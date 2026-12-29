"""A sound that cannot be played ends, so that scripts waiting for it go on."""
import os
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def probe(name):
    binary = os.environ.get('RENEGADE_HOST_RUNTIME',
                            str(ROOT / 'build/host-a31-asan/a31_m00_interactive_runtime'))
    return subprocess.run([binary, name], capture_output=True, text=True, timeout=110)


class SpatialSoundTest(unittest.TestCase):
    def test_listener_direction_and_return_from_dropoff(self):
        result = probe('--audio-spatial-mix-selftest')
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("spatial_mix checks=22 failures=0", result.stdout)

    def test_attached_sounds_and_two_listeners(self):
        result = probe('--audio-scene-motion-selftest')
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("audio_scene_motion failures=0", result.stdout)


class RestoredSoundTest(unittest.TestCase):
    def test_stream_and_resident_image_ownership(self):
        result = probe("--audio-restore-selftest")
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        cases = [line for line in result.stdout.splitlines() if line.startswith("sound_route ")]
        self.assertEqual(len(cases), 5)
        for i, line in enumerate(cases):
            self.assertIn(f"case={i} prior={int(i in (1, 2, 4))} pseudo={int(i >= 3)}", line)
            self.assertIn(f"starts=1 streams={int(i >= 3)} silent=0 ends=1 ok=1", line)


class SoundEndTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.ran = probe('--audio-sound-end-selftest')
        cls.results = dict(re.findall(r'^sound_end case=(\w+) result=(\w+)', cls.ran.stdout, re.M))

    def test_probe_passes(self):
        self.assertEqual(self.ran.returncode, 0, self.ran.stdout + self.ran.stderr)

    def test_unusable_data_ends(self):
        for case in ('undecodable', 'unreadable', 'unopenable'):
            for kind in ('2d', '3d'):
                with self.subTest(case=case, kind=kind):
                    self.assertEqual(self.results.get(f'{case}_{kind}'), 'on_time')

    def test_unheard_sounds_end(self):
        for case in ('out_of_range', 'menu_open', 'effects_off', 'no_free_voice'):
            with self.subTest(case=case):
                self.assertEqual(self.results.get(case), 'on_time')

    def test_absent_files_keep_the_original_result(self):
        # No 2D object at all; a 3D object that waits, as in the original game.
        self.assertEqual(self.results.get('absent_2d'), 'no_object')
        self.assertEqual(self.results.get('absent_3d'), 'never')


class StartSoundsTest(unittest.TestCase):
    def test_first_update_after_loading(self):
        ran = probe('--audio-start-sounds-selftest')
        self.assertEqual(ran.returncode, 0, ran.stdout + ran.stderr)
        # Without the preparation the first update decodes and releases.
        self.assertRegex(ran.stdout, r'prepared=0 .* decodes_in_update=2 released_before_update=0')
        self.assertRegex(ran.stdout, r'prepared=1 .* decodes_in_update=0 released_before_update=1')


class ScriptParameterSoundsTest(unittest.TestCase):
    """The level's sound plan holds what the scripts of placed objects play."""

    def m02_plan(self, history=()):
        data = ROOT / 'retail-pc'
        if not (data / 'Data/M02.mix').is_file():
            self.skipTest('retail data is not available')
        binary = os.environ.get('RENEGADE_HOST_RUNTIME',
                                str(ROOT / 'build/host-a31-asan/a31_m00_interactive_runtime'))
        with tempfile.TemporaryDirectory() as work:
            for name in ('user/save', 'user/cache', 'cache', 'mods'):
                (Path(work) / name).mkdir(parents=True)
            env = dict(os.environ, ASAN_OPTIONS='detect_leaks=0',
                       A31_HOST_SOUND_AHEAD='12', A31_HOST_SOUND_PLAN='1')
            if history:
                (Path(work) / 'user/cache/M02.first-use').write_text(
                    'RVFIRST1 M02.mix\n' + ''.join(f's 0 {name}\n' for name in history)
                    + f'END {len(history)}\n')
                env['A31_HOST_FIRST_USE'] = '1'
            lines = []
            with subprocess.Popen(
                    [binary, str(data), f'{work}/user', f'{work}/cache', f'{work}/mods', 'M02.mix'],
                    cwd=work, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                    errors='replace', env=env) as engine:
                # The plan is complete before the first frame; the rest is not needed.
                for line in engine.stdout:
                    lines.append(line)
                    if line.startswith('a31.sound_ahead cycle=1'):
                        break
                engine.kill()
        self.assertTrue(lines and lines[-1].startswith('a31.sound_ahead cycle=1'), lines[-20:])
        return ''.join(lines)

    def test_m02_ambience_is_planned(self):
        log = self.m02_plan()
        first = re.findall(r'^a31\.sound_plan group=start .*name=(\S+)', log, re.M)
        planned = set(re.findall(r'^a31\.sound_plan group=scripts .*name=(\S+)', log, re.M))
        # Played in the first frame. The console reads about 45 files while loading.
        self.assertLessEqual({
            'radior1.wav', 'radio1.wav', 'comloop4.wav', 'comloop11.wav', 'comoper1.wav',
            'amb_helipad.wav', 'amb_hon_power.wav', 'amb_obelisk1.wav', 'amb_obelisk2.wav',
            'amb_obelisk3.wav', 'pplant_main.wav', 'hivolt3.wav', 'comm_roommix.wav',
            'm01eval_dsgn0254r1ncxk_snd.wav'}, set(first))
        self.assertLess(len(first), 40)
        # These wait for an event or a timer and must not take that time.
        self.assertFalse({'rocket_launcher_reload_1.wav', '01-i000e.wav'} & set(first))
        planned |= set(first)
        # Announcements of a destroyed building are large and come later.
        self.assertEqual([name for name in planned if name.startswith('m00evan_')], [])
        groups = re.findall(r'^a31\.sound_plan group=(\w+)', log, re.M)
        order = list(dict.fromkeys(groups))
        self.assertEqual(groups, sorted(groups, key=order.index))
        self.assertEqual(order[:2], ['start', 'scripts'])
        self.assertLess(order.index('vehicles'), order.index('mission'))

    def test_replay_preserves_first_frame_then_recorded_order(self):
        # The first-use list can mix animation-independent sounds with ambient
        # loops, footsteps and script entries already known to WWAudio.
        history = ('StpSnowR3.wav', 'Radio1.wav', 'history_only.wav',
                   'HELI_CHINOOK_START.WAV', 'stpsnowr1.wav')
        log = self.m02_plan(history)
        self.assertIn('first_use_list read=1 names=5', log)
        rows = re.findall(r'^a31\.sound_plan group=(\w+) positional=(\d) bytes=-?\d+ name=(.+)$',
                          log, re.M)
        rows = [(group, int(spatial), name.lower()) for group, spatial, name in rows]
        self.assertEqual([r for r in rows if r[2] == 'radio1.wav'], [('start', 1, 'radio1.wav')])
        first = sum(group == 'start' for group, _, _ in rows)
        self.assertTrue(all(group == 'start' for group, _, _ in rows[:first]))
        self.assertEqual(rows[first:first + 4], [
            ('noted', 1, 'stpsnowr3.wav'), ('noted', 0, 'history_only.wav'),
            ('noted', 1, 'heli_chinook_start.wav'), ('noted', 1, 'stpsnowr1.wav')])
        self.assertEqual(sum(group == 'noted' for group, _, _ in rows), 4)
        for name in history:
            self.assertEqual(sum(key == name.lower() for _, _, key in rows), 1, name)

    def test_interval_is_the_parameter_the_scripts_declare(self):
        plan = (ROOT / 'port/platform/a35_level_sound_plan.h').read_text(encoding='latin1')
        known = re.findall(r'\{ "(M00_\w+)", (\d+)U \},', plan)
        self.assertEqual(len(known), 3)
        scripts = ROOT / 'upstream/CnC_Renegade/Code/Scripts'
        text = ''.join((scripts / name).read_text(encoding='latin1')
                       for name in ('Test_DAY.cpp', 'Test_RMV_Toolkit.cpp', 'Toolkit_Sounds.cpp'))
        for name, position in known:
            declared = re.search(rf'DECLARE_SCRIPT\s*\({name},\s*"([^"]*)"', text).group(1).split(',')
            self.assertEqual([declared[int(position) + i].split('=')[0].split(':')[0].strip()
                              for i in (0, 1)], ['Frequency_Min', 'Frequency_Max'], name)


if __name__ == '__main__':
    unittest.main()
