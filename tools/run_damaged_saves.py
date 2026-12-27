#!/usr/bin/env python3
"""Load one save of a mission again and again in the host program, each time with other damage.

The save is made first, by the same program. A case must end as "loaded" or as "refused";
one that ends the program is named with its position, and --case repeats it alone.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

# Records whose damage once ended the program: NUMBER, or NUMBER.VALUE inside it.
KNOWN = {
    "19088641.2": "gear of a vehicle",
    "909991659": "state of a soldier",
    "915991207.9": "body of a soldier",
    "1212000336.3": "name of a dazzle",
    "910991546": "owner of a weapon",
    "8281530.0": "state of a building part",
    "134809383.13": "definition of a conversation",
    "910991114.12": "player of a soldier",
}


def run(options, folder, step, **switches):
    for name in ("user/save", "cache", "mods"):
        (folder / name).mkdir(parents=True, exist_ok=True)
    env = {key: value for key, value in os.environ.items() if not key.startswith("A31_HOST_")}
    env.update(A31_HOST_FRESH_PROCESS=step, ASAN_OPTIONS="detect_leaks=0:alloc_dealloc_mismatch=0", **switches)
    log = folder / f"{step}.log"
    with log.open("w") as stream:
        code = subprocess.run(
            [options.binary.resolve(), options.retail.absolute(), "user", "cache", "mods",
             f"{options.mission}.mix", "CAMPAIGN_RESUME"],
            env=env, cwd=folder, stdout=stream, stderr=subprocess.STDOUT, timeout=options.seconds + 600).returncode
    return code, log


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mission", help="M13, M01, ...")
    parser.add_argument("--save", type=Path, help="folder with hostresume.sav and hostresume.txt of an earlier run")
    parser.add_argument("--seconds", type=int, default=150)
    parser.add_argument("--seed", type=int, default=1,
                        help="negative: random bits only; 0: the pointers with a known class")
    parser.add_argument("--case", type=int, default=-1)
    parser.add_argument("--records", default="", help="only these records, NUMBER[.VALUE][,...]")
    parser.add_argument("--known", action="store_true", help="only the records that once ended the program")
    parser.add_argument("--frames", type=int, default=15, help="frames of 16 ms played after loading")
    parser.add_argument("--binary", type=Path, default=ROOT / "build/host-a31-asan/a31_m00_interactive_runtime")
    parser.add_argument("--retail", type=Path, default=ROOT / "retail-pc")
    parser.add_argument("--output", type=Path, default=ROOT / "build/damaged-saves")
    options = parser.parse_args()
    folder = options.output / f"{options.mission}-{time.strftime('%H%M%S')}"
    (folder / "user/save").mkdir(parents=True)
    if options.save:
        for path in options.save.iterdir():
            shutil.copy(path, folder / "user/save")
    else:
        code, log = run(options, folder, "save")
        if not (folder / "user/save/hostresume.sav").exists():
            print(f"no save, exit {code}: {log}")
            return 1
    switches = {"A31_HOST_DAMAGED_SAVE": f"{options.seconds},{options.seed},{options.case},{options.frames}"}
    if options.known or options.records:
        switches["A31_HOST_DAMAGED_RECORDS"] = options.records or ",".join(KNOWN)
    code, log = run(options, folder, "load", **switches)
    print(log)
    lines = [line for line in log.read_text(errors="replace").splitlines() if line.startswith("damaged save")]
    # What was loaded or refused stands in the log, the rest is shown.
    print("\n".join(line for line in lines if not re.search(r" (loaded 10|refused 11)$", line)))
    return code if lines else 1


if __name__ == "__main__":
    sys.exit(main())
