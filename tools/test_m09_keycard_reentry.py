"""Run the staged keycard zone callbacks with a recording command interface."""
from pathlib import Path
import subprocess
import tempfile
import unittest


class KeycardReentry(unittest.TestCase):
    def test_pending_timer_after_reentry(self):
        root = Path(__file__).resolve().parents[1]
        source = (root / "staging/scripts/Mission09.cpp").read_text("latin1")
        zone = source.split('DECLARE_SCRIPT (M09_KeyCard_Zone, "")', 1)[1]
        zone = zone.split("void Custom", 1)[0]
        fixture = r"""
#include <cassert>
#include <cmath>
#define REGISTER_VARIABLES() void Register()
#define SAVE_VARIABLE(v,id)
enum { CHECK, DIST_CHECK };
struct GameObject { float x; };
GameObject player{0}, companion{20}, door{0}, zone{0};
GameObject *STAR = &player;
struct Recorder {
    int checks = 0, timers = 0;
    bool present = true;
    GameObject *Find_Object(int id) {
        if (id == 2000010) return present ? &companion : nullptr;
        assert(id == 2000452);
        return &door;
    }
    float Get_Position(GameObject *obj) { return obj ? obj->x : 0; }
    float Get_Distance(float a, float b) { return std::abs(a - b); }
    void Start_Timer(GameObject *obj, void *, float seconds, int type) {
        assert(obj == &zone && seconds == 2 && type == DIST_CHECK);
        ++timers;
    }
    void Send_Custom_Event(GameObject *obj, GameObject *to, int type, int, float) {
        assert(obj == &zone && to == &door && type == CHECK);
        ++checks;
    }
} recorder, *Commands = &recorder;
struct Zone
""" + zone + r"""
};
int main() {
    Zone script{};
    script.Created(&zone);
    script.Entered(&zone, STAR);
    assert(recorder.timers == 1 && recorder.checks == 0);
    script.Exited(&zone, STAR);
    companion.x = 15;
    script.Entered(&zone, STAR);
    assert(recorder.checks == 1);
    Zone restored = script;
    restored.Timer_Expired(&zone, DIST_CHECK);
    assert(recorder.checks == 1 && recorder.timers == 1);
    restored.Exited(&zone, STAR);
    recorder.present = false;
    restored.Entered(&zone, STAR);
    assert(recorder.checks == 1 && recorder.timers == 2);
    restored.Timer_Expired(&zone, DIST_CHECK);
    assert(recorder.checks == 1 && recorder.timers == 3);
    recorder.present = true;
    restored.Timer_Expired(&zone, DIST_CHECK);
    assert(recorder.checks == 2 && recorder.timers == 3);
    restored.Exited(&zone, STAR);
    restored.Entered(&zone, STAR);
    assert(recorder.checks == 3);
}
"""
        with tempfile.TemporaryDirectory() as folder:
            binary = Path(folder) / "zone"
            subprocess.run(["g++", "-std=c++17", "-x", "c++", "-", "-o", binary],
                           input=fixture, text=True, check=True)
            subprocess.run([binary], cwd=folder, check=True)
