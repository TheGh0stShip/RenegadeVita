"""Check deferred position ordering and continued mixing during stream cleanup
with deterministic interleavings in sanitized and optimized host builds."""
from pathlib import Path
import os
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PROVIDER = ROOT / 'port/audio/vita/renegade_miles_provider.cpp'


class DeferredPositionTests(unittest.TestCase):
    def build_and_run(self, flags):
        with tempfile.TemporaryDirectory(prefix='renegade-audio-position-') as folder:
            binary = Path(folder) / 'test'
            subprocess.run(['g++', '-std=c++17', *flags, '-Wall', '-Wextra', '-Werror', '-pthread',
                            '-D_UNIX=1', '-DRENEGADE_MILES_MANUAL_MIX=1',
                            '-I' + str(ROOT / 'port/audio/miles'),
                            '-I' + str(ROOT / 'port/audio/vita'),
                            '-I' + str(ROOT / 'port/compatibility/include'),
                            str(ROOT / 'tools/vita_audio_deferred_position_test.cpp'),
                            str(ROOT / 'port/audio/vita/renegade_wave_decoder.cpp'),
                            '-o', str(binary)], check=True)
            completed = subprocess.run(
                [str(binary)], check=True, capture_output=True, text=True, timeout=600,
                env={**os.environ, 'ASAN_OPTIONS': 'detect_leaks=1:halt_on_error=1',
                     'UBSAN_OPTIONS': 'halt_on_error=1:print_stacktrace=1'})
            for name in ('locked scan', 'non-blocking', 'ordering', 'mix', 'release', 'full queue', 'concurrent'):
                self.assertIn('deferred position %s PASS' % name, completed.stdout)
            self.assertIn('stream prefix audible ticks 2/2 PASS', completed.stdout)
            self.assertIn('stream close audible ticks 6/6 PASS', completed.stdout)

    def test_sanitized(self):
        self.build_and_run(['-O1', '-g', '-fsanitize=address,undefined', '-fno-omit-frame-pointer'])

    def test_optimized(self):
        self.build_and_run(['-O3', '-fno-math-errno', '-fno-trapping-math'])

    def test_wiring(self):
        loader = (ROOT / 'staging/wwaudio/SoundBuffer.cpp').read_text(encoding='latin1')
        stream = loader[loader.index('StreamSoundBufferClass::Load_From_File (FileClass &file)'):]
        prefix = stream[stream.index('unsigned char buffer[4096]'):]
        self.assertLess(prefix.index('file.Read'), prefix.index('MMSLockClass lock;'))
        self.assertLess(prefix.index('MMSLockClass lock;'), prefix.index('Renegade_Miles_Locked_Stream_Info'))
        self.assertLess(prefix.index('Renegade_Miles_Locked_Stream_Info'), prefix.index('Free_Buffer ();'))
        self.assertIn('if (parsed) Set_Stats (info);', prefix)
        self.assertIn('else Determine_Stats (NULL, 0);', prefix)
        owner = (ROOT / 'staging/wwaudio/WWAudio.cpp').read_text(encoding='latin1')
        self.assertEqual(owner.count('Renegade_Miles_Locked_User_Data('), 4)
        for kind in ('2D', '3D'):
            for method in ('Get', 'Peek'):
                fn = owner.split(f'WWAudioClass::{method}_{kind}_Sample (', 1)[1].split('\n}', 1)[0]
                self.assertLess(fn.index('MMSLockClass lock;'), fn.index('Renegade_Miles_Locked_User_Data(lock,'))
                if method == 'Peek':
                    self.assertIn(f'index >= m_{kind}SampleHandles.Count ()', fn)
        source = PROVIDER.read_text()
        lock = source[source.index('void AIL_lock(void)'):source.index('void AIL_unlock(void)')]
        self.assertIn('Apply_Pending_Positions_Locked();', lock)
        thread = source[source.index('void *Output_Thread(void *)'):source.index('bool Start_Output()')]
        self.assertLess(thread.index('Apply_Pending_Positions_Locked();'),
                        thread.index('Mix_Locked(output.data(), kOutputFrames, &mix_summary);'))
        release = source[source.index('void Release_Sample('):source.index('bool Read_Stream_Image(')]
        self.assertIn('Forget_Pending_Position_Locked(sample);', release)
        position = source[source.index('void AIL_set_3D_position('):
                          source.index('void AIL_set_3D_orientation(')]
        self.assertIn('pthread_mutex_trylock(&g_mutex)', position)
        self.assertLess(position.index('Apply_Pending_Positions_Locked();'),
                        position.index('Apply_3D_Position_Locked(sample, x, y, z);'))


if __name__ == '__main__':
    unittest.main()
