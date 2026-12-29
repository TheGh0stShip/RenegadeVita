"""Exercise the staged M03, M05, M07 and M11 objective handlers."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

from tools.test_m10_follow_up_fixes import save_ids, script_body

ROOT = Path(__file__).resolve().parents[1]
SOURCES = ROOT / "staging/scripts"


def production(sources):
    m3, m5 = ((sources / ("Mission" + m + ".cpp")).read_text(encoding="latin1")
              for m in ("03", "05"))
    m7 = script_body((sources / "Mission07.cpp").read_text(encoding="latin1"), "M07_Objective_Controller")
    m11 = (sources / "Mission11.cpp").read_text(encoding="latin1")
    add = m11.index("case M11_ADD_THIRD_OBJECTIVE_JDG:")
    end = m11.index("case M11_ADD_FORTH_OBJECTIVE_JDG:", add)
    scripts = "\n".join((
        "void third(int event) { switch(event) {" + m11[add:end] + "} }",
        m7[:m7.index("void Timer_Expired")] + "};",
        script_body((sources / "Mission07.cpp").read_text("latin1"), "M07_Stockpile_Controller"),
        m3[m3.index("enum { M03_KEYCARD_DROPPED"):m3.index("DECLARE_SCRIPT(M03_Objective_Controller")],
        script_body(m3, "M03_Objective_Controller"), script_body(m3, "M03_Key_Card"),
        script_body(m3, "M03_Conversation_Zone"), script_body(m5, "M05_Objective_Controller"),
    ))
    # Only text identity matters. Each distinct string ID gets a distinct value.
    strings = sorted(set(re.findall(r"\bIDS_\w+", scripts)))
    return HARNESS.replace("@STRINGS@", ", ".join(strings)).replace("@SCRIPTS@", scripts)


HARNESS = r"""
#include <cassert>
#include <functional>
#include <map>
#include <string>
#define DECLARE_SCRIPT(name,params) struct name : Script
#define REGISTER_VARIABLES() void Register()
#define SAVE_VARIABLE(a,b) ((void)0)
enum { @STRINGS@ };
enum { OBJECTIVE_STATUS_PENDING, OBJECTIVE_STATUS_ACCOMPLISHED, OBJECTIVE_STATUS_FAILED,
       OBJECTIVE_TYPE_PRIMARY, OBJECTIVE_TYPE_SECONDARY, OBJECTIVE_TYPE_TERTIARY,
       ACTION_COMPLETE_CONVERSATION_ENDED, ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT,
       TEXT_COLOR_OBJECTIVE_PRIMARY, SECONDARY_POG_DELAY, CUSTOM_EVENT_POWERUP_GRANTED,
       ENTERED, BASE_ENTERED, DOGFIGHT_ENDED, SAKURA_DOGFIGHT, GUNBOAT_KILLED,
       REMOVE_SECONDARY_POG, OBJECTIVE_STATUS_HIDDEN,
       M11_ADD_THIRD_OBJECTIVE_JDG=10, M11_THIRD_OBJECTIVE_JDG, M11_END_THIRD_OBJECTIVE_JDG,
       M05_RELOCATE=5028, M07_SSM_CRATE_KILLED, CUSTOM_EVENT_SYSTEM_FIRST=1000000000 };
using ActionCompleteReason = int;
struct ActionParamsStruct {};
struct Vector3 { float x; Vector3(float x=0,float=0,float=0):x(x) {} };
struct GameObject { int id; };
GameObject player{1}, controller{1100004}, card{9007}, zone{2013086};
GameObject *STAR=&player;
struct Script {
    GameObject *Owner() { return &controller; }
    int Get_Int_Parameter(const char*) { return 4; }
};
struct Objective {
    int added=0, initial=-1, changes=0, status=-1, radar=0, message=-1, priority=-1;
    int fixed_calls=0;
    float x=0, fixed_x=0;
    std::string texture;
};
struct Table {
    int mode=0, starts=0, drops=0, timers=0, moves=0, clears=0, wins=0;
    bool watched=false, present=true;
    int absent=0;
    std::map<int,GameObject> objects;
    std::map<int,Objective> objectives;
    std::function<void(int)> finish;
    std::function<void(GameObject*,int,int)> deliver;
    GameObject *Find_Object(int id) {
        if(id==absent) return nullptr;
        if(id==card.id) return present ? &card : nullptr;
        auto& g=objects[id]; g.id=id; return &g;
    }
    int Get_ID(GameObject *g) { return g->id; }
    Vector3 Get_Position(GameObject *g) { return Vector3(g->id); }
    void Set_Position(GameObject *g,Vector3 p) { assert(g==STAR); moves=int(p.x); }
    bool Has_Key(GameObject*,int) { return false; }
    void Add_Objective(int id,int,int status,int,void*,int) {
        auto& o=objectives[id]; ++o.added; o.initial=o.status=status;
    }
    void Set_Objective_Radar_Blip(int id,Vector3 pos) {
        auto& o=objectives[id]; ++o.fixed_calls; o.fixed_x=pos.x;
    }
    void Set_Objective_Radar_Blip_Object(int id,GameObject *g) { objectives[id].radar=g->id; }
    void Set_Objective_HUD_Info(int id,float p,const char *texture,int msg) {
        auto& o=objectives[id]; o.priority=int(p); o.texture=texture; o.message=msg;
    }
    void Set_Objective_HUD_Info_Position(int id,float p,const char *texture,int msg,Vector3 pos) {
        Set_Objective_HUD_Info(id,p,texture,msg); objectives[id].x=pos.x;
    }
    void Set_Objective_Status(int id,int status) {
        auto& o=objectives[id]; ++o.changes; o.status=status;
    }
    void Clear_Radar_Marker(int id) { clears=id; }
    void Mission_Complete(bool won) { wins+=won ? 1 : -1; }
    void Send_Custom_Event(GameObject *from,GameObject *to,int type,int param,float delay=0) {
        if(to && (to->id==controller.id || to->id==100657) && delay==0) deliver(from,type,param);
    }
    int Create_Conversation(const char*,float,float,bool) { return mode==2 ? -1 : 8; }
    void Join_Conversation(GameObject*,int id,bool=false,bool=false) { assert(id==8); }
    void Monitor_Conversation(GameObject*,int id) { assert(id==8); watched=true; }
    void Start_Conversation(int id,int action) {
        assert(id==8); ++starts;
        if(mode==1 && watched) finish(action);
    }
    GameObject *Create_Object(const char*,Vector3) { ++drops; return Find_Object(42); }
    void Start_Timer(GameObject*,Script*,float,int id) { if(id==1004) ++timers; }
    float Get_Random(float a,float) { return a; }
    void Set_Facing(GameObject*,float) {}
    void Enable_Spawner(int,bool) {}
    void Attach_Script(GameObject*,const char*,const char*) {}
    void Set_HUD_Help_Text(int,int) {}
    void Set_Wind(float,float,float,float) {}
    void Set_Background_Music(const char*) {}
    void Set_Num_Tertiary_Objectives(int) {}
    void Destroy_Object(GameObject*) {}
    void Enable_Hibernation(GameObject*,bool) {}
    void Debug_Message(const char*,...) {}
} sink,*Commands=&sink;
@SCRIPTS@

void guidance(int order) {
    sink=Table{};
    M03_Objective_Controller m{};
    M03_Key_Card key{};
    m.Created(&controller);
    sink.deliver=[&](GameObject *obj,int type,int param) { m.Custom(&controller,type,param,obj); };
    auto& o=sink.objectives[1007];
    if(order==0) {
        m.Custom(&controller,307,3,&zone);
        assert(o.radar==1215546 && o.x==1215546);
    }
    key.Created(&card);
    key.Custom(&card,999,1,STAR);
    assert(o.changes==0);
    if(order!=0) {
        assert(!o.added && !o.radar);
        if(order==2) sink.present=false;
        if(order>=3) {
            key.Custom(&card,CUSTOM_EVENT_POWERUP_GRANTED,0,STAR);
            assert(o.added==1 && o.initial==OBJECTIVE_STATUS_HIDDEN && o.changes==1);
            assert(o.status==OBJECTIVE_STATUS_ACCOMPLISHED && !o.radar && o.priority==-1);
        }
        // Holding the card can bypass the briefing zone completely.
        if(order!=4) m.Custom(&controller,307,3,&zone);
    }
    if(order>=3) {
        assert(!o.radar && o.status==OBJECTIVE_STATUS_ACCOMPLISHED && o.changes==1);
    } else {
        assert(o.radar==(order==2 ? 1215546 : card.id) && o.x==o.radar);
        assert(o.priority==95 && o.message==IDS_POG_LOCATE && !o.changes);
        key.Custom(&card,CUSTOM_EVENT_POWERUP_GRANTED,0,STAR);
    }
    int count=o.changes;
    key.Custom(&card,CUSTOM_EVENT_POWERUP_GRANTED,0,STAR);
    m.Timer_Expired(&controller,1007);
    assert(o.added==1 && o.status==OBJECTIVE_STATUS_ACCOMPLISHED && o.changes==count);
}
void feedback() {
    sink=Table{};
    M03_Objective_Controller m{};
    m.Created(&controller);
    for(int n=0;n<3;n++) m.Custom(&controller,304,1,STAR);
    assert(sink.timers==1 && sink.objectives[1004].changes==1);
    m.Timer_Expired(&controller,1004);
    assert(sink.drops==1 && sink.objectives[1004].changes==1);
}
void routing(int id,int param) {
    sink=Table{};
    M05_Objective_Controller m{};
    m.Custom(STAR,501,3,STAR);
    m.Custom(STAR,id,3,STAR);
    auto active=sink.objectives[501], before=sink.objectives[id];
    assert(active.priority>0 && before.priority>0);
    m.Custom(STAR,id,param,STAR);
    auto& other=sink.objectives[501];
    assert(other.priority==active.priority && other.message==active.message && !other.changes);
    auto& o=sink.objectives[id];
    assert(o.priority==-1 && o.texture==before.texture && o.message==before.message);
    assert(o.status==(param==1 ? OBJECTIVE_STATUS_ACCOMPLISHED : OBJECTIVE_STATUS_FAILED));
    assert(sink.wins==(id==506 && param==1));
    sink.clears=0;
    for(int event: {1000000032,1000000033}) for(int remark: {1,2,3,4}) {
        m.Custom(STAR,event,remark,STAR);
        assert(!sink.objectives.count(event) && !sink.clears);
    }
    for(int location: {0,1}) {
        m.Custom(STAR,M05_RELOCATE,location,STAR);
        assert(sink.moves==108474+location && !sink.clears && !sink.objectives.count(M05_RELOCATE));
    }
}
void fixed_targets() {
    // Both destinations have world coordinates but no PhysicalGameObj.
    // The position setter is the only way to give the radar a blip.
    for (bool missing : {false, true}) {
        sink=Table{};
        M07_Objective_Controller m{};
        m.Created(&controller);
        if (missing) sink.absent=168926;
        m.Custom(&controller,708,3,STAR);
        if (missing) sink.absent=100688;
        third(M11_ADD_THIRD_OBJECTIVE_JDG);
        for (int id : {708, int(M11_THIRD_OBJECTIVE_JDG)}) {
            auto& o=sink.objectives.at(id);
            assert(o.added==1 && !o.radar && o.status==OBJECTIVE_STATUS_PENDING);
            assert(o.fixed_calls==int(!missing));
            assert(o.fixed_x==o.x && o.x==(missing ? 0 : id==708 ? 168926 : 100688));
        }
        third(M11_END_THIRD_OBJECTIVE_JDG);
        assert(sink.objectives.at(M11_THIRD_OBJECTIVE_JDG).status==OBJECTIVE_STATUS_ACCOMPLISHED);
    }
}
void shared_target() {
    for(bool completed: {false,true}) {
        sink=Table{};
        M07_Objective_Controller m{};
        m.Created(&controller);
        m.Custom(&controller,702,3,STAR);
        m.Custom(&controller,702,1,STAR);
        if(completed) m.Custom(&controller,701,1,STAR);
        m.Custom(&controller,702,2,STAR);
        assert(sink.wins==(completed ? 0 : -1));
        assert(sink.objectives[702].status==(completed ? OBJECTIVE_STATUS_ACCOMPLISHED : OBJECTIVE_STATUS_FAILED));
    }
    sink=Table{};
    M07_Objective_Controller objectives{};
    objectives.Created(&controller);
    objectives.Custom(&controller,706,3,STAR);
    M07_Stockpile_Controller stockpile{};
    stockpile.Created(&controller);
    sink.deliver=[&](GameObject *from,int type,int param) {
        assert(type==706 && param==1);
        objectives.Custom(&controller,type,param,from);
    };
    for(int i=1;i<=5;++i) {
        stockpile.Custom(&controller,M07_SSM_CRATE_KILLED,1,STAR);
        assert(sink.objectives[706].changes==int(i>=4));
    }
    assert(sink.objectives[706].status==OBJECTIVE_STATUS_ACCOMPLISHED);
    sink=Table{};
    M07_Objective_Controller m{};
    m.Created(&controller);
    m.Custom(&controller,710,3,STAR);
    for(int id: {709,710}) {
        auto& o=sink.objectives[id];
        assert(o.added==1 && o.radar==100717 && !o.fixed_calls && o.status==OBJECTIVE_STATUS_PENDING);
    }
    for(int event: {1000000032,1000000033}) for(int remark: {1,2,3,4,5}) {
        m.Custom(&controller,event,remark,STAR);
        assert(!sink.objectives.count(event) && !sink.clears && !sink.wins);
    }
    m.Custom(&controller,710,5,STAR);
    assert(sink.objectives[710].status==OBJECTIVE_STATUS_HIDDEN);
    m.Custom(&controller,710,4,STAR);
    assert(sink.objectives[710].status==OBJECTIVE_STATUS_PENDING);
    m.Custom(&controller,710,1,STAR);
    assert(sink.clears==710 && sink.objectives[710].status==OBJECTIVE_STATUS_ACCOMPLISHED);
    assert(!sink.objectives[709].changes && !sink.wins);
    m.Custom(&controller,709,2,STAR);
    assert(sink.clears==709 && sink.objectives[709].status==OBJECTIVE_STATUS_FAILED && sink.wins==-1);
}
void briefing(int mission,int mode) {
    sink=Table{}; sink.mode=mode;
    M03_Conversation_Zone z{};
    M03_Objective_Controller m3{};
    M05_Objective_Controller m5{};
    sink.deliver=[&](GameObject *obj,int type,int param) { m3.Custom(&controller,type,param,obj); };
    sink.finish=[&](int action) {
        assert(action==(mission==3 ? 100004 : 300503));
        if(mission==3) z.Action_Complete(&zone,action,ACTION_COMPLETE_CONVERSATION_ENDED);
        else m5.Action_Complete(&controller,action,ACTION_COMPLETE_CONVERSATION_ENDED);
    };
    if(mission==3) z.Entered(&zone,STAR);
    else m5.Timer_Expired(&controller,m5.HOTWIRE);
    auto& o=sink.objectives[mission==3 ? 1007 : 503];
    if(mode==0) { assert(!o.added && sink.watched); sink.finish(mission==3 ? 100004 : 300503); }
    assert(sink.starts==(mode!=2) && o.added==1 && o.status==OBJECTIVE_STATUS_PENDING);
}
int main(int argc,char **argv) {
    assert(argc==2);
    std::string which=argv[1];
    if(which=="guidance") for(int n: {0,1,2,3,4}) guidance(n);
    else if(which=="feedback") feedback();
    else if(which=="shared") shared_target();
    else if(which=="fixed") fixed_targets();
    else if(which=="routing") for(int id: {504,506}) for(int param: {1,2}) routing(id,param);
    else if(which=="briefing") for(int m: {3,5}) for(int mode: {0,1,2}) briefing(m,mode);
    else assert(false);
}
"""


class CampaignMarkerTargets(unittest.TestCase):
    def test_saved_card_reference(self):
        src = (SOURCES / "Mission03.cpp").read_text(encoding="latin1")
        fields = save_ids(script_body(src, "M03_Objective_Controller"))
        self.assertEqual(fields["dropped_keycard_id"], 14)
        self.assertEqual(sorted(fields.values()), list(range(1, 15)))

    def test_original_controllers(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "markers"
            subprocess.run(["g++", "-std=c++17", "-O1", "-g", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", str(exe)],
                           input=production(SOURCES), text=True, check=True)
            for case in ("guidance", "feedback", "routing", "briefing", "shared", "fixed"):
                with self.subTest(case=case):
                    subprocess.run([str(exe), case], check=True)
