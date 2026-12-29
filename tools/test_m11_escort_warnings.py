"""Run Sydney's staged warning callbacks with synchronous and delayed engine events."""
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
        + "} }\n"
    )


HARNESS = r"""
#include <cassert>
#include <cstring>
#include <functional>
#include <string>
#include <cstdio>

struct GameObject {} escort, controller;
enum ActionCompleteReason {
    NONE, ACTION_COMPLETE_CONVERSATION_ENDED, ACTION_COMPLETE_CONVERSATION_INTERRUPTED,
    ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT
};
constexpr auto ended = ACTION_COMPLETE_CONVERSATION_ENDED;
constexpr auto interrupted = ACTION_COMPLETE_CONVERSATION_INTERRUPTED;
constexpr auto unable = ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT;
enum { IDS_M11DSGN_DSGN1007I1DSGN_TXT, IDS_M11DSGN_DSGN1008I1DSGN_TXT,
       TEXT_COLOR_OBJECTIVE_PRIMARY, M11_MISSION_CONTROLLER_JDG, M11_END_MISSION_FAIL_JDG,
       M01_MODIFY_YOUR_ACTION_06_JDG, M01_DOING_ANIMATION_02_JDG };
struct ActionParamsStruct {
    void Set_Basic(void*, int priority, int id) {
        assert(priority == 100 && id == M01_DOING_ANIMATION_02_JDG);
    }
    void Set_Animation(const char *name, bool loop) {
        assert(!strcmp(name, "S_A_HUMAN.H_A_CON2") && !loop);
    }
};
struct Sink {
    int created=0, started=0, stopped=0, failed=0, retries=0, animations=0;
    int id=1000, monitor=0, joined=0, expected=1, create_failure=1;
    ActionCompleteReason immediate=NONE;
    std::function<void(int,ActionCompleteReason)> callback;
    int help=0;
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

int main() {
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
        source = HARNESS.replace("// CALLBACKS", callbacks())
        with tempfile.TemporaryDirectory(prefix="m11-escort-") as work:
            exe = Path(work) / "warnings"
            subprocess.run(["c++", "-std=c++17", "-O1", "-g", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-no-pie", "-x", "c++", "-", "-o", exe],
                           check=True, text=True, input=source)
            run = subprocess.run([exe], capture_output=True, text=True, timeout=15)
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
            self.assertIn("M11 escort warnings PASS", run.stdout)


if __name__ == "__main__":
    unittest.main()
