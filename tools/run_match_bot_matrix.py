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
    "eight": (8, "teamplay", 3600),
    "standard": (12, "teamplay", 3600),
    "crowded": (24, "teamplay", 3600),
    "multi": (24, "teamplay", 7200),
    "economy": (12, "economy", 15000),
}


def result(log, case, code):
    """A late failure must not be hidden by a successful first round."""
    bots, check, frames = CASES[case]
    rows = re.findall(rf"^a31\.bot_{check}=(.+)$", log, re.MULTILINE)
    rounds = re.findall(r"^a31\.hardware_equivalent_cycle=(\d+)$", log, re.MULTILINE)
    ends = re.findall(rf"^a31\.bots frame={frames} active={bots} ", log, re.MULTILINE)
    servers = re.findall(r"^a31\.bots_server=(\S+)", log, re.MULTILINE)
    ok = (code == 0 and rounds == ["1", "2"] and len(ends) == 2 and servers == ["PASS", "PASS"]
          and len(rows) == 2 and all(r.startswith("PASS ") for r in rows))
    return {"passed": ok, "exit": code, "bots": bots, "frames_per_round": frames, "rounds": rows}


def play(binary, retail, output, case, level):
    name = "Skirmish00.mix" if level == "Practice" else f"C&C_{level}.mix"
    folder = output / f"{case}-{level}"
    user, cache, mods = (folder / key for key in ("user", "cache", "mods"))
    for path in (user / "config", cache, mods):
        path.mkdir(parents=True)
    env = dict(os.environ, A31_HOST_LOCAL_BOTS=str(CASES[case][0]))
    for flag in ("A31_HOST_BOT_TEAMPLAY", "A31_HOST_BOT_ECONOMY"):
        env.pop(flag, None)
    if case == "economy":
        env["A31_HOST_BOT_ECONOMY"] = "1"
    else:
        env["A31_HOST_BOT_TEAMPLAY"] = "multi" if case == "multi" else "1"
    logfile = folder / "play.log"
    with logfile.open("xb") as log:
        try:
            code = subprocess.run([binary, retail, user, cache, mods, name, "PRACTICE_SOAK"],
                                  env=env, stdout=log, stderr=subprocess.STDOUT, timeout=600).returncode
        except subprocess.TimeoutExpired:
            code = "timeout"
    row = result(logfile.read_text(errors="replace"), case, code)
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
