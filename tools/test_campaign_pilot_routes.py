"""Route files may only use what the campaign pilot understands."""
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "port/developer/campaign_pilot.cpp").read_text()
ROUTES = sorted((ROOT / "tools/campaign_pilot").glob("M*.route"))
VERBS = set(re.findall(r'\bis\("([a-z-]+)"\)', SOURCE)) | {"keys-not"}
NO_TARGET = {"wait", "exit", "aided", "unaided"}


def goals(route):
    for number, line in enumerate(route.read_text().splitlines(), 1):
        words = line.split("#")[0].split()
        if words:
            yield number, words[0], [w for w in words[1:] if not re.fullmatch(r"(limit|value)=[\d.]+", w)]


class RouteTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which("cmake"), "needs cmake")
    def test_the_route_table_uses_the_names_of_the_level_archives(self):
        build = (ROOT / "CMakeLists.txt").read_text()
        block = build[build.index("  foreach(route_file IN LISTS RENEGADE_PILOT_ROUTE_FILES)"):]
        block = block[:block.index("endif()\ninclude(")]
        with tempfile.TemporaryDirectory() as directory:
            script = Path(directory) / "routes.cmake"
            script.write_text(
                f'set(RENEGADE_ROOT "{ROOT}")\nset(RENEGADE_GENERATED_INCLUDE "{directory}")\n'
                f'set(RENEGADE_PILOT_ROUTE_FILES "{";".join(map(str, ROUTES))}")\n{block}')
            subprocess.run(["cmake", "-P", str(script)], check=True, capture_output=True, text=True)
            table = (Path(directory) / "campaign_pilot_routes.h").read_text()
        names = re.findall(r'(?m)^\t\{"([^"]+)", R"route\(', table)
        # The tutorial is the one level whose archive is not named Mxx.mix.
        self.assertEqual(names, ["M00_Tutorial.mix" if route.stem == "M00" else f"{route.stem}.mix"
                                 for route in ROUTES])

    def test_every_goal_is_understood(self):
        self.assertTrue(ROUTES)
        for route in ROUTES:
            for number, verb, target in goals(route):
                with self.subTest(route=route.name, line=number):
                    self.assertIn(verb, VERBS)
                    self.assertEqual(bool(target), verb not in NO_TARGET)
                    if verb == "at":
                        self.assertEqual(len([float(value) for value in target]), 3)

    def test_routes_fit_the_goal_table(self):
        most = int(re.search(r"MAX_GOALS = (\d+);", SOURCE)[1])
        for route in ROUTES:
            self.assertLessEqual(len(list(goals(route))), most, route.name)

    def test_the_guide_lists_every_verb(self):
        guide = (ROOT / "tools/campaign_pilot/README.md").read_text()
        for verb in VERBS:
            self.assertRegex(guide, r"(?m)^\|.*`%s\b" % re.escape(verb))

    def test_a_failed_mission_is_restarted_from_its_own_popup(self):
        """M07 fails the mission in the frame the player dies: the death popup never comes."""
        host = (ROOT / "tools/host_a30_definitions/a31_interactive_main.cpp").read_text()
        start = host.index("static bool Restart_Mission_After_Death")
        restart = host[start:host.index("\n}\n", start)]
        for used in ("cGod::Mission_Failed()", "IDD_FAILED_OPTIONS", "IDC_FAILED_OPTION_RESTART",
                     "cGod::Star_Killed()", "IDD_DEATH_OPTIONS", "IDC_DEATH_OPTION_RESTART"):
            self.assertIn(used, restart)
        self.assertRegex(host, r"failed\) && \+\+deaths <= lives")

    def test_m02_boards_the_tank_the_mission_drops(self):
        # Mission02.cpp creates it when the player enters zone 405120.
        route = [(verb, target[0] if target else "") for _, verb, target in
                 goals(ROOT / "tools/campaign_pilot/M02.route")]
        self.assertLess(route.index(("goto", "405120")), route.index(("board", "GDI_Mammoth_Tank_Player")))
        self.assertLess(route.index(("board", "GDI_Mammoth_Tank_Player")), route.index(("goto", "405121")))

    def test_tanks_are_aimed_with_the_crosshair(self):
        # The original view follows the hull there, so turning the view hits nothing.
        look = SOURCE[SOURCE.index("void Pilot::Look_Along("):]
        self.assertLess(look.index("Move_Crosshair(direction)"), look.index("Pad.rx ="))
        self.assertIn("Is_2D_Targeting()", SOURCE)

    def test_a_zone_counts_when_the_game_sees_the_player_in_it(self):
        # In a tank the soldier sits off its middle. The last zone of M13 is
        # thinner than that, and the ending waits until the game reports it.
        goto = SOURCE[SOURCE.index('if (is("goto")) {'):]
        goto = goto[:goto.index("Go_To(floor")]
        self.assertIn("Star->Get_Position(&body)", goto)
        self.assertRegex(goto, r"Overlap_Test\(box, body\) == CollisionMath::INSIDE\) return true")
        self.assertNotIn("Overlap_Test(box, Position)", goto)

    def test_a_won_m11_goes_on_to_the_end_of_the_campaign(self):
        host = (ROOT / "tools/host_a30_definitions/a31_interactive_main.cpp").read_text()
        won = host[host.index('Print("campaign_pilot_mission_won", passed);'):]
        self.assertRegex(won[:300], r'level_mix, "M11\.mix"\)\) \{\s*passed = finish_campaign\(\);')
        finish = host[host.index("const auto finish_campaign"):]
        finish = finish[:finish.index("const auto hand_off_mission")]
        for step in ("CampaignManager::Continue()", "IDD_SCORE_SCREEN", "R_Finale.bik", "MainMenuDialogClass::Get_Instance() != NULL"):
            self.assertIn(step, finish)

    def test_the_search_for_a_way_looks_towards_the_goal_first(self):
        # Spread evenly, the ways of M10 took 21277 and 22566 places; the console stops at 6000.
        search = SOURCE[SOURCE.index("bool Pilot::Search_Step("):]
        search = search[:search.index("\nbool Pilot::Follow_Trail(")]
        self.assertIn("std::pop_heap(Next_Places.begin()", search)
        self.assertRegex(search, r"walked \+ \(goal - stand\)\.Length\(\)")
        self.assertNotIn("Places[Looked]", search)

    def test_an_escort_does_not_wait_for_an_enemy_shots_cannot_reach(self):
        escort = SOURCE[SOURCE.index('if (is("escort")) {'):]
        escort = escort[:escort.index('if (is("with")) {')]
        self.assertRegex(escort, r"const bool busy = [^;]*Now - Spared_Until > 10")
        self.assertIn("Now - Escort_Still > 4", escort)  # and walks up to whoever waits

    def test_a_passenger_steps_aside_when_the_lift_stands_between_floors(self):
        # M09 moves its cars by script; caught at the wall of the shaft they wait for the passenger.
        ride = SOURCE[SOURCE.index('if (is("ride"))'):]
        self.assertRegex(ride[:1100], r"Now - Car_Still > 4 &&[^{]*\{[^}]*Move_Towards\(Car_Place")
        # But never off the platform: Sydney rode on alone and died.
        self.assertRegex(ride[:1100], r"if \(Floor_Under\([^;]*Floor_Under\([^;]*\) Move_Towards\(Car_Place")

    def test_a_lift_with_its_lower_zones_on_top_is_ridden_too(self):
        # M10, power plant: he stood before the open car, and got out when it started.
        ride = SOURCE[SOURCE.index("bool Pilot::Ride_Lift()"):]
        ride = ride[:ride.index("\n}\n")]
        self.assertRegex(ride, r"foot\.Z > std::min\(low\.Center\.Z, high\.Center\.Z\)")
        self.assertRegex(ride, r"foot\.Z < std::max\(low\.Center\.Z, high\.Center\.Z\)")
        reach = SOURCE[SOURCE.index("bool Pilot::Reach_Car("):]
        reach = reach[:reach.index("\n}\n")]
        self.assertRegex(reach, r"const bool waiting = fabsf\(Wanted\.Z - Position\.Z\) > 3[^;]*Overlap_Test\(call,")
        self.assertIn("Flat(Wanted - middle) > edge && !waiting", reach)

    def test_he_goes_straight_into_a_revolving_door(self):
        # M10, refinery: 0.4 m beside the middle he stood at the jambs until a teleport.
        gate = SOURCE[SOURCE.index("bool Pilot::Pass_Gate("):]
        self.assertIn("return Line_Up(lift, low.Center);", gate[:gate.index("\n}\n")])
        line = SOURCE[SOURCE.index("bool Pilot::Line_Up("):]
        line = line[:line.index("\n}\n")]
        self.assertRegex(line, r"straight = beside < 0\.12f;\s*Move_Towards\(straight \? middle : before")
        self.assertIn("Now - Line_Begin > 6", line)  # never for good

    def test_a_useless_shot_is_not_tried_again_from_the_same_place(self):
        # Two visceroids behind the rim of their pen took turns for 220 seconds.
        self.assertIn("std::map<int, Spare> Spares", SOURCE)
        spared = SOURCE[SOURCE.index("bool Pilot::Spared(int id)"):]
        spared = spared[:spared.index("\n}\n")]
        self.assertIn("(Position - spare->second.from).Length() < 1", spared)
        self.assertIn("(Where(object) - spare->second.at).Length() < 1", spared)

    def test_m11_meets_the_new_guards_before_sydney_is_led_out(self):
        # Mission11.cpp creates them at these places when she is freed.
        route = [(verb, " ".join(target)) for _, verb, target in goals(ROOT / "tools/campaign_pilot/M11.route")]
        free = route.index(("until-objective", "14"))
        led = next(i for i, (verb, _) in enumerate(route) if verb == "escort")
        between = [target for verb, target in route[free:led] if verb == "at"]
        for guard in range(100662, 100668):  # M11_PowerCore_StealthSoldier_Group2_JDG
            self.assertLess(route.index(("kill", str(guard))), free)
        for x, y, z in ((-0.7, 20.6, -34.2), (9.5, 28.2, -39.5), (-1.2, 31.7, -39.5)):
            near = [t for t in between if abs(float(t.split()[0]) - x) < 3 and abs(float(t.split()[1]) - y) < 3 and
                    abs(float(t.split()[2]) - z) < 1]
            self.assertTrue(near, (x, y, z))


class LiftBoardingTests(unittest.TestCase):
    def test_optional_pickup_cannot_redirect_a_jump_out_of_the_lift(self):
        start = SOURCE.index('if (Fighting || Ride ||', SOURCE.index('bool Pilot::Collect()'))
        stop = SOURCE.index('ScriptableGameObj *object', start)
        program = r'''
#include <cassert>
#include <cstring>
struct PathClass { enum { ACTION_NONE }; };
struct Player { bool Is_On_Ladder() { return false; } };
bool On_Tiberium() { return false; }
bool may_collect(const char *verb) {
    Player player, *Star = &player;
    bool Fighting = false, Ride = false;
    int Path_Action = PathClass::ACTION_NONE;
    float Now = 10, Target_Seen = 0;
    @GUARD@
    return true;
}
int main() {
    assert(!may_collect("jump"));
    assert(!may_collect("ride"));
    assert(!may_collect("escort"));
    assert(may_collect("goto"));
    assert(may_collect("wait"));
}
'''
        with tempfile.TemporaryDirectory() as directory:
            binary = Path(directory) / 'collect'
            subprocess.run(['c++', '-std=c++17', '-x', 'c++', '-', '-o', str(binary)],
                           check=True, input=program.replace('@GUARD@', SOURCE[start:stop]), text=True)
            subprocess.run([str(binary)], check=True)

    def test_only_a_reached_boarding_point_can_advance_during_lift_steering(self):
        start = SOURCE.index('static bool At_Boarding_Point(')
        stop = SOURCE.index('void Pilot::Think()', start)
        program = r'''
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
struct Vector3 {
    float X, Y, Z;
    Vector3 operator-(Vector3 v) const { return {X-v.X, Y-v.Y, Z-v.Z}; }
};
float Flat(Vector3 v) { return std::hypot(v.X, v.Y); }
struct Goal { const char *verb, *target; float value; };
@PREDICATE@
int main() {
    const Goal ride{"ride", "-9.8", 0}, point{"at", "1 2 0", 0.8f};
    const Goal jump{"jump", "1 2 0", 0.8f};
    const Vector3 deck{1.2f, 2, 0.1f};
    assert(At_Boarding_Point(point, ride, deck));
    assert(At_Boarding_Point(jump, ride, deck));
    assert(!At_Boarding_Point(point, ride, {1, 2, -9.8f}));
    assert(!At_Boarding_Point(jump, ride, {1, 2, 1}));
    assert(!At_Boarding_Point(point, ride, {2, 2, 0}));
    assert(!At_Boarding_Point(point, jump, deck));
    assert(!At_Boarding_Point({"goto", "1 2 0", 1}, ride, deck));
    assert(!At_Boarding_Point({"jump", "1 2", 1}, ride, deck));
}
'''
        with tempfile.TemporaryDirectory() as directory:
            binary = Path(directory) / 'boarding'
            subprocess.run(['c++', '-std=c++17', '-fsanitize=address,undefined',
                            '-x', 'c++', '-', '-o', str(binary)], check=True,
                           input=program.replace('@PREDICATE@', SOURCE[start:stop]), text=True)
            subprocess.run([str(binary)], check=True)


class EscortOutcomeTests(unittest.TestCase):
    def test_missing_escort_does_not_advance_the_route(self):
        start = SOURCE.index('if (is("take") && !object && Goal_Object)')
        stop = SOURCE.index('const Vector3 at = Where(object);', start)
        fragment = SOURCE[start:stop]
        program = r'''
#include <cassert>
#include <cstring>
struct Object {
    bool pending = false;
    float health = 10;
    bool Is_Delete_Pending() { return pending; }
    Object *As_DamageableGameObj() { return this; }
    Object *Get_Defense_Object() { return this; }
    float Get_Health() { return health; }
};
using ScriptableGameObj = Object;
static Object *zone;
struct GameObjManager { static Object *Find_ScriptableGameObj(int) { return zone; } };
static unsigned logs;
void Log(const char *, const char *) { ++logs; }
static bool Escort_Unavailable_Logged;
bool Work(const char *verb, Object *object, bool Goal_Object = false, float Now = 2) {
    struct { const char *target = "100644"; float value = 7; } goal;
    const float Goal_Start = 0;
    const auto is = [verb](const char *name) { return !strcmp(verb, name); };
@FRAGMENT@
        return false;
    }
    return false;
}
int main() {
    Object live, dead, pending, marker;
    dead.health = 0; pending.pending = true;
    for (Object *target : {static_cast<Object *>(nullptr), &dead, &pending}) {
        Escort_Unavailable_Logged = false; logs = 0;
        for (Object *place : {&marker, static_cast<Object *>(nullptr)}) {
            zone = place;
            assert(!Work("escort", target));
            assert(!Work("escort", target));
        }
        assert(logs == 1);
    }
    zone = nullptr;
    assert(Work("escort", &live));
    zone = &marker;
    assert(!Work("escort", &live));
    assert(Work("goto", nullptr));
    assert(!Work("goto", nullptr, false, 0.5f));
    assert(Work("take", nullptr, true, 0));
}
'''
        program = '#include <initializer_list>\n' + program.replace('@FRAGMENT@', fragment)
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / 'escort.cpp'
            source.write_text(program)
            binary = Path(directory) / 'escort'
            subprocess.run(['c++', '-std=c++17', '-Wall', '-Wextra',
                            '-fsanitize=address,undefined', str(source), '-o', str(binary)],
                           check=True, capture_output=True)
            subprocess.run([str(binary)], check=True, capture_output=True)


if __name__ == "__main__":
    unittest.main()
