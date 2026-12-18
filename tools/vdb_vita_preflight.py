"""Read-only PS Vita preflight. Plain VDB status uses legacy VitaCompanion."""
import json
from pathlib import Path
import subprocess
import sys


WRAPPER = (Path(__file__).resolve().parents[1] /
           ".agents/skills/vita-automated-runtime/scripts/vdb-ps-vita.sh")
TITLE = "RNEGA3101"


def query(*args):
    # Let the local wrapper select the paired profile. Never log the raw reply.
    try:
        response = subprocess.run(["bash", str(WRAPPER), "--json", "debug", *args],
                                  capture_output=True, timeout=15)
        data = json.loads(response.stdout)
    except (OSError, subprocess.TimeoutExpired, ValueError) as exc:
        raise RuntimeError(f"VDB {args[0]} failed ({type(exc).__name__})") from None
    if (response.returncode or not isinstance(data, dict) or data.get("ok") is not True
            or not isinstance(data.get("result"), dict)):
        raise RuntimeError(f"VDB {args[0]} failed")
    return data["result"]


def preflight(run=query):
    doctor = run("doctor")
    device = run("device-info")
    caps = run("capabilities")
    for reply in (doctor, caps):
        if (reply.get("paired") is not True or reply.get("authentication") != "hmac-sha256-psk"
                or reply.get("endpoint") != "10.0.0.202:31337"
                or reply.get("protocol") != "VDB1.1"
                or not device.get("device_identity")
                or reply.get("device_identity") != device["device_identity"]):
            raise RuntimeError("Unexpected paired gateway or device identity")
    if device.get("model") != "ps_vita":
        raise RuntimeError("Expected PS Vita hardware")
    broker = run("status").get("broker")
    if not isinstance(broker, dict) or broker.get("state") != 1 or broker.get("last_error") != 0:
        raise RuntimeError("VDB broker unavailable or reporting an error")
    process = run("process-status", TITLE)
    if process.get("title_id") != TITLE or not isinstance(process.get("running"), bool):
        raise RuntimeError("Unexpected Renegade process reply")
    # VDB1.1 can report stopped while the title is rendering. Never permit
    # replacement if either source still lists the game. Keep the list private.
    targets = run("targets").get("targets")
    if not isinstance(targets, list) or not all(isinstance(t, dict) and
            isinstance(t.get("title_id"), str) and t["title_id"] for t in targets):
        raise RuntimeError("Unexpected VDB targets reply")
    running = process["running"] or any(t["title_id"] == TITLE for t in targets)
    features = ("file.stat.v1", "file.read.v2", "file.write.v1", "process.launch.v1",
                "process.kill.v1", "input.button.v1")
    return {"model": "ps_vita", "paired": True, "protocol": "VDB1.1",
            "broker_abi": f"{broker['abi_major']}.{broker['abi_minor']}",
            "title": TITLE, "running": running,
            "advertised": [name for name in features if name in caps["capabilities"]]}


if __name__ == "__main__":
    if not WRAPPER.is_file():
        sys.exit("Missing local paired PS Vita wrapper")
    try:
        print(json.dumps(preflight(), sort_keys=True))
    except (KeyError, TypeError, RuntimeError) as error:
        sys.exit(str(error))
