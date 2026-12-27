"""A save reaches its file in pieces, byte for byte as the original wrote it.

Each variable of a save cost seven calls of the file; the picture stood for them.
The reference is the staged writer without the patch."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / 'staging'
UPSTREAM = ROOT / 'upstream/CnC_Renegade/Code'
PATCH = ROOT / 'port/patches/campaign-a45-save-chunk-window.patch'


class SaveChunkWindowTests(unittest.TestCase):
    def test_same_bytes_fewer_calls(self):
        with tempfile.TemporaryDirectory(prefix='renegade-save-window-') as folder:
            old = Path(folder) / 'old'
            (old / 'wwlib').mkdir(parents=True)
            (old / 'combat').mkdir()
            for name in ('wwlib/chunkio.cpp', 'wwlib/chunkio.h', 'combat/savegame.cpp'):
                (old / name).write_bytes((STAGE / name).read_bytes())
            subprocess.run(['patch', '--batch', '--reverse', '--fuzz=0', '-d', str(old), '-p1', '-i', str(PATCH)],
                           check=True, capture_output=True)
            results = []
            for stage in (old, STAGE):
                binary = Path(folder) / ('before' if stage is old else 'after')
                subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined',
                                '-fno-omit-frame-pointer', '-D_UNIX=1', '-DRENEGADE_VITA_PORT=1', '-DNDEBUG=1',
                                '-fno-strict-aliasing', '-w',
                                '-include', str(ROOT / 'port/compatibility/include/msvc_compat.h'),
                                '-I' + str(stage / 'wwlib'),
                                '-I' + str(ROOT / 'port/compatibility/include'),
                                '-I' + str(STAGE / 'wwlib'), '-I' + str(STAGE / 'wwmath'),
                                '-I' + str(UPSTREAM / 'wwdebug'), '-I' + str(UPSTREAM / 'wwlib'),
                                str(ROOT / 'tools/host_save_chunk_window_test.cpp'),
                                str(stage / 'wwlib/chunkio.cpp'), '-o', str(binary)], check=True)
                run = subprocess.run([str(binary)], check=True, capture_output=True, text=True, timeout=300)
                results.append((run.stdout, int(run.stderr.split('calls ')[1])))
            (before, calls_before), (after, calls_after) = results
            self.assertEqual(before.count('tree '), 120)
            self.assertIn('error=1', before)
            self.assertEqual(before, after)
            self.assertLess(calls_after * 10, calls_before)

    def test_save_hears_of_the_last_piece(self):
        save = (STAGE / 'combat/savegame.cpp').read_text('latin1')
        body = save[save.index('void _cdecl SaveGameManager::Save_Game('):]
        body = body[:body.index('\n}\n')]
        end = body.index('save_succeeded = csave.End_Chunk() && save_succeeded;')
        self.assertLess(end, body.index('file->Abort_Write();'))


if __name__ == '__main__':
    unittest.main()
