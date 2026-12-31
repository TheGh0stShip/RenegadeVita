"""Exercise the original Petra C observers with immediate and delayed events."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

from tools.original_owner_source_replay import ROOT, replay_to_patch
from tools.test_m08_readiness import STAGED, script_body


class PetraControllerTests(unittest.TestCase):
    def test_patch_replay(self):
        with tempfile.TemporaryDirectory() as directory:
            replay_to_patch(directory, "scripts", [STAGED.name],
                            "scripts-m08-petra-controller.patch")
            controller = (Path(directory) / STAGED.name).read_bytes()
        with tempfile.TemporaryDirectory() as directory:
            before, _ = replay_to_patch(directory, "scripts", [STAGED.name],
                                        "scripts-m08-prison-exits.patch")
            self.assertEqual(controller, before[STAGED.name].encode("latin1"))
            exits = (Path(directory) / STAGED.name).read_bytes()
        with tempfile.TemporaryDirectory() as directory:
            before, _ = replay_to_patch(directory, "scripts", [STAGED.name],
                                        "scripts-m08-prisoner-replies.patch")
            self.assertEqual(exits, before[STAGED.name].encode("latin1"))
            self.assertEqual((Path(directory) / STAGED.name).read_bytes(), STAGED.read_bytes())
        text = STAGED.read_text(encoding="latin1")
        self.assertEqual(text.count("Find_Object(100389)"), 1)
        self.assertIn("M08_Find_Petra_C(), M08_PLAYER_VEHICLE_ID",
                      script_body(text, "M08_Petra_B_Controller"))

    def test_authored_sequence(self):
        from tools.audit_m13_level_owners import MixArchive, chunks, level_records
        data = ROOT / "retail-pc/Data"
        if not all((data / n).is_file() for n in ("M08.mix", "always.dat")):
            self.skipTest("M08 retail archives unavailable")
        mix = MixArchive(data / "M08.mix")
        bindings, ids = [], set()
        for name in ("m08.ldd", "m08.lsd"):
            level = level_records(chunks(mix.read_binary(name)))
            ids.update(o["instance_id"] for o in level["objects"])
            bindings.extend((r["name"], (r["owner"] or {}).get("instance_id"))
                            for r in level["script_records"])
        self.assertNotIn(100389, ids)
        self.assertTrue({100370, *range(111759, 111765)} <= ids)
        for name, owners in (("M08_Petra_C_Controller", [109626]),
                             ("M08_Activate_Petra_C", [100374, 109613, 109615, 109616, 109619]),
                             ("M08_Deactivate_Petra_C", [100373, 100375, 109614, 109617, 109618])):
            self.assertCountEqual([obj for n, obj in bindings if n == name], owners)
        shared = MixArchive(data / "always.dat")
        for i in (1, 2, 3):
            text = shared.read_binary(f"x8i_troopdropc{i}.txt").decode("latin1")
            rows = re.findall(r'(?im)^\s*-(\d+)\s+Attach_Script,\s*\d+,\s*"M08_Petra_C_(\w+)",\s*"(\d+)"', text)
            self.assertCountEqual(rows, [("0", "Helo", str(i)), ("401", "Unit", str(i))])

    def test_events(self):
        text = STAGED.read_text(encoding="latin1")
        helper = text[text.index("static const int M08_PETRA_C_FLIGHT_STARTED"):text.index("// Petra B\n")]
        code = r"""
#include <cassert>
#include <cstring>
#include <map>
#include <string>
#include <vector>
struct GameObject {int id;};
struct Vector3 {Vector3(int,int,int) {}};
struct CombatSound {int Type;};
enum {M08_PLAYER_VEHICLE_ID=7000, M08_PETRA_C_LOGICAL,
      M08_PETRA_C_CREATED=8031, M08_PETRA_C_KILLED, M08_PETRA_C_HELO_KILLED,
      M08_PETRA_C_ACTIVATE, M08_PETRA_C_DEACTIVATE, M08_PETRA_C_UNIT_STATUS=8037,
      INNATE_PRIORITY_ENEMY_SEEN=20, RUN=1};
using ActionCompleteReason = int;
constexpr int ACTION_COMPLETE_NORMAL = 1;
struct ActionParamsStruct {
    GameObject *goal = nullptr;
    void Set_Basic(void*, int, int) {}
    void Set_Movement(GameObject *g, int, float) {goal=g;}
};
struct Script {
    int Get_Int_Parameter(const char *) {return 1;}
    std::map<int,std::pair<void*,size_t>> fields;
    void field(void *ptr,size_t size,int id) {
        assert(!fields.count(id)); fields[id]={ptr,size};
    }
    void restore(const Script &from) {
        for (auto &p : from.fields) {
            auto &dst=fields.at(p.first);
            assert(dst.second==p.second.second);
            std::memcpy(dst.first,p.second.first,dst.second);
        }
    }
};
#define DECLARE_SCRIPT(name, params) struct name : Script
#define REGISTER_VARIABLES() void register_fields()
#define SAVE_VARIABLE(var, id) field(&(var), sizeof(var), id)
struct Engine {
    GameObject player{1}, unit{2}, vehicle{3}, zone{4};
    std::map<int,GameObject> objs;
    std::vector<std::pair<int,float>> due;
    std::vector<std::string> sequences;
    std::vector<int> locations;
    bool fail=false;
    int last=100, timers=0, moves=0;
    GameObject *goal=nullptr;
    GameObject *Find_Object(int id) {
        auto it=objs.find(id);return it==objs.end()?nullptr:&it->second;
    }
    int Get_ID(GameObject *obj) {return obj->id;}
    bool Is_A_Star(GameObject *obj) {return obj==&player;}
    int Get_Position(GameObject *obj) {return obj->id;}
    float Get_Facing(GameObject *obj) {return float(obj->id);}
    GameObject *Create_Object(const char *name,int position) {
        assert(!strcmp(name,"Invisible_Object"));
        if(fail) return nullptr;
        locations.push_back(position); ++last;
        return &(objs[last]=GameObject{last});
    }
    void Set_Facing(GameObject*, float angle) {assert(angle==locations.back());}
    void Attach_Script(GameObject*,const char *name,const char *seq) {
        assert(!strcmp(name,"Test_Cinematic"));sequences.emplace_back(seq);
    }
    void Create_Logical_Sound(GameObject*,int type,Vector3,float) {assert(type==M08_PETRA_C_LOGICAL);}
    void Action_Reset(GameObject*,int) {}
    void Action_Goto(GameObject*,const ActionParamsStruct &p) {++moves;goal=p.goal;}
    void Start_Timer(GameObject*,Script*,float delay,int id) {assert(delay==20 && id==0);++timers;}
    void Apply_Damage(GameObject*,float,const char*) {assert(false);}
    void Send_Custom_Event(GameObject*,GameObject*,int,int,float);
} e;
Engine *Commands=&e;
#define STAR (&e.player)
@helper@
@classes@
M08_Petra_C_Controller *controller;
M08_Petra_C_Unit *participant;
void Engine::Send_Custom_Event(GameObject *from,GameObject *to,int type,int param,float delay) {
    assert(to);
    if(to==&unit) {assert(!delay);participant->Custom(to,type,param,from);return;}
    assert(to==Find_Object(109626));
    if(delay) {assert(from==to && type==8033);due.push_back({param,delay});}
    else controller->Custom(to,type,param,from);
}
int main() {
    assert(!M08_Find_Petra_C());
    e.objs[100389]={100389};
    assert(M08_Find_Petra_C()==e.Find_Object(100389));
    e.objs[109626]={109626};
    auto *c=e.Find_Object(109626);
    assert(M08_Find_Petra_C()==c);
    for (int id=111759;id<=111764;++id)e.objs[id]={id};
    e.objs[100370]={100370};
    M08_Petra_C_Controller initial{}, loaded{};
    M08_Petra_C_Unit unit{}, after{};
    M08_Petra_C_Helo flight{};
    M08_Activate_Petra_C enter{};
    M08_Deactivate_Petra_C leave{};
    controller=&initial;participant=&unit;
    initial.register_fields();loaded.register_fields();
    unit.register_fields();after.register_fields();
    assert(initial.fields.size()==12 && unit.fields.size()==2);
    initial.Created(c);
    enter.Entered(&e.zone,&e.unit);
    assert(!initial.petra_c_active);
    enter.Entered(&e.zone,STAR);
    enter.Entered(&e.zone,STAR);
    assert(initial.petra_c_active && e.locations==std::vector<int>{111760});
    assert((e.due==std::vector<std::pair<int,float>>{{2,1},{3,2}}));
    loaded.restore(initial); controller=&loaded;
    leave.Entered(&e.zone,STAR);
    loaded.Custom(c,8033,2,c);
    assert(!loaded.petra_c_active && e.locations.size()==1);
    enter.Entered(&e.zone,STAR);
    assert(e.locations.size()==1 && e.due.size()==4);
    for(auto event : e.due) loaded.Custom(c,8033,event.first,c);
    assert((e.locations==std::vector<int>{111760,111762,111764}));
    assert((e.sequences==std::vector<std::string>{"X8I_TroopDropC1.txt","X8I_TroopDropC2.txt","X8I_TroopDropC3.txt"}));
    for(int id : {-1,0,4,999})loaded.Custom(c,8033,id,c);
    assert(e.locations.size()==3);
    // A real interruption can retry before registration.
    auto *a = &(e.objs[901]={901});
    auto *b = &(e.objs[902]={902});
    flight.Created(a);
    assert(loaded.pending_drop[0]==901);
    flight.Killed(a,nullptr);
    assert(e.locations.size()==4 && e.locations.back()==111759);
    flight.Created(b);
    flight.Killed(a,nullptr);
    assert(e.locations.size()==4 && loaded.pending_drop[0]==902);
    unit.Created(&e.unit);
    assert(loaded.m08_petra_c1_unit==1 && !loaded.pending_drop[0]);
    assert(e.timers==1 && e.goal==STAR);
    flight.Killed(&e.vehicle,nullptr);
    assert(e.locations.size()==4);
    unit.Sound_Heard(&e.unit,{M08_PETRA_C_LOGICAL});
    assert(e.timers==1);
    after.restore(unit);participant=&after;
    after.Timer_Expired(&e.unit,0);
    assert(e.timers==2 && e.goal==STAR);
    leave.Entered(&e.zone,STAR);
    after.Sound_Heard(&e.unit,{M08_PETRA_C_LOGICAL});
    assert(e.goal==e.Find_Object(100370));
    int moves=e.moves;
    after.Timer_Expired(&e.unit,0);
    assert(e.moves==moves && e.timers==2 && !after.follow_timer_pending);
    enter.Entered(&e.zone,STAR);
    after.Sound_Heard(&e.unit,{M08_PETRA_C_LOGICAL});
    assert(e.goal==STAR && e.timers==3);
    e.fail=true;
    after.Killed(&e.unit,nullptr);
    assert(!loaded.m08_petra_c1_unit && e.locations.size()==4);
    e.fail=false;
    loaded.Custom(c,8033,1,c);
    assert(e.locations.size()==5 && e.locations.back()==111760);
    e.objs.erase(loaded.pending_drop[0]);
    loaded.Custom(c,8033,1,c);
    assert(e.locations.size()==6 && e.locations.back()==111759);
    // A previously active zone from an old save has only the first nine
    // fields. Only a real departure and re-entry start new sequences.
    M08_Petra_C_Controller legacy{};
    legacy.register_fields();
    loaded.fields.erase(10);loaded.fields.erase(11);loaded.fields.erase(12);
    legacy.restore(loaded);
    controller=&legacy;
    assert(legacy.petra_c_active && legacy.pending_drop[0]==0);
    enter.Entered(&e.zone,STAR);
    assert(e.locations.size()==6);
    leave.Entered(&e.zone,STAR);
    e.due.clear();
    enter.Entered(&e.zone,STAR);
    for(auto event : e.due) legacy.Custom(c,8033,event.first,c);
    assert(e.locations.size()==9);
}
"""
        names = ("M08_Petra_C_Controller", "M08_Petra_C_Unit", "M08_Petra_C_Helo",
                 "M08_Activate_Petra_C", "M08_Deactivate_Petra_C")
        code = code.replace("@helper@", helper).replace(
            "@classes@", "\n".join(script_body(text, name) for name in names))
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / "controller"
            subprocess.run(["g++", "-std=c++17", "-O1", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", exe],
                           input=code, text=True, check=True)
            subprocess.run([exe], check=True, timeout=10)


if __name__ == "__main__":
    unittest.main()
