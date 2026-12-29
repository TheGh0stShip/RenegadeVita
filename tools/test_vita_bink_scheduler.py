"""Run actual BINK update/read-ahead/drop code with deterministic media and time."""
from pathlib import Path
import os
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class BinkSchedulerTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temporary = tempfile.TemporaryDirectory(prefix="renegade-bink-")
        cls.addClassCleanup(cls.temporary.cleanup)
        directory = Path(cls.temporary.name)
        source = (ROOT / "port/platform/a4_binkmovie_boundary.cpp").read_text()

        def section(start, end):
            offset = source.index(start)
            return source[offset:source.index(end, offset)]

        (directory / "bink-scheduler-production.inc").write_text("\n".join([
            section("bool Audio_Output_Under_Pressure()", "uint32_t Read_Movie_Buttons()"),
            section("bool Drop_Pending_Video_If_Late(", "bool Submit_Video_Packet()"),
            section("void End_Demux(", "void Flush_Decoders()"),
            section("void BINKMovie::Update()", "void BINKMovie::Render()"),
        ]))
        cls.executable = directory / "bink-scheduler"
        command = ["g++", "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
                   f"-I{directory}", str(ROOT / "tools/vita_bink_scheduler_test.cpp"),
                   "-o", str(cls.executable)]
        if os.environ.get("RENEGADE_BINK_SANITIZE") == "1":
            command[2:3] = ["-O1", "-g", "-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
        subprocess.run(command, check=True, capture_output=True, text=True)

    def test_presentation_clock_rebases_only_on_resume_or_clock_rollback(self):
        source = (ROOT / "port/platform/a4_binkmovie_boundary.cpp").read_text()
        clock = source[source.index("uint32_t g_movie_resume_epoch ="):
                       source.index("size_t Queued_Audio_Samples()")]
        harness = r"""
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstddef>
int64_t now = 400;
uint32_t epoch = 9;
std::atomic<int64_t> g_presentation_start_us(0);
const char g_movie_name[] = "fixture";
void A30_Vita_Log(const char *, ...) {}
uint32_t A31_Vita_Resume_Epoch() { return epoch; }
int64_t sceKernelGetProcessTimeWide() { return now; }
""" + clock + r"""
int main() {
    assert(Current_Movie_Elapsed_Us() == 0);
    assert(Start_Presentation_Clock("draw"));
    now += 33000;
    assert(Current_Movie_Elapsed_Us() == 33000);
    now += 10000000;
    ++epoch;
    assert(!Start_Presentation_Clock("draw"));
    assert(Current_Movie_Elapsed_Us() == 33000);
    now += 250000;
    assert(Current_Movie_Elapsed_Us() == 283000);
    now = 5;
    assert(Current_Movie_Elapsed_Us() == 283000);
    now += 11000;
    assert(Current_Movie_Elapsed_Us() == 294000);
    g_presentation_start_us = 0;
    assert(Current_Movie_Elapsed_Us() == 0);
    assert(Start_Presentation_Clock("next"));
    assert(Current_Movie_Elapsed_Us() == 0);
}
"""
        exe = self.executable.with_name("movie-clock")
        subprocess.run(["g++", "-std=c++17", "-Wall", "-Werror", "-x", "c++",
                        "-", "-o", str(exe)], input=harness, text=True, check=True)
        subprocess.run([str(exe)], check=True)

    def run_case(self, name):
        result = subprocess.run([str(self.executable), name], check=True,
                                capture_output=True, text=True)
        self.assertIn(f"bink_scheduler={name} PASS", result.stdout)

    def test_interleaved_playback(self): self.run_case("interleaved-playback")
    def test_early_frame(self): self.run_case("early-frame")
    def test_briefing_audio_tail(self): self.run_case("briefing-tail")
    def test_pressure_before_eof(self): self.run_case("audio-pressure")
    def test_late_frame_after_eof(self): self.run_case("late-at-eof")
    def test_final_draw_before_completion(self): self.run_case("last-draw")
    def test_late_frame_progress(self): self.run_case("late-frame-progress")
    def test_queue_limit(self): self.run_case("queue-limit")
    def test_byte_limit(self): self.run_case("byte-limit")
    def test_allocation_failure(self): self.run_case("allocation-failure")
    def test_skip(self): self.run_case("skip")


if __name__ == "__main__":
    unittest.main()
