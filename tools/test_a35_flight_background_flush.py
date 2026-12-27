"""Background flight-recorder flushing persists what synchronous flushing does."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class FlightBackgroundFlushTests(unittest.TestCase):
    def test_background_matches_synchronous_under_sanitizers(self):
        for sanitizer in ('address,undefined', 'thread'):
            with self.subTest(sanitizer=sanitizer), \
                    tempfile.TemporaryDirectory(prefix='renegade-flight-bg-') as folder:
                binary = Path(folder) / 'test'
                subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-fsanitize=' + sanitizer,
                                '-fno-omit-frame-pointer', '-Wall', '-Wextra', '-Werror', '-pthread',
                                '-I' + str(ROOT / 'port/developer'),
                                str(ROOT / 'tools/host_a35_flight_background_test.cpp'),
                                str(ROOT / 'port/developer/a35_campaign_flight_recorder.cpp'),
                                str(ROOT / 'port/developer/a35_script_lookup_telemetry.cpp'),
                                '-o', str(binary)], check=True)
                subprocess.run([str(binary)], check=True, timeout=300)

    def test_only_final_reasons_block_the_game_thread(self):
        source = (ROOT / 'port/developer/a35_campaign_flight_recorder.cpp').read_text()
        final = source[source.index('bool Is_Final_Flush('):]
        final = final[:final.index('\n}\n')]
        for reason in ('shutdown', 'pre-clean-exit', 'best-effort-fatal-snapshot', 'final'):
            self.assertIn('"' + reason + '"', final)
        for reason in ('checkpoint', 'mission-progress-change', 'slow-frame-over-250ms'):
            self.assertNotIn('"' + reason + '"', final)
        flush = source[source.index('bool A35_Campaign_Flight_Flush(const char *reason)'):]
        self.assertLess(flush.index('const CallerWrite writing(Is_Final_Flush(reason));'),
                        flush.index('return Write_Flight_Files(gRecorder, reason);'))

    def test_a_spoken_line_does_not_write_at_every_step(self):
        runtime = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()

        def function(name):
            start = runtime.index('bool ' + name + '(')
            return runtime[start:runtime.index('\n}\n', start) + 3]

        loop = runtime[runtime.index('if (!mission_progress_recorded ||\n\t\t\t\t\tMission_Progress_Changed('):]
        loop = loop[:loop.index('last_mission_progress = mission_progress;')]
        self.assertLess(loop.index('A35_Campaign_Flight_Record_Mission('), loop.index('Mission_Goals_Changed('))
        self.assertLess(loop.index('Mission_Goals_Changed('), loop.index('Flush("mission-progress-change")'))
        self.assertEqual(runtime.count('Flush("mission-progress-change")'), 1)
        body = """
#include <assert.h>
#include <string.h>
#include "a31_interactive_runtime_policy.h"
""" + function('Mission_Progress_Changed') + function('Mission_Goals_Changed') + """
int main()
{
	const A31MissionProgressState before = {};
	auto step = [&](auto change, bool goals) {
		A31MissionProgressState after = before;
		change(after);
		assert(Mission_Progress_Changed(before, after));
		assert(Mission_Goals_Changed(before, after) == goals);
	};
	typedef A31MissionProgressState &S;
	step([](S s) { s.active_conversation_count = 1; }, false);
	step([](S s) { s.active_conversation_state = 2; }, false);
	step([](S s) { s.active_conversation_current_remark = 1; }, false);
	step([](S s) { s.active_conversation_speech_playing = true; }, false);
	step([](S s) { s.star_available = true; }, true);
	step([](S s) { s.player_control_enabled = true; }, true);
	step([](S s) { s.objective_count = 1; }, true);
	step([](S s) { s.objective_status[5] = 1; }, true);
	assert(!Mission_Goals_Changed(before, before));
}
"""
        with tempfile.TemporaryDirectory(prefix='renegade-flight-steps-') as folder:
            source, binary = Path(folder) / 'steps.cpp', Path(folder) / 'steps'
            source.write_text(body)
            subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-I' + str(ROOT / 'port/platform'),
                            str(source), '-o', str(binary)], check=True)
            subprocess.run([str(binary)], check=True)

    def test_one_recorded_mission_writes_its_goals_and_checkpoints(self):
        runtime = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()

        def function(name):
            start = runtime.index('bool ' + name + '(')
            return runtime[start:runtime.index('\n}\n', start) + 3]

        source = (ROOT / 'tools/host_a35_flight_mission_writes_test.cpp').read_text()
        self.assertEqual(source.count('// FUNCTIONS OF THE RUNTIME'), 1)
        source = source.replace('// FUNCTIONS OF THE RUNTIME',
                                function('Mission_Progress_Changed') + function('Mission_Goals_Changed'))
        with tempfile.TemporaryDirectory(prefix='renegade-flight-mission-') as folder:
            path, binary = Path(folder) / 'mission.cpp', Path(folder) / 'mission'
            path.write_text(source)
            subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined', '-Wall', '-Wextra',
                            '-Werror', '-pthread', '-I' + str(ROOT / 'port/developer'), '-I' + str(ROOT / 'port/platform'),
                            str(path), str(ROOT / 'port/developer/a35_campaign_flight_recorder.cpp'),
                            str(ROOT / 'port/developer/a35_script_lookup_telemetry.cpp'), '-o', str(binary)], check=True)
            done = subprocess.run([str(binary), folder, str(ROOT / 'tools/fixtures/m13_progress_steps.txt')],
                                  capture_output=True, text=True, timeout=120)
        self.assertEqual(done.returncode, 0, done.stderr)
        # 717 steps, 107 checkpoints. Three steps changed control; then the win.
        self.assertEqual(done.stdout.split(), ['steps=717', 'goals=3', 'ends=1', 'checkpoints=107', 'files=111',
                                               'most_at_once=1'])

    def test_deaths_and_mission_ends_are_written_at_once(self):
        runtime = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()
        helper = runtime[runtime.index('void Record_Mission_End('):]
        helper = helper[:helper.index('\n}\n')]
        self.assertLess(helper.index('A35_Campaign_Flight_Record_Event('),
                        helper.index('A35_Campaign_Flight_Flush("mission-end")'))
        ending = runtime[runtime.index('result.mission_completion_observed = true;'):]
        self.assertLess(ending.index('Record_Mission_End(result.mission_succeeded ? "won" : "failed"'),
                        ending.index('cGod::Mission_Failed();'))
        self.assertLess(ending.index('Record_Mission_End('), ending.index('Run_Original_Campaign_Intermission('))
        death = runtime[runtime.index('if (first_star_death) {'):]
        self.assertLess(death.index('Record_Mission_End("star_killed"'), death.index('cGod::Star_Killed();'))

    def test_only_play_is_written_at_the_lowest_priority(self):
        # The game thread needs the locks of the requests, the recorder and the
        # script lookups. The worker holds none of them while its priority is low.
        source = (ROOT / 'port/developer/a35_campaign_flight_recorder.cpp').read_text()
        worker = source[source.index('void *Flush_Worker(void *)'):source.index('bool Ensure_Flush_Worker()')]
        self.assertIn('\t\t\tif (play) Set_Worker_Priority(false);\n'
                      '\t\t\tWrite_Flight_Files(*gFlushSnapshot, reason);\n'
                      '\t\t\tif (play) Set_Worker_Priority(true);\n\t\t\tRecorderLock lock;', worker)
        self.assertEqual(worker.count('Set_Worker_Priority('), 2)
        write = source[source.index('bool Write_Flight_Files('):source.index('pthread_mutex_t gRecorderMutex')]
        self.assertLess(write.index('if (plan.rest && Build_Path(path, sizeof(path), "campaign-flight-summary.json"))'),
                        write.index('Write_Lookups(r, file);'))
        self.assertNotIn('Lock', write)


if __name__ == '__main__':
    unittest.main()
