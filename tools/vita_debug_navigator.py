#!/usr/bin/env python3
"""Queue and remotely activate the development-only Vita campaign navigator.

The native runtime validates the requested original save or mission, performs
normal session teardown, and re-enters through the original load/replay owner.
This helper never reads pairing credentials or retail/save contents.
"""

import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile
from datetime import datetime, timezone

if __package__:
    from .collect_device_frame import check_device, command
else:
    from collect_device_frame import check_device, command


ROOT = Path(__file__).resolve().parents[1]
VDB = ROOT / ".agents/skills/vita-automated-runtime/scripts/vdb-ps-vita.sh"
REMOTE_CONFIG = "ux0:/data/renegade/user/config"
ENABLE_NAME = "debug-navigator-v1.flag"
REQUEST_NAME = "debug-navigator-request-v1.txt"


def mission_archive(value):
    name = value[:-4] if value.lower().endswith(".mix") else value
    allowed = {"M00_Tutorial", "M13", *(f"M{index:02d}" for index in range(1, 12))}
    if name not in allowed:
        raise ValueError("mission must be M00_Tutorial, M13, or M01 through M11")
    return name + ".mix"


def checkpoint_slot(value):
    if re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_-]{0,63}\.[sS][aA][vV]", value) is None:
        raise ValueError("checkpoint must be a simple original .sav basename")
    return value


def request_payload(kind, target):
    if kind == "mission":
        archive = mission_archive(target)
        return REQUEST_NAME, f"RVMS1 {archive}\n".encode("ascii"), archive
    slot = checkpoint_slot(target)
    return REQUEST_NAME, f"RVCP1 {slot}\n".encode("ascii"), slot


def run_vdb(arguments):
    completed = subprocess.run(
        [str(VDB), "--json", *arguments], cwd=ROOT, text=True,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=30)
    if completed.returncode != 0:
        raise RuntimeError(f"VDB command failed ({completed.returncode}): {completed.stdout.strip()}")
    return {"arguments": arguments, "returncode": completed.returncode,
            "output": completed.stdout.strip()}


def paired_bridge(args):
    """Use the same explicitly selected target as the frame collector."""
    check_device(args)
    connection = args.vdb_src, args.profile
    # On PSTV process-status can report native_result=-1 while the title
    # is in debug targets and its live campaign log is advancing.
    targets = command(*connection, "debug", "targets")["targets"]
    active = [t for t in targets if t.get("title_id") == "RNEGA3101" and t.get("pid", 0) > 0]
    if len(active) != 1:
        raise RuntimeError("Expected one running Renegade target")

    def send(arguments):
        result = command(*connection, *arguments)
        return {"arguments": arguments, "returncode": 0,
                "output": json.dumps({"ok": True, "result": result})}
    return send


def tap_local_start(bridge=None):
    """Use the running title's opt-in RVDEV1 controller, with a timed release."""
    bridge = bridge or run_vdb
    with tempfile.TemporaryDirectory(dir=ROOT / "build") as temp:
        ack = Path(temp) / "ack"
        bridge(["fs", "pull", "--vdb1", f"{REMOTE_CONFIG}/dev-input-ack.txt", str(ack)])
        match = re.fullmatch(r"RVDEV1 ([0-9a-f]{16}) ([0-9]+) (?:IDLE|RELEASED)\n",
                             ack.read_text(encoding="ascii"))
        if not match:
            raise RuntimeError("local controller is not idle")
        seq = int(match[2]) + 1
        cmd = Path(temp) / "start"
        cmd.write_text(f"RVDEV1 {match[1]} {seq} 8 128 128 128 128 180\n", encoding="ascii")
        dest = f"{REMOTE_CONFIG}/dev-input-command.txt"
        staged = f"{dest}.{Path(temp).name}.stage"
        old = json.loads(bridge(["fs", "hash", "--vdb1", dest])["output"])["result"]["sha256"]
        bridge(["fs", "push", "--vdb1", str(cmd), staged])
        bridge(["fs", "replace", "--vdb1", staged, dest,
                 "--source-sha256", hashlib.sha256(cmd.read_bytes()).hexdigest(),
                 "--destination-sha256", old])
        return {"local_start_sequence": seq, "duration_ms": 180}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    selector = parser.add_mutually_exclusive_group(required=True)
    selector.add_argument("--mission")
    selector.add_argument("--checkpoint")
    parser.add_argument("--execute", action="store_true",
                        help="Push the live request and tap Start (dev306+)")
    parser.add_argument("--evidence-dir", type=Path)
    parser.add_argument("--device", choices=("ps_vita", "pstv"))
    parser.add_argument("--vdb-src", type=Path)
    parser.add_argument("--profile", type=Path)
    parser.add_argument("--candidate")
    parser.add_argument("--expected-eboot-sha256")
    parser.add_argument("--local-input", action="store_true",
                        help="Use the game's enabled RVDEV1 channel via paired VDB")
    args = parser.parse_args()
    target_options = (args.device, args.vdb_src, args.profile, args.candidate,
                      args.expected_eboot_sha256)
    if any(value is not None for value in target_options) and not all(target_options):
        parser.error("Specify --device, --vdb-src, --profile, --candidate and --expected-eboot-sha256 together")

    kind = "mission" if args.mission is not None else "checkpoint"
    target = args.mission if args.mission is not None else args.checkpoint
    request_name, payload, normalized = request_payload(kind, target)
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ")
    evidence = args.evidence_dir or ROOT / "build/debug-navigator" / stamp
    evidence.mkdir(parents=True, exist_ok=False)
    marker = b"RVNAV1\n"
    marker_path = evidence / ENABLE_NAME
    request_path = evidence / request_name
    marker_path.write_bytes(marker)
    request_path.write_bytes(payload)

    receipt = {
        "schema": 1,
        "status": "PREPARED_NOT_EXECUTED",
        "kind": kind,
        "target": normalized,
        "development_build_required": True,
        "original_owner": "CampaignManager::Replay_Level" if kind == "mission"
                          else "SaveGameManager/GameInitMgrClass",
        "marker_sha256": hashlib.sha256(marker).hexdigest(),
        "request_sha256": hashlib.sha256(payload).hexdigest(),
        "remote_request": f"{REMOTE_CONFIG}/{request_name}",
        "remote_input": ["start"],
        "device": args.device or "ps_vita",
        "candidate": args.candidate,
        "expected_eboot_sha256": args.expected_eboot_sha256,
        "save_contents_modified": False,
        "game_may_autosave": True,
        "commands": [],
    }
    receipt_path = evidence / "receipt.json"
    try:
        if args.execute:
            if not args.device and not VDB.is_file():
                raise RuntimeError(f"paired VDB wrapper unavailable: {VDB}")
            bridge = paired_bridge(args) if args.device else run_vdb
            if args.local_input:
                enabled = bridge(["fs", "hash", "--vdb1", f"{REMOTE_CONFIG}/dev-input-enable.flag"])
                if json.loads(enabled["output"])["result"]["sha256"] != hashlib.sha256(b"RVDEV1\n").hexdigest():
                    raise RuntimeError("RVDEV1 input must be enabled before launch")
            for pending in (REQUEST_NAME, "dev-mission-launch-v1.txt", "dev-checkpoint-launch-v1.txt"):
                status = bridge(["fs", "state", "--vdb1",
                                  f"{REMOTE_CONFIG}/{pending}"])
                receipt["commands"].append(status)
                state = json.loads(status["output"])["result"]["state"]
                if state != "absent":
                    raise RuntimeError(
                        f"refusing to replace pending remote navigator path: {pending} ({state})")
            for local, remote in (
                    (marker_path, f"{REMOTE_CONFIG}/{ENABLE_NAME}"),
                    (request_path, f"{REMOTE_CONFIG}/{request_name}")):
                if local == marker_path:
                    check = bridge(["fs", "state", "--vdb1", remote])
                    state = json.loads(check["output"])["result"]["state"]
                    if state == "regular":
                        existing = bridge(["fs", "hash", "--vdb1", remote])
                        if json.loads(existing["output"])["result"]["sha256"] != receipt["marker_sha256"]:
                            raise RuntimeError("unexpected navigator marker")
                        continue
                    if state != "absent":
                        raise RuntimeError("unexpected navigator marker state")
                result = bridge(["fs", "push", "--vdb1", str(local), remote])
                receipt["commands"].append(result)
            result = tap_local_start(bridge) if args.local_input else bridge(
                ["debug", "input", *receipt["remote_input"], "--duration-ms", "180"])
            receipt["commands"].append(result)
            receipt["status"] = "QUEUED_AND_START_SENT_UNASSESSED"
    except Exception as error:
        receipt["status"] = "FAILED"
        receipt["error"] = str(error)
        receipt_path.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
        raise
    receipt_path.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"receipt": str(receipt_path), "status": receipt["status"],
                      "kind": kind, "target": normalized}, sort_keys=True))


if __name__ == "__main__":
    main()
