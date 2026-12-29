"""M08 has two cell escape paths and three object-based exits."""
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest

from tools.original_owner_source_replay import ROOT, replay_to_patch
from tools.test_m08_readiness import STAGED, script_body

WAYPATH = ROOT / "staging/wwphys/waypath.cpp"
PATCH = "scripts-m08-prison-exits.patch"


class PrisonExits(unittest.TestCase):
    def test_waypath_owner(self):
        with tempfile.TemporaryDirectory() as directory:
            replay_to_patch(directory, "wwphys", [WAYPATH.name], PATCH)
            self.assertEqual((Path(directory) / WAYPATH.name).read_bytes(), WAYPATH.read_bytes())

    def test_authored_exits(self):
        from tools.audit_m13_level_owners import MixArchive, chunks, flatten, level_records, microchunks
        file = ROOT / "retail-pc/Data/M08.mix"
        if not file.is_file():
            self.skipTest("private M08 unavailable")
        mix = MixArchive(file)
        level = level_records(chunks(mix.read_binary("m08.ldd")))
        objects = {r["instance_id"] for r in level["objects"]}
        exits = [(r["owner"]["instance_id"], r["parameters"]) for r in level["script_records"]
                 if r["name"] == "M08_Unarmed_Prisoner"]
        self.assertCountEqual(exits, [
            (100193, "100750,0"), (100194, "100750,0"),
            (100239, "100759,0"), (100240, "100759,0"),
            (100710, "102957,102956"), (100713, "102958,102956"), (100714, "102730,102956")])
        self.assertFalse(objects.intersection({100750, 100759}))
        self.assertTrue({102730, 102957, 102958, 102956} <= objects)

        # Match the repeated pointer fields to the original serialized waypoints.
        points, paths = {}, {}
        for node in flatten(chunks(mix.read_binary("m08.lsd"))):
            if node.kind == 0x04290112:
                fields = dict(microchunks(node.data))
                points[fields[1]] = struct.unpack("<I", fields[4])[0]
            elif node.kind == 0x04290219:
                entries = microchunks(node.data)
                fields = dict(entries)
                number = struct.unpack("<I", fields[3])[0]
                if number in (100750, 100759):
                    self.assertNotIn(number, paths)
                    self.assertEqual(struct.unpack("<I", fields[2])[0], 12)
                    paths[number] = [ptr for kind, ptr in entries if kind == 4]
        self.assertEqual({n: [points[p] for p in refs] for n, refs in paths.items()}, {
            100750: [100751, 100752, 100753, 900230, 100754, 100755, 900231, 100756, 100757, 100758],
            100759: [100760, 100761, 100762, 100763, 100764, 900228, 100765, 100766, 100767,
                     100768, 100769]})

    def test_release_approach_retry_and_object_routes(self):
        body = script_body(STAGED.read_text(encoding="latin1"), "M08_Unarmed_Prisoner")
        helper = WAYPATH.read_text(encoding="latin1").split("bool WWPhys_Get_Human_Waypath_Start", 1)[1]
        helper = "bool WWPhys_Get_Human_Waypath_Start" + helper.split("\n}", 1)[0] + "\n}"
        probe = r"""
#include <cassert>
#include <cstring>
#include <vector>
struct GameObject {};
struct Vector3 {
    float x, y, z;
    Vector3(float a=0, float b=0, float c=0): x(a), y(b), z(c) {}
};
struct WaypointClass {
    Vector3 pos{17, 29, 5};
    Vector3 Get_Position() const {return pos;}
};
struct WaypathClass {
    enum {FLAG_HUMAN=4};
    bool human=true, entry=true;
    int count=2;
    WaypointClass node;
    bool Get_Flag(int f) {assert(f==4); return human;}
    int Get_Point_Count() {return count;}
    WaypointClass *Get_Point(int i) {assert(i==0); return entry ? &node : nullptr;}
} path;
struct PathfindClass {
    static PathfindClass *Get_Instance();
    WaypathClass *Find_Waypath(int id) {return id==100750 || id==100759 ? &path : nullptr;}
} finder;
bool available=true;
PathfindClass *PathfindClass::Get_Instance() {return available ? &finder : nullptr;}
enum {SCRIPT_PLAYERTYPE_GDI, SCRIPT_PLAYERTYPE_NEUTRAL, INNATE_PRIORITY_ENEMY_SEEN, RUN,
      M08_FREE_PRISONER};
enum ActionCompleteReason {ACTION_COMPLETE_NORMAL, ACTION_COMPLETE_LOW_PRIORITY, BAD};
struct Base {
    int exit_id=0, next_id=0;
    int Get_Int_Parameter(const char *s) {
        if (!strcmp(s,"Exit_Cell_ID")) return exit_id;
        assert(!strcmp(s,"Weapon_Loc_ID")); return next_id;
    }
};
#define DECLARE_SCRIPT(name, params) struct name: Base
#define REGISTER_VARIABLES() void Save()
#define SAVE_VARIABLE(var, id) static_assert(id==1)
struct ActionParamsStruct {
    int WaypathID=0, action=-1;
    Vector3 loc;
    GameObject *target=nullptr;
    void Set_Basic(Base*, int p, int a) {assert(p==INNATE_PRIORITY_ENEMY_SEEN+5); action=a;}
    void Set_Movement(GameObject *p, int, float) {assert(p); target=p;}
    void Set_Movement(Vector3 v, int, float) {loc=v;}
};
struct Events {
    GameObject dest, next;
    int timers=0, last=-1, releases=0;
    bool same_id_object=false;
    std::vector<ActionParamsStruct> actions;
    GameObject *Find_Object(int id) {
        assert(id);
        if (id==102956) return &next;
        if (id==102957 || id==102958 || id==102730 || (id==100750 && same_id_object)) return &dest;
        return nullptr;
    }
    void Action_Goto(GameObject*, const ActionParamsStruct& p) {actions.push_back(p);}
    void Start_Timer(GameObject*,Base*,float sec,int timer) {assert(sec==1); ++timers; last=timer;}
    void Set_Player_Type(GameObject*,int) {}
    void Set_Innate_Is_Stationary(GameObject*,bool) {}
    void Grant_Key(GameObject*,int,bool) {++releases;}
    bool Is_A_Star(GameObject*) {return false;}
    void Give_PowerUp(GameObject*,const char*) {assert(false);}
    void Select_Weapon(GameObject*,const char*) {assert(false);}
} events, *Commands=&events;
""" + helper + "\n" + body + r"""
int main() {
    using P=M08_Unarmed_Prisoner;
    static_assert(P::EXIT_CELL==0 && P::WEAPONS==1 && P::KEEP_TRYING==2);
    GameObject actor;
    auto release=[&](int id,int next) {
        events.actions.clear();
        P p;
        p.exit_id=id; p.next_id=next; p.Created(&actor);
        int count=events.releases;
        p.Custom(&actor,M08_FREE_PRISONER,1,nullptr);
        p.Custom(&actor,M08_FREE_PRISONER,1,nullptr);
        assert(p.free && events.releases==count+1);
        return p;
    };
    auto &a=events.actions;
    for (int id : {100750,100759}) {
        path.node.pos.x+=37;
        auto p=release(id,0);
        assert(a.size()==1 && a[0].action==P::APPROACH_PATH && a[0].WaypathID==0);
        assert(a[0].loc.x==path.node.pos.x && a[0].loc.y==29 && a[0].loc.z==5);
        p.Action_Complete(&actor,P::APPROACH_PATH,BAD);
        assert(a.size()==1);
        p.Action_Complete(&actor,P::APPROACH_PATH,ACTION_COMPLETE_LOW_PRIORITY);
        assert(events.last==P::KEEP_TRYING);
        p.Timer_Expired(&actor,events.last);
        assert(a.size()==2 && a.back().action==P::APPROACH_PATH);
        p.Action_Complete(&actor,P::APPROACH_PATH,ACTION_COMPLETE_NORMAL);
        assert(a.size()==3 && a.back().action==P::EXIT_CELL && a.back().WaypathID==id);
        p.Action_Complete(&actor,P::EXIT_CELL,ACTION_COMPLETE_NORMAL);
        assert(a.size()==3);
    }
    for (int id : {102730,102957,102958}) {
        auto p=release(id,102956);
        assert(a.size()==1 && a[0].target==&events.dest && a[0].action==P::EXIT_CELL);
        p.Action_Complete(&actor,P::EXIT_CELL,ACTION_COMPLETE_NORMAL);
        assert(a.size()==2 && a[1].target==&events.next);
    }
    events.same_id_object=true; release(100750,0);
    assert(a.size()==1 && a[0].target==&events.dest && !a[0].WaypathID);
    events.same_id_object=false;
    release(123,0); assert(a.empty());
    release(100750,102956); assert(a.empty());
    available=false; release(100750,0); assert(a.empty()); available=true;
    path.human=false; release(100750,0); assert(a.empty()); path.human=true;
    path.count=1; release(100750,0); assert(a.empty()); path.count=2;
    path.entry=false; release(100750,0); assert(a.empty());
}
"""
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / "prison"
            subprocess.run(["g++", "-std=c++17", "-O1", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", exe],
                           input=probe, text=True, check=True)
            subprocess.run([exe], check=True, timeout=10)


if __name__ == "__main__":
    unittest.main()
