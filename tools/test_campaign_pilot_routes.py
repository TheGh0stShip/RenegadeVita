"""Route files may only use what the campaign pilot understands."""
import contextlib
import io
import os
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from tools import run_campaign_pilot

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "port/developer/campaign_pilot.cpp").read_text()
ROUTES = sorted((ROOT / "tools/campaign_pilot").glob("M*.route"))
VERBS = set(re.findall(r'\bis\("([a-z-]+)"\)', SOURCE)) | {"keys-not"}
NO_TARGET = {"wait", "exit", "aided", "unaided"}


def route_steps(route):
    for number, line in enumerate(route.read_text().splitlines(), 1):
        words = line.partition("#")[0].split()
        if words:
            yield number, words


def goals(route):
    for number, words in route_steps(route):
        yield number, words[0], [w for w in words[1:] if w not in ("direct", "no-pickups") and not re.fullmatch(r"(limit|value|lane)=-?[\d.]+", w)]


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

    def test_containment_door_skips_only_optional_detours(self):
        route = ROOT / "tools/campaign_pilot/M09.route"
        steps = [words for _, words in route_steps(route)]
        self.assertEqual([i for i, words in enumerate(steps, 1) if "no-pickups" in words], [11])
        self.assertEqual(steps[9][:2], ["take", "1202456"])
        self.assertEqual(steps[10], ["goto", "2000458", "no-pickups"])
        self.assertEqual(steps[11], ["goto", "2000037"])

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

    def test_m01_beach_checkpoint_waits_for_the_original_pending_objective(self):
        route = ROOT / "tools/campaign_pilot/checkpoints/M01-beach.route"
        self.assertEqual([(verb, target) for _, verb, target in goals(route)],
                         [("goto", ["116380"]), ("until-objective-pending", ["106"])])
        scripts = ROOT / "staging/scripts"
        header = (scripts / "mission1.h").read_text(encoding="latin1")
        source = (scripts / "Mission01.cpp").read_text(encoding="latin1")
        self.assertRegex(header, r"#define\s+M01_PRISONER_OBJECTIVE_JDG\s+106\b")
        self.assertRegex(source, r"DECLARE_SCRIPT\(M01_Announce_First_ObjectiveZone_JDG, [^\n]*//116380")
        intro = source.split("if (action_id == missionIntro)", 1)[1].split("escKeyConv =", 1)[0]
        self.assertIn("Add_Objective( M01_PRISONER_OBJECTIVE_JDG, OBJECTIVE_TYPE_PRIMARY, "
                      "OBJECTIVE_STATUS_PENDING", intro)

    def test_m03_beach_checkpoint_uses_the_intro_objective(self):
        route = ROOT / "tools/campaign_pilot/checkpoints/M03-beach.route"
        self.assertEqual([(verb, target) for _, verb, target in goals(route)],
                         [("until-objective-pending", ["1000"])])
        source = (ROOT / "staging/scripts/Mission03.cpp").read_text(encoding="latin1")
        # The previous version of the same event is still present in a block comment.
        source = re.sub(r"/\*.*?\*/|//[^\n]*", "", source, flags=re.S)
        intro = source.split("DECLARE_SCRIPT(M03_Intro_Substitute,", 1)[1].split("DECLARE_SCRIPT(", 1)[0]
        self.assertRegex(intro, r"if\s*\(action_id == 100001\)\s*\{\s*"
                                r"Commands->Send_Custom_Event\(obj, target, 300, 3, 0\);")
        self.assertIn("case 3: Add_Mission_Objective(type + 700);", source)
        controller = source.split("void Add_Mission_Objective(int id)", 1)[1]
        self.assertRegex(controller, r"case 1000:\s*\{\s*Commands->Add_Objective\(id, "
                                     r"OBJECTIVE_TYPE_PRIMARY, OBJECTIVE_STATUS_PENDING,")

    def test_m01_passes_the_farm_truck_before_resuming_pickups(self):
        route = (ROOT / "tools/campaign_pilot/M01.route").read_text().splitlines()
        steps = [row.partition("#")[0].split() for row in route if row.partition("#")[0].strip()]
        self.assertEqual(steps[0][:4], ["at", "-41.8", "136.8", "1.6"])
        self.assertEqual(steps[1][:4], ["at", "-40.2", "190.3", "0.2"])
        self.assertIn("direct", steps[1])
        self.assertNotIn("direct", steps[2])

    def test_m01_descends_past_the_ledge_before_resuming_pickups(self):
        route = (ROOT / "tools/campaign_pilot/M01.route").read_text().splitlines()
        steps = [row.partition("#")[0].split() for row in route if row.partition("#")[0].strip()]
        self.assertEqual([row[:4] for row in steps[2:6]], [
            ["at", "-159.5", "432.4", "28.8"], ["at", "-174.9", "446.5", "28.5"],
            ["at", "-160.4", "471.6", "20.4"], ["at", "-149.6", "499.5", "10.0"]])
        self.assertTrue(all("direct" in row for row in steps[3:6]))
        self.assertEqual(steps[6][:4], ["at", "-228.3", "485.0", "4.0"])
        self.assertEqual(steps[7][:4], ["at", "-273.7", "480.3", "21.7"])
        self.assertIn("direct", steps[7])
        self.assertEqual(steps[8][:2], ["use", "107809"])
        self.assertNotIn("direct", steps[8])

    def test_m02_boards_the_tank_the_mission_drops(self):
        # Mission02.cpp creates it when the player enters zone 405120.
        route = [(verb, target[0] if target else "") for _, verb, target in
                 goals(ROOT / "tools/campaign_pilot/M02.route")]
        self.assertLess(route.index(("goto", "405120")), route.index(("board", "GDI_Mammoth_Tank_Player")))
        self.assertLess(route.index(("board", "GDI_Mammoth_Tank_Player")), route.index(("goto", "405121")))

    def test_m02_waits_for_the_dam_script_to_give_key_six(self):
        route = (ROOT / "tools/campaign_pilot/M02.route").read_text().splitlines()
        route = [line.split("#")[0].strip() for line in route if line.split("#")[0].strip()]
        self.assertEqual(route[0], "keys-not 1 6")
        at = route.index("until-objective-pending 203 limit=45 direct")
        self.assertEqual(route[at + 1:at + 8], [
            "goto 405118 limit=90 direct", "goto 400270 limit=150 direct",
            "goto 401054 limit=150 direct", "at 1000.1 901.3 -0.4 value=1.5 limit=40 direct",
            "disable 1111116 value=203 limit=30 direct", "take-key 1111116 value=6 limit=5 direct",
            "at 1002 886 0.3 value=1.4 limit=26 direct"])

    def test_m02_takes_the_lower_passage_and_preserves_the_upper_dam_probe(self):
        base = ROOT / "tools/campaign_pilot"
        def planned(path):
            return [(verb, target) for _, verb, target in goals(path) if verb != "keys-not"]
        main = planned(base / "M02.route")
        probe = planned(base / "checkpoints/M02-dam.route")
        # Keep the original walking probe and its existing checkpoint numbers.
        self.assertEqual(main[15:21], [
            ("goto", ["400501"]), ("board", ["Nod_Light_Tank_Player"]),
            ("goto", ["400269"]), ("goto", ["401982"]), ("exit", []),
            ("until-objective-pending", ["203"])])
        self.assertEqual(probe[:25], main[:16] + main[17:19] + main[20:27])
        self.assertEqual(probe[25:], [("goto", ["405116"]), ("goto", ["405117"])])
        self.assertTrue(set(("goto", v) for v in ("405116", "405117")).isdisjoint(
            (verb, target[0]) for verb, target in main if target))
        self.assertEqual(main[37:43], [
            ("goto", ["400272"]), ("goto", ["400273"]), ("kill", ["400199"]),
            ("kill", ["1153846"]), ("until-objective-done", ["202"]), ("goto", ["400274"])])
        self.assertEqual(main[46:49], [("at", ["1063.9", "903.3", "-1.7"]),
                                       ("at", ["1062.8", "906.6", "34.3"]), ("goto", ["400192"])])

    def test_direct_walk_checks_a_matching_lift_before_exploring_a_different_floor(self):
        # On M02 a missing path at the dam used to visit 3,400 places on the
        # upper floor before taking the lift to the lower call zone.
        walk = SOURCE.split("bool Pilot::Go_To(", 1)[1].split("\n}\n", 1)[0]
        fallback = walk.split('Log("path_failed ', 1)[1].split("Explore(goal)", 1)[0]
        self.assertRegex(fallback, r"!Ride && Keep_Course\(\) && Now >= Lift_Pause && fabsf\(gap.Z\) > 3 &&"
                                   r"\s+Flat\(gap\) < 5 && Board_Lift\(Position, goal\)\) return false;")
        lift = SOURCE.split("bool Pilot::Board_Lift(", 1)[1].split("\n}\n", 1)[0]
        self.assertIn("(up ? low : high).Center - from", lift)
        self.assertIn("(up ? high : low).Center - to", lift)
        self.assertIn("if (!best) return false;", lift)

    def test_m05_follows_the_western_road_from_the_bridge_and_enters_the_inn(self):
        route = ROOT / "tools/campaign_pilot/M05.route"
        marks = [(verb, target[0]) for _, verb, target in goals(route)
                 if verb in ("goto", "use", "until-objective-done")]
        start = marks.index(("goto", "100027"))
        self.assertEqual(marks[start:marks.index(("until-objective-done", "502")) + 1],
                         [("goto", zone) for zone in ("100027", "100132", "101228", "100132",
                                                     "100032", "100039", "100741", "100174",
                                                     "100082", "100046", "100669", "100673", "100045")]
                         + [("use", "100004"), ("until-objective-done", "502")])

    def test_dam_exit_follows_the_tunnel_to_the_rooftop(self):
        route = (ROOT / "tools/campaign_pilot/M02.route").read_text().splitlines()
        marks = [line.split("#")[0].strip() for line in route if line.split("#")[0].strip()]
        index = marks.index("goto 401080 limit=200")
        self.assertEqual(marks[index + 1:index + 3], [
            "goto 401102 limit=300 direct", "goto 400193 limit=300 direct"])

    def test_m03_valley_and_final_tunnel_skip_pickup_detours(self):
        steps = [row for _, row in route_steps(ROOT / "tools/campaign_pilot/M03.route")]
        start = next(i for i, step in enumerate(steps) if step[:2] == ["goto", "1100000"])
        bend = steps[start + 1:start + 4]
        self.assertEqual([step[:4] for step in bend], [
            ["at", "-25.0", "-34.0", "10.1"], ["at", "-17.0", "-20.7", "10.0"],
            ["jump", "-9.2", "-19.9", "10.2"]])
        for step in bend:
            self.assertIn("direct", step)
        self.assertEqual(steps[-1][:2], ["goto", "2000817"])
        self.assertIn("direct", steps[-1])

    def test_m03_takes_the_open_road_after_the_shore_cannon(self):
        steps = [row for _, row in route_steps(ROOT / "tools/campaign_pilot/M03.route")]
        rim = next(i for i, step in enumerate(steps) if step[:2] == ["at", "33.0"])
        self.assertIn("direct", steps[rim])
        self.assertEqual([step[:2] for step in steps[rim + 1:rim + 6]], [
            ["kill", "1100002"], ["kill", "300059"], ["until-secondary-final", "1004"],
            ["goto", "1144628"], ["goto", "1100005"]])
        self.assertIn("direct", steps[rim + 4])
        # The first old destination is in Tiberium. The second can already be gone.
        self.assertFalse(any(step[0] == "goto" and step[1] in ("1144625", "1100014")
                             for step in steps))

    def test_m06_confirms_the_war_room_card_before_pathfinding_to_the_lab(self):
        script = (ROOT / "staging/scripts/Mission06.cpp").read_text(encoding="latin1")
        computer = script.split("DECLARE_SCRIPT(M06_WarRoom_Computer,", 1)[1].split("DECLARE_SCRIPT(", 1)[0]
        self.assertIn('Create_Object ("Level_03_Keycard"', computer)
        steps = [words for _, words in route_steps(ROOT / "tools/campaign_pilot/M06.route")]
        computer_index = next(i for i, row in enumerate(steps) if row[:2] == ["use", "101546"])
        # While the dialogue plays the original pickup often succeeds on its own.
        # The objective alone does not mean the player can open the lower door.
        after = steps[computer_index + 1:]
        self.assertEqual(after[0][:4], ["at", "35.3", "16.4", "13.4"])
        self.assertEqual(after[1][:2], ["until-objective", "603"])
        self.assertEqual(after[2], ["take-key", "Level_03_Keycard", "value=3", "limit=60", "direct"])
        self.assertEqual(after[3][:4], ["at", "43.8", "31.8", "-9.0"])
        self.assertIn("direct", after[3])
        self.assertEqual(after[4][:2], ["goto", "101011"])
        self.assertNotIn("direct", after[4])

    def test_m06_stays_on_the_stairs_and_visits_every_escort_zone_in_order(self):
        steps = [row for _, row in route_steps(ROOT / "tools/campaign_pilot/M06.route")]
        library = next(i for i, row in enumerate(steps) if row[:2] == ["goto", "101362"])
        self.assertEqual(steps[library + 1][:4], ["at", "13.6", "-20.9", "0.0"])
        self.assertEqual(steps[library + 2][:2], ["goto", "101373"])
        self.assertTrue(all("direct" in row for row in steps[library:library + 3]))
        start = next(i for i, row in enumerate(steps) if row[:2] == ["until-objective", "611"])
        escort = [row for row in steps[start + 1:] if row[0] == "goto"]
        self.assertEqual([row[1] for row in escort],
                         "101568 101570 101572 101574 101576 101578 101580 101324 101583 "
                         "101585 101390 101389 108285".split())
        self.assertEqual([row[1] for row in escort if "direct" in row], ["101572", "101574"])

    def test_m07_covers_the_evacuation_site_before_waiting_for_703(self):
        route = [(verb, target[0] if target else "") for _, verb, target in
                 goals(ROOT / "tools/campaign_pilot/M07.route")]
        at = route.index(("until-objective-done", "702"))
        self.assertEqual(route[at + 1:at + 3], [("goto", "100910"), ("until-objective", "703")])

    def test_m08_follows_the_cliff_road_until_the_research_gate(self):
        steps = [row for _, row in route_steps(ROOT / "tools/campaign_pilot/M08.route")]
        start = steps.index(["goto", "109604", "direct"])
        road = steps[start:start + 6]
        self.assertEqual([row[:2] for row in road], [["goto", zone] for zone in
                         ("109604", "109610", "100361", "109613", "109616", "100008")])
        self.assertTrue(all("direct" in row for row in road))
        self.assertIn("limit=300", road[-1])
        self.assertEqual(steps[start + 6], ["until-objective", "803", "limit=60"])

    def test_m03_and_m04_require_a_granted_key_even_after_the_pickup_disappears(self):
        for mission, cards in (("M03", ["Level_01_Keycard"]),
                               ("M04", [f"M04_L0{i}_Keycard" for i in (1, 2, 3)])):
            lines = (ROOT / f"tools/campaign_pilot/{mission}.route").read_text().splitlines()
            expected = [f"take-key {card} value={i} limit=120" for i, card in enumerate(cards, 1)]
            if mission == "M04":
                expected[0] += " direct"
            self.assertEqual([line for line in lines if "_Keycard " in line], expected)

    def test_m04_keeps_the_prisoner_conversation_on_the_cell_deck(self):
        steps = [row for _, row in route_steps(ROOT / "tools/campaign_pilot/M04.route")]
        first = next(i for i, step in enumerate(steps) if step[:2] == ["goto", "101034"])
        self.assertEqual([(s[0], s[1], s[-1]) for s in steps[first:first + 5]], [
            ("goto", "101034", "direct"), ("until-objective", "110", "direct"),
            ("kill", "100399", "direct"), ("take-key", "M04_L01_Keycard", "direct"),
            ("goto", "101146", "direct")])

    def test_m04_port_landing_cannot_complete_from_the_deck_below(self):
        steps = [row for _, row in route_steps(ROOT / "tools/campaign_pilot/M04.route")]
        start = next(i for i, step in enumerate(steps) if step[:2] == ["until-objective-done", "400"])
        climb = steps[start + 1:start + 5]
        self.assertTrue(all(step[0] == "at" and step[-1] == "direct" for step in climb))
        self.assertEqual([step[1:3] for step in climb], [
            ["11.5", "78.0"], ["11.5", "82.8"], ["-11.5", "77.5"], ["-11.5", "83.2"]])
        # Go_To allows nearly three metres of vertical separation.
        port_height = float(climb[2][3])
        self.assertGreater(port_height - 3.0, 3.0)
        self.assertLess(abs(port_height - 6.0), 1.0)

    def test_m05_enters_hotwires_house_through_the_open_side(self):
        steps = [row for _, row in route_steps(ROOT / "tools/campaign_pilot/M05.route")]
        door = next(i for i, step in enumerate(steps) if step[:2] == ["goto", "107478"])
        approach = steps[door - 2:door]
        self.assertTrue(all(step[0] == "at" and step[-1] == "direct" for step in approach))
        self.assertEqual([step[1:4] for step in approach], [
            ["-553.1", "-86.52", "14.6"], ["-555.1", "-86.52", "14.6"]])
        self.assertEqual(steps[door][-1], "direct")
        self.assertEqual(steps[door + 1][:2], ["until-objective-done", "503"])
        # Ignore optional detours at both sides of the doorway, including
        # the wait for Hotwire, then resume normal collection on the road.
        self.assertTrue(all(row[-1] == "direct" for row in steps[door - 5:door - 3]))
        self.assertEqual([row[:2] for row in steps[door + 2:door + 5]],
                         [["goto", "107478"], ["at", "-553.0"], ["at", "-548.0"]])
        self.assertTrue(all(row[-1] == "direct" for row in steps[door + 1:door + 5]))
        self.assertEqual(steps[door + 5][:2], ["goto", "100007"])
        self.assertNotIn("direct", steps[door + 5])

    def test_only_optional_m03_waits_accept_a_terminal_failure(self):
        waits = {int(args[0]): verb for _, verb, args in
                 goals(ROOT / "tools/campaign_pilot/M03.route") if verb.startswith("until-") and
                 args and args[0].isdecimal()}
        for objective in (1001, 1002, 1004):
            self.assertEqual(waits[objective], "until-secondary-final")
        self.assertEqual(waits[1008], "until-objective-done")
        self.assertEqual(waits[1010], "until-objective")

    def test_m04_uses_the_upper_entrance_and_holds_the_rally_zone(self):
        route = (ROOT / "tools/campaign_pilot/M04.route").read_text().splitlines()
        actions = [line.partition("#")[0].strip() for line in route if line.partition("#")[0].strip()]
        self.assertEqual([line for line in actions if line.startswith("enter-for ")],
                         ["enter-for 100429 value=300 limit=400", "enter-for 100425 value=200 limit=500"])
        self.assertEqual(actions[-7:], [
            "goto 101131 limit=400 direct", "until-present GDI_Prisoner_v2b limit=120",
            "use GDI_Prisoner_v2b limit=240", "with GDI_Prisoner_v2b value=8 limit=240",
            "goto 101194 limit=240", "at -9.0 2.0 -9.0 value=2 limit=120",
            "rally GDI_Prisoner_v2b value=101194 limit=600 direct"])

    def test_rally_returns_to_a_live_zone_and_waits_for_both_participants(self):
        from tools.test_campaign_and_round_binding import run_cpp
        start = SOURCE.index('if (is("rally")) {')
        stop = SOURCE.index('if (is("with")) {', start)
        enter = SOURCE.index('if (is("enter-for")) {')
        end = SOURCE.index('if (is("take-key")) {', enter)
        run_cpp(r"""
#include <cassert>
#include <cstring>
struct Vector3 { float Z = 0; bool inside = false; } Position;
struct OBBoxClass {};
namespace CollisionMath {
    enum { OUTSIDE, INSIDE };
    int Overlap_Test(const OBBoxClass &, Vector3 v) { return v.inside ? INSIDE : OUTSIDE; }
}
struct Object {
    bool pending = false, zone = true, actor = true;
    Vector3 position;
    int Get_ID() { return 1; }
    void Get_Position(Vector3 *v) { *v = position; }
    bool Is_Delete_Pending() { return pending; }
    Object *As_ScriptZoneGameObj() { return zone ? this : nullptr; }
    Object *As_DamageableGameObj() { return actor ? this : nullptr; }
    OBBoxClass Get_Bounding_Box() { return {}; }
} player, companion, marker;
using ScriptableGameObj = Object;
using ScriptZoneGameObj = Object;
Object *Star = &player, *place = &marker;
struct GameObjManager {
    static Object *Find_ScriptableGameObj(int id) { return id == 101194 ? place : nullptr; }
};
struct Goal { const char *target; float value; };
bool announced = false;
bool Objective_Goal_Met(const Goal &) { return announced; }
Vector3 Where(Object *actor) { return actor->position; }
Object *destination;
Object *Zone_Floor(Object *z, float) { return z; }
void Go_To(Object *z, float) { destination = z; }
int logs;
void Log(const char *, ...) { ++logs; }
bool work(const char *verb, Object *object, float value = 101194, float Now = 2) {
    Goal goal{"100429", value};
    float Goal_Start = 0;
    auto is = [=](const char *name) { return !strcmp(verb, name); };
""" + SOURCE[enter:end] + SOURCE[start:stop] + r"""
    return false;
}
int main() {
    assert(!work("enter-for", nullptr));
    assert(!work("enter-for", &marker) && destination == &marker);
    announced = true;
    assert(!work("enter-for", &marker));
    assert(!work("enter-for", nullptr, 300, 0.5f));
    assert(work("enter-for", nullptr, 300));
    marker.pending = true;
    assert(work("enter-for", &marker, 300));
    assert(!work("rally", &companion));
    marker.pending = false;
    marker.zone = false;
    assert(!work("rally", &companion));
    marker.zone = true;
    place = nullptr;
    assert(!work("rally", &companion));
    place = &marker;
    assert(!work("rally", &companion, 101194.5f));
    assert(!work("rally", &companion, -1));
    assert(!work("rally", &companion, 1e30f));
    destination = nullptr;
    assert(!work("rally", &companion) && destination == &marker);
    destination = nullptr;
    player.position.inside = true;
    assert(!work("rally", &companion) && destination == nullptr);
    player.position.inside = false;
    companion.position.inside = true;
    assert(!work("rally", &companion) && destination == &marker);
    player.position.inside = true;
    companion.actor = false;
    assert(!work("rally", &companion));
    companion.actor = true;
    assert(logs == 2);
    assert(work("rally", &companion) && logs == 3);
}
""")

    def test_m04_contact_logs_do_not_complete_sibling_or_future_goals(self):
        from tools.test_campaign_and_round_binding import run_cpp
        start = SOURCE.index("void Pilot::Observe_Zone(")
        stop = SOURCE.index("\n}", start) + 2
        run_cpp(r"""
#include <cassert>
#include <cstdio>
#include <cstring>
#include <strings.h>
#define stricmp strcasecmp
struct TimeManager { static float Get_Total_Seconds() { return 1; } };
int contacts, entries;
void Say(const char *format, ...) {
    if (strstr(format, "zone_contact ")) ++contacts;
    else if (strstr(format, "zone_enter ")) ++entries;
    else assert(false);
}
struct Pilot {
    struct Goal { const char *verb, *target; };
    Goal Goals[2] = {{"goto", "101131"}, {"goto", "101194"}};
    bool Blocked = false, Goal_Open = true, Zone_Entered[2] = {};
    int Current = 0, Zone_Overlap = -1;
    unsigned Zone_Contacts = 0;
    const char *Mission = "M04.mix";
    bool Out_Of_Goals() const { return Current >= 2; }
    void Observe_Zone(int, int, float, float, float);
};
""" + SOURCE[start:stop] + r"""
int main() {
    Pilot p;
    p.Observe_Zone(101137, 31, 0, 0, 0);
    p.Observe_Zone(101194, 31, 0, 0, 0);
    assert(contacts == 2 && !entries && !p.Zone_Entered[0] && !p.Zone_Entered[1]);
    p.Mission = "M03.mix";
    p.Observe_Zone(100428, 31, 0, 0, 0);
    assert(contacts == 2);
    p.Mission = "M04.mix";
    for (int i = 0; i < 100; ++i) p.Observe_Zone(101129, 31, 0, 0, 0);
    assert(contacts == 64 && !entries);
    p.Zone_Overlap = 0;
    p.Current = 1;
    p.Observe_Zone(101131, 31, 0, 0, 0);
    p.Observe_Zone(101131, 31, 0, 0, 0);
    assert(contacts == 64 && entries == 1 && p.Zone_Entered[0] && !p.Zone_Entered[1]);
    p.Observe_Zone(101194, 31, 0, 0, 0);
    assert(entries == 2 && p.Zone_Entered[1]);
}
""")

    def test_completed_objective_cancels_only_its_active_recovery(self):
        from tools.test_campaign_and_round_binding import run_cpp
        start = SOURCE.index('static bool Objective_Goal_Met(')
        query = SOURCE[start:SOURCE.index('\n}', start) + 2]
        start = SOURCE.index('if (Now < Detour_Until && Objective_Goal_Met(goal))')
        end = SOURCE.index('if (!boarded && Now < Detour_Until)', start)
        self.assertLess(end, SOURCE.index('const bool done = boarded || Work(goal);', end))
        run_cpp(r"""
#include <cassert>
#include <cstdlib>
#include <cstring>
struct Objective { int ID, Status, Type; } current;
struct ObjectiveManager {
    enum { STATUS_IS_PENDING, STATUS_ACCOMPLISHED, STATUS_FAILED, STATUS_HIDDEN };
    enum { TYPE_PRIMARY = 1, TYPE_SECONDARY, TYPE_TERTIARY };
    static int Get_Objective_Count() { return 2; }
    static Objective *Get_Objective(int i) { return i ? &current : nullptr; }
};
struct Goal { const char *verb, *target; float value; };
""" + query + r"""
int drops;
float Now = 114.95f, Detour_Until = 121.30f;
void Drop_Path() { ++drops; }
void sample(const Goal &goal) {
""" + SOURCE[start:end] + r"""
}
int main() {
    const Goal terminal{"disable", "1111116", 203};
    current = {203, ObjectiveManager::STATUS_IS_PENDING, ObjectiveManager::TYPE_PRIMARY};
    const Goal entrance{"enter-for", "100429", 203};
    assert(Objective_Goal_Met(entrance));
    assert(!Objective_Goal_Met({"enter-for", "100429", 300}));
    sample(terminal);
    assert(Objective_Goal_Met({"until-objective-pending", "203", 0}));
    current.Status = ObjectiveManager::STATUS_FAILED;
    assert(!Objective_Goal_Met(entrance));
    sample(terminal);
    assert(Objective_Goal_Met({"until-objective", "203", 0}));
    assert(!Objective_Goal_Met({"until-objective-done", "203", 0}));
    current.Status = ObjectiveManager::STATUS_ACCOMPLISHED;
    assert(Objective_Goal_Met(entrance));
    sample({"disable", "1111116", 203.5f});
    sample({"until-objective-done", "201", 0});
    sample({"until-objective-pending", "203", 0});
    sample({"goto", "203", 203});
    assert(!drops && Detour_Until > Now);
    sample(terminal);
    sample(terminal);
    assert(drops == 1 && Detour_Until < Now);
    assert(Objective_Goal_Met({"until-objective-done", "203", 0}));
    const Goal optional{"until-secondary-final", "1004", 0};
    int status = -1;
    current = {1004, ObjectiveManager::STATUS_FAILED, ObjectiveManager::TYPE_PRIMARY};
    assert(!Objective_Goal_Met(optional, &status));
    current.Type = ObjectiveManager::TYPE_TERTIARY;
    assert(!Objective_Goal_Met(optional, &status));
    current.Type = ObjectiveManager::TYPE_SECONDARY;
    assert(!Objective_Goal_Met({"until-secondary-final", "1001", 0}));
    assert(!Objective_Goal_Met({"until-objective-done", "1004", 0}));
    assert(Objective_Goal_Met(optional, &status) && status == ObjectiveManager::STATUS_FAILED);
    current.Status = ObjectiveManager::STATUS_IS_PENDING;
    assert(!Objective_Goal_Met(optional, &status));
    current.Status = ObjectiveManager::STATUS_HIDDEN;
    assert(!Objective_Goal_Met(optional, &status));
    current.Status = ObjectiveManager::STATUS_ACCOMPLISHED;
    assert(Objective_Goal_Met(optional, &status) && status == ObjectiveManager::STATUS_ACCOMPLISHED);
    current.Type = ObjectiveManager::TYPE_PRIMARY;
    assert(!Objective_Goal_Met(optional, &status));
}
""")

    def test_disable_requires_the_accomplished_objective(self):
        from tools.test_campaign_and_round_binding import run_cpp
        start = SOURCE.index('if (is("disable")) {')
        run_cpp(r"""
#include <cassert>
#include <cstring>
struct Objective { int ID, Status; } current;
struct ObjectiveManager {
    enum { STATUS_IS_PENDING, STATUS_ACCOMPLISHED, STATUS_FAILED };
    static int Get_Objective_Count() { return 2; }
    static Objective *Get_Objective(int i) { return i ? &current : nullptr; }
};
struct Terminal {
    bool removed;
    bool Is_Delete_Pending() { return removed; }
    int Get_ID() { return 1111116; }
};
int Victim_ID;
bool check(float value, Terminal *object) {
    struct { float value; } goal{value};
    auto is = [](const char *name) { return !strcmp(name, "disable"); };
""" + SOURCE[start:SOURCE.index('if (is("kill"))', start)] + r"""
    return false;
}
int main() {
    Terminal live{false}, removed{true};
    current = {203, ObjectiveManager::STATUS_IS_PENDING};
    assert(!check(203, &live) && Victim_ID == 1111116);
    assert(!check(203, &removed) && !Victim_ID);
    assert(!check(203, nullptr) && !Victim_ID);
    current.Status = ObjectiveManager::STATUS_FAILED;
    assert(!check(203, &live) && !Victim_ID);
    current.Status = ObjectiveManager::STATUS_ACCOMPLISHED;
    assert(!check(201, &live) && !check(203.5f, &live));
    assert(check(203, &live) && check(203, nullptr) && !Victim_ID);
}
""")

    def test_m02_rooftop_key_and_lift_order(self):
        route = (ROOT / "tools/campaign_pilot/M02.route").read_text().splitlines()
        route = [line.split("#")[0].strip() for line in route if line.split("#")[0].strip()]
        self.assertIn("1", route[0].split()[1:])
        self.assertEqual(route[0].split()[0], "keys-not")
        at = route.index("goto 400193 limit=300 direct")
        self.assertEqual(route[at + 1:at + 9], [
            "until-objective-pending 205 limit=180 direct", "until-objective-done 201 limit=60 direct",
            "take-key Level_01_Keycard value=1 limit=60 direct",
            "at 1203 563.2 32.4 value=1 limit=60 direct", "at 1203.8 558.3 32.4 value=0.8 limit=60 direct",
            "jump 1200.6 558.2 32.4 value=0.8 limit=20", "ride 23.1 limit=60", "goto 400194 limit=600"])

    def test_tanks_are_aimed_with_the_crosshair(self):
        # The original view follows the hull there, so turning the view hits nothing.
        look = SOURCE[SOURCE.index("void Pilot::Look_Along("):]
        self.assertLess(look.index("Move_Crosshair(direction)"), look.index("Pad.rx ="))
        self.assertIn("Is_2D_Targeting()", SOURCE)

    def test_m13_stays_with_the_repair_crew_and_crosses_the_centre_lane(self):
        route = (ROOT / "tools/campaign_pilot/M13.route").read_text().splitlines()
        steps = [line.partition("#")[0].strip().split() for line in route if line.partition("#")[0].strip()]
        self.assertEqual([r[1] for r in steps[6:10]],
                         ["1100022", "MX0_GDI_Medium_Tank_Dec", "GDI_Medium_Tank_Player",
                          "GDI_Medium_Tank_Player"])
        self.assertTrue(all("direct" in r for r in steps[:11]))
        self.assertEqual([(r[1], r[2]) for r in steps if any(w.startswith("lane=") for w in r)],
                         [("1500006", "lane=-7"), ("1500001", "lane=-7")])
        self.assertIn("direct", steps[-1])

    def test_a_zone_counts_when_the_game_sees_the_player_in_it(self):
        # In a tank the soldier sits off its middle. The last zone of M13 is
        # thinner than that, and the ending waits until the game reports it.
        goto = SOURCE[SOURCE.index('if (is("goto")) {'):]
        goto = goto[:goto.index("Go_To(floor")]
        self.assertIn("Star->Get_Position(&body)", goto)
        self.assertRegex(goto, r"Overlap_Test\(box, body\) == CollisionMath::INSIDE\) \{[^}]*return true;")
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


class ScoreProgressTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        options = mock.Mock(mission="M10", assist=False, steps=None, output=Path(folder.name),
                            binary=ROOT / "fake", retail=ROOT, route=None, checkpoint_goal=None,
                            observe_through_goal=None, load_save=None)
        with mock.patch.object(run_campaign_pilot.subprocess, "Popen"), contextlib.redirect_stdout(io.StringIO()):
            _, self.log = run_campaign_pilot.play(options, 33)
        self.path = self.log.parent / "user/config/mission-ranks-v1.cfg"
        self.ranks = "RVRANK1\nCOUNT 2\nM10 4\nM11 3\nEND\n"
        self.path.write_text(self.ranks)
        self.trace = [
            "a31.mission_ranks_loaded=true,count=0,error=0",
            "A4 campaign pilot: begin mission=M10.mix goals=25 class=UNASSISTED",
            "a31.campaign_pilot_route_loaded=true",
            "a31.campaign_pilot_deaths=0",
            "a31.campaign_pilot_mission_won=true",
            "a31.stage=campaign_original_score_movie_level_handoff",
            "a31.campaign_handoff_original_end_game=true",
            "a31.campaign_handoff_next_archive=M11.mix",
            "a31.campaign_handoff_state_saved=true",
            "a31.campaign_pilot_handed_off=true",
            "A3.1 original M10.mix pilot runtime: PASS",
            "a31.mission_ranks_loaded=true,count=1,error=0",
            "a31.campaign_handoff_state_restored=true",
            "a31.campaign_handoff_vitals health=60/100 shield=0/100 restored=1",
            "a31.campaign_handoff_inventory_restored=true",
            "A4 campaign pilot: begin mission=M11.mix goals=60 class=UNASSISTED",
            "a31.campaign_pilot_route_loaded=true",
            "a31.campaign_pilot_deaths=0",
            "a31.campaign_pilot_mission_won=true",
            "a31.stage=campaign_original_m11_finale",
            "a31.campaign_finale_score_boundary=true",
            "a31.campaign_finale_terminal_state_reset=true",
            "a31.campaign_finale_main_menu=true",
            "a31.campaign_pilot_campaign_finished=true",
            "A3.1 original M11.mix pilot runtime: PASS",
        ]

    def check(self, lines, count=2):
        self.log.write_text("\n".join(lines) + "\n")
        run_campaign_pilot.verify_progress(self.log, "M10", count)

    def test_score_handoff_and_finale_require_ordered_reloads_and_passes(self):
        self.check(self.trace)
        for i, line in enumerate(self.trace):
            with self.subTest(line=line), self.assertRaises(ValueError):
                self.check(self.trace[:i] + self.trace[i+1:])
        for bad in ["a31.mission_ranks_loaded=true,count=0,error=0",
                    "Renegade mission ranks: user-config set M10=4 failed error=2",
                    "a31.campaign_pilot_handed_off=false"]:
            with self.subTest(extra=bad), self.assertRaises(ValueError):
                self.check(self.trace[:6] + [bad] + self.trace[6:])

    def test_a_starting_save_is_admitted_once_before_the_first_win(self):
        save = ["a31.campaign_checkpoint_present=true", "a31.campaign_resume_archive_admitted=true",
                "a31.campaign_checkpoint_restored=true"]
        good = self.trace[:1] + save + self.trace[1:]
        self.log.write_text("\n".join(good))
        run_campaign_pilot.verify_progress(self.log, "M10", 2, from_save=True)
        with self.assertRaises(ValueError):
            run_campaign_pilot.verify_progress(self.log, "M10", 2)
        for bad in [self.trace, good[:2] + good[3:], good[:11] + save + good[11:],
                    [s.replace("restored=true", "restored=false") for s in good]]:
            self.log.write_text("\n".join(bad))
            with self.subTest(trace=bad), self.assertRaises(ValueError):
                run_campaign_pilot.verify_progress(self.log, "M10", 2, from_save=True)

    def test_reject_missing_truncated_or_wrong_score_records(self):
        for bad in [self.ranks[:-1], self.ranks.replace("M11", "M10"), self.ranks.replace("M11", "M09"),
                    self.ranks.replace("M10 4", "M10 6"), self.ranks.replace("COUNT 2", "COUNT 1")]:
            self.path.write_text(bad)
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                self.check(self.trace)
        self.path.unlink()
        with self.assertRaises(FileNotFoundError):
            self.check(self.trace)
        # A single non-final mission stops before the score dialog.
        self.check(self.trace[:5] + ["A3.1 original M10.mix pilot runtime: PASS"], count=1)

    def test_each_attempt_requires_the_requested_assistance_and_mission(self):
        self.check(self.trace)
        with self.assertRaises(ValueError):
            self.check(self.trace, count=3)
        retry = [self.trace[1], "a31.campaign_pilot_restarted=true"]
        trace = self.trace[:3] + retry + ["a31.campaign_pilot_deaths=1"] + self.trace[4:]
        self.check(trace)
        with self.assertRaises(ValueError):
            run_campaign_pilot.verify_progress(self.log, "M10", 2, restarts=0)
        for index in [i for i, row in enumerate(trace) if "begin mission=" in row]:
            for bad in ["class=ASSISTED", "class=UNKNOWN", ""]:
                changed = trace.copy()
                changed[index] = changed[index].replace("class=UNASSISTED", bad)
                with self.subTest(index=index, bad=bad), self.assertRaises(ValueError):
                    self.check(changed)
        with self.assertRaises(ValueError):
            self.check(self.trace[:3] + ["A4 campaign pilot: t=1 pos=0 assist teleport"] + self.trace[3:])
        aided = [s.replace("UNASSISTED", "ASSISTED") for s in trace]
        self.log.write_text("\n".join(aided))
        run_campaign_pilot.verify_progress(self.log, "M10", 2, assisted=True)
        with self.assertRaises(ValueError):
            run_campaign_pilot.verify_progress(self.log, "M10", 2)

    def test_deaths_must_match_admitted_retries_on_each_map(self):
        zero = "a31.campaign_pilot_deaths=0"
        one = "a31.campaign_pilot_deaths=1"
        retry = [self.trace[1], "a31.campaign_pilot_restarted=true"]
        for invalid in ([one], [zero, zero], retry + [zero], [zero] + retry + [one]):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                self.check(self.trace[:3] + invalid + self.trace[4:])

    def test_step_pattern_and_nominal_rate_must_match_every_mission(self):
        nominal = "a31.host_replay_frame_ms=33 native_timing_changed=0"
        pattern = "a31.campaign_pilot_steps_ms=16,33,50"
        lines = []
        for line in self.trace:
            if line.startswith("a31.mission_ranks_loaded="):
                lines.append(nominal)
            lines.append(line)
            if line == "a31.campaign_pilot_route_loaded=true":
                lines.append(pattern)
        self.log.write_text("\n".join(lines))
        run_campaign_pilot.verify_progress(self.log, "M10", 2, step=33, steps="16,33,50")
        for step, steps in [(16, "16,33,50"), (33, None), (33, "50,33,16")]:
            with self.assertRaises(ValueError):
                run_campaign_pilot.verify_progress(self.log, "M10", 2, step=step, steps=steps)
        self.log.write_text("\n".join(lines).replace(pattern, "", 1))
        with self.assertRaises(ValueError):
            run_campaign_pilot.verify_progress(self.log, "M10", 2, step=33, steps="16,33,50")
        lines.remove(pattern)
        self.log.write_text("\n".join(lines + [pattern]))
        with self.assertRaises(ValueError):
            run_campaign_pilot.verify_progress(self.log, "M10", 2, step=33, steps="16,33,50")

    def test_run_dimensions_are_checked_before_launch(self):
        parse = run_campaign_pilot.parse_options
        parse(["M13", "--missions", "12"])
        parse(["M00", "--step", "33", "--steps", "16,33,50,33,66,25,41,33"])
        for args in (["--missions", "13"], ["--step", "33", "--step", "33"],
                     ["--step", "16", "--step", "50", "--steps", "50"],
                     ["--seconds", "0"], ["--seconds", "4294968"], ["--restarts", "-1"],
                     *(["--steps", bad] for bad in ("", "0", "201", "50garbage", "4,,5", "16,", "3.3"))):
            with self.subTest(args=args), contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
                parse(["M13", *args])

    def test_easy_uses_game_difficulty_without_pilot_assistance(self):
        runner = run_campaign_pilot
        opts = runner.parse_options(["M13", "--easy", "--output", str(self.log.parent),
                                     "--binary", "host", "--retail", "."])
        with mock.patch.object(runner.subprocess, "Popen") as launch, contextlib.redirect_stdout(io.StringIO()):
            runner.play(opts, 33)
        env = launch.call_args.kwargs["env"]
        self.assertEqual(env["A31_HOST_PILOT_EASY"], "1")
        self.assertNotIn("A31_HOST_PILOT_ASSIST", env)
        for args in (["M00"], ["M13", "--assist"], ["M13", "--load-save", str(self.log)]):
            with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
                runner.parse_options([*args, "--easy"])

    def test_next_map_uses_the_route_directory_supplied_by_the_caller(self):
        folder = self.log.parent / "routes"
        folder.mkdir()
        first = folder / "M01.route"
        first.symlink_to(ROOT / "tools/campaign_pilot/M01.route")
        opts = run_campaign_pilot.parse_options(["M01", "--missions", "2", "--route", str(first),
                                                 "--output", str(folder), "--binary", "host", "--retail", "."])
        with mock.patch.object(run_campaign_pilot.subprocess, "Popen") as launch, contextlib.redirect_stdout(io.StringIO()):
            run_campaign_pilot.play(opts, 33)
        self.assertEqual(launch.call_args.kwargs["env"]["A31_HOST_PILOT_ROUTE"], str(first))


class M01HandoffTests(unittest.TestCase):
    ranks = b"RVRANK1\nCOUNT 2\nM13 4\nM01 3\nEND\n"

    def setUp(self):
        from tools.check_m01_handoff import verify
        self.check = verify
        self.lines = []
        for i, name in enumerate(("M13", "M01", "M02")):
            self.lines.append(f"a31.mission_ranks_loaded=true,count={i},error=0")
            if i:
                self.lines += ["a31.campaign_handoff_state_restored=true",
                               "a31.campaign_handoff_vitals health=60/100 shield=0/100 restored=1",
                               "a31.campaign_handoff_inventory_restored=true"]
            begin = f"A4 campaign pilot: begin mission={name}.mix goals=6 class=UNASSISTED"
            self.lines += [begin, "a31.campaign_pilot_route_loaded=true"]
            event = "A4 campaign pilot: t=2.0 pos=1,2,3 "
            if name == "M02":
                self.lines += [event + "status goal=1/46 goto 405119 control=1 cinematic=0 state=0",
                               event + "goal_done 1 goto 405119 seconds=3.3",
                               "A3.1 original M02.mix pilot runtime: FAIL"]
                break
            if name == "M01":
                self.lines += [event + "objective id=106 type=1 status=0",
                               event + "restart goal=1/6", begin, "a31.campaign_pilot_restarted=true"]
                self.lines += [event + f"objective id={key} type=1 status={state}"
                               for key in (106, 107, 108, 113) for state in (0, 1)]
            self.lines += [event + "mission_won goal=6/6", f"a31.campaign_pilot_deaths={i}",
                           "a31.campaign_pilot_mission_won=true",
                           "a31.stage=campaign_original_score_movie_level_handoff",
                           "a31.campaign_handoff_original_end_game=true",
                           f"a31.campaign_handoff_next_archive=M0{i+1}.mix",
                           "a31.campaign_handoff_state_saved=true", "a31.campaign_pilot_handed_off=true",
                           f"A3.1 original {name}.mix pilot runtime: PASS"]
        self.log = "\n".join(self.lines)

    def test_failed_m02_is_independent_of_successful_arrival(self):
        self.assertEqual(self.check(self.log, self.ranks), (0, 1))
        with self.assertRaises(ValueError):
            self.check(self.log, self.ranks.replace(b"M01 3\n", b""))

    def test_each_attempt_and_both_handoffs_are_required(self):
        for old, new in (("class=UNASSISTED", "class=ASSISTED"),
                         ("restart goal=", "assist teleport goal="),
                         ("pilot_deaths=1", "pilot_deaths=0"),
                         ("pilot_restarted=true", "pilot_restarted=false"),
                         ("handoff_inventory_restored=true", "handoff_inventory_restored=false"),
                         ("restored=1", "restored=0"), ("M02.mix\n", "M03.mix\n"),
                         ("status=1", "status=2"), ("control=1", "control=0"),
                         ("goal_done 1 goto 405119", "goal_done 1 goto 405120")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                self.check(self.log.replace(old, new, 1), self.ranks)
        with self.assertRaises(ValueError):
            self.check(self.log + "\n" + self.log, self.ranks)

    def test_prior_attempt_cannot_supply_a_missing_objective(self):
        line = "A4 campaign pilot: t=2.0 pos=1,2,3 objective id=106 type=1 status=1\n"
        restart = "A4 campaign pilot: t=2.0 pos=1,2,3 restart goal=1/6"
        bad = self.log.replace(line, "").replace(restart, line + restart)
        with self.assertRaises(ValueError):
            self.check(bad, self.ranks)


class CheckpointTests(unittest.TestCase):
    def setUp(self):
        from tools.test_m02_dam import save
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.log = self.root / "run.log"
        self.opts = mock.Mock(mission="M08", checkpoint_goal=12, observe_through_goal=None,
                              load_frames=600, require_vehicle=False, load_save=None,
                              assist=False, steps=None, missions=1, restarts=0, prior_ranks={},
                              binary=ROOT / "fake", retail=ROOT)
        self.start = ["a31.host_replay_frame_ms=33 native_timing_changed=0",
                      "A4 campaign pilot: begin mission=M08.mix goals=38 class=UNASSISTED",
                      "a31.campaign_pilot_route_loaded=true"]
        self.written = [
            "A4 campaign pilot: t=90.0 pos=88.0,310.0,-13.2 goal_begin 12 line=14 goto 100361 #",
            "A4 campaign pilot: t=104.71 pos=88.8,320.3,-13.2 goal_done 12 goto 100361 seconds=16.9",
            "a31.campaign_pilot_deaths=0",
            "a31.resume_keys phase=save player=123 ring=64",
            "a31.campaign_pilot_checkpoint_goal=12", "a31.campaign_resume_written=true",
            "a31.campaign_resume_fresh_process_written=true"]
        self.loaded = ["a31.campaign_resume_archive_admitted=true", "a31.resume_keys phase=load player=123 ring=64",
                       "a31.campaign_resume_loaded=true",
                       "a31.hardware_equivalent_complete_frames=600",
                       "a31.campaign_resume_later_player_outcome_valid=true", "a31.campaign_resume_survived=true"]
        self.save = self.root / "user/save/hostresume.sav"
        self.save.parent.mkdir(parents=True)
        self.save.write_bytes(save(1, 64, player=123).replace(b"M02.lsd", b"M08.lsd"))
        self.save.with_suffix(".txt").write_text("probe")

    def check(self, change=False):
        self.log.write_text("\n".join(self.start + self.written))
        (self.root / "reload.log").unlink(missing_ok=True)

        def reload(command, *, cwd, env, stdout, **kwargs):
            self.assertEqual(command[-2:], ["M08.mix", "CAMPAIGN_RESUME"])
            self.assertIn(cwd, (self.root, self.root / "after"))
            if cwd != self.root:
                dst = cwd / "user/save/hostresume.sav"
                self.assertEqual(dst.read_bytes(), self.save.with_name("hostafter.sav").read_bytes())
                self.assertEqual(dst.with_suffix(".txt").read_text(), "second snapshot")
                self.assertNotEqual(dst.read_bytes(), self.save.read_bytes())
            self.assertEqual(env["A31_HOST_FRESH_PROCESS"], "load")
            self.assertEqual(env["A31_HOST_RESUME_TERMINAL"], "1")
            self.assertFalse(any(name.startswith("A31_HOST_PILOT") for name in env))
            stdout.write(("a31.host_replay_frame_ms=33 native_timing_changed=0\n" +
                          "\n".join(self.loaded)).encode())
            if change:
                self.save.write_bytes(b"replaced")
            return subprocess.CompletedProcess(command, 0)

        with mock.patch.dict(os.environ, A31_HOST_PILOT_ASSIST="1", A31_HOST_PILOT_SAVE="old"), \
                mock.patch.object(run_campaign_pilot.subprocess, "run", side_effect=reload), \
                contextlib.redirect_stdout(io.StringIO()):
            run_campaign_pilot.check_checkpoint(self.opts, 33, self.log, 20)

    def test_snapshot_separates_in_process_progress_from_cold_reload(self):
        self.opts.observe_through_goal = 13
        self.opts.route = self.root / "M08.route"
        self.opts.route.write_text("# Custom route\nkeys-not 1 2\n" + "wait value=1 limit=5 direct #\n" * 38)
        after = [
            "a31.pilot_snapshot goal=12 through=13 frame=3199 elapsed_ms=105600 retries=0",
            "A4 campaign pilot: t=105.61 pos=88.8,320.3,-13.2 goal_begin 13 line=15 wait #",
            "A4 campaign pilot: t=106.61 pos=88.8,320.3,-13.2 goal_done 13 wait seconds=1.0",
            "A4 campaign pilot: end reason=observation mission=M08.mix goal=13/38",
            "a31.campaign_pilot_deaths=0",
            "a31.pilot_observation_reached=true",
        ]
        prefix, suffix = self.written[:2] + self.written[3:4], self.written[4:]
        other = self.save.with_name("hostafter.sav")
        from tools.test_m02_dam import save
        other.write_bytes(save(1, 64, player=123, other=1).replace(b"M02.lsd", b"M08.lsd"))
        other.with_suffix(".txt").write_text("second snapshot")
        second = ["a31.resume_keys phase=after player=123 ring=64", "a31.pilot_observation_saved=true"]
        self.written = prefix + after[:3] + second + after[3:] + suffix
        self.check()
        self.assertTrue((self.root / "after/reload.log").stat().st_size)
        shutil.rmtree(self.root / "after")
        for length, verb in ((37, "wait"), (38, "goto 100361")):
            self.opts.route.write_text((verb + "\n") * length)
            with self.assertRaisesRegex(ValueError, "requested route"):
                self.check()
        self.opts.route.write_text("wait\n" * 38)
        for invalid in ([], second[::-1], second + second, [second[0].replace("123", "124"), second[1]],
                        [second[0], "a31.pilot_observation_saved=false"]):
            self.written = prefix + after[:3] + invalid + after[3:] + suffix
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                self.check()
        for invalid in (after[1:], [after[0]] + after, after[:2] + after[3:],
                        [after[0].replace("3199", "3200")] + after[1:],
                        [after[0].replace("retries=0", "retries=1")] + after[1:],
                        after[:3] + [after[3].replace("M08.mix", "M03.mix")] + after[4:],
                        after[:3] + [after[3].replace("13/38", "14/38")] + after[4:],
                        after[:3] + [after[3].replace("13/38", "13/39")] + after[4:],
                        after[:2] + after[1:], after[:3] + [after[1]] + after[3:],
                        after[:1] + [after[1].replace("13 line", "12 line")] + after[2:]):
            self.written = prefix + invalid[:-3] + second + invalid[-3:] + suffix
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                self.check()
        self.written = prefix + after[:2] + [after[3].replace("observation", "blocked"),
                                             after[4], "a31.pilot_observation_reached=false"] + suffix
        with self.assertRaisesRegex(ValueError, "unexpected second checkpoint"):
            self.check()
        other.unlink()
        other.with_suffix(".txt").unlink()
        with self.assertRaisesRegex(ValueError, "checkpoint verified but live run stopped"):
            self.check()
        self.assertTrue((self.root / "reload.log").stat().st_size)
        self.opts.observe_through_goal = None
        with self.assertRaisesRegex(ValueError, "unexpected live observation"):
            self.check()

    def test_observed_key_number_must_be_present_in_the_corresponding_save(self):
        from tools.test_m02_dam import save
        route = self.root / "M04.route"

        def configure(number):
            route.write_text("keys-not 1 2 3\ntake-key First value=1\n"
                             f"take-key Second value={number} limit=10\n")

        def check():
            return run_campaign_pilot.verify_observation(trace, 1, 2, 50, self.save, route_file=route)

        trace = ["A4 campaign pilot: begin mission=M04.mix goals=2 class=UNASSISTED",
                 "a31.resume_keys phase=save player=123 ring=2",
                 "a31.pilot_snapshot goal=1 through=2 frame=9 elapsed_ms=500 retries=0",
                 "A4 campaign pilot: t=0.55 pos=1.0,2.0,3.0 goal_begin 2 line=3 take-key Second #",
                 "A4 campaign pilot: t=0.65 pos=1.0,2.0,3.0 goal_done 2 take-key Second seconds=0.1",
                 "a31.resume_keys phase=after player=123 ring=6",
                 "a31.pilot_observation_saved=true",
                 "A4 campaign pilot: end reason=observation mission=M04.mix goal=2/2",
                 "a31.campaign_pilot_deaths=0", "a31.pilot_observation_reached=true"]
        after = self.save.with_name("hostafter.sav")
        self.save.write_bytes(save(0, 2, player=123))
        after.write_bytes(save(0, 6, player=123))
        configure(2)
        self.assertTrue(check()[1])
        for number in (0, 1.5, 3, 31, "2 value=3"):
            configure(number)
            with self.subTest(key=number), self.assertRaises(ValueError):
                check()
        configure(2)
        after.write_bytes(self.save.read_bytes())
        trace[5] = trace[5].replace("ring=6", "ring=2")
        with self.assertRaisesRegex(ValueError, "lacks key 2"):
            check()
        self.save.write_bytes(save(0, 0, player=123))
        with self.assertRaisesRegex(ValueError, "lacks key 1"):
            check()

    def test_dam_observation_needs_both_saved_states_and_the_original_event(self):
        from tools.test_m02_dam import save
        self.save.write_bytes(save(0, 2, player=123))
        after = self.save.with_name("hostafter.sav")
        after.write_bytes(save(1, 66, player=123))
        sample = "A4 campaign pilot: t=1.00 pos=1.0,2.0,3.0 "
        route = ROOT / "tools/campaign_pilot/M02.route"
        count = sum(1 for _, verb, _ in goals(route) if verb != "keys-not")

        def example(length, saved):
            return [f"A4 campaign pilot: begin mission=M02.mix goals={length} class=UNASSISTED",
                    sample + "objective id=203 type=1 status=0",
                    "a31.resume_keys phase=save player=123 ring=2",
                    f"a31.pilot_snapshot goal={saved} through={saved + 2} frame=9 elapsed_ms=500 retries=0",
                    sample + f"goal_begin {saved + 1} line={saved + 4} disable 1111116 #",
                    sample + "objective id=203 type=1 status=1",
                    sample + f"goal_done {saved + 1} disable 1111116 seconds=0.0",
                    sample + f"goal_begin {saved + 2} line={saved + 5} take-key 1111116 #",
                    sample + f"goal_done {saved + 2} take-key 1111116 seconds=0.0",
                    "a31.resume_keys phase=after player=123 ring=66",
                    "a31.pilot_observation_saved=true",
                    f"A4 campaign pilot: end reason=observation mission=M02.mix goal={saved + 2}/{length}",
                    "a31.campaign_pilot_deaths=0", "a31.pilot_observation_reached=true"]

        trace = example(count, 25)
        check = run_campaign_pilot.verify_observation
        self.assertEqual(check(trace, 25, 27, 50, self.save), (trace[:3], True))
        self.assertEqual(check(trace, 25, 27, 50, self.save, route_file=route), (trace[:3], True))
        for length, saved in ((27, 23), (46, 23), (65, 23), (count, 25), (50, 8)):
            sample_log = example(length, saved)
            with self.subTest(length=length):
                self.assertTrue(check(sample_log, saved, saved + 2, 50, self.save)[1])
                with self.assertRaises(ValueError):
                    check(sample_log[:1] + sample_log[2:], saved, saved + 2, 50, self.save)
        custom = self.root / "M02.route"
        custom.write_text("wait\n" * count)
        alternate = [line.replace("disable 1111116", "wait").replace("take-key 1111116", "wait")
                     for line in trace if "objective id=203" not in line]
        self.assertTrue(check(alternate, 25, 27, 50, self.save, route_file=custom)[1])
        with self.assertRaisesRegex(ValueError, "requested route"):
            check(alternate, 25, 27, 50, self.save, route_file=route)
        for invalid in (trace[:1] + trace[2:], trace[:5] + trace[6:],
                        trace[:5] + [trace[1]] + trace[6:], trace[:6] + trace[5:],
                        trace[:5] + [trace[6], trace[5]] + trace[7:],
                        [line.replace("1111116", "1000000") for line in trace],
                        [line.replace("disable 1111116", "wait").replace("take-key 1111116", "wait")
                         for line in trace],
                        [line.replace("ring=66", "ring=2") for line in trace],
                        [line.replace("after player=123", "after player=124") for line in trace]):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                check(invalid, 25, 27, 50, self.save)
        for data in (save(0, 66, player=123), save(1, 2, player=123), save(1, 64, player=123),
                     save(1, 66, player=124), save(1, 66, player=123, other=1)):
            after.write_bytes(data)
            with self.assertRaises(ValueError):
                check(trace, 25, 27, 50, self.save)

    def test_observation_checks_live_entries_against_the_saved_player(self):
        first = "A4 campaign pilot: t=1.00 pos=1.0,2.0,3.0 "
        last = "A4 campaign pilot: t=2.00 pos=2.0,3.0,4.0 "
        trace = ["A4 campaign pilot: begin mission=M02.mix goals=23 class=UNASSISTED",
                 "a31.resume_keys phase=save player=123 ring=64",
                 "a31.pilot_snapshot goal=2 through=4 frame=9 elapsed_ms=500 retries=0",
                 first + "goal_begin 3 line=4 goto 405116 #",
                 first + "goal_done 3 goto 405116 seconds=1.0",
                 first + "goal_begin 4 line=5 goto 405117 #",
                 first + "zone_enter goal=3 zone=405116 player=123",
                 last + "goal_done 4 goto 405117 seconds=1.0",
                 last + "zone_enter goal=4 zone=405117 player=123",
                 "A4 campaign pilot: end reason=observation mission=M02.mix goal=4/23",
                 "a31.campaign_pilot_deaths=0", "a31.pilot_observation_reached=true"]
        check = run_campaign_pilot.verify_observation
        self.assertEqual(check(trace, 2, 4, 50, self.save), (trace[:2], True))
        for invalid in (trace[:6] + trace[7:], trace[:8] + trace[9:],
                        trace[:6] + [trace[6].replace("123", "124")] + trace[7:],
                        trace[:6] + trace[7:9] + [trace[6]] + trace[9:],
                        trace[:6] + [last + "goal_target_absent target=405117"] + trace[7:]):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                check(invalid, 2, 4, 50, self.save)

    def test_checkpoint_requires_original_class_and_no_restart(self):
        self.opts.assist = True
        with self.assertRaises(ValueError):
            self.check()
        self.opts.assist = False
        self.start += [self.start[1], "a31.campaign_pilot_restarted=true"]
        with self.assertRaises(ValueError):
            self.check()

    def test_checkpoint_must_be_written_and_reloaded_without_a_pilot(self):
        self.check()
        for trace in (self.written, self.loaded):
            for i, line in enumerate(trace):
                trace[i] = line.replace("true", "false").replace("12", "13").replace("600", "599")
                if line.startswith("a31.campaign_pilot_deaths="):
                    trace[i] = "a31.campaign_pilot_deaths=1"
                with self.subTest(line=line), self.assertRaises(ValueError):
                    self.check()
                trace[i] = line

    def test_checkpoint_from_a_save_requires_the_original_input_and_ordered_restore(self):
        from tools.test_m02_dam import save
        self.opts.load_save = self.root / "source.sav"
        self.opts.load_save.write_bytes(save(0, 0, player=123).replace(b"M02.lsd", b"M08.lsd"))
        copy = self.save.with_name("pilotstart.sav")
        copy.write_bytes(self.opts.load_save.read_bytes())
        restore = ["a31.campaign_checkpoint_present=true", "a31.campaign_resume_archive_admitted=true",
                   "a31.campaign_checkpoint_restored=true", "a31.resume_keys phase=start player=123 ring=0"]
        clock, begin, admit = self.start
        self.start = [clock, *restore, begin, admit]
        self.check()
        self.start[4] = restore[-1].replace("ring=0", "ring=64")
        with self.assertRaisesRegex(ValueError, "key ring"):
            self.check()
        for trace in ([], restore[1:], restore[::-1], [restore[-1], *restore[:-1]],
                      restore + ["a31.campaign_checkpoint_restored=false"]):
            self.start = [clock, *trace, begin, admit]
            with self.subTest(trace=trace), self.assertRaisesRegex(ValueError, "starting checkpoint"):
                self.check()
        self.start = [clock, begin, admit, *restore]
        with self.assertRaisesRegex(ValueError, "starting checkpoint"):
            self.check()
        self.start = [clock, *restore, begin, admit]
        copy.write_bytes(b"different")
        with self.assertRaisesRegex(ValueError, "starting checkpoint"):
            self.check()
        copy.unlink()
        with self.assertRaisesRegex(ValueError, "starting checkpoint"):
            self.check()

    def test_checkpoint_cannot_be_reported_as_a_mission_win(self):
        self.written.append("a31.campaign_pilot_mission_won=true")
        with self.assertRaises(ValueError):
            self.check()

    def test_last_map_checkpoint_keeps_handoff_ranks_and_only_uses_the_last_attempt(self):
        self.opts.mission, self.opts.missions, self.opts.restarts = "M07", 2, 1
        ranks = self.root / "user/config/mission-ranks-v1.cfg"
        ranks.parent.mkdir()
        ranks.write_bytes(b"RVRANK1\nCOUNT 1\nM07 3\nEND\n")
        clock, begin, admit = self.start
        self.start = [clock, "a31.mission_ranks_loaded=true,count=0,error=0",
                      begin.replace("M08", "M07"), admit, *self.written[:3],
                      "a31.campaign_pilot_mission_won=true",
                      "a31.stage=campaign_original_score_movie_level_handoff",
                      "a31.campaign_handoff_original_end_game=true",
                      "a31.campaign_handoff_next_archive=M08.mix",
                      "a31.campaign_handoff_state_saved=true",
                      "a31.campaign_pilot_handed_off=true",
                      "A3.1 original M07.mix pilot runtime: PASS",
                      clock, "a31.mission_ranks_loaded=true,count=1,error=0",
                      "a31.campaign_handoff_state_restored=true",
                      "a31.campaign_handoff_vitals health=60/100 shield=0/100 restored=1",
                      "a31.campaign_handoff_inventory_restored=true",
                      begin, admit, self.written[0], "A4 campaign pilot: end reason=restart mission=M08.mix goal=12/38",
                      begin, "a31.campaign_pilot_restarted=true"]
        self.written[2] = "a31.campaign_pilot_deaths=1"
        self.loaded.insert(0, "a31.mission_ranks_loaded=true,count=1,error=0")
        self.check()
        # A truncated trace must not turn a retry into a zero-death success.
        restart = self.start[-2:]
        del self.start[-2:]
        self.opts.restarts = 0
        with self.assertRaisesRegex(ValueError, "death"):
            self.check()
        self.start.extend(restart)
        self.opts.restarts = 1
        self.loaded[0] = "a31.mission_ranks_loaded=true,count=0,error=0"
        with self.assertRaisesRegex(ValueError, "ranks"):
            self.check()
        self.loaded[0] = "a31.mission_ranks_loaded=true,count=1,error=0"
        for trace, key in ((self.start, "a31.campaign_handoff_inventory_restored=true"),
                           (self.start, "a31.campaign_pilot_mission_won=true"),
                           (self.written, self.written[0]), (self.written, self.written[1])):
            i = trace.index(key)
            del trace[i]
            with self.subTest(missing=key), self.assertRaises(ValueError):
                self.check()
            trace.insert(i, key)
        ranks.write_bytes(b"RVRANK1\nCOUNT 1\nM08 3\nEND\n")
        with self.assertRaisesRegex(ValueError, "rank file"):
            self.check()

    def test_carry_ranks_requires_exact_campaign_prefix_and_preserves_values(self):
        ranks = self.root / "user/config/mission-ranks-v1.cfg"
        ranks.parent.mkdir()
        prefix = b"RVRANK1\nCOUNT 2\nM13 4\nM01 2\nEND\n"
        args = ["M02", "--load-save", str(self.save), "--carry-ranks",
                "--output", str(self.root / "continue"), "--binary", "host", "--retail", "."]
        for invalid in [None, b"", prefix + b"extra", prefix.replace(b"M01", b"M02"),
                        prefix.replace(b"M13 4", b"M13 0"), prefix.replace(b"M01", b"M13")]:
            if invalid is not None:
                ranks.write_bytes(invalid)
            with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
                run_campaign_pilot.parse_options(args)
        ranks.write_bytes(prefix)
        opts = run_campaign_pilot.parse_options(args)
        with mock.patch.object(run_campaign_pilot.subprocess, "Popen"), contextlib.redirect_stdout(io.StringIO()):
            _, log = run_campaign_pilot.play(opts, 33)
        copy = log.parent / "user/config/mission-ranks-v1.cfg"
        self.assertEqual(copy.read_bytes(), prefix)
        log.write_text("\n".join(["a31.mission_ranks_loaded=true,count=2,error=0",
                                  *run_campaign_pilot.START_SAVE, self.start[1].replace("M08", "M02"),
                                  self.start[2], "a31.campaign_pilot_deaths=0", "a31.campaign_pilot_mission_won=true",
                                  "A3.1 original M02.mix pilot runtime: PASS"]))
        run_campaign_pilot.verify_progress(log, "M02", 1, True, prior_ranks=opts.prior_ranks)
        copy.write_bytes(prefix.replace(b"M01 2", b"M01 3"))
        with self.assertRaisesRegex(ValueError, "rank file"):
            run_campaign_pilot.verify_progress(log, "M02", 1, True, prior_ranks=opts.prior_ranks)
        self.assertEqual(ranks.read_bytes(), prefix)

    def test_checkpoint_must_not_advance_into_next_goal_on_the_same_frame(self):
        self.written.insert(2, "A4 campaign pilot: t=104.71 pos=88.8,320.3,-13.2 goal_begin 13 line=15 exit  #")
        with self.assertRaisesRegex(ValueError, "advanced past checkpoint"):
            self.check()

    def test_checkpoint_waypoint_cannot_be_proved_by_its_absence(self):
        absent = "A4 campaign pilot: t=91.1 pos=88.0,310.0,-13.2 goal_target_absent target=100361"
        self.written.insert(0, absent.replace("100361", "100200"))
        self.check()  # An earlier one-shot zone does not invalidate the later crossing.
        self.written.insert(2, absent)
        with self.assertRaisesRegex(ValueError, "waypoint"):
            self.check()

    def test_reload_must_leave_the_save_unchanged(self):
        with self.assertRaises(ValueError):
            self.check(change=True)

    def test_timeout_stays_failed_if_writer_exits_cleanly_during_cleanup(self):
        runner = run_campaign_pilot
        opts = runner.parse_options(["M08", "--checkpoint-goal", "12", "--output", str(self.root)])
        process = mock.Mock()
        process.wait.side_effect = [subprocess.TimeoutExpired("host", 1), 0]
        self.log.write_text("")
        with mock.patch.object(runner, "parse_options", return_value=opts), \
                mock.patch.object(runner, "play", return_value=(process, self.log)), \
                mock.patch.object(runner, "check_checkpoint") as verify, \
                contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(runner.main(), 1)
            verify.assert_not_called()

    def test_cold_reload_rejects_failure_even_if_player_survives(self):
        for event in ("completion=1 success=0 star_killed=0", "completion=0 success=0 star_killed=1",
                      "completion=1 success=1 star_killed=1", "completion=1 success="):
            self.loaded.append("a31.resume_terminal frame=420 " + event)
            with self.subTest(event=event), self.assertRaisesRegex(ValueError, "terminal"):
                self.check()
            self.loaded.pop()
        self.loaded.append("a31.resume_terminal frame=420 completion=1 success=1 star_killed=0")
        self.check()

    def test_key_ring_samples_must_belong_to_the_write_and_reload(self):
        for trace, index in ((self.written, 3), (self.loaded, 1)):
            original = trace[:]
            for at in (0, len(trace) - 1):
                trace.insert(at, trace.pop(index))
                with self.subTest(at=at), self.assertRaisesRegex(ValueError, "key ring"):
                    self.check()
                trace[:] = original

    def test_reload_requires_exact_live_player_and_serialized_keys(self):
        self.check()
        good = self.loaded[1]
        for bad in (good.replace("ring=64", "ring=0"), good.replace("player=123", "player=124"),
                    good + "\n" + good, "", good.replace("phase=load", "phase=start")):
            self.loaded[1] = bad
            with self.subTest(bad=bad), self.assertRaisesRegex(ValueError, "key ring"):
                self.check()
        # The same wrong ring in both live samples must not pass by agreement.
        self.loaded[1] = good.replace("ring=64", "ring=0")
        self.written[3] = self.written[3].replace("ring=64", "ring=0")
        with self.assertRaisesRegex(ValueError, "key ring"):
            self.check()

    def test_cold_reload_rejects_a_second_clock_or_pilot(self):
        for extra in ("a31.host_replay_frame_ms=16 native_timing_changed=0",
                      "a31.campaign_pilot_steps_ms=16,50", self.start[1]):
            self.loaded.append(extra)
            with self.subTest(extra=extra), self.assertRaisesRegex(ValueError, "pilot-free"):
                self.check()
            self.loaded.pop()

    def test_occupied_checkpoint_requires_one_matching_nonzero_vehicle(self):
        def moment(ids):
            return f"a31.resume_moment conversations=0 vehicle={ids} cinematic=0"

        self.loaded.append(moment("0/0"))
        self.check()  # Ordinary on-foot checkpoints are still valid.
        self.loaded.pop()
        self.opts.require_vehicle = True
        valid = moment("1500000484/1500000484")
        seat = "vehicle=1500000484 seat=0 driver=1 seated=1 human=1 control=1"
        self.written.append("a31.resume_seat phase=save " + seat)
        self.loaded.append("a31.resume_seat phase=load " + seat)
        baseline = self.loaded
        for records in ([], [moment("0/0")], [moment("484/0")], [moment("0/484")],
                        [moment("484/485")], [moment("484/4840")], [valid, valid],
                        [valid, moment("0/0")], [moment("484/484x")]):
            with self.subTest(records=records), self.assertRaisesRegex(ValueError, "vehicle"):
                self.loaded = baseline + records
                self.check()
        self.loaded = baseline + [valid]
        self.check()

    def test_occupied_checkpoint_cannot_silently_change_seats(self):
        self.opts.require_vehicle = True
        self.loaded.append("a31.resume_moment conversations=0 vehicle=81/81 cinematic=0")
        passenger = "vehicle=81 seat=1 driver=0 seated=1 human=1 control=1"
        self.written.append("a31.resume_seat phase=save " + passenger)
        baseline = self.loaded
        loaded = "a31.resume_seat phase=load " + passenger
        self.loaded = baseline + [loaded]
        self.check()
        for old, new in (("seat=1", "seat=2"), ("seat=1", "seat=-1"), ("driver=0", "driver=1"),
                         ("seated=1", "seated=0"), ("human=1", "human=0"), ("control=1", "control=0"),
                         ("vehicle=81", "vehicle=82"), ("phase=load", "phase=save")):
            with self.subTest(old=old), self.assertRaisesRegex(ValueError, "vehicle"):
                self.loaded = baseline + [loaded.replace(old, new)]
                self.check()
        for rows in ([], [loaded, loaded]):
            with self.subTest(rows=rows), self.assertRaisesRegex(ValueError, "vehicle"):
                self.loaded = baseline + rows
                self.check()
        self.loaded = baseline + [loaded]
        self.written.pop()
        with self.assertRaisesRegex(ValueError, "vehicle"):
            self.check()

    def test_vehicle_requirement_is_opt_in_for_checkpoint_runs(self):
        settings = ["M02", "--checkpoint-goal", "11"]
        self.assertFalse(run_campaign_pilot.parse_options(settings).require_vehicle)
        self.assertTrue(run_campaign_pilot.parse_options(settings + ["--require-vehicle"]).require_vehicle)

    def test_reject_conflicting_or_unbounded_checkpoint_settings(self):
        for flags in [["--require-vehicle"], ["--checkpoint-goal", "0"], ["--checkpoint-goal", "129"],
                      ["--observe-through-goal", "5"],
                      ["--checkpoint-goal", "5", "--observe-through-goal", "5"],
                      ["--checkpoint-goal", "5", "--observe-through-goal", "129"],
                      ["--checkpoint-goal", "5", "--observe-through-goal", "6", "--assist"],
                      ["--checkpoint-goal", "5", "--observe-through-goal", "6", "--steps", "33,50"],
                      ["--carry-ranks"], ["--checkpoint-goal", "5", "--missions", "5"],
                      ["--checkpoint-goal", "5", "--restarts", "1"],
                      ["--checkpoint-goal", "5", "--load-frames", "36001"],
                      ["--load-frames", "600"], ["--load-save", str(self.root / "missing")]]:
            with self.subTest(flags=flags), contextlib.redirect_stderr(io.StringIO()), \
                    self.assertRaises(SystemExit) as error:
                run_campaign_pilot.parse_options(["M08", *flags])
            self.assertEqual(error.exception.code, 2)

    def test_start_save_and_later_checkpoint_use_different_files(self):
        args = ["M02", "--load-save", str(self.save), "--checkpoint-goal", "2",
                "--binary", str(self.root / "host"), "--retail", str(self.root),
                "--output", str(self.root / "output")]
        opts = run_campaign_pilot.parse_options(args)
        self.assertEqual(opts.restarts, 0)
        with mock.patch.object(run_campaign_pilot.subprocess, "Popen") as launch:
            _, log = run_campaign_pilot.play(opts, 33)
        env = launch.call_args.kwargs["env"]
        self.assertEqual(env["A31_HOST_PILOT_CHECKPOINT_GOAL"], "2")
        self.assertEqual(env["A31_HOST_PILOT_SAVE"], r"save\pilotstart.sav")
        folder = log.parent / "user/save"
        self.assertEqual((folder / "pilotstart.sav").read_bytes(), self.save.read_bytes())
        self.assertFalse((folder / "hostresume.sav").exists())
        chain = run_campaign_pilot.parse_options(args + ["--missions", "2"])
        self.assertEqual((chain.missions, chain.restarts, chain.checkpoint_goal), (2, 0, 2))
        for invalid in (["--missions", "11"], ["--restarts", "1"]):
            with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
                run_campaign_pilot.parse_options(args + invalid)

    def test_checkpoint_defaults_are_independent_of_normal_restarts(self):
        chain = run_campaign_pilot.parse_options(["M13", "--checkpoint-goal", "2", "--missions", "2",
                                                  "--restarts", "3"])
        self.assertEqual((chain.missions, chain.restarts), (2, 3))
        self.assertEqual(run_campaign_pilot.parse_options(["M08"]).restarts, 10)
        save = run_campaign_pilot.parse_options(["M08", "--checkpoint-goal", "12"])
        self.assertEqual((save.restarts, save.load_frames), (0, 600))
        load = run_campaign_pilot.parse_options(["M08", "--load-save", str(self.save)])
        self.assertEqual(load.restarts, 0)


class PrisonExitTests(unittest.TestCase):
    def test_m08_requires_key_possession_live_exit_and_objectives(self):
        route = (ROOT / "tools/campaign_pilot/M08.route").read_text()
        commands = [line.split("#", 1)[0].strip() for line in route.splitlines()]
        self.assertIn("keys-not 2", commands)
        start = commands.index("goto 100050 direct")
        self.assertEqual(commands[start:start + 7], [
            "goto 100050 direct", "kill M08_Nod_Warden limit=300 direct",
            "take-key Level_02_Keycard value=2 limit=60 direct", "goto 100007 limit=300 direct",
            "goto 100349 direct", "until-objective-pending 802 limit=60 direct",
            "until-objective-done 801 limit=60 direct"])

    def test_big_elevator_boards_before_the_lower_exit(self):
        route = [(verb, " ".join(target)) for _, verb, target in
                 goals(ROOT / "tools/campaign_pilot/M08.route")]
        lift = route.index(("goto", "100018"))
        self.assertEqual(route[lift + 1:lift + 5], [
            ("at", "39.9 514.7 -22.6"), ("jump", "44.7 514.7 -22.6"),
            ("ride", "-78"), ("goto", "109602")])

    def test_production_route_parser_pickup_and_key_guards(self):
        def fragment(first, last):
            start = SOURCE.index(first)
            return SOURCE[start:SOURCE.index(last, start)]

        program = r'''
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
@ROUTE@
int Pickup_ID, drops, Path_Failures;
float Path_Time;
void Log(const char *, ...) {}
void Drop_Path() { ++drops; }
bool collect(Goal *Goals, int Current, bool empty = false) {
    auto Out_Of_Goals = [=]() { return empty; };
    @DIRECT@
    return true;
}
struct Card { bool pending; bool Is_Delete_Pending() { return pending; } };
struct Player {
    int keys = 0;
    bool Has_Key(int key) { return keys & (1 << key); }
    void Give_Key(int key) { keys |= 1 << key; }
    void Remove_Key(int key) { keys &= ~(1 << key); }
} player, *Star = &player;
int Keys_Lent, Keys_Not;
void lend(int near_by) {
    @LEND@
}
int outcome(Goal goal, Card *object) {
    auto is = [&](const char *verb) { return !strcmp(goal.verb, verb); };
    @KEY@
    return 2; // continue towards the card
}
int main() {
    Goal route[3];
    assert(Read_Route("goto 100050\ntake-key Level_02_Keycard value=2 limit=60 direct\n"
                      "at 1 2 3 direct # note\n", route) == 3);
    assert(!route[0].direct && route[1].direct && route[2].direct);
    assert(!strcmp(route[2].target, "1 2 3"));
    Goal key = route[1];
    assert(!strcmp(key.target, "Level_02_Keycard") && key.value == 2 && key.limit == 60);
    Pickup_ID = 106078;
    assert(collect(route, 0) && Pickup_ID == 106078);
    assert(!collect(route, 1) && !Pickup_ID && drops == 1 && Path_Time < 0);
    assert(!collect(route, 1) && drops == 1);
    assert(collect(nullptr, 0, true));
    Goal door[2];
    assert(Read_Route("goto 2000458 no-pickups\ngoto 2000037\n", door) == 2);
    assert(!door[0].direct && door[0].skip_pickups && !strcmp(door[0].target, "2000458"));
    Pickup_ID = 27;
    assert(!collect(door, 0) && !Pickup_ID && drops == 2);
    assert(!door[1].skip_pickups && collect(door, 1));
    Card live{false}, gone{true};
    Keys_Not = 1 << 2;
    player.Give_Key(1);
    lend((1 << 1) | (1 << 2));
    assert(!player.Has_Key(1));
    lend(0);
    assert(player.Has_Key(1) && !player.Has_Key(2));
    assert(!outcome(key, nullptr) && !outcome(key, &gone) && outcome(key, &live) == 2);
    player.Give_Key(2);
    lend(1 << 2);
    assert(outcome(key, nullptr) == 1 && outcome(key, &live) == 1);
    for (float invalid : {-1.f, 0.f, 2.5f, 31.f}) {
        key.value = invalid;
        assert(!outcome(key, &live));
    }
}
'''
        program = program.replace('@ROUTE@', fragment('struct Goal {', 'class Pilot {'))
        program = program.replace('@DIRECT@', fragment('if (!Out_Of_Goals() && (Goals[Current].direct || Goals[Current].skip_pickups))',
                                                       'const char *verb = Out_Of_Goals()'))
        program = program.replace('@LEND@', fragment('for (int key = 1; key < 31; ++key)', '\n}'))
        program = program.replace('@KEY@', fragment('if (is("take-key")) {', 'if (object) Goal_Object'))
        with tempfile.TemporaryDirectory() as folder:
            binary = Path(folder) / 'prison'
            subprocess.run(['c++', '-std=c++17', '-fsanitize=address,undefined', '-x', 'c++',
                            '-', '-o', str(binary)], check=True, input=program, text=True)
            subprocess.run([str(binary)], check=True)


class PilotPathTests(unittest.TestCase):
    def test_stalled_pickup_returns_control_to_current_waypoint(self):
        start = SOURCE.index('if (!object) {', SOURCE.index('bool Pilot::Collect()'))
        stop = SOURCE.index('\n}', start)
        program = r'''
#include <algorithm>
#include <cassert>
#include <vector>
struct Point {
    float x, z;
    Point operator-(Point p) const { return {x-p.x, z-p.z}; }
    float Length2() const { return x*x + z*z; }
    float Length() const { return __builtin_sqrtf(Length2()); }
};
struct PowerUpGameObj { int Get_ID() const { return 42; } } item;
Point Where(PowerUpGameObj *) { return {-67.3f, 12.9f}; }
PowerUpGameObj *Pick_Pickup() { return &item; }
const char *Preset(PowerUpGameObj *) { return "POW_Armor_050"; }
void Log(const char *, ...) {}
struct Pilot {
    Point Position{-61.6f, 9.2f}, Pickup_Origin{};
    int Ignored[32]{}, Ignored_Count = 0, Pickup_ID = 0, Path_Failures = 0, Unstick_Count = 0;
    float Step, Now = 0, Pickup_Time, Pickup_Limit, Pickup_Still, Path_Time;
    float Sidestep_Until = 0, Unstick_Until = 0;
    bool Exploring = false, Assisted = false, path = false;
    std::vector<int> Trail;
    void Drop_Path() { path = false; }
    void Go_To(Point, float) { path = true; }
    bool collect(float step) {
        Now += step;
        Step = step;
        auto *object = Pickup_ID ? &item : nullptr;
        @COLLECT@
    }
};
int main() {
    for (float step : {0.016f, 0.033f, 0.050f}) {
        Pilot p{};
        assert(p.collect(step));
        p.Exploring = true;
        p.Trail.push_back(1);
        p.Path_Failures = p.Unstick_Count = 2;
        p.Sidestep_Until = p.Unstick_Until = p.Path_Time = 5;
        while (p.collect(step)) {
            p.Position.x += p.Position.x > -61.6f ? -0.08f : 0.08f;
            assert(p.Now < 2.7f);
        }
        assert(p.Now >= 2.5f && !p.Pickup_ID && !p.path && !p.Exploring && p.Trail.empty());
        assert(p.Ignored_Count == 1 && p.Ignored[0] == 42 && p.Path_Time < 0);
        assert(!p.Path_Failures && !p.Unstick_Count && !p.Sidestep_Until && !p.Unstick_Until);
    }
    Pilot moving{};
    assert(moving.collect(0.033f) && moving.collect(3)); // one long frame
    for (int i = 0; i < 140; ++i) {
        if (i == 35) moving.Position.x += 0.75f; // walking away around a corner
        if (i == 70 || i == 105) moving.Position.z += 0.75f; // climbing
        assert(moving.collect(0.033f) && moving.Pickup_ID == 42);
    }
    Pilot original{};
    original.Assisted = true;
    for (int i = 0; i < 60; ++i) assert(original.collect(0.05f));
    assert(original.Pickup_ID == 42 && original.Ignored_Count == 0);
}
'''
        with tempfile.TemporaryDirectory() as directory:
            binary = Path(directory) / "pilot-pickup"
            subprocess.run(["c++", "-std=c++17", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-no-pie", "-x", "c++", "-", "-o", str(binary)],
                           input=program.replace("@COLLECT@", SOURCE[start:stop]), text=True, check=True)
            subprocess.run([str(binary)], check=True)

    def test_vehicle_change_returns_both_solves_and_releases_the_previous_path(self):
        start = SOURCE.index("void Pilot::Read_World()")
        read = SOURCE[SOURCE.index("VehicleGameObj *ride =", start):SOURCE.index("if (Star) Star->Get_Position", start)]
        start = SOURCE.index("void Pilot::Drop_Path()")
        drop = SOURCE[start:SOURCE.index("\n}", start) + 2]
        code = r'''
#include <cassert>
#include <cstddef>
struct VehicleGameObj {};
struct Player {
    VehicleGameObj *vehicle = nullptr;
    VehicleGameObj *Get_Vehicle() { return vehicle; }
};
struct PathClass { enum Action { ACTION_NONE, BUSY }; };
struct PathMgrClass {
    static void Return_Path_Object(int *counter) { assert((*counter)++ == 0); }
};
#define REF_PTR_RELEASE(p) do { if (p) { ++*p; p = nullptr; } } while(0)
struct Pilot {
    Player *Star;
    VehicleGameObj *Ride;
    int *Path, *Solver, *Next_Solver;
    float Ride_Health = 0, Path_Time = 9;
    int Path_Failures = 3, Next_For = 4;
    PathClass::Action Path_Action = PathClass::BUSY;
    void Drop_Path();
    void Log(const char *, ...) {}
    float Vigour(VehicleGameObj *) { return 1; }
    void Read() {
''' + read + r'''
    }
};
''' + drop + r'''
int main() {
    VehicleGameObj a, b;
    VehicleGameObj *bodies[] = {nullptr, &a, &b};
    for (auto before : bodies) for (auto after : bodies) {
        Player player{after};
        int path = 0, active = 0, ahead = 0;
        Pilot p{&player, before, &path, &active, &ahead};
        p.Read();
        p.Read();
        assert(p.Ride == after);
        if (before == after) {
            assert(!path && !active && !ahead && p.Path && p.Solver && p.Next_Solver);
            assert(p.Path_Action == PathClass::BUSY && p.Path_Failures == 3 && p.Next_For == 4);
        } else {
            assert(path == 1 && active == 1 && ahead == 1);
            assert(!p.Path && !p.Solver && !p.Next_Solver);
            assert(p.Path_Action == PathClass::ACTION_NONE && !p.Path_Failures);
            assert(p.Next_For == -1 && p.Path_Time < -1);
        }
    }
}
'''
        with tempfile.TemporaryDirectory() as directory:
            binary = Path(directory) / "pilot-path"
            subprocess.run(["c++", "-std=c++17", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-no-pie", "-x", "c++", "-", "-o", str(binary)],
                           input=code, text=True, check=True)
            subprocess.run([str(binary)], check=True)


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
        retry_start = SOURCE.index('static bool Retry_Boarding(')
        retry = SOURCE[retry_start:SOURCE.index('\n}', retry_start) + 2]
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
    const Goal roof{"jump", "1200.6 558.2 32.4", 0.8f};
    Vector3 target{};
    assert(Retry_Boarding(roof, {1204.9f, 558.3f, 32.4f}, target));
    assert(target.X == 1200.6f && target.Y == 558.2f);
    assert(!Retry_Boarding(roof, {1200.9f, 558.2f, 32.5f}, target));
    assert(!Retry_Boarding(roof, {1204.9f, 558.3f, 30}, target));
    assert(!Retry_Boarding(roof, {1204.9f, 558.3f, 23.1f}, target));
    assert(!Retry_Boarding(roof, {1210, 558.3f, 32.4f}, target));
    assert(!Retry_Boarding({"escort", "1 2 0", 1}, {4, 2, 0}, target));
}
'''
        with tempfile.TemporaryDirectory() as directory:
            binary = Path(directory) / 'boarding'
            subprocess.run(['c++', '-std=c++17', '-fsanitize=address,undefined',
                            '-x', 'c++', '-', '-o', str(binary)], check=True,
                           input=program.replace('@PREDICATE@', retry + SOURCE[start:stop]), text=True)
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
            assert(!Work("rally", target));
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
