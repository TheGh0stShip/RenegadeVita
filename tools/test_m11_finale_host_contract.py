import pathlib
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[1]
PROBE = ROOT / "tools" / "host_a30_definitions" / "m11_finale_probe.h"
MAIN = ROOT / "tools" / "host_a30_definitions" / "a31_interactive_main.cpp"


class M11FinaleHostContract(unittest.TestCase):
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
            "sydney->Set_Position(",
        ):
            self.assertNotIn(forbidden, self.probe)

    def test_authored_objective_and_boss_zones_are_crossed(self):
        for required in (
            "M11_End_First_Objective_Zone_JDG",
            "M11_Start_Third_Objective_Zone_JDG",
            "M11_PowerCore_EntryZone_JDG",
            "M11_End_Third_Objective_Zone_JDG",
            "M11_Okay_ToPlay_MidtroZone_JDG",
            "M11_Level03Key_Script_JDG",
        ):
            self.assertIn(required, self.probe)

    def test_all_escort_rallies_and_elevators_are_exercised(self):
        for required in (
            "M11_Sydney_Rally_Zone_01_JDG",
            "M11_Sydney_Rally_Zone_02_JDG",
            "M11_Sydney_Rally_Zone_03_JDG",
            "M11_Sydney_Rally_Zone_03b_JDG",
            "M11_Silo_ElevatorZone01_JDG",
            "M11_Silo_ElevatorZone01_Top_JDG",
            "M11_Silo_ElevatorZone04_JDG",
            "M11_Silo_ElevatorZone04_Top_JDG",
        ):
            self.assertIn(required, self.probe)

        self.assertIn("endpoint == 100149", self.probe)
        self.assertIn("endpoint == 100162", self.probe)

    def test_real_interaction_boundaries_are_used(self):
        self.assertIn("star->Set_Position(center)", self.probe)
        self.assertIn("moveable->Link_To_Carrier(nullptr, nullptr)", self.probe)
        self.assertIn("powerup->Grant(star)", self.probe)
        self.assertIn("Strike(star, petrova)", self.probe)

    def test_route_is_opt_in_and_checkpointed(self):
        self.assertIn('getenv("A31_HOST_M11_ROUTE")', self.main)
        self.assertIn("m11_finale_probe.Step", self.main)
        self.assertIn("m11_finale_probe.Checkpoint(false)", self.main)
        self.assertIn("m11_finale_probe.Passed", self.main)


if __name__ == "__main__":
    unittest.main()
