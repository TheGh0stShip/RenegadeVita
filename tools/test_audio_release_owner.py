"""Sounds that have ended are released by the game thread, after their delay."""
import os
from pathlib import Path
import subprocess
import unittest

ROOT = Path(__file__).resolve().parents[1]


class AudioReleaseOwnerTest(unittest.TestCase):
    def probe(self, name):
        binary = os.environ.get('RENEGADE_HOST_RUNTIME',
                                str(ROOT / 'build/host-a31-asan/a31_m00_interactive_runtime'))
        result = subprocess.run([binary, name], capture_output=True, text=True, timeout=60)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        return result.stdout

    def test_game_thread_releases(self):
        self.assertIn('before_update=0 after_update=1 at_end=2 other_thread=0',
                      self.probe('--audio-release-owner-selftest'))

    def test_destructors_run_without_the_list_lock(self):
        self.assertIn('destroyed=2', self.probe('--audio-release-selftest'))

    def test_flush_keeps_late_objects(self):
        self.assertIn('destroyed_before_end=2049', self.probe('--audio-flush-enqueue-selftest'))


if __name__ == '__main__':
    unittest.main()
