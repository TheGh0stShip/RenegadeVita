"""Missed vblanks and cache ages follow the frames that reach the display."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RENDERER = ROOT / "port/renderer/vita/ww3d_vita_renderer.cpp"

WINDOW = r"""
#include "ww3d_vita_present_window.h"
#include <cassert>
using RenegadeVitaRenderer::PresentWindow;
int main()
{
    PresentWindow w = {};
    unsigned vcount = 0xFFFFFFF0U;            // the counter may wrap
    assert(!w.Record(vcount, 5000));          // only a starting point
    // A full queue: a swap returns in the same vblank as the last one, the
    // next one two later. The display shows a new picture every vblank.
    bool done = false;
    unsigned single_swaps = 0;
    for (int i = 0; i < 120; ++i) {
        const unsigned step = i % 2 ? 2 : 0;
        vcount += step;
        if (step > 1) single_swaps += step - 1;
        assert(!done);
        done = w.Record(vcount, 100);
    }
    assert(done && w.Vblanks() == 120 && w.Missed() == 0 && w.max_delta == 2);
    assert(single_swaps == 60);               // what the sum over swaps reported
    assert(w.swap_us == 12000 && w.peak_us == 100);
    // 30 frames a second: every second vblank has no new picture, and the
    // window starts where the last one ended.
    w.Restart();
    for (int i = 0; i < 120; ++i) { vcount += 2; done = w.Record(vcount, i); }
    assert(done && w.Vblanks() == 240 && w.Missed() == 120 && w.peak_us == 119);
    w.Restart();
    // One long stall counts with its full length.
    for (int i = 0; i < 120; ++i) { vcount += i == 60 ? 31 : 1; done = w.Record(vcount, 0); }
    assert(done && w.Missed() == 30 && w.max_delta == 31);
    assert(w.swap_us == 0 && w.peak_us == 0);  // nothing left of the window before
}
"""

FRAMES = r"""
#include <cassert>
#include <cstdint>
struct Statistics { bool initialized; uint32_t frames, presented_frames; };
static void Opaque_Sort_Barrier() {}
Statistics g_statistics = {};
#include "frames.inc"
int main()
{
    // Before the renderer runs nothing is counted.
    End_Frame(true);
    assert(g_statistics.presented_frames == 0);
    g_statistics.initialized = true;
    unsigned windows = 0;
    for (uint32_t shown = 1; shown <= 1200; ++shown) {
        for (uint32_t scene = 0; scene < 1 + shown % 4; ++scene) {   // shadow textures and the like
            Begin_Frame(true, true, 0, 0, 0);
            assert(Shown_Frame() == shown);
            End_Frame(false);
            assert(Shown_Frame() == shown);
        }
        Begin_Frame(true, true, 0, 0, 0);
        assert(Shown_Frame() == shown);
        windows += Shown_Frame() % 120U == 0U;
        End_Frame(true);
    }
    assert(g_statistics.presented_frames == 1200 && g_statistics.frames == 1200 + 3000);
    assert(windows == 10);
}
"""


def body(source, signature):
    start = source.index(signature)
    return source[start:source.index("\n}\n", start) + 3]


def run(main, include=None):
    with tempfile.TemporaryDirectory(prefix="shown-frames-") as folder:
        if include is not None:
            (Path(folder) / "frames.inc").write_text(include)
        binary = Path(folder) / "test"
        subprocess.run(["g++", "-std=c++17", "-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                        "-I", folder, "-I", ROOT / "port/renderer/vita", "-x", "c++", "-", "-o", binary],
                       input=main, text=True, check=True)
        return subprocess.run([binary], capture_output=True, text=True, timeout=30)


class ShownFrameTests(unittest.TestCase):
    def test_missed_vblanks_over_a_window(self):
        result = run(WINDOW)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_off_screen_scenes_are_not_shown_frames(self):
        source = RENDERER.read_text()
        include = "\n".join(body(source, name) for name in (
            "uint32_t Shown_Frame()", "void Begin_Frame(bool clear_color", "void End_Frame(bool present)"))
        result = run(FRAMES, include)
        self.assertEqual(result.returncode, 0, result.stderr)
        broken = include.replace("return g_statistics.presented_frames + 1U;", "return g_statistics.frames;")
        self.assertNotEqual(broken, include)
        self.assertNotEqual(run(FRAMES, broken).returncode, 0)

    def test_the_renderer_uses_shown_frames(self):
        source = RENDERER.read_text()
        reset = source.split("void Reset_Statistics()", 1)[1].split("g_statistics = {};", 1)[0]
        self.assertIn("g_present_window = {};", reset)
        self.assertIn("g_present_window_scenes = 0U;", reset)
        # The raw count is raised once and logged per window, nothing else.
        uses = re.findall(r".*g_statistics\.frames\b.*", source)
        self.assertEqual(len(uses), 3, uses)
        for text in ("g_skin_deform_cache.Begin_Frame(Shown_Frame());",
                     "const bool diagnostics = !RenegadeGameplayFPS::Reduced(RenegadeGameplayFPS::Setting());",
                     "if ((Shown_Frame() % Controller::WINDOW) != 0U) return;",
                     "g_pool_reserve.Measured(memory.all_free, Shown_Frame());",
                     "window.Missed(), window.Vblanks()"):
            self.assertIn(text, source)
        self.assertEqual(source.count("const uint32_t frame = Shown_Frame();"), 2)
        # Always age the program cache. Only sample it when diagnostics are on.
        self.assertRegex(source, r"RenegadeVitaFfpProgramWarm::End_Frame\(Shown_Frame\(\)\);\s*"
                                 r"if \(diagnostics && Shown_Frame\(\) % 120U == 0U\) \{\s*"
                                 r"RenegadeVitaFfpProgramWarm::Sample_Window\(Shown_Frame\(\)\);")


if __name__ == "__main__":
    unittest.main()
