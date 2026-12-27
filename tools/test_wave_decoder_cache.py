"""Decoded sounds: same samples from the block loops, and what a level keeps."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class WaveDecoderCacheTest(unittest.TestCase):
    def test_decoder_and_cache(self):
        with tempfile.TemporaryDirectory(prefix='renegade-wave-') as folder:
            probe = Path(folder) / 'probe'
            subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
                '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                '-DRENEGADE_MILES_MANUAL_MIX=1', '-D_UNIX=1', '-pthread',
                '-I', str(ROOT / 'port/audio/miles'), '-I', str(ROOT / 'port/compatibility/include'),
                '-I', str(ROOT / 'port/audio/vita'), str(ROOT / 'tools/wave_decoder_cache_test.cpp'),
                str(ROOT / 'port/audio/vita/renegade_wave_decoder.cpp'),
                str(ROOT / 'port/audio/vita/renegade_miles_provider.cpp'), '-o', str(probe)], check=True)
            ran = subprocess.run([str(probe)], capture_output=True, text=True, timeout=120)
            self.assertEqual(ran.returncode, 0, ran.stderr)

    def test_script_sound_table_is_current(self):
        subprocess.run(['python3', str(ROOT / 'tools/list_script_sounds.py'), '--check'], check=True)


if __name__ == '__main__':
    unittest.main()
