"""Run Sydney's staged warning and finale callbacks with synchronous and delayed events."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def sydney(path):
    text = path.read_text("latin1").split("DECLARE_SCRIPT(M11_Sydney_Script_JDG,", 1)[1]
    return text.split("DECLARE_SCRIPT(", 1)[0]


def between(text, start, end):
    offset = text.index(start)
    return text[offset:text.index(end, offset)]


def callbacks():
    staged = sydney(ROOT / "staging/scripts/Mission11.cpp")
    original = sydney(ROOT / "upstream/CnC_Renegade/Code/Scripts/Mission11.cpp")
    # The released Damaged body starts speech before attaching the monitor.
    # Keep the candidate's stop handler for this control to isolate that ordering.
    old = between(original, "void Damaged(", "void Killed(")
    return (
        between(staged, "int sydney_conv01;", "REGISTER_VARIABLES()")
        + "void Created() {\n"
        + between(staged, "first_time_damaged = true;", "void Custom(")
        + old.replace("void Damaged(", "void Old_Damaged(", 1)
        + between(staged, "void Action_Complete(", "if (action_id == sydney_conv01)")
        + "if (action_id == sydney_conv01) { assert(false); }\n"
        + between(staged, "else if (sydney_damaged_conv01_playing &&", "case ACTION_COMPLETE_PATH_BAD_START:")
        # Retain the production normal-completion case and its final branch.
        # Omit the unrelated walking and first-console actions.
        + between(staged, "case ACTION_COMPLETE_NORMAL:", "if (action_id == M01_WALKING_WAYPATH_01_JDG)")
        + "if (false) {}\n"
        + between(staged, "else if (action_id == M01_DOING_ANIMATION_02_JDG", "\n};")
    )


HARNESS = r"""
#include <cassert>
#include <cstring>
#include <functional>
#include <string>
#include <cstdio>
#include "a31_mission_completion_latch.h"

struct Objective { int ID, Type, Status; };
struct ObjectiveManager {
    enum { TYPE_PRIMARY=1, STATUS_IS_PENDING=0 };
    static Objective *list[3];
    static int Get_Objective_Count() { return 3; }
    static const Objective *Get_Objective(int i) { return list[i]; }
};
Objective *ObjectiveManager::list[3]={};
A31MissionCompletionLatch g_mission_completion_latch;
bool g_mission_completion_observation_active=true;
enum { M11_FORTH_OBJECTIVE_JDG=14, OBJECTIVE_STATUS_FAILED=2 };
// LIVE_QUERY

struct GameObject {} escort, controller;
enum ActionCompleteReason {
    NONE, ACTION_COMPLETE_NORMAL, ACTION_COMPLETE_CONVERSATION_ENDED, ACTION_COMPLETE_CONVERSATION_INTERRUPTED,
    ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT
};
constexpr auto ended = ACTION_COMPLETE_CONVERSATION_ENDED;
constexpr auto interrupted = ACTION_COMPLETE_CONVERSATION_INTERRUPTED;
constexpr auto unable = ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT;
enum { IDS_M11DSGN_DSGN1007I1DSGN_TXT, IDS_M11DSGN_DSGN1008I1DSGN_TXT,
       TEXT_COLOR_OBJECTIVE_PRIMARY, M11_MISSION_CONTROLLER_JDG, M11_END_MISSION_FAIL_JDG,
       M01_MODIFY_YOUR_ACTION_06_JDG, M01_DOING_ANIMATION_02_JDG, M11_END_MISSION_PASS_JDG };
struct ActionParamsStruct {
    void Set_Basic(void*, int priority, int id) {
        assert(priority == 100 && id == M01_DOING_ANIMATION_02_JDG);
    }
    void Set_Animation(const char *name, bool loop) {
        assert(!strcmp(name, "S_A_HUMAN.H_A_CON2") && !loop);
    }
};
struct Sink {
    int passes=0, losses=0, accepted=0;
    void Mission_Complete(bool success) {
        if (success) ++passes; else ++losses;
        if (g_mission_completion_latch.Mission_Complete(success)) ++accepted;
    }
    void dispatch(int param) {
        auto *Commands=this;
        switch (param) {
            // CONTROLLER_RESULTS
        }
    }
    int created=0, started=0, stopped=0, failed=0, retries=0, animations=0;
    int id=1000, monitor=0, joined=0, expected=1, create_failure=1;
    ActionCompleteReason immediate=NONE;
    std::function<void(int,ActionCompleteReason)> callback;
    int help=0, status_changes=0;
    void Set_Objective_Status(int n, int status) {
        assert(n==M11_FORTH_OBJECTIVE_JDG && status==OBJECTIVE_STATUS_FAILED);
        auto *goal=ObjectiveManager::list[2];
        assert(goal && goal->ID==n && goal->Status==0 && goal->Type==1);
        goal->Status=status;
        ++status_changes;
    }
    float health=50.f;
    float Get_Health(GameObject *who) { assert(who==&escort); return health; }
    void Set_HUD_Help_Text(int, int) { ++help; }
    int Create_Conversation(const char *name, int priority, float distance, bool interruptible) {
        assert(std::string(name) == "M11_Sydney_Damaged_Conversation_0" + std::to_string(expected));
        assert(priority==90 && distance==1000 && interruptible);
        ++created;
        if (create_failure<=0) return create_failure;
        return ++id;
    }
    void Join_Conversation(GameObject *who, int n, bool move, bool turn, bool face) {
        assert(n==id && who==(expected==1 ? &escort : nullptr));
        assert(!move && turn==(expected==1) && face==turn);
        joined=n;
    }
    void Monitor_Conversation(GameObject *who, int n) {
        assert(who==&escort && n==id);
        monitor=n;
    }
    void Start_Conversation(int n, int action) {
        assert(n==id && n==action && joined==n);
        ++started;
        if (immediate!=NONE && monitor==n) callback(n,immediate);
    }
    void Stop_Conversation(int n) {
        assert(n==id && n==monitor);
        ++stopped;
        callback(n,interrupted);
    }
    GameObject *Find_Object(int n) { assert(n==M11_MISSION_CONTROLLER_JDG); return &controller; }
    int Get_Random_Int(int,int) { return 0; }
    void Create_2D_Sound(const char*) {}
    void Send_Custom_Event(GameObject *from, GameObject *to, int type, int code, float delay) {
        assert(from==&escort && type==0);
        if (code==M11_END_MISSION_FAIL_JDG) {
            assert(to==&controller && delay==5);
            ++failed;
        } else if (code==M11_END_MISSION_PASS_JDG) {
            assert(to==&controller && delay==0);
            dispatch(code);
        } else {
            assert(to==&escort && code==M01_MODIFY_YOUR_ACTION_06_JDG && delay==2);
            ++retries;
        }
    }
    void Action_Play_Animation(GameObject *who, ActionParamsStruct&) {
        assert(who==&escort);
        ++animations;
    }
};
enum { M11_ADD_FORTH_OBJECTIVE_JDG=100, M11_REAL_SYDNEY_MOBIUS_JDG=100644,
       OBJECTIVE_TYPE_PRIMARY=1, OBJECTIVE_STATUS_PENDING=0,
       IDS_Enc_ObjTitle_Primary_M11_04=300, IDS_Enc_Obj_Primary_M11_04, IDS_POG_PROTECT };
struct ObjectiveSink : Sink {
    int additions=0, blips=0, displays=0;
    bool present=true;
    GameObject *Find_Object(int n) {
        assert(n==M11_REAL_SYDNEY_MOBIUS_JDG);
        return present ? &escort : nullptr;
    }
    void Add_Objective(int id, int type, int status, int title, const char *sound, int text) {
        assert(id==14 && type==1 && status==0 && title==IDS_Enc_ObjTitle_Primary_M11_04);
        assert(!sound && text==IDS_Enc_Obj_Primary_M11_04);
        ++additions;
    }
    void Set_Objective_Radar_Blip_Object(int n, GameObject *who) {
        assert(n==14 && who==&escort && additions==1);
        ++blips;
    }
    void Set_Objective_HUD_Info(int n, int priority, const char *texture, int label) {
        assert(n==14 && priority==93 && texture && label==IDS_POG_PROTECT && additions==1);
        ++displays;
    }
    void Debug_Message(const char*) {}
};

void delayed_protect() {
    // The controller queued the event five seconds earlier, before death.
    for (bool present : {false,true}) {
        for (float health : {-1.f,0.f,1.f,100.f}) {
            ObjectiveSink previous, current;
            previous.health=current.health=health;
            previous.present=current.present=present;
            auto *Commands=&previous;
            switch (M11_ADD_FORTH_OBJECTIVE_JDG) {
                // PREVIOUS_ADD
            }
            assert(previous.additions==1);
            Commands=&current;
            switch (M11_ADD_FORTH_OBJECTIVE_JDG) {
                // DELAYED_ADD
            }
            const int live=present && health>0.f;
            assert(current.additions==live && current.blips==live && current.displays==live);
            assert(!current.failed && !current.status_changes);
        }
    }
}

struct Sydney {
    Sink *Commands;
    // CALLBACKS
    void check(int armed, int playing=0) const {
        assert(first_time_damaged==(armed==1) && second_time_damaged==(armed==2)
               && third_time_damaged==(armed==3));
        assert(sydney_damaged_conv01_playing==(playing==1));
        assert(sydney_damaged_conv02_playing==(playing==2));
        assert(sydney_damaged_conv03_playing==(playing==3));
        assert(sydney_damaged_conv01==(playing==1 ? Commands->id : 0));
        assert(sydney_damaged_conv02==(playing==2 ? Commands->id : 0));
        assert(sydney_damaged_conv03==(playing==3 ? Commands->id : 0));
    }
    void hit() { Damaged(&escort,nullptr,1.f); }
};

struct Trial {
    Sink sink;
    Sydney s{&sink};
    explicit Trial(int stage) {
        sink.callback=[this](int id, ActionCompleteReason reason) {
            s.Action_Complete(&escort,id,reason);
        };
        s.Created();
        for (int i=1; i<stage; ++i) {
            s.check(i);
            s.hit();
            s.check(0,i);
            sink.callback(sink.id,ended);
            ++sink.expected;
        }
        s.check(stage);
    }
};

void escort_loss() {
    for (int mode=0; mode<9; ++mode) {
        Objective other{17,1,0}, protect{14,1,0};
        auto &list=ObjectiveManager::list;
        list[0]=&other;
        list[1]=nullptr;
        list[2]=mode==1 ? nullptr : &protect;
        if (mode==2) protect.Type=2;
        if (mode==3) protect.Status=1;
        if (mode==4) protect.Status=OBJECTIVE_STATUS_FAILED;
        g_mission_completion_latch.Reset();
        if (mode==5 || mode==6) g_mission_completion_latch.Mission_Complete(mode==5);
        if (mode==7) g_mission_completion_latch.Star_Killed();
        g_mission_completion_observation_active=mode!=8;
        const int before=protect.Status;
        Trial t(1);
        t.s.Killed(&escort,nullptr);
        assert(t.sink.failed==1 && t.sink.status_changes==(mode==0));
        assert(protect.Status==(mode==0 ? OBJECTIVE_STATUS_FAILED : before));
        assert(other.Status==0 && t.s.killedYet);
        // Reissue the same ID before a duplicate death callback.
        protect.Status=0;
        t.s.Killed(&escort,nullptr);
        assert(t.sink.status_changes==(mode==0) && protect.Status==0 && other.Status==0);
        list[0]=list[2]=nullptr;
    }
    g_mission_completion_latch.Reset();
    g_mission_completion_observation_active=true;
}

void finale_order() {
    // A finished death animation can report NORMAL for the interrupted console action.
    enum { alive, late_loss, death_before_completion, failure_already_received };
    for (int mode : {alive, late_loss, death_before_completion, failure_already_received}) {
        g_mission_completion_latch.Reset();
        Objective other{17,1,0}, protect{14,1,0};
        ObjectiveManager::list[0]=&other;
        ObjectiveManager::list[2]=&protect;
        Trial t(1);
        auto &q=t.sink;
        t.s.missionEndConv=4001;
        q.callback(4001,ended);
        assert(q.animations==1);
        q.callback(4002,ACTION_COMPLETE_NORMAL);
        assert(!q.passes && !q.failed);
        const bool lost=mode==death_before_completion || mode==failure_already_received;
        if (lost) {
            q.health=0;
            t.s.Killed(&escort,nullptr);
            assert(q.failed==1 && protect.Status==OBJECTIVE_STATUS_FAILED);
            if (mode==failure_already_received) q.dispatch(M11_END_MISSION_FAIL_JDG);
        }
        q.callback(M01_DOING_ANIMATION_02_JDG,ACTION_COMPLETE_NORMAL);
        assert(q.passes==int(!lost));
        if (mode==late_loss) {
            q.health=0;
            t.s.Killed(&escort,nullptr);
            assert(q.failed==1 && protect.Status==0);
        }
        if (mode==death_before_completion) assert(!q.accepted);
        if (mode==late_loss || mode==death_before_completion) q.dispatch(M11_END_MISSION_FAIL_JDG);
        assert(q.accepted==1 && q.losses==int(mode!=alive));
        assert(g_mission_completion_latch.State().mission_succeeded==!lost && other.Status==0);
        ObjectiveManager::list[0]=ObjectiveManager::list[2]=nullptr;
    }
    g_mission_completion_latch.Reset();
}

int main() {
    finale_order();
    escort_loss();
    delayed_protect();
    for (int stage : {1,2,3}) {
        // Damaged runs even for healing, blocked hits and lethal damage.
        // None may spend a warning or replace the authored death notice.
        {
            Trial t(stage);
            auto &q=t.sink;
            const int help=q.help;
            t.s.Damaged(&escort,nullptr,0.f);
            t.s.Damaged(&escort,nullptr,-10.f);
            q.health=0.f;
            t.s.hit();
            t.s.check(stage);
            assert(q.help==help && q.created==stage-1 && q.started==stage-1);
            t.s.Killed(&escort,nullptr);
            assert(q.help==help+1 && q.failed==1 && !q.stopped);
        }
        for (int failure : {-1,0}) {
            Trial t(stage);
            t.sink.create_failure=failure;
            t.s.hit();
            t.s.check(stage);
            assert(t.sink.created==stage && t.sink.started==stage-1);
            t.sink.create_failure=1;
            t.s.hit();
            t.s.check(0,stage);
        }
        for (auto reason : {interrupted,unable}) {
            Trial legacy(stage);
            legacy.sink.immediate=reason;
            legacy.s.Old_Damaged(&escort,nullptr,1.f);
            legacy.s.check(0,stage);
            legacy.s.Old_Damaged(&escort,nullptr,1.f);
            assert(legacy.sink.created==stage); // warning remains lost
            for (bool synchronous : {false,true}) {
                Trial t(stage);
                auto &q=t.sink;
                auto &s=t.s;
                if (synchronous) q.immediate=reason;
                s.hit();
                const int old=q.id;
                if (!synchronous) {
                    s.check(0,stage);
                    s.hit();
                    q.callback(old+100,reason);
                    q.callback(old+100,ended);
                    s.check(0,stage);
                    q.callback(old,reason);
                }
                s.check(stage);
                assert(q.created==stage && q.started==stage && !q.retries);
                q.callback(old,ended);
                q.callback(old,reason);
                s.check(stage);
                q.immediate=NONE;
                s.hit();
                q.callback(old,ended);
                q.callback(old,reason);
                s.check(0,stage);
                assert(q.id!=old && q.monitor==q.id && q.created==stage+1);
                q.callback(q.id,ended);
                q.callback(q.id,ended);
                q.callback(q.id,reason);
                q.expected=stage==3 ? 3 : stage+1;
                s.check(q.expected);
                q.immediate=ended;
                s.hit();
                s.check(3);
                assert(!q.failed && !q.animations && !q.retries);
            }
        }
        Trial dead(stage);
        dead.s.hit();
        dead.s.Killed(&escort,nullptr);
        dead.sink.callback(dead.sink.id,ended);
        dead.s.hit();
        dead.s.check(0);
        assert(dead.s.killedYet && dead.sink.failed==1 && dead.sink.stopped==1);
        assert(dead.sink.created==stage && !dead.sink.retries && !dead.sink.animations);

        Trial finale(stage);
        finale.s.hit();
        finale.s.missionEndConv=4000;
        finale.sink.callback(4000,interrupted);
        finale.sink.callback(4000,interrupted);
        assert(finale.sink.retries==1 && !finale.s.missionEndConv);
        finale.s.missionEndConv=4001;
        finale.sink.callback(4001,ended);
        assert(finale.sink.animations==1);
        finale.s.check(0,stage);
        finale.sink.callback(finale.sink.id,unable);
        finale.s.check(stage);
        assert(finale.s.missionEndConv==4001 && finale.sink.retries==1);
    }
    puts("M11 escort warnings PASS stages=3 lost_before_monitor=6 stop_and_retry=12");
}
"""


class EscortWarnings(unittest.TestCase):
    def test_staged_sydney_callbacks(self):
        boundary = (ROOT / "port/platform/a31_gameplay_boundary.cpp").read_text()
        start = boundary.index("static bool Primary_Objective_Has_Status(")
        live = boundary.index("bool A31_Interactive_Has_Live_Primary_Objective(", start)
        query = boundary[start:boundary.index("\n}", live) + 2]
        source = HARNESS.replace("// CALLBACKS", callbacks()).replace("// LIVE_QUERY", query)
        mission = (ROOT / "staging/scripts/Mission11.cpp").read_text("latin1")
        controller = between(mission, "DECLARE_SCRIPT(M11_Mission_Controller_JDG,", "\n};")
        source = source.replace("// CONTROLLER_RESULTS", between(
            controller, "case M11_END_MISSION_PASS_JDG:", "case M11_ADD_FIRST_OBJECTIVE_JDG:"))
        for token, folder in (("// PREVIOUS_ADD", "upstream/CnC_Renegade/Code/Scripts"),
                              ("// DELAYED_ADD", "staging/scripts")):
            script = (ROOT / folder / "Mission11.cpp").read_text(encoding="latin-1")
            add = between(script, "case M11_ADD_FORTH_OBJECTIVE_JDG:", "case M11_END_FORTH_OBJECTIVE_JDG:")
            source = source.replace(token, add)
        with tempfile.TemporaryDirectory(prefix="m11-escort-") as work:
            exe = Path(work) / "warnings"
            subprocess.run(["c++", "-std=c++17", "-I", ROOT / "port/platform",
                            "-O1", "-g", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-no-pie", "-x", "c++", "-", "-o", exe],
                           check=True, text=True, input=source)
            run = subprocess.run([exe], capture_output=True, text=True, timeout=15)
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
            self.assertIn("M11 escort warnings PASS", run.stdout)


if __name__ == "__main__":
    unittest.main()
