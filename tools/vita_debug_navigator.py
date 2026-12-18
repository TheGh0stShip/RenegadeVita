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
from datetime import datetime, timezone


ROOT = Path(__file__).resolve().parents[1]
VDB = ROOT / ".agents/skills/vita-automated-runtime/scripts/vdb-ps-vita.sh"
REMOTE_CONFIG = "ux0:/data/renegade/user/config"
ENABLE_NAME = "debug-navigator-v1.flag"
MISSION_NAME = "dev-mission-launch-v1.txt"
CHECKPOINT_NAME = "dev-checkpoint-launch-v1.txt"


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
        return MISSION_NAME, f"RVMS1 {archive}\n".encode("ascii"), archive
    slot = checkpoint_slot(target)
    return CHECKPOINT_NAME, f"RVCP1 {slot}\n".encode("ascii"), slot


def run_vdb(arguments):
    completed = subprocess.run(
        [str(VDB), "--json", *arguments], cwd=ROOT, text=True,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=30)
    if completed.returncode != 0:
        raise RuntimeError(f"VDB command failed ({completed.returncode}): {completed.stdout.strip()}")
    return {"arguments": arguments, "returncode": completed.returncode,
            "output": completed.stdout.strip()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    selector = parser.add_mutually_exclusive_group(required=True)
    selector.add_argument("--mission")
    selector.add_argument("--checkpoint")
    parser.add_argument("--execute", action="store_true",
                        help="Push the request and inject L+R+Select+Start")
    parser.add_argument("--evidence-dir", type=Path)
    args = parser.parse_args()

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
        "remote_input": ["l", "r", "select", "start"],
        "save_contents_modified": False,
        "commands": [],
    }
    receipt_path = evidence / "receipt.json"
    try:
        if args.execute:
            if not VDB.is_file():
                raise RuntimeError(f"paired VDB wrapper unavailable: {VDB}")
            for pending in (MISSION_NAME, CHECKPOINT_NAME):
                status = run_vdb(["fs", "state", "--vdb1",
                                  f"{REMOTE_CONFIG}/{pending}"])
                receipt["commands"].append(status)
                state = json.loads(status["output"])["state"]
                if state != "absent":
                    raise RuntimeError(
                        f"refusing to replace pending remote navigator path: {pending} ({state})")
            for local, remote in (
                    (marker_path, f"{REMOTE_CONFIG}/{ENABLE_NAME}"),
                    (request_path, f"{REMOTE_CONFIG}/{request_name}")):
                result = run_vdb(["fs", "push", "--vdb1", str(local), remote])
                receipt["commands"].append(result)
            result = run_vdb(["debug", "combo", "l", "r", "select", "start",
                              "--duration-ms", "180"])
            receipt["commands"].append(result)
            receipt["status"] = "QUEUED_AND_CHORD_SENT_UNASSESSED"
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
