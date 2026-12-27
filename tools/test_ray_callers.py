"""Rays are charged to the function that cast them, split by static and moving objects."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.ray_callers import read_log, table
from tools.test_frame_profile import PROCESSMGR_H, PROFILE_CPP, PROFILE_INCLUDE, ROOT, THREADMGR_H

SOURCE = r"""
#include "renegade_vita_frame_profile.h"
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
static uint64_t g_now = 1000000000ULL;
SceUInt64 sceKernelGetProcessTimeWide(void) { return g_now; }
SceUInt32 sceKernelGetProcessTimeLow(void) { return static_cast<SceUInt32>(g_now); }
SceInt64 sceKernelGetSystemTimeWide(void) { return static_cast<SceInt64>(g_now); }
SceUID sceKernelGetThreadId(void) { return 5; }
int sceKernelGetThreadInfo(SceUID, SceKernelThreadInfo *) { return -1; }
// port/developer/frame_load.cpp: no GPU times here.
void Frame_Load_Profile_Fields(char *text, size_t capacity) { if (capacity != 0U) text[0] = 0; }
int A30_Vita_Log(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    vprintf(format, arguments);
    va_end(arguments);
    return 0;
}
#define KEEP __attribute__((noinline))
KEEP bool Cast(bool moving)
{
    RenegadeRayProfile ray(__builtin_return_address(0));
    g_now += 30;
    if (!moving) return true;
    ray.Moving_Objects();
    g_now += 12;
    return false;
}
KEEP void Soldier_Sees() { Cast(true); asm volatile(""); }
KEEP void Rain_Falls() { for (int i = 0; i < 3; ++i) { Cast(false); asm volatile(""); } }
int main()
{
    Renegade_Frame_Profile_Configure();
    Soldier_Sees();   // loading: not part of a frame
    for (int frame = 0; frame < 240; ++frame) {
        Renegade_Frame_Profile_Begin_Frame();
        Soldier_Sees();
        if (frame >= 120) Rain_Falls();
        Renegade_Frame_Profile_End_Frame(1000);
    }
}
"""


class RayCallerTests(unittest.TestCase):
    def test_named_callers(self):
        with tempfile.TemporaryDirectory(prefix="ray-callers-") as folder:
            folder = Path(folder)
            kernel = folder / "psp2/kernel"
            kernel.mkdir(parents=True)
            (kernel / "processmgr.h").write_text(PROCESSMGR_H)
            (kernel / "threadmgr.h").write_text(THREADMGR_H)
            (folder / "rays.cpp").write_text(SOURCE)
            binary = folder / "rays"
            subprocess.run(["g++", "-std=c++17", "-O1", "-g", "-fno-optimize-sibling-calls",
                            "-DRENEGADE_VITA_FRAME_PROFILE=1", "-DRENEGADE_VITA_DEVELOPMENT_CHECKPOINT=1",
                            "-I", folder, "-I", PROFILE_INCLUDE, PROFILE_CPP, folder / "rays.cpp",
                            "-o", binary, "-pthread"], check=True)
            log = subprocess.run([binary], check=True, capture_output=True, text=True).stdout
            rows, frames, omitted = table(log, str(binary))
            self.assertEqual((frames, omitted), (240, 0))
            self.assertEqual([(r["function"], r["calls"], r["static_us"], r["dynamic_us"]) for r in rows],
                             [("Rain_Falls()", 360, 10800, 0), ("Soldier_Sees()", 240, 7200, 2880)])
            rows, frames, _ = table(log, str(binary), last=0)
            self.assertEqual((len(rows), frames), (1, 120))

    def test_continued_lines_count_their_frames_once(self):
        head = "A4 rays v1: window=3 frames=120 first=%d callers=11 omitted=4 offset:calls:static_us:dynamic_us"
        totals, frames, omitted = read_log(head % 0 + " +10:1:2:3 -A:4:5:6\n" + head % 10 + " +20:7:8:9\n")
        self.assertEqual(totals, {16: [1, 2, 3], -10: [4, 5, 6], 32: [7, 8, 9]})
        self.assertEqual((frames, omitted), (120, 4))

    def test_the_scene_ray_uses_it(self):
        source = (ROOT / "staging/wwphys/pscene_collision.cpp").read_text(encoding="latin-1")
        body = source.split("bool PhysicsSceneClass::Cast_Ray(", 1)[1].split("\n}", 1)[0]
        self.assertIn("RenegadeRayProfile ray_profile(__builtin_return_address(0));", body)
        self.assertLess(body.index("StaticCullingSystem->Cast_Ray"), body.index("ray_profile.Moving_Objects()"))
        self.assertLess(body.index("ray_profile.Moving_Objects()"), body.index("DynamicCullingSystem->Cast_Ray"))


if __name__ == "__main__":
    unittest.main()
