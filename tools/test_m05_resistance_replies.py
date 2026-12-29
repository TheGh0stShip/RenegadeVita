"""Run the staged M05/M07 civilian poke script with deterministic engine calls."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class ResistanceReplies(unittest.TestCase):
    def test_preset_groups_failure_and_saved_indices(self):
        source = (ROOT / "staging/scripts/Mission05.cpp").read_text(encoding="latin1")
        start = source.index("RESISTANCE_CONV_TABLE_SIZE")
        script = source[source.rindex("#define", 0, start):
                        source.index("DECLARE_SCRIPT(M05_DataDisc_01_DLS", start)]
        harness = r"""
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
struct GameObject {};
enum ActionCompleteReason { ACTION_COMPLETE_CONVERSATION_ENDED };
#define DECLARE_SCRIPT(name, text) struct name
#define REGISTER_VARIABLES() void Register()
#define SAVE_VARIABLE(field, id)
struct Calls {
    const char *preset;
    const char *line = nullptr;
    int value, created = 0, joined = 0, started = 0, draws = 0;
    bool missing = false;
    const char *Get_Preset_Name(GameObject *) { return preset; }
    int Get_Random_Int(int a, int b) {
        assert(a == 0 && b == 37 && ++draws < 80);
        int result = value;
        value = (value + 1) % b;
        return result;
    }
    int Create_Conversation(const char *name, int, float, bool) {
        ++created;
        line = name;
        return missing ? -1 : 42;
    }
    void Join_Conversation(GameObject *obj, int id, bool move, bool turn) {
        assert(obj && id == 42 && !move && turn);
        ++joined;
    }
    void Start_Conversation(int id, int action) {
        assert(id == 42 && action == 0 && joined == started + 1);
        ++started;
    }
} calls, *Commands = &calls;
#include "script.inc"

static void Check(const char *preset, int first, int last) {
    GameObject civilian;
    for (int seed = 0; seed <= 36; ++seed) {
        calls = Calls{};
        calls.preset = preset;
        calls.value = seed;
        M05_Resistance_Poke_Conversation script;
        script.Created(&civilian);
        script.Poked(&civilian, nullptr);
        if (first < 0) {
            assert(!calls.created && !script.conversation);
            continue;
        }
        const int expected = (seed < first || seed > last) ? first : seed;
        char name[20];
        snprintf(name, sizeof(name), "M05_CON%03d", 44 + expected);
        assert(calls.started == 1 && !strcmp(calls.line, name));
        script.Poked(&civilian, nullptr);
        assert(calls.created == 1);
        script.Action_Complete(&civilian, 0, ACTION_COMPLETE_CONVERSATION_ENDED);
        script.Poked(&civilian, nullptr);
        assert(calls.started == 2 && strcmp(calls.line, name));
        assert(script.last >= first && script.last <= last);
    }
}

int main() {
    for (const char *name : {"Civ_Resist_Male_v1b", "Civ_Resist_Male_v1c",
                             "Civ_Resist_Male_v2b", "Civ_Resist_Male_v2c"})
        Check(name, 22, 36);
    Check("Civ_Resist_Female_v0b", 1, 11);
    Check("Civ_Resist_Female_v0c", 1, 11);
    Check("Civ_Resist_Male_v0c", 12, 21);
    Check("Civ_Resist_Male_v2b_unknown", -1, -1);
    Check(nullptr, -1, -1);
    calls = Calls{};
    calls.preset = "Civ_Resist_Male_v2c";
    calls.missing = true;
    GameObject civilian;
    M05_Resistance_Poke_Conversation script;
    script.Created(&civilian);
    // An old save can retain the previous single-entry fallback.
    script.random = script.last = 0;
    script.Poked(&civilian, nullptr);
    assert(!script.conversation && calls.created == 1 && !calls.joined && !calls.started);
    calls.missing = false;
    script.Poked(&civilian, nullptr);
    assert(calls.started == 1 && script.last >= 22 && script.last <= 36);
}
"""
        with tempfile.TemporaryDirectory(prefix="resistance-") as directory:
            work = Path(directory)
            (work / "script.inc").write_text(script)
            (work / "test.cpp").write_text(harness)
            subprocess.run(["g++", "-std=c++17", "-O1", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "test.cpp", "-o", "test"],
                           cwd=work, check=True)
            subprocess.run([work / "test"], cwd=work, timeout=10, check=True)
