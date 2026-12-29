"""Use the real path-activity query with the M05, M06 and M09 retry conditions."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.test_m10_follow_up_fixes import block

ROOT = Path(__file__).resolve().parents[1] / "staging"


def production(root):
    combat = (root / "combat/scriptcommands.cpp").read_text(encoding="latin1")
    action = (root / "combat/action.cpp").read_text(encoding="latin1")
    methods = [block(combat, name) for name in ("int\tGet_Action_ID(", "bool\tIs_Performing_Pathfind_Action(")]
    handlers = []
    for mission, name in (("05", "GO_CHINOOK"), ("06", "SYDNEY_MOVE_LOC"), ("09", "MOBIUS_GOTO")):
        src = (root / f"scripts/Mission{mission}.cpp").read_text(encoding="latin1")
        start = f"if((action_id == {name}) && (action_id != Commands->Get_Action_ID(obj))"
        handlers.append(block(src, start))
    return (HARNESS.replace("@BUSY@", block(action, "bool\tActionClass::Is_Busy("))
            .replace("@METHODS@", "\n".join(methods)).replace("@RETRIES@", "\n".join(handlers)))


HARNESS = r"""
#include <cassert>
#include <cstddef>
#include <initializer_list>
#define SCRIPT_PTR_CHECK_RET(obj,val) if(!(obj)) return val
#define SCRIPT_TRACE(msg)
enum { GO_CHINOOK=10, SYDNEY_MOVE_LOC, MOBIUS_GOTO, MOVE_LOC_LOW_PRIORITY,
       RESEND_GOTO, ACTION_COMPLETE_LOW_PRIORITY };
struct ActionCode {
    bool busy=false;
    bool Is_Busy() { return busy; }
};
struct ActionClass {
    struct ActionCode *ActionCode=nullptr;
    int ActionID=0;
    ActionClass& Get_Parameters() { return *this; }
    bool Is_Busy();
};
@BUSY@
struct SmartGameObj {
    ActionClass *action=nullptr;
    ActionClass *Get_Action() { return action; }
};
struct GameObject {
    SmartGameObj *smart=nullptr;
    SmartGameObj *As_SmartGameObj() { return smart; }
};
struct Table {
    @METHODS@
    int timer=0;
    float delay=0;
    void Start_Timer(GameObject*,void*,float seconds,int id) { timer=id; delay=seconds; }
} sink,*Commands=&sink;
struct Observer {
    void Complete(GameObject *obj,int action_id,int reason) {
        @RETRIES@
    }
};
int main() {
    GameObject obj;
    SmartGameObj smart;
    ActionClass action;
    ActionCode path;
    assert(!sink.Is_Performing_Pathfind_Action(nullptr));
    assert(!sink.Is_Performing_Pathfind_Action(&obj));
    obj.smart=&smart;
    assert(!sink.Is_Performing_Pathfind_Action(&obj));
    smart.action=&action;
    assert(!sink.Is_Performing_Pathfind_Action(&obj));
    action.ActionCode=&path;
    Observer script;
    for(int id: {GO_CHINOOK,SYDNEY_MOVE_LOC,MOBIUS_GOTO}) {
        sink.timer=0;
        action.ActionID=0;
        path.busy=true;
        assert(sink.Is_Performing_Pathfind_Action(&obj));
        script.Complete(&obj,id,ACTION_COMPLETE_LOW_PRIORITY);
        assert(!sink.timer);
        path.busy=false;
        action.ActionID=id;
        script.Complete(&obj,id,ACTION_COMPLETE_LOW_PRIORITY);
        assert(!sink.timer);
        action.ActionID=0;
        script.Complete(&obj,id,0);
        assert(!sink.timer);
        script.Complete(&obj,id,ACTION_COMPLETE_LOW_PRIORITY);
        assert(sink.timer==(id==GO_CHINOOK ? GO_CHINOOK :
                            id==MOBIUS_GOTO ? RESEND_GOTO : MOVE_LOC_LOW_PRIORITY));
        assert(sink.delay==(id==MOBIUS_GOTO ? 5 : 4));
    }
}
"""


class CampaignPathActions(unittest.TestCase):
    def test_busy_and_idle_callbacks(self):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "busy"
            subprocess.run(["g++", "-std=c++17", "-O1", "-g", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", str(exe)],
                           input=production(ROOT), text=True, check=True)
            subprocess.run([str(exe)], check=True)
