"""Production rank storage: process restarts, atomic replacement and malformed input.

This suite compiles an asset-free C++ probe and is run only during authorized
host validation. The source-only audit does not execute it.
"""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PROBE = r'''
#include "renegade_mission_ranks.h"
#include <assert.h>
#include <sys/stat.h>
#include <string>
using namespace RenegadeMissionRanks;
int main(int argc, char **argv) {
    assert(argc == 3);
    const char *path = argv[2];
    const char *key = "Software\\Westwood\\Renegade\\Ranks";
    if (strcmp(argv[1], "reject") == 0) {
        assert(!Configure(path, key));
        assert(!Reopen_For_Retry());
        assert(!Get_Status().ready && Get("m13", 99) == 99);
        assert(!Set("M13", 5));
        return 0;
    }
    assert(Configure(path, key));
    assert(Matches_Key("software\\westwood\\renegade\\RANKS"));
    assert(!Matches_Key("Software\\Westwood\\Renegade\\Options"));
    if (strcmp(argv[1], "seed") == 0) {
        assert(Set("M13", 3)); assert(Set("M01", 5));
        assert(Set("M02", INT32_MIN)); assert(Set("M03", INT32_MAX));
    } else if (strcmp(argv[1], "reload") == 0) {
        assert(Get("m13") == 3 && Get("m01") == 5);
        assert(Get("M02") == INT32_MIN && Get("m03") == INT32_MAX);
        assert(Set("m13", 4)); // Replace an existing destination, preserving spelling.
        char stored_name[NameBytes];
        assert(Get_Name(0, stored_name, sizeof(stored_name)) && strcmp(stored_name, "M13") == 0);
        assert(Delete("m01") && Get("M01", 77) == 77);
        assert(!Set("../outside", 5) && !Set("M13\nM01", 5));
    } else if (strcmp(argv[1], "write-failure") == 0) {
        assert(Get("M13") == 4);
        const std::string temporary = std::string(path) + ".tmp";
        assert(mkdir(temporary.c_str(), 0700) == 0); // Deterministic fopen failure.
        assert(!Set("M13", 1) && Get("M13") == 4);
        assert(!Get_Status().last_write_ok && Get_Status().error != 0);
        assert(rmdir(temporary.c_str()) == 0);
    } else if (strcmp(argv[1], "verify") == 0) {
        assert(Get("m13") == 4 && Get("m01", 99) == 99);
        assert(Clear() && Get("M13", 99) == 99);
    } else if (strcmp(argv[1], "capacity") == 0) {
        assert(Get_Status().count == 0);
        char name[96];
        for (int i = 0; i < MaxEntries; ++i) {
            snprintf(name, sizeof(name), "m%03d", i);
            assert(Set(name, i));
        }
        assert(!Set("extra", 5) && Get_Status().count == MaxEntries);
        memset(name, 'M', sizeof(name)); name[sizeof(name) - 1] = 0;
        assert(!Set(name, 1)); // Full record; must not truncate into another key.
        assert(Clear());
        assert(Set(name, 1)); // 95 characters is allowed.
        std::string too_long(96, 'M'); assert(!Set(too_long.c_str(), 1));
    } else {
        return 2;
    }
    return 0;
}
'''


MENU_PROBE = r'''
#include "renegade_mission_ranks.h"
#include <cassert>
#include <string>
#include <strings.h>
#define RENEGADE_A4_ORIGINAL_FRONTEND 1
#define RENEGADE_VITA_M00_DEMO 0
#define RENEGADE_VITA_PORT 1
#define APPLICATION_SUB_KEY_NAME_MISSION_RANKS "ranks"
#define WWASSERT assert
#define stricmp strcasecmp
struct StringClass : std::string {
    using std::string::string;
    int Get_Length() const { return int(size()); }
    void Erase(int pos, int length) { erase(pos, length); }
    operator const char *() const { return c_str(); }
};
struct RegistryClass {
    explicit RegistryClass(const char *key) { assert(RenegadeMissionRanks::Matches_Key(key)); }
    bool Is_Valid() const { return true; }
    int Get_Int(const char *name, int fallback) { return RenegadeMissionRanks::Get(name, fallback); }
    void Set_Int(const char *name, int value) { RenegadeMissionRanks::Set(name, value); }
};
struct Trace {
    bool pause_loop_active, terminal_dialog_active;
    bool menu_loop_active = true, reload_requested = false, tutorial_start_latched = false;
};
static Trace trace;
[[maybe_unused]] static Trace A4_Frontend_Get_Trace() { return trace; }
static int opened, removed, back_sounds;
struct RenegadeDialogMgrClass {
    enum { LOC_MAIN_MENU };
    static void Goto_Location(int where) {
        assert(where == LOC_MAIN_MENU && !removed);
        ++opened;
    }
};
static bool flushing;
struct DialogMgrClass { static bool Is_Flushing_Dialogs() { return flushing; } };
struct StyleMgrClass {
    enum { EVENT_MENU_BACK };
    static void Play_Sound(int) { ++back_sounds; }
};
struct DialogBaseClass { void End_Dialog() { ++removed; } };
struct ListCtrlClass {};
using DWORD = unsigned long;
enum { IDOK = 1, IDC_LOAD_GAME_BUTTON = 11034, IDC_DELETE_GAME_BUTTON = 11036 };
struct MenuDialogClass : DialogBaseClass {
    void On_Command(int, int, DWORD) {}
    struct Stack { int count; int Count() { return count; } } MenuStack;
    virtual void On_Last_Menu_Ending() = 0;
    void End_Dialog();
};
struct LoadSPGameMenuClass : MenuDialogClass {
    int requests = 0;
    void Load_Game() {
        ++requests;
        trace.tutorial_start_latched = true;
        trace.reload_requested = trace.pause_loop_active;
    }
    void Delete_Game(bool) { assert(false); }
    void On_Command(int, int, DWORD);
    void On_ListCtrl_DblClk(ListCtrlClass *, int, int);
    void On_Last_Menu_Ending() override;
    static int Get_Game_Rank(const char *);
    static bool Set_Game_Rank(const char *, int);
};
@BASE_END@
@LOAD_END@
@COMMAND@
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
@DOUBLE_CLICK@
#pragma GCC diagnostic pop
@RANK@
@SET_RANK@
int main(int argc, char **argv) {
    assert(argc == 3);
    if (std::string(argv[1]) == "rank") {
        assert(RenegadeMissionRanks::Configure(argv[2], "ranks"));
        assert(RenegadeMissionRanks::Set("M02", 3));
        assert(LoadSPGameMenuClass::Get_Game_Rank("M02.mix") == 3);
        assert(LoadSPGameMenuClass::Get_Game_Rank("m02.LSD") == 3);
        assert(LoadSPGameMenuClass::Get_Game_Rank("M02.sav") == 0);
        assert(LoadSPGameMenuClass::Get_Game_Rank("m02.SAV") == 0);
        assert(LoadSPGameMenuClass::Get_Game_Rank("savegame02.sav") == 0);
        assert(RenegadeMissionRanks::Get("M02", 0) == 3);
        for (int invalid : {INT32_MIN, -1, 6, INT32_MAX}) {
            assert(RenegadeMissionRanks::Set("M03", invalid));
            assert(RenegadeMissionRanks::Configure(argv[2], "ranks"));
            assert(LoadSPGameMenuClass::Get_Game_Rank("M03.mix") == 0);
            assert(LoadSPGameMenuClass::Set_Game_Rank("M03.lsd", 3));
            assert(RenegadeMissionRanks::Get("M03") == 3);
            assert(!LoadSPGameMenuClass::Set_Game_Rank("M03.lsd", invalid));
            assert(RenegadeMissionRanks::Get("M03") == 3);
        }
        std::string tmp = std::string(argv[2]) + ".tmp";
        assert(mkdir(tmp.c_str(), 0700) == 0);
        // A tie needs no write, even when a higher rank cannot be saved.
        assert(LoadSPGameMenuClass::Set_Game_Rank("M03.lsd", 3));
        assert(!LoadSPGameMenuClass::Set_Game_Rank("M03.lsd", 5));
        assert(RenegadeMissionRanks::Configure(argv[2], "ranks"));
        assert(LoadSPGameMenuClass::Get_Game_Rank("M03.lsd") == 3);
        assert(LoadSPGameMenuClass::Set_Game_Rank("M03.lsd", 1));
        assert(std::remove(tmp.c_str()) == 0);
        assert(LoadSPGameMenuClass::Set_Game_Rank("M03.lsd", 5));
        assert(LoadSPGameMenuClass::Set_Game_Rank("M03.lsd", 1));
        assert(RenegadeMissionRanks::Configure(argv[2], "ranks"));
        assert(LoadSPGameMenuClass::Get_Game_Rank("M03.mix") == 5);
        // Restoring the file alone must not make an unvalidated store writable.
        const std::string copy = std::string(argv[2]) + ".offline";
        assert(std::rename(argv[2], copy.c_str()) == 0);
        assert(mkdir(argv[2], 0700) == 0);
        assert(!RenegadeMissionRanks::Configure(argv[2], "ranks"));
        assert(!RenegadeMissionRanks::Reopen_For_Retry());
        assert(rmdir(argv[2]) == 0);
        // Never create a fresh profile when the unavailable file disappears.
        assert(!RenegadeMissionRanks::Reopen_For_Retry());
        assert(access(argv[2], F_OK) != 0);
        assert(std::rename(copy.c_str(), argv[2]) == 0);
        assert(!RenegadeMissionRanks::Set("M01", 2));
        assert(!RenegadeMissionRanks::Get_Status().ready);
        assert(RenegadeMissionRanks::Reopen_For_Retry());
        assert(LoadSPGameMenuClass::Get_Game_Rank("M03.mix") == 5);
        assert(LoadSPGameMenuClass::Get_Game_Rank("M01.mix") == 0);
        assert(LoadSPGameMenuClass::Set_Game_Rank("M01.mix", 2));
        assert(RenegadeMissionRanks::Configure(argv[2], "ranks"));
        assert(LoadSPGameMenuClass::Get_Game_Rank("M01.mix") == 2);
        assert(LoadSPGameMenuClass::Get_Game_Rank("M03.mix") == 5);
        assert(!RenegadeMissionRanks::Configure(nullptr, nullptr));
        assert(!RenegadeMissionRanks::Reopen_For_Retry());
        return 0;
    }
    LoadSPGameMenuClass menu;
    if (std::string(argv[1]) == "cross") {
        ListCtrlClass list;
        for (int mode = 0; mode < 3; ++mode) {
            trace = {mode > 0, mode == 2};
            // A suspended world still has its original start latched.
            trace.tutorial_start_latched = trace.pause_loop_active;
            menu.requests = 0;
            menu.On_Command(IDOK, 0, 0);
            assert(menu.requests == 1);
            // WWUI forwards the same Return when the dialog count stays flat.
            menu.On_ListCtrl_DblClk(&list, 11035, 0);
            assert(menu.requests == 1);
            trace.reload_requested = false;
            trace.tutorial_start_latched = trace.pause_loop_active;
            // A separate pointer activation must still reach the load owner.
            menu.On_ListCtrl_DblClk(&list, 11035, 0);
            assert(menu.requests == 2);
        }
        return 0;
    }
    auto close = [&](int count, bool pause, bool terminal, bool flush, int expected, int sound) {
        opened = removed = back_sounds = 0;
        flushing = flush;
        trace = {pause, terminal};
        menu.MenuStack.count = count;
        menu.End_Dialog();
        assert(removed == 1 && opened == expected && back_sounds == sound);
    };
    close(1, false, false, false, 1, 0); // standalone
    close(2, true, false, false, 0, 1); // return to EVA
    close(1, true, true, true, 0, 0); // teardown
    close(1, true, true, false, 0, 0); // death or mission failure
    close(1, false, false, false, 1, 0); // next frontend
}
'''


class MissionRanksTests(unittest.TestCase):
    def test_score_identity_survives_a_missing_or_replaced_slot(self):
        # Compile the staged identity capture at the point Save_Stats runs,
        # followed by the real mission-number conversion and rank writer.
        source = (ROOT / "staging/commando/scorescreen.cpp").read_text()
        start = source.index("_SSStats_map_name = The_Game()->Get_Map_Name();")
        capture = source[start:source.index("_SSStats_reload_count =", start)]
        self.assertIn("Set_Game_Rank( _SSStats_map_name, overall_stars )", source)
        def function(path, signature):
            data = (ROOT / "staging/commando" / path).read_text()
            index = data.index(signature)
            return data[index:data.index("\n}", index) + 2]
        code = r'''
#include "renegade_mission_ranks.h"
#include <cassert>
#include <string>
#include <strings.h>
#define RENEGADE_VITA_PORT 1
#define WWASSERT assert
#define NUM_MISSIONS 13
#define APPLICATION_SUB_KEY_NAME_MISSION_RANKS "ranks"
#define stricmp strcasecmp
#define strnicmp strncasecmp
struct StringClass : std::string {
    using std::string::string;
    StringClass(int, bool) {}
    StringClass(const char *s) : std::string(s) {}
    StringClass() = default;
    int Get_Length() const { return int(size()); }
    const char *Peek_Buffer() const { return c_str(); }
    void Erase(int pos, int length) { erase(pos, length); }
    operator const char *() const { return c_str(); }
};
struct RegistryClass {
    explicit RegistryClass(const char *) {}
    bool Is_Valid() const { return true; }
    int Get_Int(const char *name, int fallback) { return RenegadeMissionRanks::Get(name, fallback); }
    void Set_Int(const char *name, int value) { assert(RenegadeMissionRanks::Set(name, value)); }
};
struct LoadSPGameMenuClass { static bool Set_Game_Rank(const char *, int); };
struct cGameData {
    static int Get_Mission_Number_From_Map_Name(const char *);
    StringClass map;
    const StringClass &Get_Map_Name() { return map; }
} game;
cGameData *PTheGameData = &game;
cGameData *The_Game() { return &game; }
const char *current, *slot;
int reads;
struct SaveGameManager {
    static const char *Get_Map_Filename() { return current; }
    static bool Peek_Map_Name(const char *, StringClass &name) {
        ++reads;
        if (slot) name = slot;
        return slot != nullptr;
    }
};
''' + function("gamedata.cpp", "int\tcGameData::Get_Mission_Number_From_Map_Name(") + "\nbool\n" + \
            function("dlgloadspgame.cpp", "LoadSPGameMenuClass::Set_Game_Rank\n(") + r'''
void score(const char *source, const char *live, const char *disk, int expected, const char *key) {
    game.map = source;
    current = live;
    slot = disk;
    reads = 0;
    StringClass _SSStats_map_name;
    int _SSStats_mission_number;
''' + capture + r'''
    assert(_SSStats_mission_number == expected);
    if (strcasestr(source, ".sav")) assert(!reads);
    LoadSPGameMenuClass::Set_Game_Rank(_SSStats_map_name, 3);
    assert(RenegadeMissionRanks::Get(key) == 3 && RenegadeMissionRanks::Get("M07") == 0);
    assert(RenegadeMissionRanks::Clear());
}
int main(int argc, char **argv) {
    assert(argc == 3 && RenegadeMissionRanks::Configure(argv[2], "ranks"));
    score("save\\savegame02.sav", "M03.lsd", nullptr, 3, "M03");
    score("save\\savegame02.sav", "M03.lsd", "M07.lsd", 3, "M03");
    score("save/autosave.SAV", "m03.LSD", "M03.lsd", 3, "M03");
    score("save\\quicksaveB.sav", "M13.lsd", "M07.lsd", 13, "M13");
    score("M01.mix", "M07.lsd", nullptr, 1, "M01");
    score("M00_Tutorial.mix", "M07.lsd", nullptr, 0, "M00_Tutorial");
}
'''
        with tempfile.TemporaryDirectory(prefix="vita-loaded-score-") as directory:
            folder = Path(directory)
            self.run_probe(self.compile_probe(folder, code), "score", folder / "ranks.cfg")

    def menu_probe(self, mode):
        # Compile the real last-menu notification and rank lookup against
        # a counted frontend. The registry uses the production file store.
        code = MENU_PROBE
        for label, source, signature in (
            ("@BASE_END@", "wwui/menudialog.cpp", "MenuDialogClass::End_Dialog (void)"),
            ("@LOAD_END@", "commando/dlgloadspgame.cpp", "LoadSPGameMenuClass::On_Last_Menu_Ending (void)"),
            ("@COMMAND@", "commando/dlgloadspgame.cpp", "LoadSPGameMenuClass::On_Command (int"),
            ("@DOUBLE_CLICK@", "commando/dlgloadspgame.cpp", "LoadSPGameMenuClass::On_ListCtrl_DblClk\n("),
            ("@RANK@", "commando/dlgloadspgame.cpp", "LoadSPGameMenuClass::Get_Game_Rank\n("),
            ("@SET_RANK@", "commando/dlgloadspgame.cpp", "LoadSPGameMenuClass::Set_Game_Rank\n("),
        ):
            data = (ROOT / "staging" / source).read_text(errors="replace")
            start = data.index(signature)
            start = data.rindex("\n", 0, start - 1) + 1
            code = code.replace(label, data[start:data.index("\n}", start) + 2])
        with tempfile.TemporaryDirectory(prefix="vita-load-menu-") as temporary:
            folder = Path(temporary)
            binary = self.compile_probe(folder, code)
            self.run_probe(binary, mode, folder / "ranks.cfg")

    def test_cross_on_a_save_queues_once_and_preserves_pointer_activation(self):
        self.menu_probe("cross")

    def test_save_named_after_ranked_mission_is_not_a_replay(self):
        self.menu_probe("rank")

    def test_cancel_last_load_menu_never_opens_frontend_over_terminal_world(self):
        self.menu_probe("back")

    def compile_probe(self, folder, code=PROBE):
        source, binary = folder / "probe.cpp", folder / "probe"
        source.write_text(code)
        subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                        "-fsanitize=address,undefined", "-fno-omit-frame-pointer", "-fno-pie", "-no-pie",
                        "-pthread", "-I" + str(ROOT / "port/filesystem"), str(source), "-o", str(binary)],
                       check=True, timeout=45)
        return binary

    def run_probe(self, binary, mode, path):
        subprocess.run([str(binary), mode, str(path)], check=True, timeout=30,
                       env={**os.environ, "ASAN_OPTIONS": "detect_leaks=1:halt_on_error=1",
                            "UBSAN_OPTIONS": "halt_on_error=1"})

    def test_separate_process_reload_replacement_delete_and_failed_write(self):
        with tempfile.TemporaryDirectory(prefix="vita-mission-ranks-") as temporary:
            folder = Path(temporary)
            binary = self.compile_probe(folder)
            path = folder / "ranks.cfg"
            for phase in ("seed", "reload", "write-failure", "verify", "capacity"):
                self.run_probe(binary, phase, path)
            self.assertFalse(Path(str(path) + ".tmp").exists())

    def test_corrupt_existing_file_is_rejected_without_overwrite(self):
        with tempfile.TemporaryDirectory(prefix="vita-mission-ranks-corrupt-") as temporary:
            folder = Path(temporary)
            binary = self.compile_probe(folder)
            path = folder / "ranks.cfg"
            header = b"RVRANK1\nCOUNT 1\n"
            invalid = [b"", b"RVRANK2\nCOUNT 0\nEND\n", b"RVRANK1\n",
                       b"RVRANK1\nCOUNT 0\n", header, header + b"m13 5\n",
                       header + b"m13 5", b"RVRANK1\nCOUNT 2\nm13 5\nM13 4\nEND\n",
                       header + b"m13 5\0ignored\nEND\n",
                       header + b"m13 2147483648\nEND\n", header + b"m13 -2147483649\nEND\n",
                       header + b"../outside 5\nEND\n", header + b"m13 +5\nEND\n",
                       header + b"m13  5\nEND\n", header + b"m" * 96 + b" 1\nEND\n",
                       b"RVRANK1\nCOUNT 129\n" + b"".join(f"m{i:03d} 1\n".encode() for i in range(129)) + b"END\n",
                       b"RVRANK1\nCOUNT -1\nEND\n", b"RVRANK1\nCOUNT +1\nm13 5\nEND\n",
                       b"RVRANK1\nCOUNT 99999999999999999999\nEND\n",
                       header + b"m13 5\nEND\ntrailing", b"RVRANK1\nCOUNT 0\nEND\n\0"]
            for payload in invalid:
                with self.subTest(payload=payload[:40]):
                    path.write_bytes(payload)
                    backup = path.with_name("ranks.cfg.previous")
                    backup.write_bytes(header + b"M13 3\nEND\n")
                    self.run_probe(binary, "reject", path)
                    self.assertEqual(path.read_bytes(), payload)
                    self.assertEqual(backup.read_bytes(), header + b"M13 3\nEND\n")
                    self.assertFalse(Path(str(path) + ".tmp").exists())


if __name__ == "__main__":
    unittest.main()
