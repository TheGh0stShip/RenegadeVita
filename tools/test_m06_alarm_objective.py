"""Test both ways to complete the shared secondary objective in the château."""
import unittest

from tools.test_campaign_and_round_binding import run_cpp, script


class M06SharedObjective(unittest.TestCase):
    def test_either_panel_resolves_once(self):
        controller = script("Mission06.cpp", "M06_Alarm_Controller")
        terminal = script("Mission06.cpp", "M06_Alarm_Terminal_DLS")
        run_cpp(r"""
#include <cassert>
#include <cstring>
#include <cstdio>
#include <initializer_list>
struct Vector3 { float X, Y, Z; Vector3(float x, float y, float z) : X(x), Y(y), Z(z) {} };
struct GameObject { int id; bool indicator = false; bool present = true; };
struct ActionParamsStruct {};
enum ActionCompleteReason { ACTION_COMPLETE_CONVERSATION_ENDED };
enum { M06_ALARMED = 1100, M06_STAND_DOWN, M06_SOUND_ALARM, M06_SOUND_ALARM_ON,
       M06_SOUND_ALARM_OFF, M00_CUSTOM_CAMERA_ALARM };
#define DECLARE_SCRIPT(name, params) struct name
#define REGISTER_VARIABLES() void Register()
#define SAVE_VARIABLE(value, id)
struct M06_Alarm_Controller;
struct Engine {
    GameObject control{100018}, star{1}, panels[2]{{101548},{101549}}, debris{200000};
    M06_Alarm_Controller *script;
    int started = 0, pending = 0, timers = 0, replies = 0, off = 0, credit = 0, events = 0;
    GameObject *Find_Object(int id) {
        if (id == control.id) return &control;
        for (auto &p : panels) if (p.id == id && p.present) return &p;
        return nullptr;
    }
    void Enable_HUD_Pokable_Indicator(GameObject *p, bool on) {
        assert(p && p->present);
        p->indicator = on;
    }
    void Enable_Hibernation(GameObject *, bool) {}
    void Set_Animation_Frame(GameObject *, const char *, int) {}
    void Start_Timer(GameObject *p, M06_Alarm_Controller *s, float delay, int id) {
        assert(p == &control && s == script && delay == 0 && id == 0);
        ++pending; ++timers;
    }
    bool Is_A_Star(GameObject *p) { return p == &star; }
    GameObject *Get_A_Star(Vector3) { return &star; }
    void Debug_Message(const char *, ...) {}
    int Get_ID(GameObject *p) { return p->id; }
    Vector3 Get_Position(GameObject *) { return {1,2,3}; }
    float Get_Facing(GameObject *) { return 1; }
    void Set_Facing(GameObject *, float) {}
    GameObject *Create_Object(const char *, Vector3) { return &debris; }
    void Create_Sound(const char *, Vector3, GameObject *) { ++started; }
    void Create_Logical_Sound(GameObject *, int id, Vector3, float) {
        if (id == M06_SOUND_ALARM_OFF) ++off;
    }
    int Create_Conversation(const char *name) {
        assert(!strcmp(name, "M06_CON018"));
        return 77;
    }
    void Join_Conversation(GameObject *, int, bool, bool) {}
    void Start_Conversation(int id, int action) { assert(id == 77 && action == 300000); ++replies; }
    void Monitor_Conversation(GameObject *, int) {}
    void Send_Custom_Event(GameObject *, GameObject *, int, int, float);
    void Drain();
} engine, *Commands = &engine;
""" + controller + terminal + r"""

void Engine::Send_Custom_Event(GameObject *from, GameObject *to, int type, int param, float delay) {
    assert(to == &control && param == 1 && delay == 0);
    if (type == 609) { ++credit; return; }
    assert(type == M06_STAND_DOWN);
    ++events;
    script->Custom(to, type, param, from);
}
void Engine::Drain() {
    while (pending) { --pending; script->Timer_Expired(&control, script->STAND_DOWN); }
}

int main() {
    unsigned cases = 0, duplicates = 0, stale = 0, repeated = 0;
    for (int first : {0, 1}) for (bool active : {false, true})
    for (int late : {0, int(M06_SOUND_ALARM), int(M00_CUSTOM_CAMERA_ALARM)})
    for (bool delayed : {false, true}) for (bool gone : {false, true}) {
        engine = Engine{};
        M06_Alarm_Controller controller;
        engine.script = &controller;
        controller.Created(&engine.control);
        M06_Alarm_Terminal_DLS actors[2];
        for (int k : {0, 1}) actors[k].Created(&engine.panels[k]);
        auto &a = engine.panels[first], &b = engine.panels[1-first];
        actors[first].Poked(&a, &engine.control);
        assert(a.indicator && b.indicator && !engine.pending);
        if (active) controller.Custom(&engine.control, M06_SOUND_ALARM, 0, &engine.star);
        if (gone) {
            a.present = false;
            actors[first].Killed(&a, &engine.star);
        } else {
            actors[first].Poked(&a, &engine.star);
            actors[first].Poked(&a, &engine.star);
            if (engine.events != 1) ++repeated;
        }
        assert(controller.stand_down && engine.pending);
        if (b.indicator || (a.present && a.indicator)) ++stale;
        if (late) controller.Custom(&engine.control, late, 0, &engine.star);
        if (delayed) engine.Drain();
        // Deliver the second panel event on either side of the first timer.
        actors[1-first].Poked(&b, &engine.star);
        engine.Drain();
        actors[1-first].Killed(&b, &engine.star);
        engine.Drain();
        if (engine.timers != 1 || engine.off != 1 || engine.credit != 1 ||
            engine.started != int(active) || engine.replies != int(active)) ++duplicates;
        ++cases;
    }
    printf("cases=%u duplicate_effects=%u stale_prompts=%u repeated_input=%u\n",
           cases, duplicates, stale, repeated);
    return (duplicates || stale || repeated) ? 1 : 0;
}
""")

    def test_objective_marker_tracks_a_present_panel(self):
        owner = script("Mission06.cpp", "M06_Objective_Controller")
        branch = owner[owner.index("case 609:"):owner.index("case 610:")]
        run_cpp(r"""
#include <cassert>
#include <cmath>
#include <initializer_list>
enum { OBJECTIVE_TYPE_SECONDARY, OBJECTIVE_STATUS_PENDING, IDS_Enc_ObjTitle_Hidden_M06_01,
       IDS_Enc_Obj_Hidden_M06_01, IDS_POG_DISABLE };
struct Vector3 { float x; };
struct GameObject { int id; Vector3 pos; };
struct WWMath { static float Min(float a, float b) { return a < b ? a : b; } };
struct Recorder {
    GameObject star{1,{0}}, a{101548,{-5}}, b{101549,{5}};
    bool have_star, have_a, have_b;
    int blip, hud, added, bad_positions;
    void Add_Objective(int id, int, int, int, void *, int) { assert(id == 609); ++added; }
    GameObject *Find_Object(int id) {
        assert(id == a.id || id == b.id);
        return id == a.id ? (have_a ? &a : nullptr) : (have_b ? &b : nullptr);
    }
    Vector3 Get_Position(GameObject *p) {
        if (!p) { ++bad_positions; return {0}; }
        return p->pos;
    }
    float Get_Distance(Vector3 a, Vector3 b) { return fabsf(a.x - b.x); }
    void Set_Objective_Radar_Blip_Object(int id, GameObject *p) {
        assert(id == 609 && p && !blip); blip = p->id;
    }
    void Set_Objective_HUD_Info_Position(int id, float, const char *, int, Vector3 pos) {
        assert(id == 609 && !hud); hud = pos.x < 0 ? a.id : b.id;
    }
} engine, *Commands = &engine;
#define STAR (engine.have_star ? &engine.star : nullptr)
void add(bool accomplished_609) {
    GameObject *object;
    switch (609) {
""" + branch + r"""
    }
}
int main() {
    for (bool done : {false, true}) for (int mask = 0; mask < 8; ++mask)
    for (float x : {-4.f, 0.f, 4.f}) {
        engine = Recorder{};
        engine.have_a = mask & 1;
        engine.have_b = mask & 2;
        engine.have_star = mask & 4;
        engine.star.pos.x = x;
        add(done);
        int expected = 0;
        if (!done && (engine.have_a || engine.have_b)) {
            bool nearer_b = engine.have_star && x > 0;
            expected = engine.have_a && (!engine.have_b || !nearer_b) ? engine.a.id : engine.b.id;
        }
        assert(engine.added == 1 && !engine.bad_positions);
        assert(engine.blip == expected && engine.hud == expected);
    }
}
""")
