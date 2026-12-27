#!/usr/bin/env python3
"""Branch counts of a pilot run, for a profile guided build.

  compiler_profile.py collect --root CHECKOUT --output FRAMES.prof DUMP...
  compiler_profile.py use --root CHECKOUT --objects OBJECT_FOLDER --output FOLDER FRAMES.prof
  compiler_profile.py show FRAMES.prof

A build with RENEGADE_VITA_PGO=generate writes a dump (port/developer/
compiler_profile.cpp). 'collect' adds one or more dumps of the same sources up
into one file. 'use' is called by cmake/RenegadeCodeLayout.cmake: it writes the
files the compiler looks for and prints the sources they belong to. A source
that changed since the counts were taken is left out. The compiler itself drops
the counts of single functions whose branches differ, for example because a
header changed, so old counts can cost speed but never change what code does.

Counts taken on the host are valid for the console compiler wherever both see
the same branches; functions with console-only code are compiled as usual."""
import argparse
import hashlib
import json
import re
import struct
import sys
import zlib
from pathlib import Path

MAGIC = 0x67636461
FUNCTION, ARCS, SUMMARY = 0x01000000, 0x01a10000, 0xa1000000
HEADER = b"RVPROF1\n"
STORE = b"RVPROFS1"
# The checkout itself may be called "port": the last such folder counts.
SOURCE = re.compile(r"(?:^|/)((?:staging|port)/(?!(?:.*/)?(?:staging|port)/).*\.(?:cpp|CPP|c|C))\.gcda$")


class BadProfile(Exception):
    pass


def read_dump(path):
    """object name -> data as the compiler's library wrote it"""
    data = Path(path).read_bytes()
    if data[:8] != HEADER:
        raise BadProfile(f"{path}: not a profile dump")
    units, name, at, count = {}, None, 8, None
    while at + 5 <= len(data) and count is None:
        kind, size = data[at:at + 1], struct.unpack_from("<I", data, at + 1)[0]
        part = data[at + 5:at + 5 + size]
        if len(part) != size:
            break
        at += 5 + size
        if kind == b"N":
            name = part.decode()
            units[name] = b""
        elif kind == b"D" and name:
            units[name] += part
        elif kind == b"E" and size == 4:
            count = struct.unpack("<I", part)[0]
        else:
            raise BadProfile(f"{path}: unknown record")
    if count is None or count != len(units):
        raise BadProfile(f"{path}: cut off")
    return units


def read_unit(name, data):
    """[ident, line checksum, branch checksum, counts] per function"""
    if len(data) < 16 or struct.unpack_from("<I", data)[0] != MAGIC:
        raise BadProfile(f"{name}: not compiler data")
    functions, at = [], 16
    while at + 8 <= len(data):
        tag, size = struct.unpack_from("<Ii", data, at)
        at += 8
        if tag == 0:
            break
        if tag == FUNCTION and size == 12:
            functions.append([*struct.unpack_from("<III", data, at), []])
        elif tag == ARCS and functions:
            # A negative size stands for that many zero bytes.
            functions[-1][3] = [0] * (-size // 8) if size < 0 else list(struct.unpack_from(f"<{size // 8}Q", data, at))
        at += max(size, 0)
    return functions


def write_unit(functions, version, largest):
    out = [struct.pack("<IIII", MAGIC, version, 0, 0),
           struct.pack("<IiII", SUMMARY, 8, 1, min(largest, 0xffffffff))]
    for ident, lines, branches, counts in functions:
        out.append(struct.pack("<IiIII", FUNCTION, 12, ident, lines, branches))
        size = 8 * len(counts)
        out.append(struct.pack("<Ii", ARCS, size if any(counts) else -size))
        if any(counts):
            out.append(struct.pack(f"<{len(counts)}Q", *counts))
    out.append(struct.pack("<I", 0))
    return b"".join(out)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def collect(root, dumps):
    units = {}
    for dump in dumps:
        for name, data in read_dump(dump).items():
            match = SOURCE.search(name)
            if not match:
                continue
            functions = read_unit(name, data)
            old = units.setdefault(match[1], functions)
            if old is functions:
                continue
            if [f[:3] + [len(f[3])] for f in old] != [f[:3] + [len(f[3])] for f in functions]:
                raise BadProfile(f"{match[1]}: the dumps come from different builds")
            for mine, more in zip(old, functions):
                mine[3] = [a + b for a, b in zip(mine[3], more[3])]
    if not units:
        raise BadProfile("no known source in these dumps")
    return {name: {"source": digest(root / name), "functions": functions}
            for name, functions in sorted(units.items()) if (root / name).is_file()}


def store(path, units):
    text = json.dumps(units, separators=(",", ":"), sort_keys=True).encode()
    Path(path).write_bytes(STORE + zlib.compress(text, 9))


def load(path):
    data = Path(path).read_bytes()
    if data[:8] != STORE:
        raise BadProfile(f"{path}: not a stored profile")
    return json.loads(zlib.decompress(data[8:]))


def compiler_version(text):
    """15.2.0 -> the four characters the compiler compares"""
    major, minor = (int(x) for x in text.split(".")[:2])
    word = f"{chr(ord('A') + major // 10)}{major % 10}{minor}*"
    return struct.unpack(">I", word.encode())[0]


def use(units, root, objects, output, version):
    output.mkdir(parents=True, exist_ok=True)
    largest = max((c for u in units.values() for f in u["functions"] for c in f[3]), default=0)
    used, changed = [], []
    for name, unit in units.items():
        source = root / name
        if not source.is_file() or digest(source) != unit["source"]:
            changed.append(name)
            continue
        path = output / f"{objects}/{name}.gcda".replace("/", "#")
        data = write_unit(unit["functions"], version, largest)
        if not path.is_file() or path.read_bytes() != data:
            path.write_bytes(data)
        used.append(name)
    return used, changed


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    one = commands.add_parser("collect")
    one.add_argument("dumps", nargs="+")
    one.add_argument("--root", type=Path, required=True)
    one.add_argument("--output", required=True)
    one = commands.add_parser("use")
    one.add_argument("profile")
    one.add_argument("--root", type=Path, required=True)
    one.add_argument("--objects", required=True, help="absolute folder of the target's object files")
    one.add_argument("--compiler", required=True, help="version of the compiler that reads the counts")
    one.add_argument("--output", type=Path, required=True)
    one = commands.add_parser("show")
    one.add_argument("profile")
    options = parser.parse_args()
    try:
        if options.command == "collect":
            units = collect(options.root, options.dumps)
            store(options.output, units)
            print(f"{len(units)} units, {sum(len(u['functions']) for u in units.values())} functions")
        elif options.command == "use":
            used, changed = use(load(options.profile), options.root, options.objects.rstrip("/"),
                                options.output, compiler_version(options.compiler))
            print("\n".join(used))
            print(f"{len(used)} units with counts, {len(changed)} changed since and left out", file=sys.stderr)
        else:
            units = load(options.profile)
            functions = [f for u in units.values() for f in u["functions"]]
            print(f"{len(units)} units, {len(functions)} functions, {sum(any(f[3]) for f in functions)} of them ran, "
                  f"largest count {max(max(f[3], default=0) for f in functions)}")
    except (BadProfile, OSError) as error:
        print(f"compiler_profile: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
