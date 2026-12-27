#!/usr/bin/env python3
"""Read the script registrations compiled into a retail Scripts DLL.

DECLARE_SCRIPT expands to one static ScriptRegistrant<T> per script. Its
initializer pushes the parameter descriptor and the script name, loads the
address of the registrant and calls one shared constructor. ScriptRegistrar
matches Create_Script requests against those names only, so the set of calls to
that constructor is the complete list of scripts the DLL can create. A name
that is absent cannot be created, whatever strings the DLL holds elsewhere.

The retail DLL is only read. `--write` stores its hash, the registration count
and a digest of all names and descriptors, which lets the source registry be
compared with retail on a machine without the DLL.
"""
from __future__ import annotations

import argparse
from collections import defaultdict
import hashlib
import json
from pathlib import Path
import re
import struct
from datetime import datetime, timezone

ROOT = Path(__file__).resolve().parents[1]
RECEIPT = ROOT / 'reports/campaign/RETAIL_SCRIPT_REGISTRY.json'
IDENTIFIER = re.compile(r'[A-Za-z_]\w*')


class PeImage:
    def __init__(self, payload):
        self.payload = payload
        if payload[:2] != b'MZ':
            raise ValueError('not a PE image')
        header = struct.unpack_from('<I', payload, 60)[0]
        if payload[header:header + 4] != b'PE\0\0':
            raise ValueError('missing PE signature')
        machine, count, self.timestamp = struct.unpack_from('<HHI', payload, header + 4)
        optional = struct.unpack_from('<H', payload, header + 20)[0]
        if machine != 0x14C or struct.unpack_from('<H', payload, header + 24)[0] != 0x10B:
            raise ValueError('expected a 32-bit x86 image')
        self.linker = payload[header + 26]
        self.base = struct.unpack_from('<I', payload, header + 52)[0]
        self.sections = []
        for index in range(count):
            at = header + 24 + optional + 40 * index
            name = payload[at:at + 8].rstrip(b'\0').decode('latin1')
            _, address, size, offset = struct.unpack_from('<IIII', payload, at + 8)
            self.sections.append((name, address + self.base, offset, size))

    def offset(self, address):
        for _, start, offset, size in self.sections:
            if start <= address < start + size:
                return offset + address - start
        return None

    def string(self, address):
        start = self.offset(address)
        if start is None:
            return None
        end = self.payload.find(b'\0', start)
        text = self.payload[start:end]
        return text.decode('latin1') if end >= 0 and all(c in (9, 10, 13) or 32 <= c < 127 for c in text) else None


def registrations(payload):
    """Return ({script name: parameter descriptor}, PeImage). Raise unless complete."""
    image = PeImage(payload)
    _, start, offset, size = next(row for row in image.sections if row[0] == '.text')
    sites, calls = defaultdict(list), defaultdict(int)
    for at in range(offset, offset + size - 4):
        if payload[at] != 0xE8:
            continue
        target = start + at - offset + 5 + struct.unpack_from('<i', payload, at + 1)[0]
        calls[target] += 1
        begin = at - 15
        # push descriptor; push name; mov ecx, registrant; call constructor
        if begin < offset or (payload[begin], payload[begin + 5], payload[begin + 10]) != (0x68, 0x68, 0xB9):
            continue
        descriptor, name = (image.string(struct.unpack_from('<I', payload, begin + k)[0]) for k in (1, 6))
        if name and descriptor is not None and IDENTIFIER.fullmatch(name):
            sites[target].append((name, descriptor))
    if not sites:
        raise ValueError('no script registrations found')
    constructor = max(sites, key=lambda key: len(sites[key]))
    rows = sites[constructor]
    if len(rows) != calls[constructor]:
        raise ValueError(f'{calls[constructor] - len(rows)} registrant calls were not decoded')
    table = dict(rows)
    if len(table) != len(rows):
        raise ValueError('a script name is registered twice')
    return table, image


def digest(table):
    """Order-independent identity of a {name: descriptor} registry."""
    text = ''.join(f'{name}\0{table[name]}\n' for name in sorted(table))
    return hashlib.sha256(text.encode('latin1')).hexdigest()


def receipt(paths):
    rows = []
    for path in paths:
        payload = path.read_bytes()
        table, image = registrations(payload)
        rows.append({'file': path.name, 'sha256': hashlib.sha256(payload).hexdigest(), 'bytes': len(payload),
                     'linked_utc': datetime.fromtimestamp(image.timestamp, timezone.utc).strftime('%Y-%m-%d'),
                     'linker_major': image.linker, 'registrations': len(table), 'registry_sha256': digest(table)})
    return {'schema_version': 1, 'dlls': rows}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('dll', type=Path, nargs='+')
    parser.add_argument('--write', type=Path, help=f'store the receipt, normally {RECEIPT.relative_to(ROOT)}')
    parser.add_argument('--find', action='append', default=[], help='report whether a script name is registered')
    args = parser.parse_args()
    result = receipt(args.dll)
    if args.write:
        args.write.write_text(json.dumps(result, indent=2) + '\n')
    for path in args.dll:
        names = {name.lower() for name in registrations(path.read_bytes())[0]}
        for name in args.find:
            print(f"{path.name}: {name} {'registered' if name.lower() in names else 'not registered'}")
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
