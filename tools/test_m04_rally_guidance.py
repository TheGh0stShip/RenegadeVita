"""M04 controller issues the rally guidance once, then retires it on victory."""
import subprocess
import tempfile
import unittest
from pathlib import Path

from tools.test_m04_conversation_gate_preempt import CONTROLLER, MISSION04, function, script_body


def program(source):
    controller = script_body(source, CONTROLLER)
    start = controller.index("void Action_Complete(")
    gate = controller[start:controller.index("if (action_id == missionIntroConv", start)]
    protect = function(controller, "if (action_id == protectPOWsConv")
    victory = function(controller, "if (param == M01_END_MISSION_PASS_JDG)")
    zone = script_body(source, "M04_Firefight_RallyZone")
    return (HARNESS.replace("@BRIEFING@", gate + protect + "\n} break; } }")
            .replace("@PASS@", victory).replace("@ZONE@", zone))


HARNESS = r"""
#include <cassert>
#include <cstring>
#include <string>
struct GameObject {} owner, zone, player, actors[3], other;
#define STAR (&player)
#define DECLARE_SCRIPT(name, args) struct name
#define REGISTER_VARIABLES() void Register()
#define SAVE_VARIABLE(field, index) ((void)0)
enum { M04_OBJECTIVE_CONTROLLER_JDG=9, M01_START_ACTING_JDG=20, M01_DO_END_MISSION_CHECK_JDG=21 };
enum ActionCompleteReason { ACTION_COMPLETE_CONVERSATION_ENDED,
    ACTION_COMPLETE_CONVERSATION_INTERRUPTED, ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT };
enum { OBJECTIVE_TYPE_PRIMARY, OBJECTIVE_STATUS_PENDING, OBJECTIVE_STATUS_ACCOMPLISHED,
       IDS_Enc_ObjTitle_Primary_M04_06, IDS_Enc_Obj_Primary_M04_06, IDS_POG_PROTECT,
       RADAR_BLIP_SHAPE_OBJECTIVE, RADAR_BLIP_COLOR_PRIMARY_OBJECTIVE, M01_END_MISSION_PASS_JDG };
struct Vector3 {
    float x,y,z;
    Vector3(float a,float b,float c):x(a),y(b),z(c) {}
    bool operator==(Vector3 v) const { return x==v.x && y==v.y && z==v.z; }
};
struct Sink {
    bool present;
    Vector3 point{12,-9,6};
    std::string events;
    int difficulty=0, checks=0;
    int Get_Difficulty_Level() { return difficulty; }
    GameObject *Find_Object(int id) {
        if(id==0) return nullptr;
        if(id>=1 && id<=3) return &actors[id-1];
        if(id==M04_OBJECTIVE_CONTROLLER_JDG) return &owner;
        assert(id==101194); return present ? &zone : nullptr;
    }
    void Send_Custom_Event(GameObject *from,GameObject *to,int type,int param,float delay) {
        assert(from==&zone && to==&owner && type==0 && param==M01_DO_END_MISSION_CHECK_JDG && delay==0);
        ++checks;
    }
    Vector3 Get_Position(GameObject *g) { assert(present && g==&zone); return point; }
    void Add_Objective(int id,int type,int state,int title,void*,int text) {
        assert(id==800 && type==OBJECTIVE_TYPE_PRIMARY && state==OBJECTIVE_STATUS_PENDING);
        assert(title==IDS_Enc_ObjTitle_Primary_M04_06 && text==IDS_Enc_Obj_Primary_M04_06);
        events+='A';
    }
    void Add_Radar_Marker(int id,Vector3 p,int shape,int color) {
        assert(id==801 && shape==RADAR_BLIP_SHAPE_OBJECTIVE && color==RADAR_BLIP_COLOR_PRIMARY_OBJECTIVE);
        assert(p==(present ? point : Vector3(2.55f,-5.29f,-16.96f)));
        events+='R';
    }
    void Set_Objective_HUD_Info_Position(int id,float priority,const char *tex,int msg,Vector3 p) {
        assert(id==800 && priority==99 && !strcmp(tex,"POG_M04_1_06.tga") && msg==IDS_POG_PROTECT);
        assert(p==(present ? point : Vector3(-0.401f,3.878f,-8.850f)));
        events+='H';
    }
    void Set_Objective_Status(int id,int state) {
        assert(id==800 && state==OBJECTIVE_STATUS_ACCOMPLISHED); events+='C';
    }
    void Clear_Radar_Marker(int id) { assert(id==801); events+='X'; }
    void Create_Sound(const char*,Vector3,GameObject *g) { assert(g==&owner); events+='S'; }
    void Mission_Complete(bool won) { assert(won); events+='W'; }
} sink,*Commands=&sink;
struct Controller {
    bool protect_pows_step_done=false, mission_started=true;
    int protectPOWsConv=42, conversation_starting=0;
    @BRIEFING@
    void Custom(GameObject *obj,int param) { @PASS@ }
};
@ZONE@
void check_rally(int difficulty) {
    sink=Sink{true};
    sink.difficulty=difficulty;
    M04_Firefight_RallyZone z;
    z.Created(&zone);
    assert(!z.prisoner01_ID && !z.prisoner02_ID && !z.prisoner03_ID);
    assert(!z.player_at_rallypoint && z.prisoner01_at_rallypoint && z.prisoner02_at_rallypoint);
    assert(z.prisoner03_at_rallypoint==(difficulty==0));
    z.Entered(&zone,&other);
    for(int n=1;n<=3;n++) z.Custom(&zone,n,n,&owner);
    z.Custom(&zone,0,M01_START_ACTING_JDG,&owner);
    z.Entered(&zone,&actors[1]);
    z.Exited(&zone,&actors[1]);
    if(difficulty==0) {
        z.Entered(&zone,&actors[2]);
        z.Exited(&zone,&actors[2]);
    }
    z.Entered(&zone,STAR);
    if(difficulty!=0) {
        assert(!sink.checks);
        z.Entered(&zone,&actors[2]);
    }
    assert(sink.checks==1);
}
int main() {
    for(int d:{0,1,2}) check_rally(d);
    for(bool present:{false,true}) for(int mode:{0,1,2}) {
        sink=Sink{present};
        Controller c;
        c.Action_Complete(&owner,41,ACTION_COMPLETE_CONVERSATION_ENDED);
        c.Action_Complete(&owner,42,ACTION_COMPLETE_CONVERSATION_INTERRUPTED);
        assert(sink.events.empty());
        if(mode) {
            if(mode==2) c.conversation_starting=42;
            c.Action_Complete(&owner,42,mode==2 ? ACTION_COMPLETE_CONVERSATION_INTERRUPTED
                                              : ACTION_COMPLETE_CONVERSATION_ENDED);
            c.conversation_starting=0;
            assert(sink.events=="ARH");
            c.Action_Complete(&owner,42,ACTION_COMPLETE_CONVERSATION_ENDED);
        }
        c.Custom(&owner,-1);
        assert(sink.events==(mode ? "ARH" : ""));
        c.Custom(&owner,M01_END_MISSION_PASS_JDG);
        assert(sink.events==(mode ? "ARHCXSW" : "SW"));
        c.Custom(&owner,M01_END_MISSION_PASS_JDG);
        assert(sink.events==(mode ? "ARHCXSW" : "SW"));
    }
}
"""


class M04RallyGuidance(unittest.TestCase):
    def test_controller(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "rally"
            subprocess.run(["g++", "-std=c++17", "-O1", "-g", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", str(exe)],
                           text=True, input=program(MISSION04.read_text("latin1")), check=True)
            subprocess.run([str(exe)], check=True, timeout=10)


if __name__ == "__main__":
    unittest.main()
