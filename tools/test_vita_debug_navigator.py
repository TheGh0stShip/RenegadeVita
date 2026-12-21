from pathlib import Path
import json
import tempfile
import unittest
from unittest.mock import patch
from tools import vita_debug_navigator as navigator

from tools.vita_debug_navigator import (
    REQUEST_NAME, checkpoint_slot, mission_archive,
    request_payload,
)


class VitaDebugNavigatorTests(unittest.TestCase):
    def test_selected_target_never_falls_back_to_handheld(self):
        for failure in ("model", "hash", "stopped", "missing", None):
            with self.subTest(failure=failure), tempfile.TemporaryDirectory() as tmp:
                out = Path(tmp) / "receipt"
                argv = ["navigator", "--execute", "--mission", "M13", "--device", "pstv",
                        "--candidate", "A3.5-dev398", "--vdb-src", tmp, "--profile", "private.toml",
                        "--evidence-dir", str(out)]
                if failure != "missing":
                    argv.extend(["--expected-eboot-sha256", "a" * 64])
                calls = []

                def send(src, profile, *args):
                    self.assertEqual((src, profile), (Path(tmp), Path("private.toml")))
                    calls.append(args)
                    if args[1] == "device-info":
                        return {"model": "ps_vita" if failure == "model" else "pstv"}
                    if args[1] == "hash":
                        return {"sha256": ("b" if failure == "hash" else "a") * 64}
                    if args[1] == "targets":
                        return {"targets": [] if failure == "stopped" else [
                            {"title_id": "RNEGA3101", "pid": 123}]}
                    return {"state": "absent"}

                with patch("sys.argv", argv), patch.object(navigator, "run_vdb") as default, \
                        patch.object(navigator, "command", send), \
                        patch("builtins.print"), \
                        patch("tools.collect_device_frame.command", send), patch("sys.stderr"):
                    if failure:
                        with self.assertRaises((ValueError, RuntimeError, SystemExit)):
                            navigator.main()
                        self.assertFalse(any(c[1] in ("input", "push") for c in calls))
                    else:
                        navigator.main()
                        self.assertEqual(calls[-1], ("debug", "input", "start", "--duration-ms", "180"))
                        receipt = (out / "receipt.json").read_text()
                        self.assertEqual(json.loads(receipt)["device"], "pstv")
                        self.assertNotIn("private.toml", receipt)
                    default.assert_not_called()

    def test_title_local_start(self):
        calls = []

        def bridge(args):
            calls.append(args)
            if args[1] == "pull":
                Path(args[-1]).write_text("RVDEV1 0123456789abcdef 4 RELEASED\n")
            if args[1] == "push":
                self.assertEqual(Path(args[-2]).read_bytes(),
                                 b"RVDEV1 0123456789abcdef 5 8 128 128 128 128 180\n")
            return {"output": json.dumps({"result": {"sha256": "a" * 64}})}

        with patch.object(navigator, "run_vdb", bridge):
            self.assertEqual(navigator.tap_local_start()["local_start_sequence"], 5)
        self.assertEqual([c[1] for c in calls], ["pull", "hash", "push", "replace"])
        self.assertEqual(calls[-1][3], calls[-2][-1])
        self.assertEqual(calls[-1][-1], "a" * 64)

    def test_live_delivery_and_busy_queue(self):
        root = Path(__file__).resolve().parents[1]
        for kind, target, expected in (("mission", "M11", b"RVMS1 M11.mix\n"),
                                       ("checkpoint", "slot.sav", b"RVCP1 slot.sav\n")):
            for busy in (None, REQUEST_NAME, "dev-mission-launch-v1.txt",
                         "dev-checkpoint-launch-v1.txt"):
                calls = []

                def bridge(args):
                    calls.append(args)
                    state = "regular" if Path(args[-1]).name == busy else "absent"
                    return {"output": json.dumps({"ok": True, "result": {"state": state}})}

                with self.subTest(kind=kind, busy=busy), tempfile.TemporaryDirectory(dir=root / "build") as tmp:
                    out = Path(tmp) / "receipt"
                    argv = ["navigator", "--" + kind, target, "--execute", "--evidence-dir", str(out)]
                    with patch("sys.argv", argv), patch.object(navigator, "VDB", Path(__file__)), \
                            patch.object(navigator, "run_vdb", bridge), patch("builtins.print"):
                        if busy:
                            with self.assertRaises(RuntimeError):
                                navigator.main()
                            self.assertTrue(all(c[1] == "state" for c in calls))
                            self.assertEqual(json.loads((out / "receipt.json").read_text())["status"], "FAILED")
                            continue
                        navigator.main()
                    self.assertEqual([c[1] for c in calls], ["state"] * 4 + ["push", "push", "input"])
                    self.assertEqual(calls[-2][-1], navigator.REMOTE_CONFIG + "/" + REQUEST_NAME)
                    self.assertEqual(Path(calls[-2][-2]).read_bytes(), expected)
                    self.assertEqual(calls[-1], ["debug", "input", "start", "--duration-ms", "180"])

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
                         (REQUEST_NAME, b"RVMS1 M03.mix\n", "M03.mix"))
        self.assertEqual(request_payload("checkpoint", "quick-a.sav"),
                         (REQUEST_NAME, b"RVCP1 quick-a.sav\n", "quick-a.sav"))

    def test_runtime_requires_opt_in_chord_and_clean_reentry(self):
        root = Path(__file__).resolve().parents[1]
        runtime = (root / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        block = runtime[runtime.index("bool Development_Navigator_Enabled"):]
        block = block[:block.index("bool Try_Latch_Development_Campaign_Mission")]
        for required in (
                "RENEGADE_VITA_DEVELOPMENT_CHECKPOINT",
                "debug-navigator-v1.flag", '"RVNAV1\\n"',
                REQUEST_NAME, "!IS_MISSION", "buttons != SCE_CTRL_START",
                "A4_Frontend_Resolve_Single_Player_Archive",
                "result.reload_source", "result.reload_is_replay",
                "result.start_exit_requested = true"):
            self.assertIn(required, block)
        for excluded in ("SCE_CTRL_LTRIGGER", "SCE_CTRL_RTRIGGER", "-launch-v1.txt"):
            self.assertNotIn(excluded, block)
        self.assertEqual(runtime.count(REQUEST_NAME), 1)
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
