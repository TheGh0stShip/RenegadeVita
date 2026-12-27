"""The game clock of the host build does not follow changes of the wall clock."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

SOURCE = r'''
#include <cassert>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
// A wall clock that is set back by 0.6 s with every reading.
static int calls;
static int Stepping_Clock(struct timeval *now, void *)
{
	now->tv_sec = 1000000 - calls++;
	now->tv_usec = 400000;
	return 0;
}
#define gettimeofday Stepping_Clock
#include "mmsystem.h"
int main()
{
	const DWORD start = timeGetTime();
	usleep(30000);
	const DWORD passed = timeGetTime() - start;
	assert(passed >= 29U && passed < 5000U);
	return 0;
}
'''


STEPPED = r'''
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include "mmsystem.h"
#include "random.h"
#include "host_stepped_time.h"
static bool stepped = false;
static std::atomic<uint32_t> milliseconds{1U};
extern "C" int Renegade_Host_Audio_Clock(DWORD *now)
{
	if (stepped) *now = milliseconds;
	return stepped;
}
// REAL_DELAY restart|keep [START]
int main(int count, char **values)
{
	usleep(1000 * atoi(values[1]));
	(void)TIMEGETTIME();
	stepped = true;
	if (values[2][0] == 'r' && !Host_Start_Stepped_Time(milliseconds, count > 3 ? values[3] : NULL)) return 2;
	for (int frame = 0; frame < 60; ++frame) {
		RandomClass variant(TIMEGETTIME()); // as in TwiddlerClass::Twiddle
		printf("%lu:%d ", (unsigned long)TIMEGETTIME(), variant(0, 4));
		milliseconds += 16U;
	}
}
'''


class HostClock(unittest.TestCase):
    def test_a_step_of_the_wall_clock_is_not_seen(self):
        with tempfile.TemporaryDirectory() as work:
            source, binary = Path(work) / 'clock.cpp', Path(work) / 'clock'
            source.write_text(SOURCE)
            subprocess.run(['g++', '-std=c++17', '-D_UNIX=1', '-DRENEGADE_VITA_PORT=1',
                            '-I' + str(ROOT / 'port/compatibility/include'),
                            str(source), '-o', str(binary)], check=True)
            subprocess.run([str(binary)], check=True, timeout=20)

    def test_stepped_time_does_not_depend_on_the_start_of_the_program(self):
        with tempfile.TemporaryDirectory() as work:
            source, binary = Path(work) / 'stepped.cpp', Path(work) / 'stepped'
            source.write_text(STEPPED)
            subprocess.run(['g++', '-std=c++17', '-fpermissive', '-w', '-fwrapv', '-D_UNIX=1', '-DRENEGADE_VITA_PORT=1',
                            '-include', str(ROOT / 'port/compatibility/include/msvc_compat.h'),
                            '-DRENEGADE_HOST_ABI_TEST=1', '-DRENEGADE_A35_ORIGINAL_WWAUDIO=1',
                            '-I' + str(ROOT / 'port/compatibility/include'), '-I' + str(ROOT / 'staging/wwlib'),
                            '-I' + str(ROOT / 'tools/host_a30_definitions'), str(source),
                            str(ROOT / 'staging/wwlib/systimer.cpp'), str(ROOT / 'staging/wwlib/random.cpp'),
                            '-o', str(binary)], check=True)

            def run(*values):
                return subprocess.run([str(binary), *map(str, values)], capture_output=True, text=True)
            first = run(0, 'restart')
            self.assertEqual(first.returncode, 0)
            self.assertTrue(first.stdout.startswith('10000:'), first.stdout[:40])
            self.assertEqual(first.stdout, run(40, 'restart').stdout)
            # Without the new start the same frames get other times and other variants.
            variants = [[pair.split(':')[1] for pair in run(delay, 'keep').stdout.split()] for delay in (0, 40)]
            self.assertNotEqual(*variants)
            self.assertNotEqual(first.stdout, run(0, 'restart', 10007).stdout)
            self.assertEqual(run(0, 'restart', 10007).stdout, run(25, 'restart', 10007).stdout)
            for wrong in ('0', '', '-5', '12x', '1000000001'):
                self.assertEqual(run(0, 'restart', wrong).returncode, 2, wrong)

    def test_the_engine_starts_its_stepped_clock_this_way(self):
        main = (ROOT / 'tools/host_a30_definitions/a31_interactive_main.cpp').read_text(encoding='utf-8')
        on = main.index('HostFixedSimulationClock = campaign_pilot')
        start = main.index('!Host_Start_Stepped_Time(HostAudioClockMilliseconds, clock_start)')
        self.assertLess(on, start)
        self.assertLess(start, main.index('"Data\\\\%s", level_mix'))



if __name__ == '__main__':
    unittest.main()
