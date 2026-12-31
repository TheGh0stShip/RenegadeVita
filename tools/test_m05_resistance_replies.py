"""Exercise the staged M05/M07 and M08 reply scripts through the monitor contract."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

from tools.original_owner_source_replay import ROOT, replay_to_patch


def reply_script(name, table, following):
    source = (ROOT / "staging/scripts" / name).read_text(encoding="latin1")
    start = source.index(table + "_CONV_TABLE_SIZE")
    return source[source.rindex("#define", 0, start):
                  source.index("DECLARE_SCRIPT(" + following, start)]


class ResistanceReplies(unittest.TestCase):
    def test_patch_replay(self):
        with tempfile.TemporaryDirectory() as directory:
            names = ["Mission03.cpp", "Mission05.cpp"]
            replay_to_patch(directory, "scripts", names, "scripts-beta-m03-m05-interactions.patch")
            for name in names:
                self.assertEqual((Path(directory) / name).read_bytes(),
                                 (ROOT / "staging/scripts" / name).read_bytes())

    def test_radio_retry_and_escort_orders(self):
        scripts = ROOT / "staging/scripts"
        action = (ROOT / "staging/combat/action.cpp").read_text("latin1")
        toolkit = (scripts / "toolkit.h").read_text("latin1")

        def callback(name):
            start = action.index("ActionClass::" + name + "(")
            return action[action.rindex("\n", 0, start):action.index("\n}", start) + 2]

        def owner(level, name):
            text = (scripts / f"Mission{level:02}.cpp").read_text("latin1")
            start = text.index("DECLARE_SCRIPT(" + name + ",")
            return text[start:text.index("\n};", start) + 3]

        with tempfile.TemporaryDirectory() as directory:
            work = Path(directory)
            (work / "prio.inc").write_text("\n".join(re.findall(
                r"^#define INNATE_PRIORITY_\w+[ \t]+\d+", toolkit, re.MULTILINE)) + "\n")
            (work / "action.inc").write_text("\n".join(callback(name) for name in
                ("Done", "Reset", "Notify_Completed", "Request_Action")))
            (work / "scripts.inc").write_text("\n".join((
                owner(3, "M03_Beach_Radio"), owner(5, "M05_Cache_Escort"), owner(5, "M05_Civ_Lead"))))
            subprocess.run(["g++", "-std=c++17", "-g", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-I", work,
                            ROOT / "tools/fixtures/mission_interactions.cpp", "-o", work / "test"],
                           check=True)
            subprocess.run([work / "test"], timeout=10, check=True)

    def test_preset_groups_failure_and_saved_indices(self):
        script = reply_script("Mission05.cpp", "RESISTANCE", "M05_DataDisc_01_DLS")
        script += reply_script("mission08.cpp", "PRISONER", "M08_Enable_KaneConversation")
        harness = r"""
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
struct GameObject {};
enum ActionCompleteReason { ACTION_COMPLETE_NORMAL, ACTION_COMPLETE_CONVERSATION_ENDED,
    ACTION_COMPLETE_CONVERSATION_INTERRUPTED, ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT };
#define DECLARE_SCRIPT(name, text) struct name
#define REGISTER_VARIABLES() void Register()
#define SAVE_VARIABLE(field, id) ids |= 1U << (id)
static unsigned ids;
struct Calls {
    const char *preset, *line;
    GameObject *speaker, *monitor;
    void *observer;
    void (*complete)(void *, GameObject *, int, ActionCompleteReason);
    int size, value, created, joined, started, draws, action;
    bool missing, reject;
    const char *Get_Preset_Name(GameObject *) { return preset; }
    int Get_Random_Int(int a, int b) {
        assert(a == 0 && b == size && ++draws < 200);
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
        speaker = obj;
        ++joined;
    }
    void Monitor_Conversation(GameObject *obj, int id) {
        assert(id == 42 && obj == speaker && !monitor);
        monitor = obj;
    }
    void Finish(ActionCompleteReason reason) {
        // The engine sends Action_Complete only to the registered object.
        GameObject *target = monitor;
        monitor = nullptr;
        if (target) complete(observer, target, action, reason);
    }
    void Start_Conversation(int id, int tag) {
        assert(id == 42 && tag != 0 && joined == started + 1 && monitor == speaker);
        ++started;
        action = tag;
        if (reject) Finish(ACTION_COMPLETE_CONVERSATION_INTERRUPTED);
    }
} calls, *Commands = &calls;
#include "script.inc"

template<class Script>
static void Check(const char *preset, int first, int last, int size, int mission, int offset) {
    GameObject civilian;
    for (int seed = 0; seed < size; ++seed) {
        calls = Calls{};
        calls.preset = preset;
        calls.value = seed;
        calls.size = size;
        Script script;
        ids = 0;
        script.Register();
        assert(ids == ((1U << 1) | (1U << 2) | (1U << 4)));
        // Older saves have no monitored line, even when slot 3 was true.
        assert(!script.reply_pending);
        calls.observer = &script;
        calls.complete = [](void *p, GameObject *obj, int action, ActionCompleteReason reason) {
            static_cast<Script *>(p)->Action_Complete(obj, action, reason);
        };
        script.Created(&civilian);
        script.Poked(&civilian, nullptr);
        if (first < 0) {
            assert(!calls.created && !script.reply_pending);
            continue;
        }
        const int expected = (seed < first || seed > last) ? first : seed;
        char name[20];
        snprintf(name, sizeof(name), "M%02d_CON%03d", mission, offset + expected);
        assert(calls.started == 1 && !strcmp(calls.line, name));
        for (auto reason : {ACTION_COMPLETE_CONVERSATION_ENDED, ACTION_COMPLETE_CONVERSATION_INTERRUPTED,
                            ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT}) {
            const int n = calls.created;
            const char *previous = calls.line;
            script.Action_Complete(&civilian, calls.action + 1, reason);
            script.Action_Complete(&civilian, calls.action, ACTION_COMPLETE_NORMAL);
            script.Poked(&civilian, nullptr);
            assert(calls.created == n && script.reply_pending);
            calls.Finish(reason);
            assert(!script.reply_pending);
            script.Poked(&civilian, nullptr);
            assert(calls.started == n + 1 && strcmp(calls.line, previous));
            assert(script.last >= first && script.last <= last);
        }
        calls.Finish(ACTION_COMPLETE_CONVERSATION_ENDED);
        calls.missing = true;
        script.random = script.last = 0;
        const int n = calls.started;
        script.Poked(&civilian, nullptr);
        assert(!script.reply_pending && calls.joined == n && !calls.monitor);
        calls.missing = false;
        calls.reject = true;
        script.Poked(&civilian, nullptr);
        assert(!script.reply_pending && calls.started == n + 1);
        calls.reject = false;
        script.Poked(&civilian, nullptr);
        assert(calls.started == n + 2 && script.reply_pending);
    }
}

int main() {
    using Civilian = M05_Resistance_Poke_Conversation;
    using Prisoner = M08_Prisoner_Poke_Conversation;
    for (const char *name : {"Civ_Resist_Male_v1a", "Civ_Resist_Male_v1b", "Civ_Resist_Male_v1c",
                             "Civ_Resist_Male_v1d", "Civ_Resist_Male_v2b", "Civ_Resist_Male_v2c"})
        Check<Civilian>(name, 22, 36, 37, 5, 44);
    for (char suffix : {'a','b','c','d'}) {
        char preset[40];
        snprintf(preset, sizeof(preset), "Civ_Resist_Female_v0%c", suffix);
        Check<Civilian>(preset, 1, 11, 37, 5, 44);
        snprintf(preset, sizeof(preset), "Civ_Resist_Male_v0%c", suffix);
        Check<Civilian>(preset, 12, 21, 37, 5, 44);
    }
    Check<Civilian>("Civ_Resist_Male_v2b_unknown", -1, -1, 37, 5, 44);
    Check<Civilian>(nullptr, -1, -1, 37, 5, 44);
    for (int group = 0; group < 3; ++group) {
        for (char suffix : {'a','b'}) {
            char preset[40];
            snprintf(preset, sizeof(preset), "GDI_Prisoner_v%d%c", group, suffix);
            Check<Prisoner>(preset, group * 10, group * 10 + 9, 30, 8, 11);
        }
    }
    Check<Prisoner>("GDI_Prisoner_v3a", -1, -1, 30, 8, 11);
    Check<Prisoner>(nullptr, -1, -1, 30, 8, 11);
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
