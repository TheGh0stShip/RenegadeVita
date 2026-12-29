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
GameObject self{100018}, actor{1500000250}, decoy{108275}, sydney{101010};
GameObject *obj=&self, *STAR=&self;
void Action_Complete(GameObject*,int,int);
enum { M06_MENDOZA_ID=6001, M11_ADD_SECOND_OBJECTIVE_JDG=11,
       M11_ADD_SECOND_OBJECTIVE_POG_JDG, M11_PLAY_SECOND_INTRO_CONVERSATION_JDG,
       M11_SECOND_OBJECTIVE_JDG=2, M11_SIMPLE_SYDNEY_MOBIUS_JDG=101010,
       OBJECTIVE_TYPE_PRIMARY=1, OBJECTIVE_STATUS_PENDING=0, OBJECTIVE_STATUS_ACCOMPLISHED=1,
       IDS_Enc_ObjTitle_Primary_M11_01=3, IDS_Enc_Obj_Primary_M11_01, IDS_POG_RESCUE,
       IDS_Enc_ObjTitle_Primary_M06_04, IDS_Enc_Obj_Primary_M06_04, IDS_POG_ELIMINATE,
       ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT=7 };
struct Sink {
    bool present=true, monitored=false;
    int adds=0, priority=-99, blip=0, mode=0, action=0, starts=0, completions=0, credited=0;
    Vector3 pos{0,0,0};
    std::function<void(int,int)> send;
    void Send_Custom_Event(GameObject*,GameObject*,int type,int param,float delay=0) {
        if (delay==0) send(type,param);
    }
    int Get_ID(GameObject *g) { assert(g); return g->id; }
    GameObject *Find_Object(int id) {
        if (id==self.id) return &self;
        if (id==decoy.id) return &decoy;
        if (id==actor.id) return present ? &actor : nullptr;
        if (id==sydney.id) return present ? &sydney : nullptr;
        return nullptr;
    }
    Vector3 Get_Position(GameObject *g) { return {float(g->id),1,2}; }
    void Add_Objective(int,int,int,int,void*,int) { ++adds; }
    void Set_Objective_Radar_Blip_Object(int,GameObject *g) { blip=g->id; }
    void Set_Objective_HUD_Info_Position(int,int p,const char*,int,Vector3 point) {
        if(adds) { priority=p; pos=point; }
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
    static void Set_Objective_Status(int id,int state) { assert(entry.ID==id);entry.Status=state; }
};
struct CombatManager {
    static void Mission_Complete(bool ok) {
        assert(ok && (entry.ID!=604 || entry.Status!=0)); ++sink.completions;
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
            for mission in ("M06", "M10", "M11"):
                with self.subTest(mission=mission):
                    subprocess.run([str(exe), mission], check=True)
