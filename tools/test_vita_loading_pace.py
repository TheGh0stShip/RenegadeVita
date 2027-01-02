"""Loading screen: when it is drawn, what a phase cost, and no wait after the end."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / 'port/platform/vita/a31_vita_runtime.cpp'
COMBAT = ROOT / 'staging/combat/combat.cpp'
CMAKE = ROOT / 'CMakeLists.txt'

PACE = r'''
#include "renegade_vita_loading_pace.h"
#include <cstdio>
#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); ++bad; } } while (0)
int main()
{
	int bad = 0;
	RenegadeVitaLoadingPace pace;
	const uint32_t interval = 250000U;
	RenegadeStorageTime storage = {};
	CHECK(pace.Due(5U, interval, false));	// the first picture
	pace.Drew(5U, 14005U);
	// Two seconds of short work, one call of the presenter each millisecond.
	unsigned drawn = 0U;
	uint64_t now = 14005U, last = 5U, longest = 0U;
	while (now < 2000000U) {
		now += 1000U;
		if (!pace.Due(now, interval, false)) continue;
		if (now - last > longest) longest = now - last;
		last = now;
		pace.Drew(now, now + 14000U);
		now += 14000U;
		++drawn;
	}
	CHECK(drawn >= 7U && drawn <= 8U);
	CHECK(longest >= interval && longest < interval + 16000U);
	CHECK(pace.Due(now, interval, true));	// a step of the bar is shown at once
	CHECK(pace.Due(1U, interval, false));	// a clock that went back never blocks

	// The first line has no begin; the second gets the time between the two.
	RenegadeVitaLoadingPace::Phase phase = pace.End_Phase(now, storage);
	CHECK(phase.elapsed_ms == 0U && phase.reads == 0U);
	CHECK(phase.drawn == drawn + 1U && phase.draw_ms == 14U * (drawn + 1U));
	storage.reads = 40U; storage.us = 233000U; storage.bytes = 2860641U;
	pace.Drew(now + 100U, now + 14100U);
	phase = pace.End_Phase(now + 900000U, storage);
	CHECK(phase.elapsed_ms == 900U && phase.drawn == 1U && phase.draw_ms == 14U);
	CHECK(phase.reads == 40U && phase.read_ms == 233U && phase.read_kb == 2793U);
	phase = pace.End_Phase(now + 901000U, storage);
	CHECK(phase.elapsed_ms == 1U && phase.drawn == 0U && phase.draw_ms == 0U && phase.reads == 0U);
	return bad;
}
'''

WAIT = r'''
#include <cstdio>
struct ThreadClass { static int slept; static void Sleep_Ms(int ms) { slept += ms; } };
int ThreadClass::slept = 0;
struct { int left; bool Is_Running() { return left > 0; } } thread;
struct CombatManager { static bool Is_Load_Level_Complete(void); };
%s
int main()
{
	thread.left = 0;
	const bool done = CombatManager::Is_Load_Level_Complete();
	printf("%%d %%d\n", done, ThreadClass::slept);
	ThreadClass::slept = 0;
	thread.left = 1;
	const bool running = !CombatManager::Is_Load_Level_Complete();
	printf("%%d %%d\n", running, ThreadClass::slept);
}
'''

LOADING_PREAMBLE = r'''
#include "renegade_load_io.h"
#include "renegade_vita_loading_pace.h"
#include <cstdint>
#include <initializer_list>
static uint64_t now;
static unsigned pictures, services, ticks, textures, mode;
static uint64_t sceKernelGetProcessTimeWide() { return now; }
enum { SCE_KERNEL_POWER_TICK_DEFAULT };
static void sceKernelPowerTick(int) { ++ticks; }
static unsigned Renegade_File_Factory_Get_Load_Io_Mode() { return mode; }
static void A30_Vita_Log(const char *, ...) {}
static void Apply_Original_Loading_Presentation_Rect(const char *, bool) {}
'''

CALLBACK = LOADING_PREAMBLE + r'''
#define IS_MISSION false
static void Commando_Render_Original_Loading_Screen(void *, bool) {}
struct A31ClientConnect { static void Service_Loading(uint32_t) { ++services; } };
struct cNetwork { static void Update() {} };
struct TextureLoader { static void Update(void (*)()) { ++textures; } };
struct CombatManager { static int Get_Load_Progress() { return 0; } static void Set_Load_Progress(int) {} };
// The presenter asks its clock again, a little later: the services before it take their time.
static unsigned late, asked, dropped;
static uint64_t last_picture, longest;
struct Presenter {
	RenegadeVitaLoadingPace Pace;
	bool Picture_Due(uint64_t now_us, uint32_t interval_us) const { return Pace.Due(now_us, interval_us, false); }
	void Render_Original_Progress(const char *, bool, int step)
	{
		++services; ++ticks;
		now += late * (100U + asked++ * 700U %% 2000U);
		if ((mode & RENEGADE_LOAD_IO_REPAINT_CADENCE) != 0U &&
			!Pace.Due(now, Renegade_Load_Io_Substatus_Repaint_Interval_Us(mode), step >= 0)) { ++dropped; return; }
		Pace.Drew(now, now);
		if (pictures++ != 0U && now - last_picture > longest) longest = now - last_picture;
		last_picture = now;
	}
} presenter;
static Presenter *g_active_loading_presenter;
static void *g_original_reload_loading_screen;
%s
int main()
{
	for (unsigned active = 0; active < 2; ++active) for (unsigned value : {3U, 7U}) {
		mode = value; g_active_loading_presenter = active ? &presenter : NULL;
		pictures = services = ticks = textures = 0; now += 1000000U;
		for (int call = 0; call < 2000; ++call) { now += 1000U; A31_Vita_Render_Original_Loading_Callback("status", -1); }
		printf("%%u %%u %%u %%u\n", pictures, services, ticks, textures);
	}
	// A minute with a call each millisecond, and some time before the second question.
	late = 1; pictures = 0;
	for (int call = 0; call < 60000; ++call) { now += 1000U; A31_Vita_Render_Original_Loading_Callback("status", -1); }
	printf("%%u %%u\n", dropped, unsigned(longest / 1000U));
	// A step of the bar, drawn without the callback, counts as a picture too.
	presenter.Render_Original_Progress("step", true, 3);
	pictures = 0;
	for (int call = 0; call < 200; ++call) { now += 1000U; A31_Vita_Render_Original_Loading_Callback("status", -1); }
	printf("%%u\n", pictures);
}
'''


# Exercise the real presenter and synchronous callback in the same translation
# unit. Long texture queues can pump the supplied callback repeatedly, with no
# matching game frame. Count both network owners separately from finished work.
LOADING_SERVICE = LOADING_PREAMBLE + r'''
#include <cstring>
static unsigned updates;
static bool mission;
#define IS_MISSION mission
struct A31ClientConnect { static void Service_Loading(uint32_t) { ++services; } };
struct cNetwork { static void Update() { ++updates; } };
struct TextureLoader {
    static void Update(void (*pump)()) {
        ++textures;
        if (pump) for (int i = 0; i < 7; ++i) pump();
    }
};
static void Commando_Render_Original_Loading_Screen(void *, bool network) {
    ++pictures;
    TextureLoader::Update(network ? &cNetwork::Update : nullptr);
}
struct StringClass { operator const char *() const { return ""; } };
struct SaveLoadStatus {
    static void Get_Status_Text(StringClass &, int) {}
    static int Get_Status_Count() { return 1; }
};
struct CombatManager {
    static int Get_Load_Progress() { return 1; }
    static void Set_Load_Progress(int) {}
};
static void sceDisplayWaitVblankStart() {}
static RenegadeStorageTime Storage_Time_Total() { return {}; }
constexpr unsigned kLoadingProgressCatchupFrames = 1U;
constexpr unsigned kLoadingProgressReferenceCatchupFrames = 3U;
struct Presenter {
    RenegadeVitaLoadingPace Pace;
    int LastMirroredLoadProgress = 1;
    bool BackdropReady = true;
    void *Screen = this;
    %s
} presenter;
static Presenter *g_active_loading_presenter;
static void *g_original_reload_loading_screen;
%s
int main()
{
    mode = 7;
    g_active_loading_presenter = &presenter;
    for (bool solo : {false, true}) {
        mission = solo;
        ticks = updates = pictures = services = textures = 0;
        now += 1000000;
        presenter.Render_Original_Progress("campaign_texture_prepare");
        presenter.Render_Original_Progress("campaign_texture_prepare");
        presenter.Render_Original_Progress("remote_player_replication", false);
        printf("%%u %%u %%u %%u %%u\n", ticks, textures, pictures, services, updates);
        ticks = updates = pictures = services = textures = 0;
        g_original_reload_loading_screen = &presenter;
        now += 1000000;
        A31_Vita_Render_Original_Loading_Callback("reload", 1);
        now += 60000;
        A31_Vita_Render_Original_Loading_Callback("reload", -1);
        g_original_reload_loading_screen = nullptr;
        printf("%%u %%u %%u %%u %%u\n", ticks, textures, pictures, services, updates);
    }
}
'''


def run(program, *flags):
    with tempfile.TemporaryDirectory() as folder:
        source, binary = Path(folder) / 'a.cpp', Path(folder) / 'a'
        source.write_text(program)
        subprocess.run(['g++', '-std=gnu++17', '-Wall', '-Werror', *flags, '-I', str(ROOT / 'port/platform'),
                        str(source), '-o', str(binary)], check=True)
        return subprocess.run([str(binary)], capture_output=True, text=True)


def part(text, begin, end):
    start = text.index(begin)
    return text[start:text.index(end, start)]


class LoadingPaceTests(unittest.TestCase):
    def test_pictures_and_phase_times(self):
        result = run(PACE)
        self.assertEqual((result.returncode, result.stdout), (0, ''))

    def test_finished_load_is_not_waited_for(self):
        text = COMBAT.read_text(encoding='latin1')
        function = re.sub(r'^bool\s+', 'bool ', part(text, 'bool\tCombatManager::Is_Load_Level_Complete', '\n}\n') + '\n}\n')
        # The level is loaded inside Load_Level_Threaded there.
        self.assertEqual(run(WAIT % function, '-D__vita__').stdout, '1 0\n1 50\n')
        # The threaded original asks every 50 ms.
        self.assertEqual(run(WAIT % function).stdout, '1 50\n1 50\n')

    def callback(self, code):
        output = run(CALLBACK % code, '-DRENEGADE_A4_ORIGINAL_FRONTEND', '-I', str(ROOT / 'port/filesystem')).stdout
        return [tuple(map(int, row.split())) for row in output.splitlines()]

    def test_status_calls_without_a_picture_still_serve(self):
        text = RUNTIME.read_text()
        code = part(text, 'static void Serve_Loading_Without_Picture(', '// One line per atomic write-only session')
        rows = self.callback(code)
        # No loading screen: nothing. Then two seconds with a call each millisecond.
        self.assertEqual(rows[:2], [(0, 0, 0, 0)] * 2)
        self.assertEqual(rows[2], (40, 40, 40, 0))
        self.assertEqual(rows[3], (8, 40, 40, 32))
        # No picture that the callback asks for is refused, and none is missing.
        dropped, longest = rows[4]
        self.assertEqual(dropped, 0)
        self.assertLess(longest, 260)
        self.assertEqual(rows[5], (0,))
        # With a clock of its own the callback lost pictures to the other one.
        apart = code.replace('due = g_active_loading_presenter->Picture_Due(now_us, interval_us);', ';')
        self.assertNotEqual(apart, code)
        dropped, longest = self.callback(apart)[4]
        self.assertGreater(dropped, 0)
        self.assertGreater(longest, 400)

    def test_loading_pumps_peers_without_replaying_campaign_time(self):
        text = RUNTIME.read_text()
        presenter = part(text, 'bool Picture_Due(', '\nprivate:')
        callback = part(text, 'static void Serve_Loading_Without_Picture(',
                        '// One line per atomic write-only session')
        result = run(LOADING_SERVICE % (presenter, callback),
                     '-DRENEGADE_A4_ORIGINAL_FRONTEND', '-I', str(ROOT / 'port/filesystem'))
        self.assertEqual(result.returncode, 0, result.stderr)
        # Picture and skipped picture, then an explicitly suppressed service.
        # The borrowed reload screen leaves the power tick to the skipped
        # picture path. Check ticks, texture drains, pictures, client service
        # and local session updates separately.
        self.assertEqual(result.stdout.splitlines(), [
            '3 3 1 2 14', '1 2 1 2 14',   # network
            '3 3 1 0 0', '1 2 1 0 0',     # campaign
        ])

    def test_presenter_keeps_its_other_duties(self):
        presenter = part(RUNTIME.read_text(), 'void Render_Original_Progress(', '\nprivate:')
        # The idle timer and a waiting client are served on every call ...
        decision = presenter.index('const bool draw = ')
        self.assertLess(presenter.index('sceKernelPowerTick('), decision)
        self.assertLess(presenter.index('A31ClientConnect::Service_Loading('), decision)
        # ... and a call without a picture still finishes textures and serves the network.
        skipped = part(presenter, '} else {', '}\n')
        self.assertIn('TextureLoader::Update(update_network ? &cNetwork::Update : NULL);', skipped)
        # The former repaints stay selectable for a comparison.
        self.assertIn('const bool draw = !coarse || Pace.Due(', presenter)
        self.assertIn('progress_changed || minimum_progress >= 0', presenter)
        self.assertIn('elapsed_ms=%u drawn=%u draw_ms=%u reads=%u read_ms=%u read_kb=%u', presenter)

    def test_reads_are_timed_in_development_builds_only(self):
        text = CMAKE.read_text()
        block = part(text, 'if(RENEGADE_VITA_DEVELOPMENT_CHECKPOINT AND NOT RENEGADE_VITA_M00_DEMO)\n  # port/developer/frame_load.cpp', 'endif()')
        for name in ('sceIoRead', 'sceIoPread'):
            self.assertEqual(text.count(f'--wrap={name}'), block.count(f'--wrap={name}'))
            self.assertIn(f'-Wl,--wrap={name}', block)
        self.assertEqual(text.count('port/developer/storage_time.cpp\n'), 2)


if __name__ == '__main__':
    unittest.main()
