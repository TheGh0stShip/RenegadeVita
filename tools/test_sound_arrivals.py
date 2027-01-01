"""During play no sound makes the game wait for the storage."""
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
ENGINE = os.environ.get('RENEGADE_HOST_RUNTIME', str(ROOT / 'build/host-a31-asan/a31_m00_interactive_runtime'))


class SoundArrivalsTest(unittest.TestCase):
    def build_and_run(self, *flags, music=False, wrapper=()):
        with tempfile.TemporaryDirectory(prefix='renegade-arrivals-') as folder:
            work = Path(folder)
            sounds = []
            if music:
                sdk = Path(os.environ.get('VITASDK', '/usr/local/vitasdk')) / 'arm-vita-eabi/include'
                if not (sdk / 'mpg123.h').is_file() or not shutil.which('ffmpeg'):
                    self.skipTest('needs ffmpeg and the headers of the SDK')
                for header in ('mpg123.h', 'fmt123.h'):
                    shutil.copy2(sdk / header, work / header)
                flags += ('-DRENEGADE_AUDIO_MPG123=1', '-I' + folder)
                # Below and above the size that is read piece by piece.
                for name, seconds in (('small.mp3', 2), ('music.mp3', 20)):
                    subprocess.run(['ffmpeg', '-v', 'error', '-f', 'lavfi', '-i',
                                    f'sine=frequency=440:sample_rate=44100:duration={seconds}',
                                    '-ac', '2', '-b:a', '128k', str(work / name)], check=True)
                    sounds.append(str(work / name))
            binary = work / 'test'
            subprocess.run(['g++', '-std=c++17', '-g', '-O1', '-Wall', '-Wextra', '-Werror', '-pthread',
                            '-D_UNIX=1', '-DRENEGADE_MILES_MANUAL_MIX=1',
                            *flags,
                            '-I' + str(ROOT / 'port/audio/miles'), '-I' + str(ROOT / 'port/audio/vita'),
                            '-I' + str(ROOT / 'port/compatibility/include'),
                            str(ROOT / 'tools/sound_arrivals_test.cpp'),
                            str(ROOT / 'port/audio/vita/renegade_miles_provider.cpp'),
                            str(ROOT / 'port/audio/vita/renegade_wave_decoder.cpp'), *(['-l:libmpg123.so.0'] if music else []),
                            '-Wl,--wrap=pread,--wrap=open', '-o', str(binary)], check=True)
            (work / 'data').mkdir()
            ran = subprocess.run([*wrapper, str(binary), str(work / 'data'), *sounds],
                                 capture_output=True, text=True, timeout=240)
            self.assertEqual(ran.returncode, 0, ran.stderr)
            self.assertIn(f'sound_arrivals=passed mpeg={len(sounds)}', ran.stdout)

    def test_memory(self):
        self.build_and_run('-fsanitize=address,undefined', '-fno-omit-frame-pointer')

    def test_threads(self):
        self.build_and_run('-fsanitize=thread', wrapper=('setarch', platform.machine(), '-R'))

    def test_music(self):
        self.build_and_run('-fsanitize=address,undefined', '-fno-omit-frame-pointer', music=True)


class ConsoleOrderTest(unittest.TestCase):
    """The console's runtime does what the engine test below does on a PC."""

    @classmethod
    def setUpClass(cls):
        cls.runtime = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text(encoding='latin1')

    def test_level_preparation(self):
        body = self.runtime[self.runtime.index('void Prepare_Original_Level_Loading_Resources('):]
        body = body[:body.index('\n}\n')]
        steps = ['Set_Mode(RENEGADE_SOUNDS_LOADING)', 'Read_Level_Sounds_Ahead(', 'Warm_Original_Campaign_Referenced_Textures(',
                 'Prebuild_Level_Static_Geometry(', '&& tutorial_mode == 0U) Finish_Level_Sounds(',
                 'Warm_Opening_Sounds(', 'Prepare_First_Audio_Update(', 'Set_Mode(RENEGADE_SOUNDS_ARRIVE)']
        places = [body.index(step) for step in steps]
        self.assertEqual(places, sorted(places))
        # The tutorial's own step already asks for the sounds.
        self.assertLess(body.index('if (plan_sounds) Finish_Level_Sounds('), body.index('Warm_Tutorial_First_Use_Resources('))

    def test_every_frame_and_the_end(self):
        frame = self.runtime.index('++result.frames;\n')
        self.assertIn('Set_Mode(RENEGADE_SOUNDS_ARRIVE)', self.runtime[frame:frame + 700])
        end = self.runtime.index('Log_Stuck_Sound_Reader(audio_file_factory.foresight, "level_end")')
        self.assertIn('Set_Mode(RENEGADE_SOUNDS_READ_AT_ONCE)', self.runtime[end:end + 300])
        self.assertIn('Renegade_Sound_Index_Open(sound_index.physical)', self.runtime)

    def test_memory(self):
        # What the read-ahead and the decoded sounds may take together. The
        # effects of the largest mission need 19.2 MB.
        limit = int(re.search(r'kSoundReadaheadLimit = (\d+)U \* 1024U \* 1024U;', self.runtime).group(1))
        decoded = int(re.search(r'least = 4U \* 1024U \* 1024U, most = (\d+)U', self.runtime).group(1))
        self.assertGreaterEqual(limit, 20)
        self.assertLessEqual(limit + decoded, 32)


class PlayTest(unittest.TestCase):
    """The rule, with the real game: in play, the game thread opens no file for a sound."""

    def play(self, mission, **settings):
        if not (ROOT / f'retail-pc/Data/{mission}').is_file() or not Path(ENGINE).is_file():
            self.skipTest('needs the retail data and the host engine')
        with tempfile.TemporaryDirectory(prefix='renegade-play-') as work:
            for name in ('user/save', 'cache', 'mods'):
                (Path(work) / name).mkdir(parents=True)
            if 'A31_HOST_SOUND_ARRIVE' in settings:
                settings['A31_HOST_SOUND_ARRIVE'] = f'{work}/sound-index.bin'
            ran = subprocess.run([ENGINE, str(ROOT / 'retail-pc'), f'{work}/user', f'{work}/cache', f'{work}/mods',
                                  mission], cwd=work, capture_output=True, text=True, errors='replace', timeout=600,
                                 env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0', A31_HOST_SOUND_AHEAD='24',
                                          A31_HOST_SOUND_PLAN='1', **settings))
        self.assertEqual(ran.returncode, 0, ran.stdout[-3000:])
        return ran.stdout

    def test_opening_sounds_use_installed_members_after_effects(self):
        header = (ROOT / 'port/platform/a35_opening_sounds.h').read_text()
        for mission, count in [('M03.mix', 2), ('M09.mix', 10), ('M11.mix', 26)]:
            with self.subTest(mission=mission):
                expected = re.findall(r'\{ "' + re.escape(mission) + r'", "([^"]+)"', header)
                self.assertEqual(len(set(expected)), count)
                text = self.play(mission).split('a31.sound_ahead cycle=1', 1)[0]
                rows = re.findall(r'^a31\.sound_plan group=(\w+) positional=\d bytes=(-?\d+) name=(.+)$', text, re.M)
                names = [n.lower() for g, size, n in rows if g == 'opening']
                self.assertEqual(names, expected)
                for g, size, name in rows:
                    if g == 'opening':
                        self.assertTrue(12 <= int(size) <= 512 * 1024, name)
                order = list(dict.fromkeys(g for g, _, _ in rows))
                self.assertLess(order.index('steps'), order.index('opening'))
                self.assertLess(order.index('opening'), order.index('mission'))

    def test_no_file_is_opened_for_a_sound(self):
        arrivals = r'^a31\.sound_arrivals cycle=\d+ opened_by_game_thread=(\d+) .* unknown=(\d+) waited=(\d+) .* failed=(\d+)'
        before = re.findall(arrivals, self.play('M11.mix'), re.M)
        self.assertTrue(before and all(int(run[0]) > 0 for run in before), before)
        output = self.play('M11.mix', A31_HOST_SOUND_ARRIVE='1')
        after = re.findall(arrivals, output, re.M)
        self.assertTrue(after)
        for opened, unknown, waited, failed in after:
            self.assertEqual((opened, unknown, failed), ('0', '0', '0'))
            self.assertGreater(int(waited), 0)
        # What any soldier or bullet can need is read before the first frame,
        # and ahead of the lines of the mission.
        plan = re.findall(r'^a31\.sound_plan group=(\w+) .*name=(\S+)', output, re.M)
        order = list(dict.fromkeys(group for group, _ in plan))
        for group in ('weapons', 'animations', 'steps', 'surfaces'):
            self.assertLess(order.index(group), order.index('mission'), group)
        names = {name.lower() for group, name in plan if group not in ('mission', 'soldiers')}
        for start in ('rico', 'stp'):
            self.assertTrue([name for name in names if name.startswith(start)], start)


if __name__ == '__main__':
    unittest.main()
