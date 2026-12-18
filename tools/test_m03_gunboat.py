"""Exercise M03's staged gunboat orders with the Steam map's event values."""
from pathlib import Path
import subprocess
import tempfile
import unittest


class GunboatOrders(unittest.TestCase):
    def test_event_routing(self):
        root = Path(__file__).resolve().parents[1]
        src = (root / "staging/scripts/Mission03.cpp").read_text("latin1")
        boat = src.split("DECLARE_SCRIPT(M03_Gunboat_Controller_RMV,", 1)[1]
        callbacks = boat[boat.index("void Custom("):boat.index("void Check_Health(")]
        fixture = r"""
#include <cassert>
#include <cstring>
enum { CANNON_KILLED = 40027, ACTION_COMPLETE_NORMAL = 0 };
using ActionCompleteReason = int;
struct GameObject {} obj;
struct Vector3 { Vector3(float,float,float) {} };
struct ActionParamsStruct {
    bool MovePathfind = true;
    int destination = -1, id = -1, priority = 0;
    void Set_Basic(void *, int p, int action) { id = action; priority = p; }
    void Set_Movement(int point, float, int) { destination = point; }
    void Set_Movement(Vector3, float, float) { destination = 40; }
};
struct Recorder {
    int moves = 0, resets = 0, destroyed = 0, destination = -1;
    int priority = 0;
    void Action_Reset(GameObject *, int p) {
        if (p >= priority) { ++resets; priority = 0; }
    }
    void Destroy_Object(GameObject *) { ++destroyed; }
    void Action_Goto(GameObject *, ActionParamsStruct p) {
        assert(!p.MovePathfind);
        priority = p.priority;
        ++moves;
        destination = p.destination;
    }
} recorder, *Commands = &recorder;
struct Boat {
    enum { STATE_AT_BEACH, STATE_AT_VILLAGE, STATE_AT_CANNON, STATE_IN_TRANSIT };
    enum { GUNBOAT_ACTION, village_start=11, village_dest=12, cannon_start=21, cannon_dest=22 };
    int state = STATE_AT_BEACH, last_state = -1, inlet_count = 0;
    bool cannon_killed = false, inlet_fire = true;
    int Get_Int_Parameter(const char *name) {
        if (!strcmp(name,"Receive_Type")) return 2000;
        if (!strcmp(name,"Receive_Param_For_Village")) return 1;
        if (!strcmp(name,"Receive_Param_For_Cannon")) return 2;
        assert(!strcmp(name,"Receive_Param_Destroy"));
        return 3;
    }
""" + callbacks + r"""
};
int main() {
    Boat boat;
    auto send = [&](int type,int param){ boat.Custom(&obj,type,param,nullptr); };
    send(7000,7000);
    assert(recorder.moves == 0 && boat.state == Boat::STATE_AT_BEACH);
    send(2000,1);
    assert(recorder.moves == 1 && recorder.destination == 11);
    send(7000,7000);
    send(2000,99);
    assert(recorder.moves == 1 && boat.state == Boat::STATE_IN_TRANSIT);
    boat.Action_Complete(&obj,0,ACTION_COMPLETE_NORMAL);
    assert(recorder.moves == 2 && recorder.destination == 12);
    send(7000,7000);
    assert(boat.inlet_fire);
    send(7000,7000);
    assert(!boat.inlet_fire && boat.inlet_count == 4);
    assert(recorder.moves == 2 && boat.state == Boat::STATE_AT_VILLAGE);
    send(2000,2);
    assert(recorder.destination == 21);
    boat.Action_Complete(&obj,0,ACTION_COMPLETE_NORMAL);
    assert(recorder.destination == 22 && boat.state == Boat::STATE_AT_CANNON);
    send(CANNON_KILLED,0);
    assert(boat.cannon_killed && recorder.resets == 1 && recorder.moves == 4);
    // The Orca cinematic destroys the cannon without calling Killed.
    boat.cannon_killed = false;
    send(8000,8000);
    assert(boat.cannon_killed && recorder.moves == 5 && recorder.destination == 40);
    // Direct kill runs Bigguns2 frame zero before the cannon's reset.
    send(CANNON_KILLED,0);
    assert(recorder.resets == 1 && recorder.priority == 100);
    send(2000,3);
    assert(recorder.destroyed == 1 && recorder.moves == 5);
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / "gunboat"
            subprocess.run(["g++", "-std=c++17", "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", binary],
                           input=fixture, text=True, check=True)
            subprocess.run([binary], cwd=tmp, check=True)
