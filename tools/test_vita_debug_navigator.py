from pathlib import Path
import unittest

from tools.vita_debug_navigator import (
    CHECKPOINT_NAME, MISSION_NAME, checkpoint_slot, mission_archive,
    request_payload,
)


class VitaDebugNavigatorTests(unittest.TestCase):
    def test_campaign_mission_denominator_is_bounded(self):
        expected = ["M00_Tutorial", "M13", *(f"M{i:02d}" for i in range(1, 12))]
        for mission in expected:
            with self.subTest(mission=mission):
                self.assertEqual(mission_archive(mission), mission + ".mix")
                self.assertEqual(mission_archive(mission + ".mix"), mission + ".mix")
        for invalid in ("M00", "M12", "M14", "M99", "m01", "../M01", "M01.sav"):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                mission_archive(invalid)

    def test_checkpoint_names_cannot_escape_save_root(self):
        for valid in ("quicksave.sav", "QuickSave_A.SAV", "m03-courtyard.sav"):
            self.assertEqual(checkpoint_slot(valid), valid)
        for invalid in ("../a.sav", "a/b.sav", "a\\b.sav", "_a.sav", "a.txt"):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                checkpoint_slot(invalid)

    def test_payloads_match_native_parsers(self):
        self.assertEqual(request_payload("mission", "M03"),
                         (MISSION_NAME, b"RVMS1 M03.mix\n", "M03.mix"))
        self.assertEqual(request_payload("checkpoint", "quick-a.sav"),
                         (CHECKPOINT_NAME, b"RVCP1 quick-a.sav\n", "quick-a.sav"))

    def test_runtime_requires_opt_in_chord_and_clean_reentry(self):
        root = Path(__file__).resolve().parents[1]
        runtime = (root / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        block = runtime[runtime.index("bool Development_Navigator_Enabled"):]
        block = block[:block.index("bool Try_Latch_Development_Campaign_Mission")]
        for required in (
                "RENEGADE_VITA_DEVELOPMENT_CHECKPOINT",
                "debug-navigator-v1.flag", '"RVNAV1\\n"',
                "SCE_CTRL_LTRIGGER", "SCE_CTRL_RTRIGGER",
                "SCE_CTRL_SELECT", "SCE_CTRL_START",
                "A4_Frontend_Resolve_Single_Player_Archive",
                "result.reload_source", "result.reload_is_replay",
                "result.start_exit_requested = true"):
            self.assertIn(required, block)
        self.assertNotIn("CampaignManager::Replay_Level(", block)
        self.assertNotIn("GameInitMgrClass::Start_Game(", block)
        self.assertLess(runtime.index("Try_Consume_Development_Navigator_Request(result)"),
                        runtime.index("Run_Original_Gameplay_Pause_Menu(frontend_menu_mode"))

    def test_remote_helper_requires_precise_absent_state(self):
        helper = Path(__file__).with_name("vita_debug_navigator.py").read_text()
        self.assertIn('["fs", "state", "--vdb1"', helper)
        self.assertIn('if state != "absent":', helper)
        self.assertNotIn('allow_missing=True', helper)
        self.assertIn('receipt["status"] = "FAILED"', helper)


if __name__ == "__main__":
    unittest.main()
