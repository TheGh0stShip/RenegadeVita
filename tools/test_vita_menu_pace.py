"""Menu loops: a picture that was shown has waited for the display already."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / 'port/platform/vita/a31_vita_runtime.cpp'

PROGRAM = r'''
#include "renegade_vita_menu_pace.h"
#include <cstdio>
#include <initializer_list>
// A display with a refresh every 16683 us. Showing a picture returns at the
// next refresh that has not been used yet.
struct Screen {
	uint64_t now = 1000; uint32_t shown = 0; uint64_t used = 0;
	bool stuck = false;	// takes every picture and never waits
	void Show(bool waits) {
		++shown;
		if (!waits || stuck) return;
		uint64_t refresh = now / 16683 + 1;
		if (refresh <= used) refresh = used + 1;
		used = refresh; now = refresh * 16683;
	}
};
static double Turns_Per_Second(unsigned work_us, bool shows, bool waits, bool stuck = false)
{
	Screen screen;
	screen.stuck = stuck;
	RenegadeVitaMenuPace pace(screen.now, screen.shown);
	const uint64_t begin = screen.now;
	for (int turn = 0; turn < 600; ++turn) {
		screen.now += work_us;
		if (shows) screen.Show(waits);
		screen.now += OLD ? 16667 : pace.Remaining(screen.now, screen.shown, waits);
	}
	return 600 * 1e6 / double(screen.now - begin);
}
int main()
{
	for (unsigned work : {1000U, 6000U, 14000U, 20000U})
		printf("%u %.1f %.1f %.1f %.1f\n", work, Turns_Per_Second(work, true, true),
			Turns_Per_Second(work, false, true), Turns_Per_Second(work, true, false),
			Turns_Per_Second(work, true, true, true));
}
'''


# The two loops that wait for the player of a network game, run as they stand.
WAITING = r'''
#include "renegade_vita_menu_pace.h"
#include <cstdio>
static uint64_t now = 1000000U, shown_at;
static unsigned turns;
struct Statistics { uint32_t presented_frames; };
struct RenegadeVitaRenderer {
	static Statistics Frames;
	static const Statistics &Get_Statistics() { return Frames; }
	static bool Display_Waits() { return true; }
};
Statistics RenegadeVitaRenderer::Frames;
static uint64_t sceKernelGetProcessTimeWide() { return now; }
static void sceKernelDelayThread(unsigned us) { now += us; }
static bool Is_Start_Pressed() { return false; }
static void Log_Direct_Player_State(const char *, unsigned) {}
static void A31_Interactive_Run_Simulation_Frame() { now += 500U; ++turns; }
struct A31ClientConnect { enum State { WaitingPlayer }; State Poll() { return WaitingPlayer; } } remote_join;
struct cNetwork { static bool I_Am_Client() { return true; } static int Get_My_Player_Object() { return 0; } static int Get_My_Id() { return 0; } };
struct CombatManager { static int Get_The_Star() { return 0; } };
static bool A31_Player_Bound(int, int, int) { return false; }
struct { void Render_Original_Progress(const char *, bool = true)
{
	if (now - shown_at < 250000U) return;
	shown_at = now; now = (now / 16683U + 1U) * 16683U; ++RenegadeVitaRenderer::Frames.presented_frames;
} } loading_presenter;
struct Audio { void On_Frame_Update(int) {} } device, *audio = &device;
@FUNCTIONS@
int main()
{
	{
		const uint64_t binding_start = now, deadline = now + 2000000U;
		uint64_t next_binding_sample = binding_start;
@DIRECT@
		printf("%u\n", turns);
	}
	{
		turns = 0;
		const uint64_t deadline = now + 2000000U;
@LAN@
		printf("%u\n", turns);
	}
}
'''


class MenuPaceTests(unittest.TestCase):
    def rates(self, old=False):
        with tempfile.TemporaryDirectory() as folder:
            source, binary = Path(folder) / 'pace.cpp', Path(folder) / 'pace'
            source.write_text(PROGRAM)
            subprocess.run(['g++', '-std=gnu++17', f'-DOLD={int(old)}', '-I', str(ROOT / 'port/platform'),
                            str(source), '-o', str(binary)], check=True)
            lines = subprocess.run([str(binary)], check=True, capture_output=True, text=True).stdout.split('\n')
        return {int(row.split()[0]): [float(value) for value in row.split()[1:]] for row in lines if row}

    def test_a_shown_turn_keeps_the_rate_of_the_display(self):
        rates = self.rates()
        for work in (1000, 6000, 14000):
            self.assertAlmostEqual(rates[work][0], 59.9, delta=0.2)
        # The fixed wait came on top of the display's and halved the rate.
        self.assertAlmostEqual(self.rates(old=True)[6000][0], 30, delta=0.2)

    def test_a_turn_without_a_picture_never_runs_faster(self):
        # Limits that count such turns keep their time: 120 of them are 2 s.
        for work in (1000, 6000, 14000):
            shown, silent, free, stuck = self.rates()[work]
            self.assertAlmostEqual(silent, 60, delta=0.1)
            self.assertAlmostEqual(free, 60, delta=0.1)
            # The display took the picture and did not wait: off, or an error.
            self.assertAlmostEqual(stuck, 60, delta=0.5)

    def test_slow_work_is_not_made_slower(self):
        self.assertAlmostEqual(self.rates()[20000][1], 50, delta=0.1)

    def test_every_menu_loop_uses_it(self):
        text = RUNTIME.read_text()
        self.assertEqual(text.count('RenegadeVitaMenuPace pace = Begin_Menu_Pace();'), 5)
        self.assertEqual(text.count('Wait_For_Menu_Turn(pace);'), 5)
        # No loop that draws the original menus keeps a fixed wait.
        for loop in re.findall(r'GameModeManager::Render\(\);(.*?)\n\t+\}\n', text, re.S):
            self.assertNotIn('sceKernelDelayThread(16667)', loop)


class WaitingLoopTests(unittest.TestCase):
    """Loops that run the game while they wait. Few of their turns show a picture."""

    def turns(self, change=lambda text: text):
        text = RUNTIME.read_text()

        def part(begin, end, start=0):
            start = text.index(begin, start)
            return text[start:text.index(end, start) + len(end)]
        begin = 'RenegadeVitaMenuPace pace = Begin_Menu_Pace();\n\t\t\t\twhile ('
        end = 'Wait_For_Menu_Turn(pace);\n\t\t\t\t}\n'
        program = WAITING.replace('@FUNCTIONS@', part('RenegadeVitaMenuPace Begin_Menu_Pace()', 'sceKernelDelayThread(wait_us);\n}\n'))
        program = program.replace('@DIRECT@', change(part(begin + 'remote_join.Poll()', end)))
        program = program.replace('@LAN@', change(part(begin + 'cNetwork::I_Am_Client()', end)))
        with tempfile.TemporaryDirectory() as folder:
            binary = Path(folder) / 'loops'
            subprocess.run(['g++', '-std=gnu++17', '-I', str(ROOT / 'port/platform'), '-x', 'c++', '-', '-o', str(binary)],
                           input=program, text=True, check=True)
            return [int(row) for row in subprocess.run([str(binary)], check=True, capture_output=True, text=True).stdout.split()]

    def test_the_game_runs_at_the_rate_of_the_display(self):
        for turns in self.turns():      # two seconds each
            self.assertTrue(110 <= turns <= 125, turns)
        for turns in self.turns(lambda text: text.replace('Wait_For_Menu_Turn(pace)', 'sceKernelDelayThread(1000)')):
            self.assertGreater(turns, 1000)

    def test_every_loop_that_waits_for_a_player_has_it(self):
        text = RUNTIME.read_text()
        for phase in ('remote_player_replication', 'lan_player_replication', 'lan_round_player_replication'):
            after = text[text.index(f'"{phase}"', text.index('Render_Original_Progress("remote_player_replication"') - 60):][:260]
            self.assertRegex(after, r'Wait_For_Menu_Turn\(\w+\);', phase)
            self.assertNotIn('sceKernelDelayThread(', after.split('Wait_For_Menu_Turn')[0], phase)


class CountedLimitTests(unittest.TestCase):
    """Limits that count turns were set when a turn took two pictures."""

    def test_limits_are_not_shorter_than_before(self):
        text = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()
        frame = int(re.search(r'FRAME_US = (\d+)U', (ROOT / 'port/platform/renegade_vita_menu_pace.h').read_text()).group(1))
        owner = int(re.search(r'ownerless_frames >= (\d+)U', text).group(1))
        score = int(re.search(r'g_campaign_pilot\.armed && frame % (\d+)U == 0U', text).group(1))
        self.assertGreaterEqual(owner * frame, 120 * 2 * frame)
        self.assertGreaterEqual(score * frame, 300 * 2 * frame)


if __name__ == '__main__':
    unittest.main()
