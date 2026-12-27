"""Waiting for a worker thread must not hang with the console's pthread library."""
from pathlib import Path
import re
import shutil
import signal
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / 'staging'
UPSTREAM = ROOT / 'upstream/CnC_Renegade/Code'
MODEL = ROOT / 'tools/console_condition_model.h'


def run(*arguments, timeout=100):
    with tempfile.TemporaryDirectory(prefix='renegade-console-wait-') as folder:
        binary = Path(folder) / 'test'
        subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-w', '-pthread', *map(str, arguments),
                        str(ROOT / 'tools/console_condition_test.cpp'), '-o', str(binary)], check=True)
        return subprocess.run([str(binary)], capture_output=True, text=True, timeout=timeout)


class ConsoleConditionTest(unittest.TestCase):
    def test_one_condition_for_two_sides_hangs(self):
        # Shows that the other tests can fail.
        self.assertEqual(run().returncode, -signal.SIGALRM)

    def test_sound_readahead(self):
        ran = run('-DTEST_READAHEAD', '-D_UNIX=1', '-DRENEGADE_VITA_PORT=1', '-DNDEBUG=1', '-fno-strict-aliasing',
                  '-include', ROOT / 'port/compatibility/include/msvc_compat.h',
                  *('-I%s' % path for path in (ROOT / 'port/compatibility/include', ROOT / 'port/filesystem',
                                               STAGE / 'wwlib', STAGE / 'wwmath', UPSTREAM / 'wwdebug', UPSTREAM / 'wwlib')),
                  STAGE / 'wwlib/ramfile.cpp', STAGE / 'wwlib/wwstring.cpp')
        self.assertEqual((ran.returncode, ran.stdout), (0, 'console_condition=passed\n'))

    def test_flight_recorder(self):
        ran = run('-DTEST_FLIGHT_RECORDER', '-include', MODEL, '-I%s' % (ROOT / 'port/developer'),
                  ROOT / 'port/developer/a35_campaign_flight_recorder.cpp',
                  ROOT / 'port/developer/a35_script_lookup_telemetry.cpp')
        self.assertEqual((ran.returncode, ran.stdout), (0, 'console_condition=passed\n'))

    def test_model_matches_the_library(self):
        # sem_post signals before it looks at the counter, and a wait lasts
        # 500 us before the thread asks again.
        gxx = shutil.which('arm-vita-eabi-g++')
        if gxx is None:
            self.skipTest('console compiler not found')
        library = subprocess.run([gxx, '-print-file-name=libpthread.a'], capture_output=True, text=True, check=True).stdout.strip()
        code = subprocess.run([str(Path(gxx).with_name('arm-vita-eabi-objdump')), '-dr', library],
                              capture_output=True, text=True, check=True).stdout
        post = re.search(r'<sem_post>:\n(.*?)\n\n', code, re.S).group(1)
        self.assertLess(post.index('pte_osSemaphorePost'), post.index('cmp\tr2, #0'))
        wait = re.search(r'<pte_osSemaphoreCancellablePend>:\n(.*?)\n\n', code, re.S).group(1)
        self.assertRegex(wait, r'#500\b')


if __name__ == '__main__':
    unittest.main()
