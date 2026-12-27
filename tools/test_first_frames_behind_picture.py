"""The first frames of a mission run while its loading picture stands.

The automatic save, the start of the scripts, the first drawing and the first
sounds took 0.4 to 0.8 s in the first visible frame, and the second one then
jumped 200 ms ahead and read what the scripts start in that time. The world and its sounds must begin with the picture gone."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.test_suspend_resume_frame_clock import extract_hook, extract_update

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / 'port/platform/vita/a31_vita_runtime.cpp'

HARNESS = r'''
#include <atomic>
#include <cstdint>
#include <cstdio>

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define TICKS_PER_SECOND 1000
#define SLOWEST_FPS 5

static std::atomic<uint32_t> g_power_resume_events(0U);
static std::atomic<uint32_t> g_power_app_resume_events(0U);
static std::atomic<uint32_t> g_power_notices(0U);
static void A30_Vita_Log(const char *, ...) {}
#include "a35_first_frames.h"
static A35FirstFrames g_first_frames;
#include "hook.inc"

static int g_now = 1000;
struct TimeManager {
	static int FrameTicks, RealFrameTicks, LastTicks;
	static int SystemTicks() { return g_now; }
	static void Update_Frame_Time()
	{
#include "update.inc"
	}
};
int TimeManager::FrameTicks = 0, TimeManager::RealFrameTicks = 0, TimeManager::LastTicks = 0;

static int g_failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::fprintf(stderr, "FAIL line %d %s\n", __LINE__, #cond); ++g_failures; } } while (0)

static int world_ms, pictures;
static uint64_t Now_Us() { return uint64_t(g_now) * 1000U; }
static bool Picture()
{
	++pictures;
	g_now += 4;
	TimeManager::Update_Frame_Time();
	CHECK(TimeManager::FrameTicks == 0 && TimeManager::RealFrameTicks == 0);
	g_now += 3;
	return true;
}
static void Frame(int work_ms, int step_ms = A35FirstFrames::STEP_MS)
{
	TimeManager::Update_Frame_Time();
	CHECK(TimeManager::FrameTicks == step_ms);
	CHECK(TimeManager::RealFrameTicks == step_ms);
	world_ms += TimeManager::FrameTicks;
	g_now += work_ms;
}
template <typename Work, typename Show>
static A35FirstFrames::Report Start(Work work, Show show)
{
	world_ms = pictures = 0;
	g_now += 20000; // the load
	const A35FirstFrames::Report report = g_first_frames.Run(Now_Us, work, show);
	CHECK(!g_first_frames.Holds_Clock());
	return report;
}
// The first frame anybody sees moves the world by its own time.
static void Visible(int since_picture_ms, int expected_ms)
{
	g_now += since_picture_ms;
	TimeManager::Update_Frame_Time();
	CHECK(TimeManager::FrameTicks == expected_ms);
}

int main()
{
	TimeManager::Update_Frame_Time();
	// In play the frame after a long one takes this step.
	Visible(789, 200);
	Visible(160, 160);

	int n = 0;
	const int m02[] = {789, 90, 38}, m02_steps[] = {5, 200, 5};
	A35FirstFrames::Report report = Start([&] { Frame(m02[n], m02_steps[n]); ++n; return true; }, Picture);
	CHECK(report.frames == 3 && report.calm && pictures == 3 && world_ms == 210);
	CHECK(report.frame_us[0] == 789000U && report.frame_us[2] == 38000U);
	Visible(10, 13);
	n = 0;
	const int m13[] = {160, 45}, m13_steps[] = {5, 160};
	report = Start([&] { Frame(m13[n], m13_steps[n]); ++n; return true; }, Picture);
	CHECK(report.frames == 2 && report.calm && world_ms == 165);

	// Always one: nobody knows how long the first will take.
	report = Start([&] { Frame(20); return true; }, Picture);
	CHECK(report.frames == 1 && report.calm && pictures == 1);

	// A mission that never gets faster starts all the same.
	n = 0;
	report = Start([&] { Frame(70, n++ == 1 ? 70 : 5); return true; }, Picture);
	CHECK(report.frames == A35FirstFrames::MOST_FRAMES && !report.calm && world_ms == 95);
	n = 0;
	report = Start([&] { Frame(900, n++ == 1 ? 200 : 5); return true; }, Picture);
	CHECK(report.frames == 2 && report.elapsed_us >= A35FirstFrames::MOST_US);

	// A menu, a message, an end or a failed picture ends it at once.
	report = Start([&] { Frame(300); return false; }, Picture);
	CHECK(report.frames == 1 && !report.calm && pictures == 0);
	report = Start([&] { Frame(300); return true; }, [] { return false; });
	CHECK(report.frames == 1 && !report.calm);

	// Sleep of the console in between is still limited afterwards.
	report = Start([&] { Frame(20); return true; }, Picture);
	g_power_resume_events.fetch_add(1U);
	Visible(60000, 200);
	Visible(33, 33);

	if (g_failures != 0) return 1;
	std::puts("first frames PASS");
	return 0;
}
'''


def compile_and_run(folder, arguments):
    binary = Path(folder) / 'test'
    subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-Wall', '-Wextra', '-Werror', '-pthread',
                    '-fsanitize=address,undefined', '-fno-omit-frame-pointer', *arguments,
                    '-o', str(binary)], check=True)
    result = subprocess.run([str(binary)], capture_output=True, text=True, timeout=120)
    return result.returncode, result.stdout + result.stderr


class FirstFramesBehindPicture(unittest.TestCase):
    def test_clock_and_end(self):
        with tempfile.TemporaryDirectory(prefix='renegade-first-frames-') as folder:
            path = Path(folder)
            (path / 'hook.inc').write_text(extract_hook(RUNTIME.read_text()))
            (path / 'update.inc').write_text(extract_update((ROOT / 'staging/combat/timemgr.cpp').read_text()))
            (path / 'harness.cpp').write_text(HARNESS)
            status, output = compile_and_run(folder, [
                '-D__vita__=1', '-DRENEGADE_VITA_PORT=1', '-I' + folder,
                '-I' + str(ROOT / 'port/platform'), str(path / 'harness.cpp')])
            self.assertEqual(status, 0, output)
            self.assertIn('first frames PASS', output)

    def test_sounds_wait(self):
        with tempfile.TemporaryDirectory(prefix='renegade-first-sounds-') as folder:
            status, output = compile_and_run(folder, [
                '-D_UNIX=1', '-DRENEGADE_MILES_MANUAL_MIX=1',
                '-I' + str(ROOT / 'port/audio/miles'), '-I' + str(ROOT / 'port/audio/vita'),
                '-I' + str(ROOT / 'port/compatibility/include'),
                str(ROOT / 'tools/host_first_frames_hold_test.cpp'),
                str(ROOT / 'port/audio/vita/renegade_wave_decoder.cpp')])
            self.assertEqual(status, 0, output)
            self.assertIn('first frames hold PASS', output)

    def test_both_starts_use_it(self):
        text = RUNTIME.read_text()
        start = text[text.index('void Run_First_Frames_Behind_Picture('):]
        start = start[:start.index('\n}\n')]
        steps = [start.index(part) for part in (
            'Renegade_Miles_Hold_Output(true);', 'g_first_frames.Run(', 'A31_Interactive_Run_Simulation_Frame();',
            'A31_Interactive_Run_Render_Frame(false)', 'Set_Static_Mesh_Upload_Limit(upload_limit);',
            'Renegade_Miles_Hold_Output(false);')]
        self.assertEqual(steps, sorted(steps))
        # Status callbacks of the save must find no loading picture to draw.
        first = text.index('Run_First_Frames_Behind_Picture(audio, loading_presenter,')
        self.assertLess(text.index('\t\t\tloading_callback.Disarm();\n'), first)
        self.assertIn('if (!start_behind_picture) loading_presenter.Release();', text[:first])
        # Reads of play, a clean count for the first visible frame, then play.
        play = text.index('\t\t\twhile (true) {\n\t\t\t\tA35FirstUseRecorder')
        self.assertLess(text.rindex('Renegade_File_Factory_Reset_Archive_Streams(reuse_archives);', 0, play), first)
        after = [text.index(part, first) for part in (
            'RenegadeVitaRenderer::Reset_Statistics();', 'loading_presenter.Release();')] + [play]
        self.assertEqual(after, sorted(after))
        again = text.index('Run_First_Frames_Behind_Picture(audio, reload_prepare_presenter,')
        self.assertLess(text.index('A31VitaScopedLoadingPresenterCallback reload_prepare_callback('), again)
        self.assertLess(text.index('world_first_render_pending = true;\n', first), again)
        self.assertLess(again, text.index('Run_Recorder_Event("restart"'))


if __name__ == '__main__':
    unittest.main()
