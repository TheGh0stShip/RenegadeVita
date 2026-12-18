import pathlib
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[1]
PROBE = ROOT / "tools" / "host_a30_definitions" / "m09_mobius_probe.h"
MAIN = ROOT / "tools" / "host_a30_definitions" / "a31_interactive_main.cpp"


class M09MobiusHostContract(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.probe = PROBE.read_text(encoding="utf-8")
        cls.main = MAIN.read_text(encoding="utf-8")

    def test_original_mission_owners_remain_authoritative(self):
        for forbidden in (
            "Mission_Complete(",
            "Set_Objective_Status(",
            "Add_Objective(",
            "Send_Custom_Event(",
            "mobius->Set_Position(",
            "Mobius()->Set_Position(",
        ):
            self.assertNotIn(forbidden, self.probe)

    def test_authored_progression_is_observed(self):
        for required in (
            "M09_Containment_Key_1",
            "M09_Containment_Key_2",
            "M09_Elevator_All_Zone",
            "M09_Surface_Objective",
            "M09_Evac_Point_Objective",
            "STATUS_ACCOMPLISHED",
            "STATUS_IS_PENDING",
        ):
            self.assertIn(required, self.probe)

    def test_complete_authored_escort_route_is_present(self):
        for required_zone in (
            "2000634",
            "2000894",
            "2000591",
            "2003038",
            "2000971",
        ):
            self.assertIn(required_zone, self.probe)

    def test_host_driver_is_explicitly_opt_in_and_result_checked(self):
        self.assertIn('getenv("A31_HOST_M09_MOBIUS")', self.main)
        self.assertIn("mobius_probe.Step", self.main)
        self.assertIn("mobius_probe.Passed", self.main)
        self.assertIn('Print_Text("campaign_handoff_next_archive"', self.main)

    def test_active_escort_reload_is_checked_before_resuming(self):
        self.assertIn('strcmp(mobius, "escort")', self.main)
        self.assertIn("mobius_probe.Checkpoint(false)", self.main)
        self.assertIn("mobius_probe.Checkpoint(true)", self.main)
        self.assertIn('"M09_Mobius_Follow"', self.probe)


if __name__ == "__main__":
    unittest.main()
