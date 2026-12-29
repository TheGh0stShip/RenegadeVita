import pathlib
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[1]
PROBE = ROOT / "tools" / "host_a30_definitions" / "m10_base_probe.h"
MAIN = ROOT / "tools" / "host_a30_definitions" / "a31_interactive_main.cpp"


class M10BaseHostContract(unittest.TestCase):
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
            'Create_Object("POW_IonCannonBeacon',
        ):
            self.assertNotIn(forbidden, self.probe)

    def test_all_seven_authored_primaries_are_exercised(self):
        for required in (
            "2000890",
            "M10_Refinery_Keycard",
            "1100166",
            "1100169",
            "2017706",
            "1153931",
            "1153932",
            "1153933",
            "M10_Ion_Cannon",
        ):
            self.assertIn(required, self.probe)

    def test_real_interaction_boundaries_are_used(self):
        self.assertIn("star->Apply_Control()", self.probe)
        self.assertIn("powerup->Grant(star)", self.probe)
        self.assertIn("Strike(star, target)", self.probe)

    def test_driver_is_opt_in_and_handoff_checked(self):
        self.assertIn('getenv("A31_HOST_M10_BASE")', self.main)
        self.assertIn("m10_base_probe.Step", self.main)
        self.assertIn("m10_base_probe.Passed", self.main)
        self.assertIn('Print_Text("campaign_handoff_next_archive"', self.main)

    def test_mid_base_reload_is_checked_before_resuming(self):
        self.assertIn('strcmp(m10_base, "checkpoint")', self.main)
        self.assertIn("save_m10_base && m10_base_probe.power_plant && !m10_base_probe.comm_center", self.main)
        self.assertIn("m10_base_probe.Status(1001) == ObjectiveManager::STATUS_ACCOMPLISHED", self.main)
        self.assertIn("m10_base_probe.Checkpoint(false)", self.main)
        self.assertIn("m10_base_probe.Checkpoint(true)", self.main)
        self.assertIn("saved_gate_frame", self.probe)
        self.assertIn("saved_building_health", self.probe)


if __name__ == "__main__":
    unittest.main()
