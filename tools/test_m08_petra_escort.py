"""Petra Canyon escort registration, original triggers and second patrol."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.original_owner_source_replay import replay_to_patch
from tools.test_m08_readiness import ROOT, STAGED, script_body
from tools.test_m10_follow_up_fixes import block


class PetraEscortTests(unittest.TestCase):
    def test_retail_receiver(self):
        from tools.audit_m13_level_owners import MixArchive, chunks, level_records
        archive = ROOT / "retail-pc/Data/M08.mix"
        if not archive.is_file():
            self.skipTest("M08 retail level unavailable")
        mix = MixArchive(archive)
        records = []
        for name in ("m08.ldd", "m08.lsd"):
            level = level_records(chunks(mix.read_binary(name)))
            self.assertNotIn(100356, {r["instance_id"] for r in level["objects"]})
            records.extend(level["script_records"])
        bindings = [(r["name"], r["parameters"], (r.get("owner") or {}).get("instance_id"),
                     r.get("spawner_id")) for r in records
                    if r["name"] in ("M08_Sakura", "M08_Activate_Sakura", "M08_Move_Sakura")]
        self.assertCountEqual(bindings, [
            ("M08_Sakura", "0", None, 100773),
            ("M08_Activate_Sakura", "0", 100349, None),
            ("M08_Move_Sakura", "2", 109604, None)])

    def test_patch_and_saved_layout(self):
        with tempfile.TemporaryDirectory() as directory:
            before, _ = replay_to_patch(directory, "scripts", [STAGED.name],
                                        "scripts-m08-petra-escort.patch")
            after = (Path(directory) / STAGED.name).read_bytes()
            # Later patches touch earlier scripts and the prisoner reply handler.
            # Keep the rest of the file byte-identical, including the escort.
            def escort_and_neighbors(source):
                start = source.index(b"DECLARE_SCRIPT(M08_Sakura,")
                replies = source.index(b"DECLARE_SCRIPT(M08_Prisoner_Poke_Conversation,", start)
                end = source.index(b"DECLARE_SCRIPT(M08_Enable_KaneConversation,", replies)
                return source[start:replies], source[end:]
            self.assertEqual(escort_and_neighbors(after), escort_and_neighbors(STAGED.read_bytes()))
            # Keep all save slots, action priorities, callbacks and later scripts unchanged.
            def outside_registration(text):
                actor = text.index("DECLARE_SCRIPT(M08_Sakura,")
                at = text.index("int sakura_id = Commands->Get_ID(obj);", actor)
                return text[:at], text[text.index("Commands->Set_Player_Type(obj,", at):]
            self.assertEqual(outside_registration(before[STAGED.name]),
                             outside_registration(after.decode("latin-1")))

    def test_registration_and_move(self):
        source = STAGED.read_text(encoding="latin-1")
        actor = script_body(source, "M08_Sakura")
        # Exercise both sides of the existing custom-event pair. Record
        # movement requests without simulating the flight or its duration.
        code = r"""
#include <cassert>
#include <cstring>
struct GameObject {};
enum { M08_SAKURA_ID, M08_MOVE_SAKURA, SCRIPT_PLAYERTYPE_GDI, RUN, INNATE_PRIORITY_ENEMY_SEEN };
using ActionCompleteReason = int;
struct Vector3 { Vector3(float,float,float) {} };
struct ActionParamsStruct {
    int WaypathID;
    void Set_Basic(void*, int, int) {}
    void Set_Movement(Vector3, int, float) {}
};
struct Engine {
    GameObject legacy, retail, actor, player;
    bool old_map = false, new_map = false;
    int registrations = 0, sent = 0, path = 0, movements = 0, patrol = 0;
    GameObject *receiver = nullptr;
    GameObject *Find_Object(int id) {
        if (id == 100356) return old_map ? &legacy : nullptr;
        if (id == 109604) return new_map ? &retail : nullptr;
        assert(id == 1500000326);
        return &actor;
    }
    int Get_ID(GameObject *obj) { assert(obj == &actor); return 1500000326; }
    bool Is_A_Star(GameObject *p) { return p == &player; }
    void Send_Custom_Event(GameObject*, GameObject*, int, int, float);
    void Set_Player_Type(GameObject*, int type) { assert(type == SCRIPT_PLAYERTYPE_GDI); }
    void Enable_Enemy_Seen(GameObject*, bool flag) { assert(flag); }
    float Get_Max_Health(GameObject*) { return 500; }
    void Action_Goto(GameObject *obj, ActionParamsStruct p) {
        assert(obj == &actor); path = p.WaypathID; ++movements;
    }
    void Action_Attack(GameObject *obj, ActionParamsStruct p) {
        assert(obj == &actor); patrol = p.WaypathID;
    }
    void Destroy_Object(GameObject*) { assert(false); }
} engine;
Engine *Commands = &engine;
struct Pilot {
    bool enemy_seen, flee;
    float health;
    int current_waypath;
""" + actor[actor.index("enum{"):actor.index(";", actor.index("enum{"))+1] + "\n"
        for method in ("void Created", "void Custom", "void Action_Complete"):
            code += block(actor, method) + "\n"
        code += r"""
} pilot;
struct Zone {
    bool already_entered;
    int sakura_id;
    int Get_Int_Parameter(const char *name) { assert(!strcmp(name,"Movement_Loc")); return 2; }
"""
        zone = script_body(source, "M08_Move_Sakura")
        for method in ("void Created", "void Entered", "void Custom"):
            code += block(zone, method) + "\n"
        code += r"""
} zone;
void Engine::Send_Custom_Event(GameObject *from, GameObject *to, int type, int param, float delay) {
    assert(to && delay == 0);
    if (type == M08_SAKURA_ID) {
        assert(from == &actor && param == Get_ID(&actor));
        receiver = to;
        ++registrations;
        zone.Custom(to, type, param, from);
    } else {
        assert(type == M08_MOVE_SAKURA && from == receiver && to == &actor && param == 2);
        ++sent;
        pilot.Custom(to, type, param, from);
    }
}
int main() {
    for (unsigned mask=0; mask<4; ++mask) {
        engine = Engine{};
        engine.old_map = mask & 1;
        engine.new_map = mask & 2;
        zone.Created(nullptr);
        pilot.Created(&engine.actor);
        assert(engine.registrations == int(mask != 0));
        assert(engine.receiver == (mask & 1 ? &engine.legacy : mask & 2 ? &engine.retail : nullptr));
        assert(engine.movements == 1 && engine.path == 100774);
        pilot.Action_Complete(&engine.actor, Pilot::INITIAL, 0);
        assert(engine.patrol == 100780);
        if (!mask) continue;
        assert(zone.sakura_id == engine.Get_ID(&engine.actor));
        zone.Entered(engine.receiver, &engine.actor);
        assert(!zone.already_entered && !engine.sent);
        zone.Entered(engine.receiver, &engine.player);
        zone.Entered(engine.receiver, &engine.player);
        assert(zone.already_entered && engine.sent == 1 && engine.movements == 2 && engine.path == 100795);
        pilot.Action_Complete(&engine.actor, Pilot::TO_SECOND, 0);
        assert(pilot.current_waypath == 100800 && engine.patrol == 100800);
    }
}
"""
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / "petra"
            subprocess.run(["g++", "-std=c++17", "-O1", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", exe],
                           input=code, text=True, check=True)
            subprocess.run([exe], check=True, timeout=10)


if __name__ == "__main__":
    unittest.main()
