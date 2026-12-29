"""Run the staged M09 evacuation and objective callbacks against a command recorder."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.test_m10_follow_up_fixes import block, script_body


ROOT = Path(__file__).resolve().parents[1]
HARNESS = r"""
#include <cassert>
#include <initializer_list>
#define REGISTER_VARIABLES() void Register()
#define SAVE_VARIABLE(v,id)
enum { M09_MISSION_COMPLETE=1002, FOLLOW, MOBIUS_KILLED, check,
       IDS_M09DSGN_DSGN0073I1DSGN_TXT, TEXT_COLOR_OBJECTIVE_PRIMARY };
enum { OBJECTIVE_STATUS_PENDING, OBJECTIVE_STATUS_ACCOMPLISHED,
       OBJECTIVE_STATUS_FAILED, OBJECTIVE_STATUS_HIDDEN };
struct GameObject { float health=100; } player, doctor, zone, controller, stranger;
GameObject *STAR=&player;
struct Recorder {
    int states[4]={0,1,1,0}, changes[4]={};
    int timers=0, losses=0, wins=0, failures_due=0;
    bool present=true;
    GameObject *Find_Object(int id) {
        if(id==2000071) return &controller;
        assert(id==2000010);
        return present ? &doctor : nullptr;
    }
    float Get_Health(GameObject *g) { assert(g); return g->health; }
    void Attach_Script(GameObject *g,const char*,const char*) { assert(g==&doctor); }
    void Set_HUD_Help_Text(int,int) {}
    void Start_Timer(GameObject *g,void*,float seconds,int type) {
        if(type==40) {
            assert(g==&controller && seconds==4); ++failures_due;
        } else {
            assert(g==&zone && type==M09_MISSION_COMPLETE && seconds==1); ++timers;
        }
    }
    void Set_Objective_Status(int id,int state) {
        assert(id==900 || id==903);
        states[id-900]=state; ++changes[id-900];
    }
    void Mission_Complete(bool success) {
        if(success) {
            for(int state: states) assert(state==OBJECTIVE_STATUS_ACCOMPLISHED);
            ++wins;
        } else ++losses;
    }
    void Send_Custom_Event(GameObject*,GameObject*,int,int,float=0);
} recorder, *Commands=&recorder;
struct Controller {
    bool objective[3]={true,true,false};
    void Remove_Pog(int id) { assert(id==903 || id==900); }
    void Add_An_Objective(int) { assert(false); }
    void Custom(GameObject *obj,int type,int param,GameObject *sender) {
        @ROUTE@
    }
    void Timer_Expired(GameObject *obj,int timer_id) { @LOSS@ }
} mission;
void Recorder::Send_Custom_Event(GameObject *from,GameObject *to,int type,int param,float delay) {
    assert(delay==0);
    if(type==FOLLOW) { assert(to==&doctor && param==2000969); return; }
    assert(to==&controller);
    mission.Custom(to,type,param,from);
}
struct Zone @ZONE@
    }
};
struct Initial { @KILLED@ };
int main() {
    for(bool player_first: {false,true}) for(int mode: {0,1,2,3,4,5}) {
        recorder=Recorder{}; mission=Controller{}; STAR=&player;
        player.health=doctor.health=100;
        Zone script{};
        script.Created(&zone);
        auto *a=player_first ? STAR : &doctor;
        auto *b=player_first ? &doctor : STAR;
        script.Entered(&zone,&stranger);
        script.Entered(&zone,a);
        script.Exited(&zone,a);
        script.Entered(&zone,b);
        assert(!recorder.timers);
        script.Entered(&zone,a);
        assert(recorder.timers==1 && !recorder.wins);
        script.Exited(&zone,b);
        script.Entered(&zone,b);
        assert(recorder.timers==1);
        assert(!recorder.changes[0] && !recorder.changes[3]);
        if(mode==1) {
            doctor.health=0;
            Initial{}.Killed(&doctor,nullptr);
            assert(recorder.failures_due==1 && recorder.states[0]==OBJECTIVE_STATUS_FAILED);
        }
        if(mode==2) player.health=0;
        if(mode==3) recorder.present=false;
        if(mode==4) STAR=nullptr;
        // Older saves can restore a queued timer without the new state field.
        if(mode==5) script.evacuation_state=0;
        script.Timer_Expired(&zone,M09_MISSION_COMPLETE);
        script.Timer_Expired(&zone,M09_MISSION_COMPLETE);
        if(!mode || mode==5) {
            assert(recorder.wins==1 && !recorder.losses);
            assert(recorder.changes[0]==1 && recorder.changes[3]==1 && mission.objective[2]);
        } else {
            assert(!recorder.wins && !recorder.changes[3]);
            assert(recorder.changes[0]==(mode==1));
            if(mode==1) {
                mission.Timer_Expired(&controller,40);
                assert(recorder.losses==1 && recorder.states[0]==OBJECTIVE_STATUS_FAILED);
            }
        }
    }
}
"""


def production():
    source = (ROOT / "staging/scripts/Mission09.cpp").read_text("latin1")
    zone = script_body(source, "M09_Evac_Point_Objective")
    controller = script_body(source, "M09_Objective_Controller")
    initial = script_body(source, "M09_Mobius_Initial_Conversation")
    # Omit the unused, legacy TIMER_RESET movement branch.
    zone = zone[zone.index("{"):zone.index("if (timer_id == TIMER_RESET)")]
    route = controller[controller.index("if (type == MOBIUS_KILLED)"):]
    switch = block(route, "switch (param)")
    route = route[:route.index(switch)] + switch
    return (HARNESS.replace("@ZONE@", zone).replace("@ROUTE@", route)
            .replace("@LOSS@", block(controller, "if (timer_id == 40)"))
            .replace("@KILLED@", block(initial, "void Killed(")))


class M09EvacObjectives(unittest.TestCase):
    def test_evacuation_order_and_interruption(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "evac"
            subprocess.run(["g++", "-std=c++17", "-O1", "-g", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", str(exe)],
                           input=production(), text=True, check=True)
            subprocess.run([str(exe)], check=True)

    def test_probe_requires_both_final_objectives(self):
        source = (ROOT / "tools/host_a30_definitions/m09_mobius_probe.h").read_text()
        passed = block(source, "bool Passed(")
        for objective in (900, 903):
            self.assertIn(f"Status({objective}) == ObjectiveManager::STATUS_ACCOMPLISHED", passed)
        self.assertIn("Status(903) == ObjectiveManager::STATUS_IS_PENDING", block(source, "bool Step("))
