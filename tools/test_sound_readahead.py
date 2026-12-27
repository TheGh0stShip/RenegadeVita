"""Sounds a level needs are read before their first use, off the game thread."""
from pathlib import Path
import platform
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / 'staging'
UPSTREAM = ROOT / 'upstream/CnC_Renegade/Code'


class SoundReadaheadTest(unittest.TestCase):
    def build_and_run(self, *flags, wrapper=()):
        with tempfile.TemporaryDirectory(prefix='renegade-readahead-') as folder:
            binary = Path(folder) / 'test'
            subprocess.run(['g++', '-std=c++17', *flags, '-g', '-D_UNIX=1', '-DRENEGADE_VITA_PORT=1',
                            '-DNDEBUG=1', '-fno-strict-aliasing', '-w', '-pthread',
                            '-include', str(ROOT / 'port/compatibility/include/msvc_compat.h'),
                            '-I' + str(ROOT / 'port/compatibility/include'),
                            '-I' + str(ROOT / 'port/filesystem'),
                            '-I' + str(STAGE / 'wwlib'), '-I' + str(STAGE / 'wwmath'),
                            '-I' + str(UPSTREAM / 'wwdebug'), '-I' + str(UPSTREAM / 'wwlib'),
                            str(ROOT / 'tools/sound_readahead_test.cpp'),
                            str(STAGE / 'wwlib/ramfile.cpp'), str(STAGE / 'wwlib/wwstring.cpp'),
                            '-o', str(binary)], check=True)
            ran = subprocess.run([*wrapper, str(binary), str(Path(folder) / 'archive')], capture_output=True, text=True, timeout=120)
            self.assertEqual(ran.returncode, 0, ran.stderr)
            self.assertIn('sound_readahead=passed', ran.stdout)

    def test_memory(self):
        self.build_and_run('-O1', '-fsanitize=address,undefined', '-fno-omit-frame-pointer')

    def test_threads(self):
        self.build_and_run('-O1', '-fsanitize=thread',
                           wrapper=('setarch', platform.machine(), '-R'))


if __name__ == '__main__':
    unittest.main()
