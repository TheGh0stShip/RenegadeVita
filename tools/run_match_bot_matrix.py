#!/usr/bin/env python3
"""Run the real two-round Practice host fixture with local retail data."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess

LEVELS = ("Practice", "Canyon", "City", "City_Flying", "Complex", "Field", "Glacier_Flying",
          "Hourglass", "Islands", "Mesa", "Under", "Volcano", "Walls", "Walls_Flying")
CASES = {
    "small": (4, "teamplay", 3600),
    "six": (6, "teamplay", 3600),
    "eight": (8, "teamplay", 3600),
    "standard": (12, "teamplay", 3600),
    "crowded": (24, "teamplay", 3600),
    "multi": (24, "teamplay", 7200),
    "economy": (12, "economy", 15000),
    "natural": (8, "economy", 15000),
    "routes": (24, "routes", 3600),
    "radio": (12, "radio", 3600),
}


def observations(block, bots, frames):
    """One complete server sample summary from this round only."""
    lines = re.findall(r"^a31\.bot_roles\b(.*)$", block, re.MULTILINE)
    if len(lines) != 1:
        return None
    match = re.fullmatch(r" drivers=(\d{1,2})/(\d{1,2}) classes=(\d{1,2})/(\d{1,2})"
                         r" paid=(\d{1,2})/(\d{1,2}) fired=(\d{1,8})/(\d{1,8})"
                         r" shots=(\d{1,10})/(\d{1,10}) close=(\d{1,4}) slow=(\d{1,4})", lines[0])
    if not match:
        return None
    values = list(map(int, match.groups()))
    drivers, classes, paid = values[:2], values[2:4], values[4:6]
    masks, shots, close, slow = values[6:8], values[8:10], values[10], values[11]
    fired = [mask.bit_count() for mask in masks]
    if (slow > max(0, close - 1) or masks[0] & masks[1] or max(masks) >= 1 << bots or close > frames // 30 or
            max(drivers + classes + paid + fired) > bots // 2 or (close and not any(drivers))):
        return None
    for side in (0, 1):
        if (bool(fired[side]) != bool(shots[side]) or shots[side] < fired[side] or
                (shots[side] and not drivers[side]) or (paid[side] and not classes[side])):
            return None
    return {"drivers": drivers, "classes": classes, "paid": paid, "fired": fired,
            "shots": shots, "close_samples": close, "slow_intervals": slow}


def result(log, case, code, level=None):
    """A late failure must not be hidden by a successful first round."""
    bots, check, frames = CASES[case]
    parts = re.split(r"^a31\.hardware_equivalent_cycle=(\d+)$", log, flags=re.MULTILINE)
    rows, roles = [], []
    ok = code == 0 and parts[1::2] == ["1", "2"]
    for block in parts[2::2]:
        if check in ("teamplay", "economy"):
            profile = observations(block, bots, frames)
            if profile is None:
                ok = False
            else:
                roles.append(profile)
        results = re.findall(rf"^a31\.bot_{check}=(.+)$", block, re.MULTILINE)
        rows.extend(results)
        # This fixture has one human and an even number of extra players.
        # A complete second round must supply its own evidence.
        split = re.findall(rf"^a31\.bots frame={frames} active=(\d+) nod=(\d+) gdi=(\d+)\b",
                           block, re.MULTILINE)
        confirmed = re.findall(r"^a31\.practice_team_dialog_confirmed=(.*)$", block, re.MULTILINE)
        servers = re.findall(r"^a31\.bots_server=(\S+)", block, re.MULTILINE)
        ok = (ok and confirmed == ["true"] and servers == ["PASS"]
              and split == [(str(bots), str(bots // 2), str(bots // 2))]
              and len(results) == 1 and results[0].startswith("PASS "))
    # Use the long, populated Practice match for contact. A short round or
    # an empty lane need not give every driver an opportunity to fire.
    if case == "multi" and level == "Practice":
        ok = (ok and len(roles) == 2 and
              all(r["close_samples"] <= 30 and min(r["drivers"]) >= 2 and
                  min(r["classes"]) >= 3 and min(r["paid"]) >= 2 for r in roles) and
              all(any(r["fired"][side] for r in roles) for side in (0, 1)))
    if case == "natural" and level == "Practice":
        ok = (ok and len(roles) == 2 and
              all(min(r["drivers"]) >= 1 and min(r["classes"]) >= 3 and min(r["paid"]) >= 2 and
                  min(r["fired"]) >= 1 and r["slow_intervals"] <= 20 for r in roles))
    return {"passed": ok, "exit": code, "bots": bots, "frames_per_round": frames,
            "rounds": rows, "roles": roles}


def play(binary, retail, output, case, level):
    name = "Skirmish00.mix" if level == "Practice" else f"C&C_{level}.mix"
    folder = output / f"{case}-{level}"
    user, cache, mods = (folder / key for key in ("user", "cache", "mods"))
    for path in (user / "config", cache, mods):
        path.mkdir(parents=True)
    env = dict(os.environ, A31_HOST_LOCAL_BOTS=str(CASES[case][0]))
    for flag in ("A31_HOST_BOT_TEAMPLAY", "A31_HOST_BOT_ECONOMY",
                 "A31_HOST_BOT_ROUTES", "A31_HOST_BOT_RADIO"):
        env.pop(flag, None)
    if case == "natural":
        env["A31_HOST_BOT_ECONOMY"] = "practice"
    elif case in ("economy", "routes", "radio"):
        env[f"A31_HOST_BOT_{case.upper()}"] = "1"
    else:
        env["A31_HOST_BOT_TEAMPLAY"] = "multi" if case == "multi" else "1"
    logfile = folder / "play.log"
    with logfile.open("xb") as log:
        try:
            code = subprocess.run([binary, retail, user, cache, mods, name, "PRACTICE_SOAK"],
                                  env=env, stdout=log, stderr=subprocess.STDOUT, timeout=600).returncode
        except subprocess.TimeoutExpired:
            code = "timeout"
    row = result(logfile.read_text(errors="replace"), case, code, level)
    print(case, level, "PASS" if row["passed"] else "FAIL", flush=True)
    return {"case": case, "level": level, **row}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--retail", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True, help="New local directory for logs and generated files")
    parser.add_argument("--levels", choices=LEVELS, nargs="+", default=LEVELS)
    parser.add_argument("--cases", choices=CASES, nargs="+", default=tuple(CASES))
    parser.add_argument("--jobs", type=int, choices=range(1, 17), default=2)
    args = parser.parse_args()
    binary, retail = args.binary.resolve(strict=True), args.retail.resolve(strict=True)
    out = args.output.resolve()
    if not binary.is_file() or not retail.is_dir() or out == retail or retail in out.parents:
        parser.error("Use a host executable, a game installation directory and a separate output directory")
    out.mkdir(parents=True, exist_ok=False)
    digest = hashlib.sha256()
    with binary.open("rb") as file:
        for block in iter(lambda: file.read(1024 * 1024), b""):
            digest.update(block)
    cases = [(c, m) for c in dict.fromkeys(args.cases) for m in dict.fromkeys(args.levels)]
    with ThreadPoolExecutor(args.jobs) as pool:
        rows = list(pool.map(lambda pair: play(binary, retail, out, *pair), cases))
    count = sum(r["passed"] for r in rows)
    report = {"host_sha256": digest.hexdigest(), "passed": count, "total": len(rows), "results": rows}
    (out / "result.json").write_text(json.dumps(report, indent=2) + "\n")
    print(f"{count}/{len(rows)} two-round cases passed")
    return int(count != len(rows))


if __name__ == "__main__":
    raise SystemExit(main())
