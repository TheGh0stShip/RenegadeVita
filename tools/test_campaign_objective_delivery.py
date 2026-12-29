"""Exercise mission callbacks with deliberately reversed and interrupted delivery."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.test_m10_follow_up_fixes import block, script_body

ROOT = Path(__file__).resolve().parents[1]
SOURCES = ROOT / "staging"


def between(text, start, end):
    a = text.index(start)
    return text[a:text.index(end, a)]


# The command sink deliberately ignores HUD updates for unknown objectives,
# just as ObjectiveManager does. Conversation interruption is synchronous.
HARNESS = r"""
#include <cassert>
#include <cstring>
#include <functional>
struct Vector3 {
    float x, y, z;
    Vector3(float x, float y, float z) : x(x), y(y), z(z) {}
};
struct GameObject { int id; };
GameObject self{100018}, actor{1500000250}, decoy{108275}, sydney{101010}, lab{100002};
GameObject *obj=&self, *STAR=&self;
@LAB_SPAWN@
void Action_Complete(GameObject*,int,int);
enum { M06_MENDOZA_ID=6001, M11_ADD_SECOND_OBJECTIVE_JDG=11,
       M11_ADD_SECOND_OBJECTIVE_POG_JDG, M11_PLAY_SECOND_INTRO_CONVERSATION_JDG,
       M11_SECOND_OBJECTIVE_JDG=2, M11_SIMPLE_SYDNEY_MOBIUS_JDG=101010,
       OBJECTIVE_TYPE_PRIMARY=1, OBJECTIVE_STATUS_PENDING=0, OBJECTIVE_STATUS_ACCOMPLISHED=1,
       IDS_Enc_ObjTitle_Primary_M11_01=3, IDS_Enc_Obj_Primary_M11_01, IDS_POG_RESCUE,
       IDS_Enc_ObjTitle_Primary_M06_04, IDS_Enc_Obj_Primary_M06_04, IDS_POG_ELIMINATE,
       IDS_Enc_ObjTitle_Primary_M08_04, IDS_Enc_Obj_Primary_M08_04, IDS_POG_DISABLE,
       IDS_POG_ESCAPE, IDS_POG_INFILTRATE, IDS_POG_DESTROY,
       ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT=7 };
struct Sink {
    bool present=true, monitored=false;
    int adds=0, priority=-99, blip=0, mode=0, action=0, starts=0, completions=0, credited=0;
    Vector3 pos{0,0,0};
    Vector3 actor_pos{0,0,0};
    GameObject *delayed=nullptr;
    int queued=0, removed=0, removal_message=0, updates=0;
    const char *removal_texture=nullptr;
    bool faced=false;
    std::function<void(int,int)> send;
    void Send_Custom_Event(GameObject *from,GameObject *to,int type,int param,float delay=0) {
        if(type==805) {
            assert(to==&lab && param==3 && delay==2.0f && (!present || faced));
            delayed=from; ++queued; return;
        }
        if (delay==0) send(type,param);
    }
    GameObject *Create_Object(const char *name,Vector3 point) {
        assert(!strcmp(name,"Raveshaw"));
        assert(point.x==-127.209f && point.y==484.503f && point.z==-189.532f);
        actor_pos=point;
        return present ? &actor : nullptr;
    }
    void Set_Facing(GameObject *g,float angle) { assert(g==&actor && angle==0); faced=true; }
    bool Is_A_Star(GameObject *g) { return g==STAR; }
    const char *Get_Preset_Name(GameObject *g) { return g==&actor ? "Raveshaw" : "Commando"; }
    int Get_ID(GameObject *g) { assert(g); return g->id; }
    GameObject *Find_Object(int id) {
        if (id==lab.id) return &lab;
        if (id==self.id) return &self;
        if (id==decoy.id) return &decoy;
        if (id==actor.id) return present ? &actor : nullptr;
        if (id==sydney.id) return present ? &sydney : nullptr;
        return nullptr;
    }
    Vector3 Get_Position(GameObject *g) {
        return g==&actor ? actor_pos : Vector3(float(g->id),1,2);
    }
    void Add_Objective(int id,int type,int status,int title,void*,int description) {
        if(queued) {
            assert(id==805 && type==OBJECTIVE_TYPE_PRIMARY && status==OBJECTIVE_STATUS_PENDING);
            assert(title==IDS_Enc_ObjTitle_Primary_M08_04 && description==IDS_Enc_Obj_Primary_M08_04);
        }
        ++adds;
    }
    void Set_Objective_Radar_Blip_Object(int id,GameObject *g) {
        if(queued) assert(id==805 && adds==1);
        blip=g->id;
    }
    void Set_Objective_HUD_Info_Position(int id,int p,const char *texture,int msg,Vector3 point) {
        if(queued) assert(id==805 && !strcmp(texture,"POG_M08_1_01.tga") && msg==IDS_POG_ELIMINATE);
        if(adds) { priority=p; pos=point; }
    }
    void Set_Objective_HUD_Info(int id,int p,const char *texture,int message) {
        assert(p==-1 && !removed);
        removed=id; removal_texture=texture; removal_message=message;
    }
    void Debug_Message(const char*) {}
    void Set_Objective_Status(int id,int status) {
        assert(status==OBJECTIVE_STATUS_ACCOMPLISHED);
        credited=id; ++completions;
    }
    int Create_Conversation(const char*,int,int,bool) { return mode==2 ? -1 : 9; }
    void Join_Conversation(GameObject*,int id) { assert(id==9); }
    void Monitor_Conversation(GameObject*,int id) { assert(id==9); monitored=true; }
    void Start_Conversation(int id,int a) {
        assert(id==9); ++starts; action=a;
        if (mode==1 && monitored) Action_Complete(obj,a,1);
    }
} sink, *Commands=&sink;
void Action_Complete(GameObject*,int action_id,int reason) {
    if(sink.mode==2) assert(reason==ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT);
    sink.action=action_id;
    GameObject *obj_con=&self;
    @HANDLERS@
}
struct Objective { int ID, Status; } entry;
struct ObjectiveManager {
    enum { STATUS_IS_PENDING=0, STATUS_ACCOMPLISHED=1 };
    static int Get_Objective_Count() { return 1; }
    static Objective *Get_Objective(int i) { assert(i==0); return &entry; }
    static void Set_Objective_Status(int id,int state) {
        assert(entry.ID==id);entry.Status=state; ++sink.updates;
    }
};
struct CombatManager {
    static void Mission_Complete(bool ok) {
        assert(ok && ((entry.ID!=604 && entry.ID!=805) || entry.Status!=0)); ++sink.completions;
    }
};
struct Controller {
    bool introConvDelivered=false, evaPingedSydneyConvDelivered=false;
    int mendoza_id=decoy.id;
    @INTRO@
    @PING@
    void m11(int param) {
        switch(param) { @RESCUE@ }
    }
    void m06(int type,int param) {
        @ACTOR@
        GameObject *object=nullptr;
        switch(type) { @COURTYARD@ }
    }
    void spawn(GameObject *mendoza) { @SPAWN@ }
    void finish() { @FINISH@ }
    void create_lab_actor() { @LAB_CREATE@ }
    void lab_objective(GameObject *sender) {
        GameObject *object=nullptr;
        switch(805) { @LAB_ADD@ }
    }
    @LAB_REMOVE@
    void landing(float RaveshawStateTimer) { @LAB_FINISH@ }
};
void conversation(int action) {
    switch(action) { @LINES@ }
}
int main(int argc,char **argv) {
    assert(argc==2);
    if(!strcmp(argv[1],"M06")) {
        for(int i : {0,1,2}) {
            sink=Sink{}; Controller c;
            sink.present=i!=2;
            sink.send=[&](int type,int param){ c.m06(type,param); };
            c.spawn(i==1 ? nullptr : &actor);
            assert(sink.adds==1);
            assert(sink.blip==(i==0 ? actor.id : 0));
            assert(sink.priority==(i==0 ? 90 : -99));
        }
        for(int state : {0,1,2,3,4}) {
            sink=Sink{}; Controller c; entry={state==4 ? 611 : 604,state==4 ? 0 : state};
            c.finish();
            assert(sink.completions==1 && entry.Status==(state==4 ? 0 : state==0 ? 1 : state));
        }
    } else if(!strcmp(argv[1],"M08")) {
        // An old timer names Havoc. A lost sender must not attach the marker to him either.
        for(int mode : {0,1,2,3}) {
            sink=Sink{}; Controller c; sink.present=mode!=1;
            c.create_lab_actor();
            assert(sink.queued==1 && !sink.adds && sink.delayed==(mode==1 ? STAR : &actor));
            const Vector3 spawn=sink.actor_pos;
            sink.actor_pos={-112,482,-191};
            c.lab_objective(mode==2 ? nullptr : mode==3 ? STAR : sink.delayed);
            const Vector3 expected=mode==0 ? sink.actor_pos : spawn;
            assert(sink.adds==1 && sink.priority==90 && sink.blip==(mode==0 ? actor.id : 0));
            assert(sink.pos.x==expected.x && sink.pos.y==expected.y && sink.pos.z==expected.z);
        }
        const char *icons[]={"POG_M08_1_01.tga","POG_M08_2_02.tga","POG_M08_2_03.tga"};
        for(int id : {805,806,807}) {
            sink=Sink{}; Controller c; c.Remove_Pog(id);
            assert(sink.removed==id && !strcmp(sink.removal_texture,icons[id-805]));
            assert(sink.removal_message==(id==805 ? IDS_POG_ELIMINATE : IDS_POG_DISABLE));
        }
        for(int state : {0,1,2,3,4}) {
            sink=Sink{}; Controller c; entry={state==4 ? 806 : 805,state==4 ? 0 : state};
            c.landing(0.1f);
            assert(!sink.updates && !sink.completions);
            c.landing(0.0f);
            assert(sink.completions==1);
            c.landing(-0.1f);
            assert(sink.updates==(state==0) && entry.Status==(state==4 ? 0 : state==0 ? 1 : state));
        }
    } else if(!strcmp(argv[1],"M11")) {
        for(bool early : {true,false}) for(bool present : {true,false}) {
            sink=Sink{}; Controller c; sink.present=present;
            sink.send=[&](int,int param){ c.m11(param); };
            if(early) c.Deliver_EVA_Pinged_Sydney_Conversation(obj);
            c.Deliver_Intro_Conversation(obj);
            if(!early) assert(sink.priority==-1);
            c.Deliver_EVA_Pinged_Sydney_Conversation(obj);
            c.Deliver_Intro_Conversation(obj);
            assert(sink.adds==1 && sink.priority==(present ? 90 : -1));
            assert(sink.pos.x==0 && sink.pos.y==96 && sink.pos.z==-34.25f);
        }
    } else {
        const int pairs[][2]={{100021,1008},{100031,1009},{100037,1010},
                              {100040,1014},{100043,1011},{100045,1017}};
        for(const auto &pair : pairs)
            for(int mode : {0,1,2}) {
                sink=Sink{}; sink.mode=mode;
                sink.send=[](int type,int param){
                    if(param==1) sink.Set_Objective_Status(type,OBJECTIVE_STATUS_ACCOMPLISHED);
                };
                int action=pair[0];
                conversation(action);
                if(!mode) {
                    assert(sink.monitored && !sink.completions);
                    Action_Complete(obj,sink.action,0);
                }
                assert(sink.starts==(mode!=2) && sink.action==action && sink.completions==1);
                assert(sink.credited==pair[1]);
            }
    }
}
"""


def production(sources):
    m6, m10, m11 = ((sources / f"scripts/Mission{m}.cpp").read_text(encoding="latin1")
                    for m in ("06", "10", "11"))
    boss = (sources / "combat/mendozabossgameobj.cpp").read_text(encoding="latin1")
    m8 = (sources / "scripts/mission08.cpp").read_text(encoding="latin1")
    controller = script_body(m8, "M08_Objective_Controller")
    relocate = block(script_body(m8, "M08_Havoc_DLS"), "if(type == M08_RELOCATE)")
    landing = (sources / "combat/raveshawbossgameobj.cpp").read_text(encoding="latin1")
    landing = block(landing, "RaveshawBossGameObjClass::STATE_IMPL_THINK(RAVESHAW_STATE_DEATH_LANDING)")
    m11 = script_body(m11, "M11_Mission_Controller_JDG")
    lines, handlers = [], []
    for number in ("021", "031", "037", "040", "043", "045"):
        start = m10.index(f'int id = Commands->Create_Conversation("M10CON{number}"')
        end = m10.index(f"Commands->Start_Conversation(id, 100{number});", start)
        if "if (id < 0)" in m10[start:end]:
            end = m10.index("}", end) + 1
        else:
            end = m10.index(";", m10.index("Commands->Monitor_Conversation", end)) + 1
        lines.append(f"case 100{number}: {{ {m10[start:end]} }} break;")
        handlers.append(block(m10, f"if (action_id == 100{number})"))
    snippets = {
        "LINES": "\n".join(lines),
        "HANDLERS": "\n".join(handlers),
        "INTRO": block(m11, "void Deliver_Intro_Conversation("),
        "PING": block(m11, "void Deliver_EVA_Pinged_Sydney_Conversation("),
        "RESCUE": between(m11, "case M11_ADD_SECOND_OBJECTIVE_JDG:", "case M11_END_SECOND_OBJECTIVE_JDG:"),
        "ACTOR": block(m6, "if(type == M06_MENDOZA_ID)"),
        "COURTYARD": block(m6, "case 604:"),
        "SPAWN": between(m6, "// Mission objective to defeat Mendoza", "// Make Sydney indestructible"),
        "FINISH": between(boss[boss.rindex("Trigger mission success"):], "\n", "\n\t}"),
        "LAB_SPAWN": block(m8, "static Vector3 M08_Raveshaw_Spawn("),
        "LAB_CREATE": relocate[relocate.index("GameObject *raveshaw"): -1],
        "LAB_ADD": block(controller, "case 805:"),
        "LAB_REMOVE": block(controller, "void Remove_Pog("),
        "LAB_FINISH": block(landing, "if (RaveshawStateTimer <= 0)"),
    }
    code = HARNESS
    for key, value in snippets.items():
        code = code.replace(f"@{key}@", value)
    return code


class CampaignObjectiveDelivery(unittest.TestCase):
    def test_original_callbacks(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "delivery"
            subprocess.run(["g++", "-std=c++17", "-O1", "-g", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", str(exe)],
                           input=production(SOURCES), text=True, check=True)
            for mission in ("M06", "M08", "M10", "M11"):
                with self.subTest(mission=mission):
                    subprocess.run([str(exe), mission], check=True)
