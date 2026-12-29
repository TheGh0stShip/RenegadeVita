"""Check M10's real airstrip owner, scene callbacks and power handoff."""

from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.original_owner_source_replay import replay_to_patch
from tools.test_m10_follow_up_fixes import MISSION10, ROOT, block, script_body


class AirstripTests(unittest.TestCase):
    def test_retail_owners(self):
        from tools.audit_m13_level_owners import MixArchive, chunks, level_records
        path = ROOT / "retail-pc/Data/M10.mix"
        if not path.is_file():
            self.skipTest("M10 retail level unavailable")
        mix = MixArchive(path)
        level = level_records(chunks(mix.read_binary("m10.ldd")))
        ids = {r["instance_id"] for r in level["objects"]}
        self.assertNotIn(1153934, ids)
        self.assertTrue({1100154, 1154061, 2007450, 2016252, 2016253} <= ids)
        owners = {(r["name"], r["parameters"]): r["owner"]["instance_id"]
                  for r in level["script_records"] if r.get("owner")}
        self.assertEqual(owners["M10_Conversation_Zone", "36"], 2016253)
        self.assertEqual(owners["M10_Conversation_Zone", "38"], 2016252)
        self.assertEqual(owners["M10_Objective_Controller", "0"], 1100154)
        self.assertEqual([r["owner"]["instance_id"] for r in level["script_records"]
                          if r["name"] == "M10_Airstrip"], [1154061])

    def test_patch_replay(self):
        with tempfile.TemporaryDirectory() as directory:
            replay_to_patch(directory, "scripts", [MISSION10.name],
                            "scripts-beta-m10-gate-confirmations.patch")
            self.assertEqual((Path(directory) / MISSION10.name).read_bytes(), MISSION10.read_bytes())

    def test_airstrip_commands(self):
        source = MISSION10.read_text(encoding="latin-1")
        zone = script_body(source, "M10_Conversation_Zone")
        entered = block(zone, "void Entered")
        # Keep the actual one-shot guard and switch. Only unrelated cases
        # need to be removed to link the callbacks against a command double.
        cases = entered[entered.index("case 36:"):entered.index("case 39:")]
        entered = entered[:entered.index("case 1:")] + cases + "\n}\n}\n}"
        harness = r"""
#include <cassert>
#include <cstring>

struct GameObject { float health; };
enum ActionCompleteReason { DONE, INTERRUPTED, ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT };
enum { KEY_OBJ };
struct Zone;
struct Engine {
    GameObject legacy{1}, retail{1}, player{}, controller{}, owner{};
    bool first = false, second = false;
    int mode = 0, number = 0, creates = 0, joins = 0, starts = 0, pending = 0, shutdowns = 0;
    GameObject *monitor = nullptr;
    Zone *listener = nullptr;
    GameObject *Find_Object(int id) {
        if (id == 1153934) return first ? &legacy : nullptr;
        if (id == 1154061) return second ? &retail : nullptr;
        if (id == 1100154) return &controller;
        return nullptr;
    }
    float Get_Health(GameObject *p) { assert(p); return p->health; }
    void Set_Building_Power(GameObject *p, bool on) {
        if (!p) return;
        assert(!on && p == (first ? &legacy : &retail));
        ++shutdowns;
    }
    int Create_Conversation(const char *name, int priority, int distance, bool interrupt) {
        assert(!strcmp(name, number == 36 ? "M10CON036" : "M10CON038"));
        assert(priority == 99 && distance == 2000 && !interrupt);
        ++creates;
        return mode == 2 ? -1 : 17;
    }
    void Join_Conversation(GameObject *p, int id) {
        assert(id == 17 && p == ((number == 38 && joins == 0) ? nullptr : &player));
        ++joins;
    }
    void Monitor_Conversation(GameObject *p, int id) {
        assert(id == 17 && p == &owner && !monitor && !starts);
        monitor = p;
    }
    void Start_Conversation(int id, int action);
    void Start_Timer(GameObject *, void *, float, int) { assert(false); }
    void Send_Custom_Event(GameObject *from, GameObject *to, int event, int arg) {
        assert(number == 36 && from == &owner && to == &controller && event == 1010 && arg == 3);
        ++pending;
    }
} engine;
Engine *Commands = &engine;
#define STAR (&engine.player)
""" + block(source, "static GameObject *M10_Find_Airstrip()") + "\n" + block(
            script_body(source, "M10_Power_Plant"), "void Power_Off") + r"""
struct Zone {
    bool already_entered = false;
    int Get_Int_Parameter(const char *name) { assert(!strcmp(name, "Conv_Num")); return engine.number; }
""" + block(zone, "void Action_Complete") + "\n" + entered + r"""
};
void Engine::Start_Conversation(int id, int action) {
    assert(id == 17 && action == 100000 + number && monitor == &owner);
    assert(listener->already_entered && joins == (number == 36 ? 1 : 2));
    ++starts;
    if (mode == 1) listener->Action_Complete(monitor, action, INTERRUPTED);
}
int main() {
    for (int mask=0; mask<16; ++mask) for (int n=36; n<=38; n+=2)
    for (int mode=0; mode<3; ++mode) {
        Zone z;
        engine = Engine{};
        engine.listener = &z;
        engine.number = n;
        engine.mode = mode;
        engine.first = mask & 1;
        engine.second = mask & 2;
        engine.legacy.health = (mask & 4) ? 1 : 0;
        engine.retail.health = (mask & 8) ? 1 : 0;
        const bool alive = engine.first ? engine.legacy.health > 0 :
                           engine.second && engine.retail.health > 0;
        Power_Off();
        assert(engine.shutdowns == int(engine.first || engine.second));
        z.Entered(&engine.owner, STAR);
        z.Entered(&engine.owner, STAR);
        assert(z.already_entered == alive && engine.creates == int(alive));
        assert(engine.starts == int(alive && mode != 2));
        if (!alive || mode == 2) assert(!engine.joins && !engine.monitor);
        if (alive && mode == 0) {
            assert(!engine.pending);
            z.Action_Complete(&engine.owner, 100000+n, DONE);
        }
        z.Entered(&engine.owner, STAR);
        assert(engine.creates == int(alive));
        assert(engine.pending == int(alive && n == 36));
    }
}
"""
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / "airstrip"
            subprocess.run(["g++", "-std=c++17", "-O1", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", exe],
                           input=harness, text=True, check=True)
            subprocess.run([exe], check=True, timeout=10)


if __name__ == "__main__":
    unittest.main()
