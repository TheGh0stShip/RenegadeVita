"""Export the reviewed dev433 GXP table as a reproducible, tagged disk cache.

Only data from the checked-in renderer and the pinned license texts can
enter the archive. No device connection or user cache is involved.
"""
import argparse
import hashlib
from pathlib import Path
import re
import struct
import zipfile
import zlib

if __package__:
    from .pack_ffp_programs import leaf
else:
    from pack_ffp_programs import leaf

ROOT = Path(__file__).resolve().parents[1]
RENDERER = ROOT / 'port/renderer/vita'
TAG = '6e7fe40-m28-w0-p1ebc26ded322'
PACK_SHA256 = '8f691532c435c7b2349f2b594320af68ae615b8062a566f474a2213ad91edd6b'
LICENSES = {
    'COPYING': '3972dc9744f6499f0f9b2dbf76696f2ae7ad8af9b23dde66d6af86c9dfb36986',
    'COPYING.LESSER': 'e3a994d82e644b03a792a930f574002658412f62407f5fee083f2555c5f23118',
}
NOTICE = """Renegade Vita by TheGh0stShip | PS Vita and PlayStation TV
Optional developer cache for the exact ffp- folder tag in this archive.
The dev433 VPK already contains these programs. Players can skip this ZIP.
Do not replace an existing cache or rename this directory for another build.

Fixed-function shaders compiled from vitaGL, modified for Renegade Vita.
vitaGL copyright 2017-2020 Rinnegatamante and contributors.
See COPYING and COPYING.LESSER for license terms.
vitaGL source https://github.com/Rinnegatamante/vitaGL/tree/6e7fe40292e8f1d10f9a94ff2cd2f4fb1ba452a5
Port patches and build scripts https://github.com/TheGh0stShip/RenegadeVita/tree/A3.5-dev433
Instructions https://github.com/TheGh0stShip/RenegadeVita/blob/main/docs/SHADERS.md
"""


def pack_programs(text=None):
    """((stage, mask, low, high) -> program bytes, keys in pack order, likely
    count, links and tag) of the shipped pack."""
    if text is None:
        text = (RENDERER / 'ffp_program_pack.inc').read_text(encoding='ascii')
    tag = re.search(r'PackTag\[\] = "([^"]+)"', text).group(1)
    count, likely, link_count = map(int, re.search(
        r'PackEntries = (\d+), PackLikely = (\d+), PackLinks = (\d+)', text).groups())
    table = [tuple(map(int, row)) for row in re.findall(
        r'\{(\d+)U, (\d+)U, (\d+)U\}', text[:text.index('PackData[] = {')])]
    data = b''.join(struct.pack('<I', int(value, 16)) for value in re.findall(
        r'0x([0-9a-f]+)U', text[text.index('PackData[] = {'):]))
    parts = [zlib.decompress(data[start:start + packed]) for start, packed, _ in table]
    if [len(part) for part in parts] != [size for _, _, size in table]:
        raise ValueError('invalid decompressed block lengths')
    index, blocks = parts[0], parts[1:]
    programs, keys = {}, []
    for number in range(count):
        mask, low, high, block, offset = struct.unpack_from('<3I2H', index, number * 16)
        start = (offset & 0x7fff) * 16
        size = (struct.unpack_from('<I', blocks[block], start + 8)[0] + 3) & ~3
        keys.append(('v' if offset & 0x8000 else 'f', mask, low, high))
        programs[keys[-1]] = blocks[block][start:start + size]
    start = count * 16 + ((count * 2 + 3) & ~3)
    links = {(vertex, *keys[entry][1:], blend) for vertex, blend, entry in (
        struct.unpack_from('<3I', index, start + number * 12) for number in range(link_count))}
    return programs, keys, likely, links, tag


def cache_files():
    text = (RENDERER / 'ffp_program_pack.inc').read_text(encoding='ascii')
    if hashlib.sha256(text.encode('ascii')).hexdigest() != PACK_SHA256:
        raise ValueError('review the changed pack before exporting it')
    programs, keys, likely, links, tag = pack_programs(text)
    if (tag, len(programs), len(keys), likely, len(links)) != (TAG, 1386, 1386, 39, 83):
        raise ValueError('unexpected program table')
    files = {}
    for key, data in programs.items():
        if (len(data) < 128 or len(data) > 8192 or data[:4] != b'GXP\0'
                or (struct.unpack_from('<I', data, 8)[0] + 3) & ~3 != len(data)
                or struct.unpack_from('<I', data, 20)[0] & 1 != (key[0] == 'f')):
            raise ValueError('invalid shader ' + leaf(key))
        files[leaf(key)] = data
    # Match the runtime's bounded record, not all 1,386 on-disk programs.
    vertex = [f'v {mask:08X}' for stage, mask, _, _ in keys[:likely] if stage == 'v']
    fragment = [f'f {mask:08X} {lo:08X} {hi:08X}'
                for stage, mask, lo, hi in keys[:likely] if stage == 'f']
    if (len(files), len(vertex), len(fragment)) != (1386, 5, 34):
        raise ValueError('unexpected cache layout')
    rows = ['renegade-vgl-ffp-keys 1', 'tag ' + tag, *vertex, *fragment, 'end 5 34', '']
    files['program-keys.txt'] = '\n'.join(rows).encode('ascii')
    return {'ffp-' + tag + '/' + name: data for name, data in files.items()}


def export_cache(output, source):
    files = cache_files()
    files['README.txt'] = NOTICE.encode('ascii')
    for name, digest in LICENSES.items():
        data = (source / name).read_bytes()
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError('unexpected vitaGL license ' + name)
        files[name] = data
    with zipfile.ZipFile(output, 'x') as archive:
        for name, data in sorted(files.items()):
            info = zipfile.ZipInfo(name)  # Fixed date, permissions and platform.
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            archive.writestr(info, data, compress_type=zipfile.ZIP_STORED)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path, help='a new ZIP file')
    parser.add_argument('--vitagl', type=Path, default=ROOT / 'build/deps/vitagl-demo/source')
    args = parser.parse_args()
    export_cache(args.output, args.vitagl)
    print(hashlib.sha256(args.output.read_bytes()).hexdigest(), args.output.name, sep='  ')
