import pathlib
import unittest

from tools.test_m10_follow_up_fixes import block


ROOT = pathlib.Path(__file__).resolve().parents[1]
PROBE = ROOT / "tools" / "host_a30_definitions" / "m08_raveshaw_probe.h"
MAIN = ROOT / "tools" / "host_a30_definitions" / "a31_interactive_main.cpp"


class M08RaveshawHostContract(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.probe = PROBE.read_text(encoding="utf-8")
        cls.main = MAIN.read_text(encoding="utf-8")

    def test_original_owners_remain_authoritative(self):
        for forbidden in (
            "Mission_Complete(",
            "Set_Objective_Status(",
            "Add_Objective(",
            "Send_Custom_Event(",
            "Create_Object(\"Raveshaw\"",
        ):
            self.assertNotIn(forbidden, self.probe)

    def test_authored_triggers_and_boss_are_observed(self):
        for required in (
            "M08_Activate_Objective_802",
            "M08_Activate_Objective_803",
            "M08_Activate_Midtro",
            '"Raveshaw"',
            "STATUS_ACCOMPLISHED",
            "STATUS_IS_PENDING",
        ):
            self.assertIn(required, self.probe)

    def test_both_reload_boundaries_are_wired(self):
        self.assertIn('strcmp(raveshaw, "midtro")', self.main)
        self.assertIn('strcmp(raveshaw, "boss")', self.main)
        self.assertIn("raveshaw_probe.Checkpoint(m08_boss_save, false)", self.main)
        self.assertIn("raveshaw_probe.Checkpoint(m08_boss_save, true)", self.main)

    def test_805_changes_only_at_victory(self):
        checkpoint = block(self.probe, "bool Checkpoint(")
        passed = block(self.probe, "bool Passed(")
        self.assertIn("Status(805) != ObjectiveManager::STATUS_IS_PENDING", checkpoint)
        self.assertIn("Status(805) == ObjectiveManager::STATUS_ACCOMPLISHED", passed)
        self.assertNotIn("Status(805) == ObjectiveManager::STATUS_IS_PENDING", passed)


if __name__ == "__main__":
    unittest.main()
