"""Run the staged M09 evacuation and objective callbacks against a command recorder."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.test_m10_follow_up_fixes import block, script_body


ROOT = Path(__file__).resolve().parents[1]
HARNESS = r"""
#include <cassert>
#include <cmath>
#include <initializer_list>
#define REGISTER_VARIABLES() void Register()
#define SAVE_VARIABLE(v,id)
enum { M09_MISSION_COMPLETE=1002, FOLLOW, MOBIUS_KILLED, check,
       IDS_M09DSGN_DSGN0073I1DSGN_TXT, TEXT_COLOR_OBJECTIVE_PRIMARY };
enum { OBJECTIVE_STATUS_PENDING, OBJECTIVE_STATUS_ACCOMPLISHED,
       OBJECTIVE_STATUS_FAILED, OBJECTIVE_STATUS_HIDDEN };
enum { MOBIUS_GOTO=40046, TOO_FAR };
struct Vector3 {
    float x,y,z;
    bool operator==(Vector3 p) const { return x==p.x && y==p.y && z==p.z; }
};
struct GameObject { float health=100; Vector3 pos{}; } player, doctor, zone, controller, stranger, marker;
struct ActionParamsStruct {
    int Priority=0, ActionID=0, ObserverID=7;
    GameObject *MoveObject=nullptr;
    float MoveArrivedDistance=0;
    Vector3 MoveLocation{};
    void Set_Basic(void*,int priority,int id) { Priority=priority; ActionID=id; }
    void Set_Movement(Vector3 p,float speed,float d) {
        assert(speed==1.2f); MoveLocation=p; MoveArrivedDistance=d;
    }
};
GameObject *STAR=&player;
struct Recorder {
    int states[4]={0,1,1,0}, changes[4]={};
    int timers=0, losses=0, wins=0, failures_due=0;
    bool present=true;
    bool marker_present=true, readable=true;
    int moves=0, polls=0;
    ActionParamsStruct current;
    Vector3 Get_Position(GameObject *g) { return g->pos; }
    float Get_Distance(Vector3 a,Vector3 b) { return std::hypot(a.x-b.x,a.y-b.y,a.z-b.z); }
    bool Get_Action_Params(GameObject *g,ActionParamsStruct &p) {
        assert(g==&doctor); p=current; return readable;
    }
    void Action_Goto(GameObject *g,ActionParamsStruct p) {
        assert(g==&doctor && p.ActionID==MOBIUS_GOTO && p.Priority==96); ++moves; current=p;
    }
    GameObject *Find_Object(int id) {
        if(id==1202054) return &zone;
        if(id==2000969) return marker_present ? &marker : nullptr;
        if(id==2000071) return &controller;
        assert(id==2000010);
        return present ? &doctor : nullptr;
    }
    float Get_Health(GameObject *g) { assert(g); return g->health; }
    void Attach_Script(GameObject *g,const char*,const char*) { assert(g==&doctor); }
    void Set_HUD_Help_Text(int,int) {}
    void Start_Timer(GameObject *g,void*,float seconds,int type) {
        if(type==TOO_FAR) {
            assert(g==&doctor && seconds==5); ++polls;
        } else if(type==40) {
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
bool inside = true;
bool A35_Zone_Contains(GameObject *volume,GameObject *actor) {
    assert(volume==&zone && actor==STAR);
    return inside;
}
struct Follow {
    int Get_ID() { return 7; }
    float last_evac_distance=-1;
    int attack_path=0;
    bool nofollow=false, too_far_stopped=false;
    @FOLLOW@
    void Timer_Expired(GameObject *obj,int timer_id) { @CATCHUP@ }
} follow;
void Recorder::Send_Custom_Event(GameObject *from,GameObject *to,int type,int param,float delay) {
    assert(delay==0);
    if(type==FOLLOW) { assert(to==&doctor && param==2000969); follow.Follow_Function(to,param); return; }
    assert(to==&controller);
    mission.Custom(to,type,param,from);
}
struct Zone @ZONE@
    }
};
struct Initial { @KILLED@ };
int main() {
    // Unrelated follow remains distance gated and respects NO_FOLLOW.
    player.pos={0,0,0};
    doctor.pos={24,0,0};
    follow.Timer_Expired(&doctor,TOO_FAR);
    assert(recorder.moves==0 && recorder.polls==1);
    doctor.pos.x=25;
    follow.Timer_Expired(&doctor,TOO_FAR);
    assert(recorder.moves==1 && recorder.polls==2 && recorder.current.MoveArrivedDistance==5);
    follow.nofollow=true;
    follow.Timer_Expired(&doctor,TOO_FAR);
    assert(recorder.moves==1 && recorder.polls==2 && follow.too_far_stopped);
    follow=Follow{};
    // Grounded edge and center from the same M09 evacuation zone. Both are
    // inside, but stopping five metres short of the edge can strand the escort.
    marker.pos={102.879f,365.56f,-3.636f};
    for(Vector3 p: {Vector3{97,375.4f,-4.64f},Vector3{108.974f,371.053f,-3.294f}}) {
        player.pos=p;
        for(int mode=0;mode<9;++mode) {
            doctor.pos={-5.483f,432.648f,-12.824f};
            recorder=Recorder{};
            Zone z{};
            z.Created(&zone);
            z.Entered(&zone,STAR);
            auto &move=recorder.current;
            assert(recorder.moves==1 && move.MoveLocation==marker.pos && move.MoveArrivedDistance==0.8f);
            if(mode==1) move.Priority=0;  // ActionClass::Done retains the other parameters.
            if(mode==2) move.ActionID=1;
            if(mode==3) move.MoveLocation=p;
            if(mode==4) move.MoveObject=STAR;
            if(mode==5) move.MoveArrivedDistance=1; // Original bad-path retry.
            if(mode==6) recorder.marker_present=false;
            if(mode==7) recorder.readable=false;
            if(mode==8) move.ObserverID=91;
            for(int tick=1;tick<=2;++tick) {
                doctor.pos.x+=30;
                follow.Timer_Expired(&doctor,TOO_FAR);
                assert(recorder.polls==tick && recorder.moves==(mode ? 1+tick : 1));
                assert(move.MoveLocation==(mode ? p : marker.pos));
                assert(move.MoveArrivedDistance==(mode ? 5.f : 0.8f));
            }
            if(mode) continue;
            // An action that stays active but makes no progress must not
            // suppress the normal catch-up indefinitely.
            follow.Timer_Expired(&doctor,TOO_FAR);
            assert(recorder.moves==2 && move.MoveLocation==p && recorder.polls==3);
            z.Exited(&zone,STAR);
            move.Priority=0;
            follow.Timer_Expired(&doctor,TOO_FAR);
            assert(recorder.moves==3 && move.MoveLocation==p && !recorder.timers);
            z.Entered(&zone,STAR);
            follow.Timer_Expired(&doctor,TOO_FAR);
            assert(recorder.moves==4 && move.MoveLocation==marker.pos && !recorder.timers);
            z.Entered(&zone,&doctor);
            assert(recorder.timers==1);
        }
    }
    // The real Exit never zeroes a live marker order. A restored order also
    // needs the player's current membership before granting the first interval.
    for(bool restored: {false,true}) {
        Zone z{};
        recorder=Recorder{}; follow=Follow{};
        doctor.pos={-5.483f,432.648f,-12.824f};
        z.Created(&zone);
        for(int visit=0;visit<3;++visit) {
            player.pos={97,375.4f,-4.64f}; inside=true;
            z.Entered(&zone,STAR);
            follow.Timer_Expired(&doctor,TOO_FAR);
            assert(recorder.current.MoveLocation==marker.pos);
            player.pos={67.6022f,401.913f,-11.9f}; inside=false;
            z.Exited(&zone,STAR);
            if(restored) follow.last_evac_distance=-1.f;
            doctor.pos.x+=5;
            follow.Timer_Expired(&doctor,TOO_FAR);
            assert(recorder.current.MoveLocation==player.pos && !recorder.timers);
        }
        z.Entered(&zone,&doctor);
        assert(!recorder.timers);
        inside=true;
        z.Entered(&zone,STAR);
        assert(recorder.timers==1);
    }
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
    follow = script_body(source, "M09_Mobius_Follow")
    movement = block(follow, "void Follow_Function (")
    if "bool Moving_To_Evacuation(" in follow:
        movement = block(follow, "bool Moving_To_Evacuation(") + movement
    # Omit the unused, legacy TIMER_RESET movement branch.
    zone = zone[zone.index("{"):zone.index("if (timer_id == TIMER_RESET)")]
    route = controller[controller.index("if (type == MOBIUS_KILLED)"):]
    switch = block(route, "switch (param)")
    route = route[:route.index(switch)] + switch
    return (HARNESS.replace("@ZONE@", zone).replace("@ROUTE@", route)
            .replace("@FOLLOW@", movement).replace("@CATCHUP@", block(follow, "if (timer_id == TOO_FAR)"))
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
