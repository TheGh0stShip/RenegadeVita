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


EMPTY = r'''
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <initializer_list>
#include <sys/stat.h>
#include "wwstring.h"
#include "renegade_find_files.h"
#include "renegade_file_factory.h"
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); abort(); } } while (0)
FileFactoryClass *_TheWritingFileFactory;
struct SaveGameMenuClass { void Get_Unique_Save_Filename(StringClass &); };
@CHOOSE@
static bool scan_error, close_error;
extern "C" FILE *__real_fopen(const char *, const char *);
extern "C" FILE *__wrap_fopen(const char *path, const char *mode)
{
	if (strstr(path, "savegame01.sav") && mode[0] == 'r') { errno = EIO; return NULL; }
	return __real_fopen(path, mode);
}
extern "C" dirent *__real_readdir(DIR *);
extern "C" dirent *__wrap_readdir(DIR *directory)
{
	dirent *entry = __real_readdir(directory);
	if (!entry && scan_error) errno = EIO;
	return entry;
}
extern "C" int __real_closedir(DIR *);
extern "C" int __wrap_closedir(DIR *directory)
{
	const int result = __real_closedir(directory);
	if (close_error) { errno = EIO; return -1; }
	// On Vita a successful close clears errno, even after a read error.
	errno = 0;
	return result;
}
static void Occupy(const char *path)
{
	FILE *file = fopen(path, "wb");
	CHECK(file && fputs("player", file) >= 0 && !fclose(file));
}
int main()
{
	const RenegadePathRoots roots = {"retail", "user", "cache", "mods"};
	Renegade_Set_Find_Roots(roots);
	CHECK(Renegade_Manual_Save_Slot_Number("savegame01.sav") == 1);
	CHECK(Renegade_Manual_Save_Slot_Number("SAVEGAME100.SAV") == 100);
	CHECK(Renegade_Manual_Save_Slot_Number("savegame2147483647.sav") == 2147483647);
	CHECK(!Renegade_Manual_Save_Slot_Number(NULL));
	for (const char *invalid : {"savegame00.sav", "savegame2.sav", "savegame003.sav",
		"savegame+2.sav", "savegame2147483648.sav", "save/savegame01.sav",
		"savegame01.sav.pending", "savegame02.sav.previous", "savegame01.savx"})
		CHECK(!Renegade_Manual_Save_Slot_Number(invalid));
	CHECK(Renegade_Manual_Save_Slot_Number("SaveGame02.sav.Previous", true) == 2);
	CHECK(Renegade_Manual_Save_Slot_Number("savegame03.sav.pending", true) == 3);
	RenegadeRootedFileFactoryClass factory(roots);
	SaveGameMenuClass menu;
	StringClass name("stale");
	auto expect = [&](const char *path) {
		menu.Get_Unique_Save_Filename(name);
		CHECK(!strcmp(name.Peek_Buffer(), path));
	};
	CHECK(!mkdir("user", 0700) && !mkdir("user/save", 0700));
	expect("");
	_TheWritingFileFactory = &factory;
	expect("save\\savegame01.sav");
	Occupy("user/save/savegame01.sav");
	CHECK(!fopen("user/save/savegame01.sav", "rb") && errno == EIO);
	expect("save\\savegame02.sav");
	Occupy("user/save/SAVEGAME02.SAV");
	Occupy("user/save/savegame02.sav.previous");
	Occupy("user/save/SaveGame03.Sav.Previous");
	Occupy("user/save/savegame04.sav.pending");
	CHECK(!mkdir("user/save/savegame05.sav", 0700));
	Occupy("user/save/savegame006.sav");
	Occupy("user/save/savegame06.sav.old");
	Occupy("user/save/savegame99999999999999999999999999.sav");
	Occupy("user/save/savegame+6.sav");
	Occupy("user/save/savegame100.sav");
	expect("save\\savegame06.sav");
	CHECK(!Renegade_Save_Recovery_Blocked("savegame01.sav"));
	CHECK(!Renegade_Save_Recovery_Blocked("skirmish.mix"));
	CHECK(Renegade_Save_Recovery_Blocked("DATA\\SAVE\\SAVEGAME02.SAV"));
	CHECK(Renegade_Save_Recovery_Blocked("savegame03.sav"));
	CHECK(!Renegade_Delete_User_Save("SAVEGAME02.SAV"));
	scan_error = true;
	expect("");
	CHECK(Renegade_Save_Recovery_Blocked("savegame01.sav"));
	CHECK(!Renegade_Delete_User_Save("savegame01.sav"));
	scan_error = false;
	close_error = true;
	expect("");
	CHECK(Renegade_Save_Recovery_Blocked("savegame01.sav"));
	CHECK(!Renegade_Delete_User_Save("savegame01.sav"));
	close_error = false;
	CHECK(!Renegade_Save_Recovery_Blocked("savegame01.sav"));
	expect("save\\savegame06.sav");
	for (int i = 6; i < 100; ++i) {
		char path[64]; snprintf(path, sizeof(path), "user/save/savegame%.2d.sav", i);
		Occupy(path);
	}
	expect("save\\savegame101.sav");
	CHECK(!rename("user/save", "user/offline"));
	expect("");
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

    def run_with_factory(self, source, *flags):
        include = [flag for name in ('port/compatibility/include', 'port/filesystem', 'staging/wwlib',
                                     'staging/wwmath', 'staging/wwdebug') for flag in ('-I', str(ROOT / name))]
        sources = [str(STAGE / 'wwlib' / name) for name in ('rawfile.cpp', 'bufffile.cpp', 'wwstring.cpp', 'chunkio.cpp')]
        self.run_cpp(source, *flags, '-D_UNIX=1', '-DNDEBUG=1', '-fno-strict-aliasing',
                     '-include', str(ROOT / 'port/compatibility/include/msvc_compat.h'), *include,
                     str(ROOT / 'port/filesystem/renegade_file_factory.cpp'),
                     str(ROOT / 'port/filesystem/renegade_paths.cpp'), *sources)

    def test_a_failed_write_keeps_the_earlier_save(self):
        self.run_with_factory(WRITE)

    def test_empty_slot_requires_a_known_unused_name(self):
        start = DIALOG.index('void\nSaveGameMenuClass::Get_Unique_Save_Filename (StringClass &filename)')
        choose = DIALOG[start:DIALOG.index('\n}\n', start) + 3]
        self.run_with_factory(EMPTY.replace('@CHOOSE@', choose),
                              str(ROOT / 'port/filesystem/renegade_find_files.cpp'),
                              '-Wl,--wrap=fopen', '-Wl,--wrap=readdir', '-Wl,--wrap=closedir')

    def test_the_player_is_told_when_writing_fails(self):
        save = DIALOG[DIALOG.index('if (Check_HD_Space ()) {'):]
        order = [save.index(part) for part in ('SaveGameManager::Save_Game(', '!SaveGameManager::Last_Save_Write_Succeeded()',
                                               'Vita_Report_Manual_Save_Failure(', 'return;', 'End_Dialog ();')]
        self.assertEqual(order, sorted(order))


if __name__ == '__main__':
    unittest.main()
