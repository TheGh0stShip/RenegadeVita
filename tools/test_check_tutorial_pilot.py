"""An engine win can still have missing lessons or assisted progress."""
import unittest

from tools.check_tutorial_pilot import PREFIX, route_events, verify


class TutorialPilotTests(unittest.TestCase):
    route = "# setup\nkeys-not 1\nwait value=30\ngoto 400037 limit=90 # entrance\n"

    def setUp(self):
        self.lines = [PREFIX + "begin mission=M00_Tutorial.mix goals=2 class=UNASSISTED",
                      "a31.campaign_pilot_route_loaded=true"]
        self.rows = [
            "goal_begin 1 line=3 wait  #",
            "objective id=6 type=1 status=3",
            "goal_done 1 wait  seconds=30.0",
            'message "jumping and climbing."',
            'message "one for health and one for armor."',
            'message "This is the Infantry Barracks."',
            "goal_begin 2 line=4 goto 400037 #entrance",
            'message "This is the Tiberium Refinery."',
            "goal_target_absent target=400037",
            "goal_done 2 goto 400037 seconds=1.0",
            *(["lift_moves model=MNHND_ELEV01 ride=1"] * 6),
            "objective id=6 type=1 status=0",
            "objective id=6 type=1 status=1",
            "mission_won goal=3/2 none",
        ]
        self.end = ["a31.campaign_pilot_deaths=0", "a31.campaign_pilot_mission_won=true",
                    "A3.1 original M00_Tutorial.mix pilot runtime: PASS"]

    def trace(self):
        return self.lines + [PREFIX + "t=1.00 pos=0,0,0 " + row for row in self.rows] + self.end

    def test_complete(self):
        self.assertEqual(route_events(self.route)[-1], ("done", 2, "goto 400037"))
        self.assertEqual(verify(self.trace(), self.route), 2)

    def test_incomplete_traces(self):
        log = self.trace()
        for i, line in enumerate(log):
            if "goal_target_absent" in line:
                self.assertEqual(verify(log[:i] + log[i + 1:], self.route), 2)
                with self.assertRaisesRegex(ValueError, "absent target 400005"):
                    verify(log[:i] + [line.replace("400037", "400005")] + log[i + 1:], self.route)
                continue
            with self.subTest(line=line), self.assertRaises(ValueError):
                verify(log[:i] + log[i + 1:], self.route)

    def test_no_credit_for_a_late_message_or_repeated_lesson(self):
        self.rows[7], self.rows[8] = self.rows[8], self.rows[7]
        with self.assertRaisesRegex(ValueError, "absent target 400037"):
            verify(self.trace(), self.route)
        self.rows[7], self.rows[8] = self.rows[8], self.rows[7]
        self.rows.insert(4, self.rows[4])
        with self.assertRaisesRegex(ValueError, "health lessons 2"):
            verify(self.trace(), self.route)

    def test_reject_assists_restarts_or_mixed_runs(self):
        good = self.trace()
        for old, new in [("UNASSISTED", "ASSISTED"), ("deaths=0", "deaths=1"),
                         ("mission_won=true", "mission_won=false"), ("status=1", "status=0"),
                         ("goal_done 2", "goal_done 1"), ("goto 400037", "goto 400038")]:
            with self.subTest(change=new), self.assertRaises(ValueError):
                verify([line.replace(old, new) for line in good], self.route)
        with self.assertRaises(ValueError):
            verify(good + good, self.route)
        for event in ["assist total teleports=0 skipped_goals=0 restored=1",
                      "goal_blocked goal=1", "restart restarts=1", "star_killed"]:
            with self.subTest(event=event), self.assertRaises(ValueError):
                verify(good[:2] + [PREFIX + event] + good[2:], self.route)


if __name__ == "__main__":
    unittest.main()

# Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
# GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
