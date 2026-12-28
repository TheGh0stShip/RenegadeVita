"""Synthetic pilot logs and native chunks for the M02 dam comparisons."""
import struct
import unittest

from tools import check_m02_dam as dam
from tools.test_tutorial_checkpoints import chunk, micro, objective
from tools.tutorial_checkpoints import CHUNKID_COMBAT, COMBAT_OBJECTIVES, LEVEL_DATA, LEVEL_INFO


def word(tag, value):
    return micro(tag, struct.pack("<I", value))


def soldier(token, player, ring):
    base = chunk(627001122, chunk(910991407, word(3, player)), True)
    ref = chunk(627001124, chunk(913991844, word(3, token)), True)
    parents = base + ref
    for tag in (207011212, 910991155, 418001841, 910991119, 909991656):
        parents = chunk(tag, parents, True)
    fields = chunk(909991657, ring)
    return chunk(0x4010E, chunk(0x100101, parents + fields, True), True)


def save(status, keys, *, player=31, token=22, extra=b"", ring=None, other=0):
    level = micro(1, b"M02.lsd\0") + word(2, 0) + micro(3, b"A\0\0\0")
    # A non-player character comes first and has a different key ring.
    objects = soldier(11, 30, word(15, 64)) + soldier(22, player, word(15, keys) if ring is None else ring)
    objects = chunk(916991654, chunk(916991653, objects + extra, True), True)
    star = chunk(916991655, chunk(916991712, chunk(913991844, word(4, token)), True), True)
    goals = chunk(COMBAT_OBJECTIVES, objective(201, other, 3) + objective(203, status, 1), True)
    return chunk(LEVEL_INFO, level) + chunk(LEVEL_DATA, chunk(CHUNKID_COMBAT, objects + star + goals, True), True)


class ApproachTests(unittest.TestCase):
    def setUp(self):
        self.begin = ("A4 campaign pilot: begin mission=M02.mix goals=27 class=UNASSISTED\n"
                      "a31.campaign_pilot_route_loaded=true\n")
        self.prefix = "A4 campaign pilot: t=1.00 pos=985.2,880.2,34.2 "
        self.events = "".join(self.prefix + event + "\n" for event in (
            "objective id=203 type=1 status=0", "objective id=209 type=2 status=0",
            "objective id=203 type=1 status=1", "goal_target_absent target=400270",
            "goal_begin 7 line=8 goto 405116 #",
            "zone_enter goal=7 zone=405116 player=31",
            "goal_done 7 goto 405116 seconds=1.0", "goal_begin 8 line=9 goto 405117 #",
        ))
        self.events += "".join("A4 campaign pilot: t=2.00 pos=1033.3,881.6,34.2 " + event + "\n" for event in (
            "goal_done 8 goto 405117 seconds=1.0", "zone_enter goal=8 zone=405117 player=31",
            "objective id=209 type=2 status=1",
        ))

    def test_only_the_current_attempt_through_arrival_counts(self):
        from tools.check_m02_approach import differences, snapshot
        first = self.begin + self.prefix + "objective id=201 type=1 status=0\n"
        second = self.begin.replace("route_loaded", "restarted") + self.events
        result = snapshot(first + second)
        self.assertEqual((result.attempt, result.position), (2, "1033.3,881.6,34.2"))
        self.assertEqual(result.objectives, {203: (1, 1), 209: (2, 0)})
        base = snapshot(self.begin + self.events)
        self.assertEqual(differences(base, result), [])
        changed = self.events.replace("209 type=2 status=0", "209 type=2 status=1")
        self.assertEqual(differences(base, snapshot(self.begin + changed)), [209])
        with self.assertRaises(ValueError):
            differences(base, snapshot(self.begin + changed.replace("209 ", "208 ")))

    def test_missing_or_ambiguous_markers_are_not_arrivals(self):
        from tools.check_m02_approach import snapshot
        valid = self.begin + self.events
        for log in (
            valid.replace("400270", "405117"), valid.replace("400270", "405116"),
            valid.replace("405116", "405115"), valid.replace("goto 405117", "goto 405118"),
            valid.replace("goal_done 8", "goal_done 9"), valid.replace("UNASSISTED", "ASSISTED"),
            valid.replace("route_loaded=true", "route_loaded=false"), valid + self.prefix + "assist total\n",
            valid.replace("203 type=1 status=1", "203 type=1 status=0"),
            valid + valid.replace("route_loaded", "restarted"),
            valid.replace("objective id=209", "objective id=bad"),
            valid.replace("t=1.00", "t=.."),
            valid.replace("goal_done 7", "restart goal=7/27"),
        ):
            with self.subTest(log=log), self.assertRaises(ValueError):
                snapshot(log)

    def test_full_and_checkpoint_routes_have_different_goal_numbers(self):
        from tools.check_m02_approach import snapshot
        for count, goal in ((46, 27), (27, 8), (23, 4), (21, 2)):
            with self.subTest(count=count):
                begin = self.begin.replace("goals=27", f"goals={count}")
                events = self.events.replace("goal_done 7 ", f"goal_done {goal-1} ")
                events = events.replace("goal_done 8 ", f"goal_done {goal} ")
                for token in ("goal_begin ", "zone_enter goal="):
                    events = events.replace(token + "7 ", f"{token}{goal-1} ")
                    events = events.replace(token + "8 ", f"{token}{goal} ")
                self.assertEqual(snapshot(begin + events).objectives[203], (1, 1))
                with self.assertRaises(ValueError):
                    snapshot(begin + events.replace(f"goal_done {goal} ", "goal_done 99 "))

    def test_real_zone_callbacks_must_belong_to_one_player_and_attempt(self):
        from tools.check_m02_approach import snapshot
        first = self.prefix + "zone_enter goal=7 zone=405116 player=31\n"
        done = self.prefix + "goal_done 7 goto 405116 seconds=1.0\n"
        valid = self.begin + self.events
        self.assertIn(first, valid)
        second = self.prefix + "goal_begin 8 line=9 goto 405117 #\n"
        late = valid.replace(first, "").replace(second, second + first)
        self.assertEqual(snapshot(late).position, "1033.3,881.6,34.2")
        for log in (
            valid.replace(first, ""), valid.replace(first, first * 2),
            valid.replace(first, "") + first, valid.replace(done + second, second + done),
            valid.replace(first, "").replace("A4 campaign pilot: t=2.00 pos=1033.3,881.6,34.2 zone_enter",
                                            first + "A4 campaign pilot: t=2.00 pos=1033.3,881.6,34.2 zone_enter"),
            valid.replace(done, done * 2), valid.replace("zone=405117 player=31", "zone=405117 player=32"),
            valid.replace("1033.3,881.6,34.2", "985.2,880.2,34.2"),
            valid.replace("t=2.00", "t=1.00"), valid.replace("t=2.00", "t=0.01"),
            valid.replace("zone_enter goal=7", "zone_enter goal=8"),
            valid.replace("zone_enter goal=8", "unrecorded goal=8"),
            self.begin + first + valid.replace(first, "").replace("route_loaded", "restarted"),
        ):
            with self.subTest(log=log), self.assertRaises(ValueError):
                snapshot(log)


class DamSaveTests(unittest.TestCase):
    def test_scientist_transition_requires_the_exact_player_keys_and_objective_delta(self):
        start = dam.Progress(31, 64, {201: (1, 0), 203: (1, 1), 207: (2, 0)})
        end = dam.Progress(31, 66, {201: (1, 1), 203: (1, 1), 205: (1, 0), 207: (2, 0)})
        dam.verify_scientist(start, end)
        for changed in [dam.Progress(30, 66, end.objectives), dam.Progress(31, 64, end.objectives),
                        dam.Progress(31, 66, {**end.objectives, 201: (1, 0)}),
                        dam.Progress(31, 66, {**end.objectives, 203: (1, 0)}),
                        dam.Progress(31, 66, {**end.objectives, 205: (2, 0)}),
                        dam.Progress(31, 66, {**end.objectives, 205: (1, 1)}),
                        dam.Progress(31, 66, {**end.objectives, 207: (2, 1)})]:
            with self.subTest(changed=changed), self.assertRaises(ValueError):
                dam.verify_scientist(start, changed)
        for changed in [end, dam.Progress(31, 0, start.objectives),
                        dam.Progress(31, 64, {**start.objectives, 205: (1, 0)})]:
            with self.subTest(changed=changed), self.assertRaises(ValueError):
                dam.verify_scientist(changed, end)

    def test_selects_player_by_reference_and_keeps_other_keys(self):
        before = dam.inspect(save(0, 2))
        after = dam.inspect(save(1, 66))
        self.assertEqual((before.player, before.keys), (31, 2))
        dam.verify(before, after, [before], [after, after])

    def test_wrong_or_unresolved_player_is_rejected(self):
        for data in (save(0, 0, token=0), save(0, 0, token=23), save(0, 0, player=0),
                     save(0, 0, extra=soldier(22, 32, word(15, 0)))):
            with self.assertRaises(ValueError):
                dam.inspect(data)

    def test_rejects_invalid_map_keys_and_envelope(self):
        valid = save(0, 0)
        for broken in (valid.replace(b"M02.lsd", b"M03.lsd"), valid[:-1],
                       save(0, 0, ring=b""), save(0, 0, ring=word(15, 0) * 2),
                       save(0, 0, ring=micro(15, b"\0\0"))):
            with self.assertRaises(ValueError):
                dam.inspect(broken)

    def test_only_the_expected_event_and_key_can_change(self):
        before = dam.inspect(save(0, 2))
        for data in (save(0, 66), save(1, 2), save(1, 64), save(1, 66, other=1),
                     save(1, 66, player=32), save(2, 66)):
            with self.assertRaises(ValueError):
                dam.verify(before, dam.inspect(data))
        with self.assertRaises(ValueError):
            dam.verify(dam.inspect(save(0, 66)), dam.inspect(save(1, 66)))

    def test_every_device_copy_is_checked(self):
        before = dam.inspect(save(0, 0))
        after = dam.inspect(save(1, 64))
        with self.assertRaisesRegex(ValueError, "pending copy"):
            dam.verify(before, after, [before, after])
        with self.assertRaisesRegex(ValueError, "completed copy"):
            dam.verify(before, after, [before], [after, dam.inspect(save(1, 0))])


def handoff_log():
    events = (
        "objective id=203 type=1 status=0", "objective id=201 type=1 status=0",
        "goal_target_absent target=400270",
        "objective id=203 type=1 status=1", "goal_done 6 take-key 1111116 seconds=1.0",
        "objective id=205 type=1 status=0", "objective id=201 type=1 status=1",
        "goal_done 21 take-key Level_01_Keycard seconds=1.0",
        "goal_done 25 ride 23.1 seconds=0.0", "goal_done 26 goto 400194 seconds=1.0",
        "mission_won goal=27/27 wait  health=24/0",
    )
    return "\n".join([
        "a31.mission_ranks_loaded=true,count=0,error=0", "a31.campaign_checkpoint_present=true",
        "a31.campaign_resume_archive_admitted=true", "a31.campaign_checkpoint_restored=true",
        "A4 campaign pilot: begin mission=M02.mix goals=27 class=UNASSISTED",
        "a31.campaign_pilot_route_loaded=true",
        *(f"A4 campaign pilot: t={i}.00 pos=0,0,0 {event}" for i, event in enumerate(events)),
        "a31.campaign_pilot_deaths=0", "a31.campaign_pilot_mission_won=true",
        "a31.stage=campaign_original_score_movie_level_handoff",
        "a31.campaign_handoff_original_end_game=true", "a31.campaign_handoff_next_archive=M03.mix",
        "a31.campaign_handoff_state_saved=true", "a31.campaign_pilot_handed_off=true",
        "A3.1 original M02.mix pilot runtime: PASS", "a31.mission_ranks_loaded=true,count=1,error=0",
        "a31.campaign_handoff_state_restored=true", "a31.campaign_handoff_vitals health=100/100 restored=1",
        "a31.campaign_handoff_inventory_restored=true",
        "A4 campaign pilot: begin mission=M03.mix goals=45 class=UNASSISTED",
        "a31.campaign_pilot_route_loaded=true",
        "A4 campaign pilot: t=12.00 pos=0,0,0 status goal=1/45 at x control=1 cinematic=0 state=0",
        "A4 campaign pilot: t=13.00 pos=0,0,0 goal_done 1 at -91.5 -98.0 -0.3 seconds=1.0",
        "A4 campaign pilot: end reason=blocked mission=M03.mix goal=15/45",
        "a31.campaign_pilot_mission_won=false", "A3.1 original M03.mix pilot runtime: FAIL",
    ])


class DamHandoffTests(unittest.TestCase):
    ranks = b"RVRANK1\nCOUNT 1\nM02 3\nEND\n"

    def test_checks_entry_even_if_the_next_mission_later_fails(self):
        self.assertEqual(dam.verify_handoff(handoff_log(), self.ranks), 3)

    def test_rejects_wrong_route_missing_progress_and_invalid_arrival(self):
        for original, changed in [
                ("UNASSISTED", "ASSISTED"), ("target=400270", "target=400194"),
                ("checkpoint_restored=true", "checkpoint_restored=false"),
                ("203 type=1 status=1", "203 type=1 status=0"), ("201 type=1", "211 type=1"),
                ("205 type=1", "205 type=2"), ("take-key 1111116", "skip"),
                ("Level_01_Keycard", "skip"), ("ride 23.1", "ride 32.4"),
                ("mission_won goal", "restart goal"), ("deaths=0", "deaths=1"),
                ("next_archive=M03", "next_archive=M04"), ("count=1", "count=2"),
                ("restored=1", "restored=0"), ("inventory_restored=true", "inventory_restored=false"),
                ("control=1", "control=0"), ("goal_done 1 at", "goal_begin 1 at")]:
            with self.subTest(original=original), self.assertRaises(ValueError):
                dam.verify_handoff(handoff_log().replace(original, changed), self.ranks)

    def test_rejects_bad_rank_duplicate_win_and_undeclared_assistance(self):
        with self.assertRaises(ValueError):
            dam.verify_handoff(handoff_log(), self.ranks.replace(b"M02", b"M01"))
        for line in ("a31.campaign_pilot_mission_won=true", "A4 campaign pilot: t=1.0 pos=x assist heal"):
            with self.assertRaises(ValueError):
                dam.verify_handoff(handoff_log().replace("a31.stage=", line + "\na31.stage="), self.ranks)
