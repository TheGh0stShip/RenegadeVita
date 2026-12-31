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
        self.assertEqual(owners["M10_Conversation_Zone", "1"], 2014069)
        self.assertEqual([r["owner"]["instance_id"] for r in level["script_records"]
                          if r["name"] == "M10_Refinery_Key_Grant"], [2000890])
        self.assertEqual([r["owner"]["instance_id"] for r in level["script_records"]
                          if r["name"] == "M10_Airstrip"], [1154061])

    def test_patch_replay(self):
        for component, name in (("scripts", "Mission10.cpp"), ("combat", "scriptcommands.cpp")):
            with self.subTest(owner=name), tempfile.TemporaryDirectory() as directory:
                replay_to_patch(directory, component, [name], "scripts-beta-m10-key-guidance.patch")
                self.assertEqual((Path(directory) / name).read_bytes(),
                                 (ROOT / "staging" / component / name).read_bytes())

    def test_refinery_key_guidance(self):
        source = MISSION10.read_text("latin1")
        commands = (ROOT / "staging/combat/scriptcommands.cpp").read_text("latin1")
        controller = script_body(source, "M10_Objective_Controller")
        add = block(block(controller, "void Add_An_Objective"), "case 1012:")
        briefing = script_body(source, "M10_Conversation_Zone")
        timer = block(briefing, "void Timer_Expired(")
        lookup = block(commands, "int A35_Unique_Powerup_ID(")
        harness = r"""
#include <cassert>
#include <cstring>
#include <strings.h>
#define stricmp strcasecmp
enum { OBJECTIVE_TYPE_PRIMARY, OBJECTIVE_STATUS_PENDING, IDS_Enc_ObjTitle_Primary_M10_08,
       IDS_Enc_Obj_Primary_M10_08, IDS_POG_ACQUIRE, KEY_OBJ };
struct Observer { const char *name; const char *Get_Name() { return name; } };
struct GameObjObserverList {
    Observer *observer;
    int Count() const { return 1; }
    Observer *operator[](int) const { return observer; }
};
Observer grant{"M10_Refinery_Keycard"}, other{"Unrelated"};
struct GameObject {
    int id;
    const char *name;
    GameObjObserverList observers;
    bool pending=false;
    GameObject *As_PhysicalGameObj() { return this; }
    GameObject *As_PowerUpGameObj() { return this; }
    bool Is_Delete_Pending() { return pending; }
    GameObject &Get_Definition() { return *this; }
    const char *Get_Name() { return name; }
    const GameObjObserverList &Get_Observers() { return observers; }
    int Get_ID() { return id; }
} officer{2000890}, controller{1100154}, card{77,"Level_01_Keycard",{&grant}}, extra{78,"Level_01_Keycard",{&other}};
struct Node {
    GameObject *obj;
    Node *next;
    Node *Next() { return next; }
    GameObject *Data() { return obj; }
    Node *Head() { return this; }
} second{&card}, first{&extra,&second};
struct GameObjManager { static Node *Get_Game_Obj_List() { return &first; } };
@LOOKUP@
struct Engine {
    GameObject *carrier=&officer, *target=nullptr;
    int health=100, issued=0, priority=0;
    GameObject *Find_Object(int id) {
        if(id==1100154) return &controller;
        if(id==2000890) return carrier;
        if(id==77 || id==78) return id==77 ? &card : &extra;
        assert(false); return nullptr;
    }
    int Get_Health(GameObject *o) { assert(o==&officer); return health; }
    int Get_Position(GameObject *o) { return o->id; }
    void Add_Objective(int id,int,int status,int,const char*,int) {
        assert(id==1012 && status==OBJECTIVE_STATUS_PENDING); ++issued;
    }
    void Set_Objective_Radar_Blip_Object(int id,GameObject *o) { assert(id==1012); target=o; }
    void Set_Objective_HUD_Info_Position(int id,int p,const char *pog,int,int pos) {
        assert(id==1012 && target->id==pos && !strcmp(pog,"POG_M10_1_08.tga")); priority=p;
    }
    void Send_Custom_Event(GameObject*,GameObject *dest,int id,int param) {
        assert(dest==&controller && id==1012 && param==3);
        auto *Commands=this;
        GameObject *object;
        switch(id) { @ADD@ }
    }
} engine, *Commands=&engine;
struct Briefing { @TIMER@ };
int main() {
    auto check=[](GameObject *expected) {
        engine.target=nullptr; engine.priority=engine.issued=0;
        Briefing{}.Timer_Expired(nullptr,KEY_OBJ);
        assert(engine.issued==1 && engine.target==expected && engine.priority==(expected ? 79 : 0));
    };
    check(&officer);
    engine.health=0; check(&card); // Officer still in the object list.
    engine.carrier=nullptr; check(&card); // Older save: only the object's observer survives.
    card.pending=true; check(nullptr);
    card.pending=false; extra.observers.observer=&grant; check(nullptr);
    extra.name="Different"; check(&card);
    card.observers.observer=&other; check(nullptr); // Reused ID with unrelated owner.
}
"""
        harness = (harness.replace("@LOOKUP@", lookup).replace("@ADD@", add)
                   .replace("@TIMER@", timer))
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / "keycard"
            subprocess.run(["g++", "-std=c++17", "-O1", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", exe],
                           input=harness, text=True, check=True)
            subprocess.run([exe], check=True, timeout=10)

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
