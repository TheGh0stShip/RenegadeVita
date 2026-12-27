"""Shared files answered from memory: same bytes, same positions, no card.

The archives are made up here. port/filesystem/renegade_asset_store.h reads
them on its thread; the original archive classes and the port's file class then
serve the same requests with and without it.
"""
import platform
import random
import struct
import subprocess
import tempfile
import unittest
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STORE = ROOT / 'port/filesystem/renegade_asset_store.h'


def write_mix(path, members):
    """The original layout: data, then index sorted by checksum, then names."""
    blob, index = bytearray(b'MIX1' + bytes(8)), []
    for name, data in members:
        index.append((zlib.crc32(name.upper().encode()), len(blob), len(data)))
        blob += data + bytes(-len(data) % 8)
    header = len(blob)
    blob += struct.pack('<I', len(index)) + b''.join(struct.pack('<III', *entry) for entry in sorted(index))
    names = len(blob)
    blob += struct.pack('<I', len(members))
    for name, _ in members:
        blob += bytes([len(name) + 1]) + name.encode() + b'\0'
    blob[4:12] = struct.pack('<II', header, names)
    path.write_bytes(blob)


def listing(names):
    body = b''.join(bytes([1, len(name) + 1]) + name.encode() + b'\0' for name in names)
    return struct.pack('<II', 0x04020527, len(body)) + body


def fixture(folder):
    noise = random.Random(5).randbytes
    data = folder / 'Data'
    data.mkdir(parents=True)
    write_mix(data / 'Always2.dat', [
        ('x1_both.w3d', b'newer' + noise(300)),
        ('always.dep', listing(['h_a_walk.w3d', 'b_listed.w3d', 'not_there.w3d'])),
        ('spark.dds', b'DDS ' + noise(70000)),
    ])
    write_mix(data / 'Always.dat', [
        ('h_a_walk.w3d', noise(9000)),
        ('always.dep', listing(['c_soldier.w3d'])),
        ('voice.wav', b'RIFF' + noise(60000)),
        ('c_soldier.w3d', noise(5000) + b'\0soldier.tga\0'),
        ('soldier.dds', b'DDS ' + noise(900)),
        ('H_B_Walk.w3d', noise(20000)),
        ('e_spark.w3d', b'\x0b\0\0\0Spark.TGA\0' + noise(50) + b'\0flash.tga\0' + b'\0absent.tga\0'),
        ('b_listed.w3d', noise(40)),
        ('w_big.w3d', noise(700000)),
        ('x1_both.w3d', b'older' + noise(300)),
        ('spark.dds', b'DDS older'),
        ('flash.tga', noise(17000)),
        ('scene.txt', b'0 Create_Object, 1, "e_spark"\r\n' * 40),
        ('ag_empty_name.w3d', b'.tga\0' + noise(16385)),
        ('e_loose.w3d', noise(33)),
        ('p_box.w3d', noise(200)),
        ('empty.w3d', b''),
    ])
    write_mix(data / 'M01.mix', [('e_level.w3d', noise(500)), ('h_a_walk.w3d', noise(77))])
    (data / 'e_loose.w3d').write_bytes(b'a loose file comes first')


class AssetStoreTests(unittest.TestCase):
    def build(self, folder, sanitizer):
        stage, compat = ROOT / 'staging', ROOT / 'port/compatibility/include'
        command = ['g++', '-std=c++17', '-O1', '-g', '-fsanitize=' + sanitizer, '-fno-omit-frame-pointer',
                   '-D_UNIX=1', '-DRENEGADE_VITA_PORT=1', '-DRENEGADE_HOST_ABI_TEST=1', '-DNDEBUG=1',
                   '-fno-strict-aliasing', '-w', '-pthread', '-include', str(compat / 'msvc_compat.h')]
        for include in [compat, ROOT / 'port/filesystem', stage / 'wwlib', stage / 'wwmath',
                        stage / 'combat', ROOT / 'upstream/CnC_Renegade/Code/wwdebug']:
            command += ['-I' + str(include)]
        command += [str(ROOT / 'tools/asset_store_test.cpp'),
                    str(ROOT / 'port/filesystem/renegade_file_factory.cpp'),
                    str(ROOT / 'port/filesystem/renegade_paths.cpp'),
                    str(ROOT / 'port/filesystem/renegade_find_files.cpp'),
                    str(stage / 'combat/ffactorylist.cpp')]
        command += [str(stage / 'wwlib' / name) for name in (
            'rawfile.cpp', 'bufffile.cpp', 'wwstring.cpp', 'chunkio.cpp', 'mixfile.cpp', 'ffactory.cpp',
            'realcrc.cpp', 'crc.cpp')]
        binary = folder / ('probe-' + sanitizer[:4])
        subprocess.run([*command, '-o', str(binary)], check=True)
        return binary

    def run_modes(self, sanitizer, modes, wrapper=()):
        with tempfile.TemporaryDirectory(prefix='asset-store-') as temporary:
            folder = Path(temporary)
            binary = self.build(folder, sanitizer)
            for mode in modes:
                root = folder / mode
                fixture(root)
                done = subprocess.run([*wrapper, str(binary), str(root), mode], capture_output=True, text=True, timeout=300)
                self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
                self.assertIn('PASS', done.stdout)

    def test_same_bytes_and_positions_without_the_card(self):
        self.run_modes('address,undefined', ('full', 'small'))

    def test_filling_and_reading_at_the_same_time(self):
        self.run_modes('thread', ('full',), wrapper=('setarch', platform.machine(), '-R'))

    def test_header_stands_alone_without_warnings(self):
        with tempfile.TemporaryDirectory(prefix='asset-store-') as temporary:
            source = Path(temporary) / 'alone.cpp'
            source.write_text('#include "renegade_asset_store.h"\nint main() { return 0; }\n')
            subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-pthread', '-fsyntax-only',
                            '-I' + str(STORE.parent), str(source)], check=True)


if __name__ == '__main__':
    unittest.main()
