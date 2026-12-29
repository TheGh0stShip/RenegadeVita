"""Exercise the staged WW3D emitter loader on synthetic and optional local tracks."""
from pathlib import Path
import os
import struct
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
WW3D = ROOT / 'staging/ww3d2'


def between(text, first, last):
    start = text.index(first)
    return text[start:text.index(last, start)]


def production():
    loader = (WW3D / 'part_ldr.cpp').read_text()
    records = (WW3D / 'w3d_file.h').read_text()
    return '\n'.join((
        between(records, 'struct W3dEmitterRotationHeaderStruct', 'struct W3dEmitterBlurTimeHeaderStruct'),
        between(loader, 'WW3DErrorType\nParticleEmitterDefClass::Load_W3D', '//\tInitialize_To_Ver2'),
        between(loader, 'template<class Key>\nstatic WW3DErrorType Read_Emitter_Track',
                '//\tRead_Blur_Time_Keyframes'),
    ))


def track(kind, count, keys=(), rand=0.0, orientation=0.0):
    data = struct.pack('<IffI', count, rand, orientation, 0)
    data += b''.join(struct.pack('<ff', time, value) for time, value in keys)
    return struct.pack('<II', kind, len(data)) + data


ROTATION, FRAME = 0x50A, 0x50B
SHORT = track(ROTATION, 1, [(1.25, -0.5)], 0.125)
EMPTY = track(FRAME, 0)
NORMAL = track(ROTATION, 1, [(0.0, 0.75), (1.25, -0.5)], 0.125)
START = track(FRAME, 0, [(0, 4.0)])


class EmitterTracks(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        temp = tempfile.TemporaryDirectory(prefix='renegade-tracks-')
        cls.addClassCleanup(temp.cleanup)
        folder = Path(temp.name)
        (folder / 'emitter.inc').write_text(production())
        cls.exe = folder / 'tracks'
        subprocess.run(['g++', '-std=c++17', '-O1', '-Wall', '-Wextra', '-Werror',
                        '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                        '-fno-omit-frame-pointer', '-I' + str(folder),
                        str(ROOT / 'tools/emitter_tracks_test.cpp'), '-o', str(cls.exe)], check=True)

    def verify(self, data, expected=None, version=0x20000, orientation=0.0):
        result = subprocess.run([str(self.exe), str(version)], input=data, capture_output=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        if expected is None:
            self.assertEqual(result.stdout, b'rejected\n')
        else:
            values = (orientation, *expected)
            self.assertEqual(result.stdout, b'loaded\n' + struct.pack('<' + 'f' * len(values), *values))

    def test_rotation_and_sprite_tracks(self):
        self.verify(SHORT + EMPTY, (0, .125, 1.25, -.5, 0, 0))
        self.verify(track(ROTATION, 1, [(.001, .5)], orientation=.25) + EMPTY,
                    (0, 0, .001, .5, 0, 0), orientation=.25)
        self.verify(NORMAL + START, (.75, .125, 1.25, -.5, 4, 0))
        self.verify(NORMAL + track(FRAME, 2, [(0, 2), (.25, 3), (2, 4)], .5),
                    (.75, .125, 1.25, -.5, 2, .5, .25, 3, 2, 4))
        self.verify(track(ROTATION, 0, [(0, .75)]) + START, (.75, 0, 4, 0))

    def test_require_pair_and_exact_counts(self):
        for data in (SHORT, EMPTY, EMPTY + SHORT, SHORT + START, NORMAL + EMPTY,
                     SHORT + EMPTY + EMPTY, NORMAL + NORMAL, START + START,
                     SHORT + track(FRAME, 1), SHORT + track(FRAME, 0, rand=.25),
                     SHORT + track(777, 0) + EMPTY,
                     track(ROTATION, 0xffffffff, [(0, 0)]) + EMPTY,
                     track(FRAME, 0xffffffff, [(0, 0)]),
                     track(ROTATION, 1, [(0, 0)]) + EMPTY,
                     track(ROTATION, 1, [(.0005, 0)]) + EMPTY,
                     track(ROTATION, 1, [(1e20, 0)]) + EMPTY,
                     track(ROTATION, 1, [(1, 0)], rand=float('nan')) + EMPTY,
                     track(ROTATION, 1, [(1, 0)], orientation=float('nan')) + EMPTY,
                     track(ROTATION, 1, [(float('inf'), 0)]) + EMPTY,
                     track(ROTATION, 1, [(1, float('nan'))]) + EMPTY):
            self.verify(data)
        self.verify(SHORT + EMPTY, version=0x20001)
        for cut in (1, 7, 18, 24):
            self.verify(NORMAL[:-cut])
            self.verify(START[:-cut])

    @unittest.skipUnless(os.environ.get('RENEGADE_LOCAL_EMITTERS'), 'requires local retail archive')
    def test_retail_tracks(self):
        from tools.renegade_cinematic_dependency_scan import MixArchive
        archive = MixArchive(Path(os.environ['RENEGADE_LOCAL_EMITTERS']))
        for name in ('e_19_Aflame1.w3d', 'e_19_Ex4Big.w3d'):
            data = archive.read_binary(name)
            at, chunks = 8, {}
            while at < len(data):
                kind, length = struct.unpack_from('<II', data, at)
                end = at + 8 + (length & 0x7fffffff)
                chunks[kind] = data[at:end]
                at = end
            self.assertEqual(at, len(data))
            version, = struct.unpack_from('<I', chunks[0x501], 8)
            self.assertEqual(version, 0x20000)
            count, random, orientation, _, time, velocity = struct.unpack_from('<IffIff', chunks[ROTATION], 8)
            self.assertEqual(count, 1)
            self.assertGreater(time, 0)
            self.verify(chunks[ROTATION] + chunks[FRAME], (0, random, time, velocity, 0, 0),
                        version, orientation)


if __name__ == '__main__':
    unittest.main()
