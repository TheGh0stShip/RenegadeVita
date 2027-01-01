"""A save carries the length and checksum of its file; a damaged one is found before it is loaded."""
from pathlib import Path
import os
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / 'staging'

HARNESS = r'''
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include "wwstring.h"
#include "widestring.h"
#include "chunkio.h"
#include "realcrc.h"
#include "saveload.h"
#include "saveloadsubsystem.h"
#include "renegade_file_factory.h"
#include "renegade_find_files.h"
#include "renegade_retail_mix_mounts.h"
void _Force_Link_Twiddler(void) {}
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); abort(); } } while (0)
enum { CHUNKID_LEVEL_INFO = 1011991648, CHUNKID_LEVEL_DATA, MICROCHUNKID_MAP_FILENAME = 1,
	MICROCHUNKID_MISSION_DESCRIPTION, MICROCHUNKID_DESCRIPTION, MICROCHUNKID_SEAL };
struct SaveGameManager {
	static bool Is_Intact(const char *);
	static bool Peek_Map_Name(const char *, StringClass &);
};
@SOURCE@

#define RENEGADE_A4_ORIGINAL_FRONTEND 1
#define RENEGADE_VITA_M00_DEMO 0
struct {char tutorial_map[96];} g_frontend_trace;
@FRONTEND@
static int accepted, notices;
struct DlgMsgBox {
	static void DoDialog(const wchar_t *, const wchar_t *) { ++notices; }
};
static void SelectSlot(bool expected)
{
	accepted = notices = 0;
	auto request = []() {
		StringClass selected("one.sav", true);
		StringClass *filename = &selected;
@MENU@
		++accepted;
	};
	request();
	CHECK(accepted == int(expected) && notices == int(!expected));
}

class SelectionSystem : public SaveLoadSubSystemClass {
public:
	SelectionSystem(uint32 id) : id_(id) {}
	uint32 Chunk_ID() const override { return id_; }
	bool Required_For_Player_Save() const override { return true; }
	bool Save(ChunkSaveClass &) override { abort(); }
	bool Load(ChunkLoadClass &) override { abort(); }
	const char *Name() const override { return "selection"; }
private:
	uint32 id_;
};
// Mirror all seven required owners in an ordinary campaign save.
// Load must reject a partial owner list before looking up the mission.
static SelectionSystem combat(0x40000), conversations(0x40700), physics(0x20050),
	encyclopedia(0x40148), audio(0x30006), map_state(0x40147), commando(0x70000);

static void Save(const char *name, bool sealed, bool finished, int audio_parts = 1)
{
	FileClass *file = _TheWritingFileFactory->Get_File(name);
	CHECK(file->Open(FileClass::WRITE));
	ChunkSaveClass csave(file);
	csave.Begin_Chunk(CHUNKID_LEVEL_INFO);
		csave.Begin_Micro_Chunk(MICROCHUNKID_MAP_FILENAME); csave.Write("M01.lsd", 8); csave.End_Micro_Chunk();
		const int id = 7; const WCHAR text[] = { 'A', 0 };
		csave.Begin_Micro_Chunk(MICROCHUNKID_DESCRIPTION); csave.Write(text, sizeof(text)); csave.End_Micro_Chunk();
		csave.Begin_Micro_Chunk(MICROCHUNKID_MISSION_DESCRIPTION); csave.Write(&id, 4); csave.End_Micro_Chunk();
		if (sealed) {
			const SaveSeal no_seal = { 0U, 0U };
			csave.Begin_Micro_Chunk(MICROCHUNKID_SEAL);
			csave.Write(&no_seal, sizeof(no_seal)); csave.End_Micro_Chunk();
		}
	csave.End_Chunk();
	csave.Begin_Chunk(CHUNKID_LEVEL_DATA);
		csave.Begin_Chunk(0x40000);
		for (int i = 0; i < 20000; i++) csave.Write(&i, 4);
		csave.End_Chunk();
		const int marker = 123;
		for (auto *owner : {&conversations, &physics, &encyclopedia, &audio, &map_state}) {
			const int count = owner == &audio ? audio_parts : 1;
			for (int i = 0; i < count; ++i) {
				csave.Begin_Chunk(owner->Chunk_ID());
				csave.Write(&marker, sizeof(marker));
				csave.End_Chunk();
			}
		}
		csave.Begin_Chunk(commando.Chunk_ID());
		csave.Write(&marker, sizeof(marker));
		csave.End_Chunk();
	csave.End_Chunk();
	const int size = file->Tell();
	int staged = 0;
	const unsigned char *content = file->Peek_Staged_Write(staged);
	const int place = content ? Find_Seal(content, staged) : -1;
	CHECK(staged == size && (place > 0) == sealed);
	for (int cut = 0; sealed && cut < place + (int)sizeof(SaveSeal); cut++) CHECK(Find_Seal(content, cut) == 0);
	if (sealed && finished) Seal_Save(*file);
	CHECK(file->Tell() == size && file->Size() == size);
	file->Close();
	_TheWritingFileFactory->Return_File(file);
}

static std::string Bytes(const char *path)
{
	std::string all; char part[4096]; size_t count; FILE *file = fopen(path, "rb"); CHECK(file);
	while ((count = fread(part, 1, sizeof(part), file)) > 0) all.append(part, count);
	fclose(file); return all;
}
static void Put(const char *path, const std::string &all)
{
	FILE *file = fopen(path, "wb"); CHECK(file && fwrite(all.data(), 1, all.size(), file) == all.size()); fclose(file);
}

static void CheckSelection(const char *name, const char *path, const std::string &whole)
{
	Put(path, whole);
	CHECK(SaveGameManager::Is_Intact(name));
	unsigned header = 0;
	memcpy(&header, &whole[4], 4);
	const size_t data = 8 + (header & 0x7fffffff);
	CHECK(data + 16 <= whole.size());
	// A valid outer envelope with a child larger than its parent.
	std::string bad = whole;
	memset(&bad[data + 12], 0xff, 4);
	Put(path, bad); CHECK(!SaveGameManager::Is_Intact(name));
	// Only an ID changes. Chunk bounds still fit, but a required owner is missing.
	for (unsigned id : {0x77777U, 0x70000U}) {
		bad = whole; memcpy(&bad[data + 8], &id, 4);
		Put(path, bad); CHECK(!SaveGameManager::Is_Intact(name));
	}
	// Preserve the outer length while leaving a partial second child header.
	bad = whole;
	unsigned short_child = unsigned(whole.size() - data - 16 - 3);
	memcpy(&bad[data + 12], &short_child, 4);
	Put(path, bad); CHECK(!SaveGameManager::Is_Intact(name));
	bad = whole.substr(0, data + 8);
	memset(&bad[data + 4], 0, 4);
	Put(path, bad); CHECK(!SaveGameManager::Is_Intact(name));
}

int main(int argc, char **argv)
{
	for (const char *folder : {"retail", "retail/data", "user", "user/save", "cache", "mods"}) mkdir(folder, 0777);
	const RenegadePathRoots roots = {"retail", "user", "cache", "mods"};
	RenegadeRootedFileFactoryClass factory(roots);
	_TheFileFactory = &factory; _TheWritingFileFactory = &factory;
	const char *const NAME = "data/save/one.sav", *const PATH = "user/save/one.sav";
	// These have valid envelopes, including a freshly computed seal when
	// requested. The owner list itself must reject missing or repeated audio.
	for (bool sealed : {false, true}) {
		for (int count : {0, 1, 2}) {
			Save(NAME, sealed, true, count);
			CHECK(SaveGameManager::Is_Intact(NAME) == (count == 1));
		}
	}
	Save(NAME, true, true);
	const std::string good = Bytes(PATH);
	CHECK(good.size() > 65536 && SaveGameManager::Is_Intact(NAME));

	// A regular destination with a readable header is not proof of a complete save.
	const char *previous = "user/save/one.sav.previous";
	std::string damaged = good;
	damaged[damaged.size() - 1] ^= 0x01;
	Put(previous, good);
	Put(PATH, damaged);
	FileClass *probe = factory.Get_File(NAME);
	CHECK(probe && probe->Is_Available());
	factory.Return_File(probe);
	CHECK(!SaveGameManager::Is_Intact(NAME));
	CHECK(access(previous, F_OK) == 0 && Bytes(previous) == good && Bytes(PATH) == damaged);
	CHECK(!Renegade_Replace_File("user/save/absent.pending", PATH));
	CHECK(Bytes(previous) == good && Bytes(PATH) == damaged);
	Renegade_Set_Find_Roots(roots);
	Put("retail/data/M07.mix", "not a MIX file");
	CHECK(!mkdir("retail/data/M08.mix", 0777));
	Put("retail/data/M10.mix", "");
	CHECK(!Renegade_Retail_Archive_Available(NULL));
	CHECK(!Renegade_Retail_Archive_Available("../M02.mix"));
	CHECK(!Renegade_Retail_Archive_Available("M02.lsd"));
	CHECK(!Renegade_Retail_Archive_Available("M12.mix"));
	auto recover = [&]() {
		return Renegade_Recover_Interrupted_Saves(roots, SaveGameManager::Is_Intact,
			Renegade_First_Free_Manual_Save_Slot);
	};
	// A new pending file and an occupied manual slot are both reserved.
	Put("user/save/savegame01.sav.pending", "unfinished");
	Put("user/save/savegame02.sav", "other game");
	CHECK(Renegade_Recover_Interrupted_Saves(roots) == 0);
	CHECK(Renegade_Recover_Interrupted_Saves(roots, SaveGameManager::Is_Intact, [] { return 0; }) == 0);
	CHECK(Bytes(previous) == good && Bytes(PATH) == damaged);
	CHECK(recover() == 1 && recover() == 0);
	CHECK(access(previous, F_OK) != 0 && Bytes(PATH) == damaged);
	CHECK(Bytes("user/save/savegame03.sav") == good && SaveGameManager::Is_Intact("savegame03.sav"));
	CHECK(Bytes("user/save/savegame01.sav.pending") == "unfinished");
	CHECK(Bytes("user/save/savegame02.sav") == "other game");
	// Preserve an unresolved pair, even when a retry has data ready to commit.
	Put(previous, damaged); Put("user/save/one.sav.pending", good);
	CHECK(recover() == 0);
	CHECK(!Renegade_Replace_File("user/save/one.sav.pending", PATH));
	CHECK(Bytes(previous) == damaged && Bytes(PATH) == damaged);
	CHECK(Bytes("user/save/one.sav.pending") == good);
	CHECK(remove("user/save/one.sav.pending") == 0);
	// A truncated main has no readable description. A verified backup still
	// gets its own selectable slot, leaving the short primary untouched.
	Put(previous, good); Put(PATH, "short");
	CHECK(recover() == 1 && Bytes(PATH) == "short");
	CHECK(Bytes("user/save/savegame04.sav") == good && SaveGameManager::Is_Intact("savegame04.sav"));
	Put(PATH, good);
	Put(previous, damaged);
	CHECK(recover() == 0 && Bytes(previous) == damaged && Bytes(PATH) == good);
	Put(previous, good);
	Put("user/save/one.sav.previous.previous", "unrelated");
	CHECK(recover() == 1 && Bytes(PATH) == good && Bytes("user/save/savegame05.sav") == good);
	CHECK(Bytes("user/save/one.sav.previous.previous") == "unrelated");

	// The four values an earlier version reads are unchanged, and it accepts the file.
	StringClass map; WideStringClass description; int mission = 0;
	FileClass *file = _TheFileFactory->Get_File(NAME); CHECK(file->Open(FileClass::READ));
	{ ChunkLoadClass cload(file); CHECK(Read_Player_Save_Envelope(cload, map, description, mission)); }
	CHECK(!strcmp(map, "M01.lsd") && mission == 7 && description.Get_Length() == 1);
	file->Close(); _TheFileFactory->Return_File(file);

	// Any changed byte is found: every one in the header, samples in the data.
	unsigned unsealed = 0;
	for (size_t at = 0; at < good.size(); at += at < 80 ? 1 : 997) {
		std::string bad = good; bad[at] ^= 0x10; Put(PATH, bad);
		if (SaveGameManager::Is_Intact(NAME)) ++unsealed;
	}
	// Only damage to the few bytes that announce the checksum hides it; the loader checks those chunks itself.
	CHECK(unsealed <= 16);
	Put(PATH, good.substr(0, good.size() - 1)); CHECK(!SaveGameManager::Is_Intact(NAME));
	Put(PATH, good.substr(0, 300)); CHECK(!SaveGameManager::Is_Intact(NAME));
	Put(PATH, good + "x"); CHECK(!SaveGameManager::Is_Intact(NAME));

	// Every single bit of the header, as the list of the Load menu reads it: a
	// text without its end is refused, nothing is read past it.
	for (int sealed = 0; sealed < 2; sealed++) {
		Save(NAME, sealed != 0, true);
		const std::string whole = Bytes(PATH);
		unsigned header = 0; memcpy(&header, &whole[4], 4); header = 8 + (header & 0x7fffffff);
		unsigned listed = 0, hidden = 0;
		for (size_t bit = 0; bit < header * 8; bit++) {
			std::string bad = whole; bad[bit / 8] ^= 1 << (bit % 8); Put(PATH, bad);
			StringClass name(0, true); WideStringClass text; int id = 0;
			FileClass *changed = _TheFileFactory->Get_File(NAME); CHECK(changed->Open(FileClass::READ));
			{ ChunkLoadClass cload(changed); if (Read_Player_Save_Envelope(cload, name, text, id)) ++listed; }
			changed->Close(); _TheFileFactory->Return_File(changed);
			if (SaveGameManager::Is_Intact(NAME)) ++hidden;
		}
		CHECK(listed > 0 && listed < header * 8);
		// As above, now by the bit: what announces the checksum, 16 bytes at most.
		CHECK(!sealed || hidden <= 16 * 8);
		printf("header bits %u listed %u hidden %u\n", header * 8, listed, hidden);
		for (unsigned tries = 0; sealed && tries < 4000; tries++) {
			std::string bad = whole; const size_t bit = header * 8 + tries * 7919u % ((whole.size() - header) * 8);
			bad[bit / 8] ^= 1 << (bit % 8); Put(PATH, bad); CHECK(!SaveGameManager::Is_Intact(NAME));
		}
	}

	// Legacy saves and all-zero placeholders have no usable checksum.
	for (bool placeholder : {false, true}) {
		Save(NAME, placeholder, false);
		const std::string original = Bytes(PATH);
		std::string unknown_map = original;
		const size_t at = unknown_map.find("M01.lsd");
		CHECK(at != std::string::npos);
		unknown_map[at] = 'X';
		Put(PATH, unknown_map); Put(previous, good);
		CHECK(SaveGameManager::Is_Intact(NAME));
		SelectSlot(false);
		CHECK(Bytes(PATH) == unknown_map && Bytes(previous) == good);
		CHECK(recover() == 1 && Bytes(PATH) == unknown_map);
		CHECK(Bytes(placeholder ? "user/save/savegame07.sav" : "user/save/savegame06.sav") == good);
		// Even a readable map name must not hide missing subsystem data.
		unsigned info_size;
		memcpy(&info_size, &original[4], sizeof(info_size));
		size_t child = 16 + (info_size & 0x7fffffffU);
		unsigned children = 0;
		while (child + 8 <= original.size()) {
			std::string partial = original;
			memset(&partial[child], 0, 4);
			Put(PATH, partial);
			CHECK(!SaveGameManager::Is_Intact(NAME));
			unsigned length;
			memcpy(&length, &original[child + 4], sizeof(length));
			child += 8 + (length & 0x7fffffffU);
			++children;
		}
		CHECK(child == original.size() && children == 7);
		for (const char *map : {"M99.lsd", "M00.lsd", "M14.lsd", "M12.lsd", "M04.lsd",
				"M05.lsd", "M06.lsd", "M07.lsd", "M08.lsd", "M09.lsd", "M10.lsd",
				"M11.lsd", "M02.lsd", "m03.LSD", "M13.lsd"}) {
			std::string candidate = original;
			candidate.replace(at, 7, map);
			Put(PATH, candidate);
			CHECK(SaveGameManager::Is_Intact(NAME));
			SelectSlot(!strcmp(map, "M02.lsd") || !strcmp(map, "m03.LSD") || !strcmp(map, "M13.lsd"));
			CHECK(Bytes(PATH) == candidate);
		}
		CheckSelection(NAME, PATH, original);
	}
	for (int i = 1; i < argc; ++i) CheckSelection(NAME, PATH, Bytes(argv[i]));
	CHECK(!SaveGameManager::Is_Intact("data/save/none.sav"));
	printf("unsealed %u\nPASS\n", unsealed);
}
'''


def original_function(text, signature):
    start = text.index(signature)
    return text[start:text.index('\n}', start) + 2]


def archive_functions(boundary):
    return '\n'.join(original_function(boundary, name) for name in (
        'void Copy_Text(', 'bool A4_Frontend_Resolve_Single_Player_Archive(',
        'bool A4_Frontend_Is_Campaign_Mission_Archive('))


class SealedSaveTests(unittest.TestCase):
    def test_menu_rejects_unusable_paths_before_teardown(self):
        menu = (STAGE / 'commando/dlgloadspgame.cpp').read_text('latin1')
        start = menu.index('char saved_archive[96] = {};')
        start = menu.rindex('#if defined(RENEGADE_A4_ORIGINAL_FRONTEND)', 0, start)
        guard = menu[start:menu.index('#endif\n#if defined(RENEGADE_VITA_FRONTEND_SINGLEPLAYER)', start)]
        boundary = (ROOT / 'port/platform/a4_frontend_lifecycle_boundary.cpp').read_text()
        start = boundary.index('bool A4_Frontend_Is_Save_Path(')
        check = boundary[start:boundary.index('\n}', start) + 2]
        header = (ROOT / 'port/platform/a4_frontend_lifecycle_boundary.h').read_text()
        self.assertIn('char tutorial_map[96];', header)
        source = r'''
#include <cassert>
#include <cstring>
#include <strings.h>
#include <string>
#define stricmp strcasecmp
#define strnicmp strncasecmp
#define RENEGADE_A4_ORIGINAL_FRONTEND 1
#define RENEGADE_VITA_M00_DEMO 0
struct {char tutorial_map[96];} g_frontend_trace;
@CHECK@
struct StringClass : std::string {
    StringClass() = default;
    StringClass(const char *s, bool) : std::string(s) {}
    int Get_Length() const {return size();}
    const char *Peek_Buffer() const {return c_str();}
};
int reads, notices, accepted, peeks;
const char *map_name = "M02.lsd";
struct SaveGameManager {
    static bool Is_Intact(const StringClass &name) {++reads; return name != "damaged.sav";}
    static bool Peek_Map_Name(const char *name, StringClass &out) {
        assert(strncmp(name, "save\\", 5) == 0);
        ++peeks;
        if (!map_name) return false;
        out.assign(map_name);
        return true;
    }
};
bool Renegade_Retail_Archive_Available(const char *archive) { return strcmp(archive, "M12.mix") != 0; }
@ARCHIVES@
struct DlgMsgBox {static void DoDialog(const wchar_t *, const wchar_t *) {++notices;}};
void choose(const std::string &name) {
    StringClass save_name(name.c_str(), true);
    @GUARD@
    ++accepted;
}
int main() {
    choose(std::string(87, 'a') + ".sav");
    choose("x..y.sav"); choose("x:y.SAV");
    choose(".sav"); choose(".SAV");
    assert(notices == 5 && !reads && !accepted);
    choose(std::string(86, 'a') + ".SAV"); choose("savegame02.sav");
    assert(notices == 5 && reads == 2 && accepted == 2);
    choose("damaged.sav");
    assert(notices == 6 && reads == 3 && accepted == 2);
    choose("M03.mix");
    assert(notices == 6 && reads == 3 && accepted == 3 && peeks == 2);
    map_name = "M00_Tutorial.lsd"; choose("slot.sav");
    map_name = "m00_tutorial.MIX"; choose("slot.sav");
    assert(accepted == 5 && peeks == 4);
    map_name = nullptr; choose("slot.sav");
    assert(accepted == 5 && peeks == 5 && notices == 7);
}
'''
        with tempfile.TemporaryDirectory() as folder:
            binary = Path(folder) / 'selection'
            subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror',
                            '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-no-pie',
                            '-x', 'c++', '-', '-o', str(binary)], text=True, check=True, timeout=30,
                           input=source.replace('@CHECK@', check).replace('@GUARD@', guard)
                           .replace('@ARCHIVES@', archive_functions(boundary)))
            subprocess.run([str(binary)], check=True, timeout=5)

    def test_damage_is_found_and_older_saves_stay_readable(self):
        text = (STAGE / 'combat/savegame.cpp').read_text('latin1')
        start = text.index('// The checksum covers the whole file')
        source = text[start:text.index('#endif', text.index('static bool Read_Player_Save_Envelope', start))]
        with tempfile.TemporaryDirectory(prefix='renegade-seal-') as folder:
            work = Path(folder)
            from tools.test_collect_retail_content_baseline import write_mix
            from tools.test_m13_level_owners import chunk
            data = work / 'retail/data'
            data.mkdir(parents=True)
            for archive in ('m02.mix', 'M03.MIX', 'M13.mix'):
                write_mix(data / archive, [(archive[:3] + '.lsd', chunk(1, b'test'))])
            write_mix(data / 'M04.mix', [('M02.lsd', chunk(1, b'wrong map'))])
            write_mix(data / 'M05.mix', [])
            write_mix(data / 'M06.mix', [('M06.lsd', b'')])
            write_mix(data / 'M09.mix', [('M09.lsd', chunk(1, b'test')[:-1])])
            write_mix(data / 'M11.mix', [('M11.lsd', b'short')])
            boundary = (ROOT / 'port/platform/a4_frontend_lifecycle_boundary.cpp').read_text()
            frontend = '\n'.join((original_function(text, 'bool SaveGameManager::Peek_Map_Name('),
                                  original_function(boundary, 'bool A4_Frontend_Is_Save_Path('),
                                  archive_functions(boundary)))
            menu = (STAGE / 'commando/dlgloadspgame.cpp').read_text('latin1')
            start = menu.index('StringClass save_name(filename->Peek_Buffer(),true);')
            guard = menu[start:menu.index('#if defined(RENEGADE_VITA_FRONTEND_SINGLEPLAYER)', start)]
            (work / 'test.cpp').write_text(HARNESS.replace('@SOURCE@', source)
                .replace('@FRONTEND@', frontend).replace('@MENU@', guard), 'latin1')
            wwlib = [str(STAGE / 'wwlib' / name) for name in ('rawfile.cpp', 'bufffile.cpp', 'wwstring.cpp',
                                                              'widestring.cpp', 'chunkio.cpp', 'realcrc.cpp',
                                                              'mixfile.cpp', 'ffactory.cpp', 'crc.cpp')]
            subprocess.run(['g++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-g', '-D_UNIX=1',
                            '-DRENEGADE_VITA_PORT=1', '-DNDEBUG=1', '-fno-strict-aliasing', '-fshort-wchar', '-w',
                            '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
                            '-include', str(ROOT / 'port/compatibility/include/msvc_compat.h'),
                            '-I' + str(ROOT / 'port/compatibility/include'), '-I' + str(ROOT / 'port/filesystem'),
                            '-I' + str(STAGE / 'wwlib'), '-I' + str(STAGE / 'wwmath'), '-I' + str(STAGE / 'wwdebug'),
                            '-I' + str(STAGE / 'wwsaveload'), '-I' + str(STAGE / 'combat'),
                            str(work / 'test.cpp'), str(ROOT / 'port/filesystem/renegade_file_factory.cpp'),
                            str(ROOT / 'port/filesystem/renegade_find_files.cpp'),
                            str(ROOT / 'port/filesystem/renegade_paths.cpp'), *wwlib,
                            *[str(STAGE / 'wwsaveload' / n) for n in
                              ('saveload.cpp', 'saveloadsubsystem.cpp', 'pointerremap.cpp', 'persistfactory.cpp')],
                            str(STAGE / 'wwlib/slnode.cpp'), str(STAGE / 'wwlib/systimer.cpp'),
                            '-o', str(work / 'test')], check=True)
            samples = [str(Path(f).resolve(strict=True)) for f in
                       os.getenv('RENEGADE_TEST_SAVE_SAMPLES', '').split(os.pathsep) if f]
            done = subprocess.run([str(work / 'test'), *samples], cwd=work, capture_output=True,
                                  text=True, timeout=300)
        self.assertEqual(done.returncode, 0, done.stderr)
        self.assertIn('PASS', done.stdout)

    def test_a_damaged_save_is_refused_before_the_current_game_ends(self):
        dialog = (STAGE / 'commando/dlgloadspgame.cpp').read_text('latin1')
        load = dialog[dialog.index('StringClass save_name(filename->Peek_Buffer(),true);'):]
        self.assertLess(load.index('!SaveGameManager::Is_Intact(save_name)'), load.index('GameInitMgrClass::Start_Game'))
        self.assertLess(load.index('!SaveGameManager::Is_Intact(save_name)'), load.index('Reset_Inventory'))
        saving = (STAGE / 'combat/savegame.cpp').read_text('latin1')
        saving = saving[saving.index('void _cdecl SaveGameManager::Save_Game'):]
        self.assertLess(saving.index('Seal_Save(*file);'), saving.index('file->Close();'))


if __name__ == '__main__':
    unittest.main()
