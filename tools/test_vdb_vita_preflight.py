import unittest
from unittest.mock import patch

from tools.vdb_vita_preflight import TITLE, preflight, query


class VitaPreflightTests(unittest.TestCase):
    def setUp(self):
        gateway = dict(paired=True, authentication="hmac-sha256-psk",
                       endpoint="10.0.0.202:31337", protocol="VDB1.1",
                       device_identity="fixture")
        self.replies = {
            ("doctor",): gateway,
            ("device-info",): dict(model="ps_vita", device_identity="fixture"),
            ("capabilities",): dict(gateway, capabilities=["file.stat.v1"]),
            ("status",): dict(broker=dict(state=1, last_error=0, abi_major=1, abi_minor=6)),
            ("process-status", TITLE): dict(title_id=TITLE, running=False),
        }

    def run_query(self, *args):
        return self.replies[args]

    def test_reports_only_advertised_features_and_no_identity(self):
        report = preflight(self.run_query)
        self.assertEqual(report["advertised"], ["file.stat.v1"])
        self.assertFalse(report["running"])
        self.assertNotIn("fixture", str(report))

    def test_rejects_wrong_device_or_broker(self):
        for command, field, value in [
            ("doctor", "paired", False), ("capabilities", "device_identity", "other"),
            ("device-info", "model", "pstv"), ("status", "broker", {"state": 0}),
            ("process-status", "title_id", "other"),
        ]:
            key = (command, TITLE) if command == "process-status" else (command,)
            with self.subTest(command=command), patch.dict(self.replies[key], {field: value}):
                with self.assertRaises(RuntimeError):
                    preflight(self.run_query)

    @patch("tools.vdb_vita_preflight.subprocess.run")
    def test_gateway_status_only_and_no_raw_error(self, run):
        run.return_value.stdout = b'{"ok":false,"error":"private data"}'
        run.return_value.returncode = 1
        with self.assertRaisesRegex(RuntimeError, "^VDB status failed$"):
            query("status")
        self.assertEqual(run.call_args.args[0][-3:], ["--json", "debug", "status"])
