"""Compile the gameplay HUD clock and option reader independently of the device."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

PROBE = r"""
#include "renegade_gameplay_fps.h"
#include <cassert>
using namespace RenegadeGameplayFPS;
int main(int argc, char **argv)
{
    assert(argc == 3);
    const Mode mode = Read(argv[1]);
    const int expected = argv[2][0] - '0';
    assert(static_cast<int>(mode) == expected);
    assert(Visible(mode) == (expected == 1 || expected == 2));
    assert(Reduced(mode) == (expected == 2 || expected == 3));
    assert(Display_Top(true, 0) == 8);
    assert(Display_Top(false, 0) == 112);
    assert(Display_Top(false, 108) == Display_Top(false, 0));
    assert(Display_Top(false, 137) == 141);
    assert(Display_Top(true, 137) == 141);
    Counter hz;
    // The first timestamp is an endpoint. Fifteen intervals give a
    // quarter-second reading without waiting for a whole second.
    for (int i = 0; i < 15; ++i) hz.Presented(16683ULL * i);
    assert(!hz.ready);
    hz.Presented(16683ULL * 15);
    assert(hz.ready && hz.tenths == 599 && hz.intervals == 0);
    for (int i = 16; i <= 60; ++i) hz.Presented(16683ULL * i);
    assert(hz.tenths == 599 && hz.intervals == 0);
    const uint64_t start = hz.start;
    // An abrupt drop changes the visible result at the next boundary.
    // Weight the actual 250245 and 280000 us spans, not their two rates.
    for (int i = 1; i <= 6; ++i) hz.Presented(start + 40000ULL * i);
    assert(hz.tenths == 599);
    hz.Presented(start + 280000ULL);
    assert(hz.tenths == 415);
    for (int i = 8; i <= 25; ++i) hz.Presented(start + 40000ULL * i);
    assert(hz.tenths == 250 && hz.intervals == 0);
    hz.Presented(hz.start + 2000000ULL);
    assert(hz.tenths == 5);  // A two-second stall remains visible.
    const uint64_t recovery = hz.start;
    for (int i = 1; i <= 15; ++i) hz.Presented(recovery + 16683ULL * i);
    assert(hz.tenths == 599);
    hz.Presented(hz.start + 45000);
    hz.Presented(hz.start + 10000);  // Backwards within the same span.
    assert(!hz.ready && hz.previous_us == 0 && hz.intervals == 0);
    hz = Counter();          // Pause, suspend and a live world reload reset the window.
    hz.Presented(6000000000ULL);
    assert(!hz.ready && hz.intervals == 0 && hz.previous_us == 0 && hz.carry_us == 0);
    int updates = 0;
    for (int i = 1; i <= 300; ++i) {
        hz.Presented(6000000000ULL + 33334ULL * i);
        updates += hz.intervals == 0;
    }
    assert(hz.ready && hz.tenths == 300 && updates == 40);
    return 0;
}
"""


class GameplayFPSTest(unittest.TestCase):
    def test_live_reload_discards_the_previous_world_before_warmup(self):
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text(encoding="latin1")
        begin = runtime.index("world_first_render_pending = true;")
        warmup = runtime.index("Run_First_Frames_Behind_Picture(audio, reload_prepare_presenter,", begin)
        # Restart reuses the HUD. Drop the old sample even on a round change
        # that doesn't run the campaign's hidden frames.
        reset = runtime.index("if (fps) fps->counter = RenegadeGameplayFPS::Counter();", begin)
        self.assertLess(reset, runtime.rindex("if (campaign_restart) {", begin, warmup))
        self.assertNotIn("fps->counter.Presented(", runtime[begin:warmup])

    def test_clock_and_opt_in(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "fps"
            flag = Path(folder) / "option"
            subprocess.run(["g++", "-std=c++11", "-Wall", "-Wextra", "-Werror", "-no-pie",
                            "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-x", "c++",
                            "-I", str(ROOT / "port/platform"), "-", "-o", str(exe)],
                           input=PROBE, text=True, check=True, timeout=30)
            for data, mode in ((None, 0), (b"", 0), (b"RVFPS1 1\n", 1), (b"RVFPS1 2\n", 2),
                               (b"RVFPS1 3\n", 3), (b"RVFPS1 2\nx", 0), (b"RVFPS1 2", 0),
                               (b"RVFPS1 3", 0), (b"RVFPS1 3\nx", 0), (b"RVFPS1 4\n", 0)):
                if data is not None:
                    flag.write_bytes(data)
                with self.subTest(data=data):
                    subprocess.run([str(exe), str(flag), str(mode)], check=True, timeout=5)
