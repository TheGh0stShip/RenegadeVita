"""Saving from the menu: an unknown amount of free space never forbids it, and a
write that fails half way is reported and leaves the earlier save as it was."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / 'staging'
DIALOG = (STAGE / 'commando/dlgsavegame.cpp').read_text('latin1').replace('\r', '')

SPACE = r'''
#include <cassert>
#include <cstdint>
#include <cstdio>
typedef long long __int64;
enum { IDS_MENU_SAVE_NO_DISK_SPACE_TITLE, IDS_MENU_SAVE_NO_DISK_SPACE_MSG };
static bool known; static uint64_t space; static int asked;
bool Renegade_Get_User_Free_Space(uint64_t &bytes) { if (known) bytes = space; return known; }
struct DlgMsgBox { static void DoDialog(int, int) { ++asked; } };
static void Vita_Report_Manual_Save_Failure(const wchar_t *) { ++asked; }
struct SaveGameMenuClass { bool Check_HD_Space(void); };
@CHECK@
int main()
{
	SaveGameMenuClass menu;
	known = true; space = 2 * 1024 * 1024; assert(menu.Check_HD_Space() && asked == 0);
	space = 2 * 1024 * 1024 - 1; assert(!menu.Check_HD_Space() && asked == 1);
	known = false; space = 0; assert(menu.Check_HD_Space() && asked == 1);
	puts("PASS");
}
'''

WRITE = r'''
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/resource.h>
#include <sys/stat.h>
#include "chunkio.h"
#include "renegade_file_factory.h"
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); abort(); } } while (0)
static bool Save(RenegadeRootedFileFactoryClass &factory, int seed, bool succeeded)
{
	FileClass *file = factory.Get_File("data/save/one.sav");
	CHECK(file->Open(FileClass::WRITE));
	ChunkSaveClass csave(file);
	csave.Begin_Chunk(1);
	for (int i = 0; i < 50000; i++) { const int value = i ^ seed; csave.Write(&value, 4); }
	csave.End_Chunk();
	if (!succeeded) file->Abort_Write();
	file->Close();
	const bool written = !file->Has_Write_Failed();
	factory.Return_File(file);
	return written;
}
static std::string Bytes()
{
	std::string all; char part[4096]; size_t count; FILE *file = fopen("user/save/one.sav", "rb"); CHECK(file);
	while ((count = fread(part, 1, sizeof(part), file)) > 0) all.append(part, count);
	fclose(file); return all;
}
int main()
{
	for (const char *folder : {"retail", "user", "user/save", "cache", "mods"}) mkdir(folder, 0777);
	const RenegadePathRoots roots = {"retail", "user", "cache", "mods"};
	RenegadeRootedFileFactoryClass factory(roots);
	CHECK(Save(factory, 1, true));
	const std::string first = Bytes(); CHECK(first.size() == 200008);

	// The card is full after half of the file.
	signal(SIGXFSZ, SIG_IGN);
	rlimit limit; CHECK(getrlimit(RLIMIT_FSIZE, &limit) == 0); const rlimit half = { 100000, limit.rlim_max };
	CHECK(setrlimit(RLIMIT_FSIZE, &half) == 0);
	CHECK(!Save(factory, 2, true));
	CHECK(setrlimit(RLIMIT_FSIZE, &limit) == 0);
	CHECK(Bytes() == first);

	// A save that the game itself could not complete is dropped the same way.
	CHECK(!Save(factory, 2, false) && Bytes() == first);
	CHECK(system("test $(ls user/save | wc -l) = 1") == 0);
	CHECK(Save(factory, 2, true) && Bytes() != first && Bytes().size() == first.size());
	puts("PASS");
}
'''


class ManualSaveTests(unittest.TestCase):
    def run_cpp(self, source, *flags):
        with tempfile.TemporaryDirectory(prefix='renegade-save-') as folder:
            work = Path(folder)
            (work / 'test.cpp').write_text(source, 'latin1')
            subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined', '-w',
                            '-DRENEGADE_VITA_PORT=1', str(work / 'test.cpp'), *flags, '-o', str(work / 'test')], check=True)
            done = subprocess.run([str(work / 'test')], cwd=work, capture_output=True, text=True, timeout=120)
        self.assertEqual(done.returncode, 0, done.stderr[-3000:])
        self.assertIn('PASS', done.stdout)

    def test_only_a_known_lack_of_space_refuses(self):
        start = DIALOG.index('bool\nSaveGameMenuClass::Check_HD_Space (void)')
        self.run_cpp(SPACE.replace('@CHECK@', DIALOG[start:DIALOG.index('\n}\n', start) + 3]))

    def test_a_failed_write_keeps_the_earlier_save(self):
        include = [flag for name in ('port/compatibility/include', 'port/filesystem', 'staging/wwlib',
                                     'staging/wwmath', 'staging/wwdebug') for flag in ('-I', str(ROOT / name))]
        sources = [str(STAGE / 'wwlib' / name) for name in ('rawfile.cpp', 'bufffile.cpp', 'wwstring.cpp', 'chunkio.cpp')]
        self.run_cpp(WRITE, '-D_UNIX=1', '-DNDEBUG=1', '-fno-strict-aliasing',
                     '-include', str(ROOT / 'port/compatibility/include/msvc_compat.h'), *include,
                     str(ROOT / 'port/filesystem/renegade_file_factory.cpp'),
                     str(ROOT / 'port/filesystem/renegade_paths.cpp'), *sources)

    def test_the_player_is_told_when_writing_fails(self):
        save = DIALOG[DIALOG.index('if (Check_HD_Space ()) {'):]
        order = [save.index(part) for part in ('SaveGameManager::Save_Game(', '!SaveGameManager::Last_Save_Write_Succeeded()',
                                               'Vita_Report_Manual_Save_Failure(', 'return;', 'End_Dialog ();')]
        self.assertEqual(order, sorted(order))


if __name__ == '__main__':
    unittest.main()
