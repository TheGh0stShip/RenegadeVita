"""Physical controller use is told apart from resting sticks and reported so that the end of a long log shows it."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

PROGRAM = r'''
#include "renegade_vita_physical_input.h"
#include <cassert>
using namespace RenegadeVitaPhysicalInput;
int main() {
    // Resting values recorded on a handheld.
    const Sample idle = {0U, 126, 138, 132, 118, false};
    const Sample stick = {0U, 126, 0, 132, 127, false}, press = {0x4000U, 128, 128, 128, 128, false};
    const Sample touch = {0U, 128, 128, 128, 128, true};
    assert(!In_Use(idle) && In_Use(stick) && In_Use(press) && In_Use(touch));

    State state;
    assert(Observe(state, idle, 1000U) == REPORT_WATCH);        // announced once at the start
    assert(Observe(state, idle, 2000U) == REPORT_NONE);
    assert(Observe(state, press, 3000U) == REPORT_USED);        // the first use is reported at once
    assert(Observe(state, press, 4000U) == REPORT_NONE && state.uses == 1U);   // one held press is one use
    assert(Observe(state, idle, 5000U) == REPORT_NONE);
    assert(Observe(state, stick, 6000U) == REPORT_NONE && state.uses == 2U);
    assert(Observe(state, idle, 7000U) == REPORT_NONE);
    assert(Observe(state, idle, 3000U + kReportUs) == REPORT_WATCH && state.uses == 2U);  // the count stays visible
    assert(Observe(state, touch, 4000U + 2U * kReportUs) == REPORT_USED && state.uses == 3U);
}
'''


class PhysicalInputTests(unittest.TestCase):
    def test_use_and_reports(self):
        with tempfile.TemporaryDirectory() as work:
            source = Path(work) / 'physical.cpp'
            source.write_text(PROGRAM)
            subprocess.run(['c++', '-std=c++17', '-Wall', '-Werror', '-fsanitize=undefined,address',
                            '-I', str(ROOT / 'port/platform'), str(source), '-o', work + '/physical'], check=True)
            subprocess.run([work + '/physical'], check=True)

    def test_sample_is_taken_before_anything_is_merged(self):
        source = (ROOT / 'port/platform/renegade_directinput.cpp').read_text()
        taken = source.index('const SceCtrlData physical = controller;')
        self.assertLess(source.index('sceCtrlPeekBufferPositive(0, &controller, 1)'), taken)
        for merged in ('Apply_Replay_Sample(controller);', 'RenegadeVitaDevInput::Apply(controller);'):
            self.assertLess(taken, source.index(merged))
        self.assertIn('Observe_Physical_Input(physical, front_touch.down);', source)


if __name__ == '__main__':
    unittest.main()
