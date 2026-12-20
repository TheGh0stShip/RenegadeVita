import hashlib
import json
import struct
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from tools.collect_pstv_runtime_log import collect
from tools.collect_device_frame import identity, verify
from tools.record_device_sequence import observe


class DeviceFrameTests(unittest.TestCase):
    def test_sequence_requires_current_mission_control_and_opt_in(self):
        session = (
            "[LIFECYCLE] START\nRuntime identity: candidate=A3.5-dev367 display=test\n"
            "A4 campaign: original selection source=M13.mix archive=M13.mix save=0\n"
            "A3.5 mission progress: frame=100 star/control=1/1 objectives=0\n"
            "A3.5 capture policy: SELECT diagnostic enabled=1 by flag\n"
            "A3.5 perf: frames=120 rolling_samples=120\n"
            "Capture: PASS candidate=A3.5-dev367 phase=interactive-player-owned "
            "reason=manual-select-visible-gameplay path=ux0:data/renegade/user/captures/"
            "manual-select-visible-gameplay-f133-t500 screenshot/state/csv/summary=1/1/1/1\n")
        self.assertEqual(observe(session, "A3.5-dev367", "M13.mix"),
                         (120, ["manual-select-visible-gameplay-f133-t500"]))
        for changed in (session.replace("enabled=1", "enabled=0"),
                        session.replace("M13.mix", "M02.mix"),
                        session.replace("1/1 objectives", "1/0 objectives"),
                        session.replace("dev367", "dev368"), session + "EVA exit queued",
                        session + "[LIFECYCLE] START\n"):
            with self.assertRaises(ValueError):
                observe(changed, "A3.5-dev367", "M13.mix")

    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.label = "pre-clean-exit-f249-t340612756"
        self.build = "A3.5-dev197"
        (self.root / "state.json").write_text(json.dumps(dict(
            milestone=self.build, reason="pre-clean-exit",
            capture=dict(frame=249, monotonic_us=340612756))))
        (self.root / "frames.csv").write_text("frame,monotonic_us\n249,235177617\n")
        self.frame = self.root / "frame.bmp"
        header = struct.pack("<2sI4xIIiiHHI", b"BM", 1566774, 54, 40, 960, 544, 1, 24, 0)
        self.frame.write_bytes(header.ljust(1566774, b"\0"))

    def test_uniform_and_nonuniform(self):
        self.assertTrue(verify(self.root, self.label, self.build)[1])
        with self.frame.open("r+b") as stream:
            stream.seek(54)
            stream.write(b"\x01")
        self.assertFalse(verify(self.root, self.label, self.build)[1])

    def test_reject_mixed_evidence(self):
        for label, build in [(self.label, "A3.5-dev367"), (self.label + "1", self.build)]:
            with self.assertRaisesRegex(ValueError, "identity"):
                verify(self.root, label, build)
        (self.root / "frames.csv").write_text("frame,monotonic_us\n248,235177617\n")
        with self.assertRaisesRegex(ValueError, "history"):
            verify(self.root, self.label, self.build)

    def test_reject_short_image(self):
        self.frame.write_bytes(b"BM")
        with self.assertRaisesRegex(ValueError, "BGR24"):
            verify(self.root, self.label, self.build)

    def test_named_events_only(self):
        self.assertEqual(identity("original-loading-screen-level-ready-t45"), ("level-ready", 0, 45))
        self.assertEqual(identity("manual-select-visible-gameplay-f7-t44")[1:], (7, 44))
        with self.assertRaises(ValueError):
            identity("../" + self.label)


class CollectPstvRuntimeLogTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.src = self.root / "src"
        (self.src / "vitadevbridge").mkdir(parents=True)
        (self.src / "vitadevbridge" / "cli.py").write_text("")
        self.profile = self.root / "paired.toml"
        self.profile.write_text("secret must not be read by collector")

    def test_refuses_non_pstv_before_file_access(self):
        with patch("tools.collect_pstv_runtime_log.command",
                   return_value={"model": "vita", "reported_firmware": "3.74"}) as call:
            with self.assertRaisesRegex(ValueError, "non-PSTV"):
                collect(self.src, self.profile, "A3.5-dev197", "0" * 64, self.root / "out")
        self.assertEqual(call.call_count, 1)

    def test_pull_hash_matches_and_writes_receipt(self):
        evidence = {
            "ux0:/data/renegade/user/logs/a35-dev197-runtime.log": b"Runtime identity: candidate=A3.5-dev197\n",
            "ux0:/data/renegade/user/captures/campaign-flight-summary.json": json.dumps({
                "candidate": "A3.5-dev197", "archive": "M01.mix", "frames_recorded": 1,
                "events_recorded": 1}).encode(),
            "ux0:/data/renegade/user/captures/campaign-flight-events.jsonl": (json.dumps({
                "candidate": "A3.5-dev197", "archive": "M01.mix", "frame": 1}) + "\n").encode(),
            "ux0:/data/renegade/user/captures/campaign-flight-frames.csv": (
                "candidate,archive,frame,monotonic_us,frame_us,render_us,simulation_us\n"
                "A3.5-dev197,M01.mix,1,100,20000,10000,9000\n").encode(),
            "ux0:/data/renegade/user/captures/campaign-flight-log-tail.txt":
                b"Runtime identity: candidate=A3.5-dev197\n",
        }
        hashes = {path: (hashlib.sha256(payload).hexdigest(), len(payload))
                  for path, payload in evidence.items()}
        def mocked(_src, _profile, *args):
            if args == ("debug", "device-info"):
                return {"model": "pstv", "reported_firmware": "3.74"}
            if args[:3] == ("fs", "hash", "--vdb1"):
                if args[3] == "ux0:/app/RNEGA3101/eboot.bin":
                    return {"sha256": "1" * 64}
                digest, size = hashes[args[3]]
                return {"sha256": digest, "size": size}
            if args[:3] == ("fs", "pull", "--vdb1"):
                payload = evidence[args[3]]
                Path(args[-1]).write_bytes(payload)
                return {"sha256": hashlib.sha256(payload).hexdigest(), "bytes": len(payload)}
            raise AssertionError(args)
        with patch("tools.collect_pstv_runtime_log.command", side_effect=mocked):
            receipt = collect(self.src, self.profile, "A3.5-dev197", "1" * 64,
                              self.root / "out")
        self.assertEqual(receipt["installed_eboot_sha256"], "1" * 64)
        self.assertEqual(receipt["flight_archive"], "M01.mix")
        self.assertEqual(len(receipt["artifacts"]), 5)
        saved = json.loads((self.root / "out" / "a3.5-dev197-vdb-pull-receipt.json").read_text())
        self.assertEqual(saved["device_model"], "pstv")

    def test_refuses_installed_executable_hash_mismatch(self):
        def mocked(_src, _profile, *args):
            if args == ("debug", "device-info"):
                return {"model": "pstv", "reported_firmware": "3.74"}
            if args[:3] == ("fs", "hash", "--vdb1"):
                return {"sha256": "1" * 64}
            raise AssertionError(args)
        with patch("tools.collect_pstv_runtime_log.command", side_effect=mocked):
            with self.assertRaisesRegex(RuntimeError, "does not match"):
                collect(self.src, self.profile, "A3.5-dev197", "2" * 64,
                        self.root / "out")


if __name__ == "__main__":
    unittest.main()
