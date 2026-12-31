"""Audit a run's shader evidence and retain only exact-tag GXP deltas locally.

The executable supplies the reviewed pack. A cache hit never has to be
copied back out. This tool never writes to the console or the source pack.
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess
import sys

if __package__:
    from .export_ffp_cache import TAG, cache_files
    from .pack_ffp_programs import leaf
else:
    from export_ffp_cache import TAG, cache_files
    from pack_ffp_programs import leaf

FOLDER = "ffp-" + TAG
REMOTE = "ux0:/data/renegade/cache/vitagl-shader-cache/" + FOLDER
NAMES = {"v": r"([0-9A-F]{8})-0\.gxp", "f": r"([0-9A-F]{8})-([0-9A-F]{8})([0-9A-F]{8})\.gxp"}
LINE = re.compile(r"^\[(A\d+\.\d+-dev\d+) ffp-program-cache \d+\] ([a-z -]+): version=1 (.*)$")


def audit_log(data):
    """First-use lines include loads and unfinished attempts. Totals overlap them."""
    kinds, counts, levels = Counter(), Counter(), Counter()
    misses, builds, problems = set(), set(), set()
    pack = warm = unpacked = False
    maximum = 0
    for line in data.decode("utf-8", "replace").splitlines():
        row = LINE.match(line)
        if not row:
            if " ffp-program-cache " in line:
                problems.add("unparsed record")
            continue
        build, event, fields = row.groups()
        builds.add(build)
        f = dict(re.findall(r"(\w+)=(\S+)", fields))
        if event == "pack":
            pack = (f["programs"], f["likely"], f["loaded"], f["links"], f["linked"],
                    f["packed_bytes"], f["failures"]) == ("1386", "39", "5/34", "83", "83", "84344", "0")
            if not pack:
                problems.add("incomplete startup pack")
        elif event == "prewarm":
            if f["tag"] != TAG:
                raise ValueError("incompatible program cache tag")
            warm = f["enabled"] == f["pack"] == "1" and f["record"] in ("absent", "valid", "cached")
            if not warm:
                problems.add("prewarm rejected or disabled")
        elif event == "unpack":
            unpacked = f["blocks"] == "30/30" and f["complete"] == "1" and f["failures"] == "0"
            if not unpacked:
                problems.add("failed unpack")
        elif event == "first-use":
            kind, stage = f["kind"], f["stage"]
            if kind not in ("compile", "storage", "link", "pack") or stage not in NAMES:
                raise ValueError("unknown first use")
            kinds[kind] += 1
            if kind in ("compile", "storage"):
                if not re.fullmatch(r"[0-9A-F]{8}(:[0-9A-F]{8}){2}", f["key"]):
                    raise ValueError("malformed shader key")
                key = tuple(int(v, 16) for v in f["key"].split(":"))
                misses.add(leaf((stage, *key)))
        elif event == "first-use total":
            levels[f["level"].split(".")[0]] += 1
            for key in ("compile", "storage", "pack", "link"):
                counts[key] += int(f[key])
            maximum = max(maximum, int(f["link_max_us"]))
        elif event == "record":
            if int(f["rc"], 16):
                problems.add("key record write failed")
        elif event == "batch":
            # Generator batches are a separate source of binaries. Never count
            # them as a clean gameplay run, even if every program was present.
            problems.add("generator batch active")
        elif event == "window":
            if int(f["total_compiles"]) or any(map(int, f["disk_loads"].split("/"))):
                problems.add("window reported compile or disk load")
        else:
            problems.add("unrecognized cache event")
        for field in ("rejects", "events_lost", "link_failures"):
            if int(f.get(field, 0)):
                problems.add(field)
    if len(builds) != 1:
        raise ValueError("missing or mixed build identity")
    if not (pack and warm and unpacked):
        problems.add("startup coverage incomplete")
    if misses or counts["compile"] or counts["storage"]:
        problems.add("inspect disk or compiler first use")
    return dict(sha256=hashlib.sha256(data).hexdigest(), build=builds.pop(),
                startup_verified=pack and warm and unpacked, closed_levels=dict(levels),
                events=dict(kinds), closed_counts=dict(counts), closed_link_max_us=maximum,
                disk_or_compiler_keys=sorted(misses), review=sorted(problems))


def key_from_name(stage, name):
    match = re.fullmatch(NAMES[stage], name)
    if not match:
        raise ValueError("unexpected program filename")
    mask, *words = match.groups()
    high, low = words or ("00000000", "00000000")
    return stage, int(mask, 16), int(low, 16), int(high, 16)


def capture(fs, dest):
    """Read only the two program directories. Return a private review manifest."""
    known = cache_files()
    entries, pending = {}, []
    if fs("state", REMOTE)["state"] != "directory":
        raise ValueError("missing tagged cache directory")
    for stage in ("v", "f"):
        folder = REMOTE + "/" + stage
        rows = fs("manifest", folder)["entries"]
        if len(rows) > 4096:
            raise ValueError("unexpected cache size")
        for row in rows:
            key = key_from_name(stage, row["path"])
            path = leaf(key)
            digest = row["sha256"]
            if (row["type"] != "file" or path in entries or not re.fullmatch("[0-9a-f]{64}", digest)
                    or not 128 <= row["size"] <= 8192):
                raise ValueError("invalid cache manifest")
            original = known.get(FOLDER + "/" + path)
            if original and hashlib.sha256(original).hexdigest() == digest and len(original) == row["size"]:
                entries[path] = "identical"
                continue
            pending.append((key, path, digest, row["size"]))
            entries[path] = "different" if original else "new"
    dest.mkdir(mode=0o700, parents=True, exist_ok=False)
    review = []
    for key, path, digest, size in pending:
        target = dest / FOLDER / path
        target.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
        fs("pull", REMOTE + "/" + path, str(target))
        data = target.read_bytes()
        if (len(data) != size or hashlib.sha256(data).hexdigest() != digest
                or data[:4] != b"GXP\0" or (struct.unpack_from("<I", data, 8)[0] + 3) & ~3 != size
                or struct.unpack_from("<I", data, 20)[0] & 1 != (key[0] == "f")):
            target.unlink()
            raise ValueError("invalid or changed device shader")
        review.append("%s %08X %08X %08X %s" % (*key, digest))
    if review:
        (dest / "review-keys.lst").write_text("".join(row + "\n" for row in sorted(review)), encoding="ascii")
    return dict(identical=sum(v == "identical" for v in entries.values()),
                known_keys=sorted(k for k, v in entries.items() if v == "identical"),
                review={k: v for k, v in sorted(entries.items()) if v != "identical"})


def collect_device(src, profile, dest):
    if __package__:
        from .collect_pstv_runtime_log import command
    else:
        from collect_pstv_runtime_log import command

    def call(*args):
        return command(src, profile, *args)

    device = call("debug", "device-info")
    identity = device.get("device_identity")
    paired = call("debug", "doctor")
    if (not identity or device["model"].lower() not in ("ps_vita", "pstv")
            or not paired["paired"] or paired["device_identity"] != identity
            or call("debug", "targets")["targets"]
            or call("debug", "process-status", "RNEGA3101")["running"]):
        raise ValueError("expected a paired idle Vita or PSTV")
    return capture(lambda op, *args: call("fs", op, "--vdb1", *args), dest)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", type=Path, nargs="+")
    parser.add_argument("--output", required=True, type=Path, help="new private receipt directory")
    parser.add_argument("--vdb-src", type=Path)
    parser.add_argument("--profile", type=Path)
    args = parser.parse_args()
    if bool(args.vdb_src) != bool(args.profile):
        parser.error("supply both --vdb-src and --profile or neither")
    runs = [audit_log(path.read_bytes()) for path in args.logs]
    if len({r["sha256"] for r in runs}) != len(runs):
        raise ValueError("duplicate runtime evidence")
    args.output.mkdir(mode=0o700, parents=True, exist_ok=False)
    receipt = dict(version=1, tag=TAG, runs=runs)
    if args.profile:
        disk = collect_device(args.vdb_src, args.profile, args.output / "cache")
        receipt["disk"] = disk
        receipt["unaccounted_keys"] = sorted({k for r in runs for k in r["disk_or_compiler_keys"]}
                                             - set(disk["review"]) - set(disk.get("known_keys", [])))
    (args.output / "receipt.json").write_text(json.dumps(receipt, indent=2, sort_keys=True) + "\n")
    attention = any(r["review"] for r in runs) or receipt.get("disk", {}).get("review")
    print(f"{len(runs)} logs, {sum(r['startup_verified'] for r in runs)} complete startups, "
          f"{sum(len(r['disk_or_compiler_keys']) for r in runs)} disk or compiler keys across runs")
    return 1 if attention else 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except subprocess.TimeoutExpired:
        sys.exit("Shader audit failed. The device timed out.")
    except (OSError, RuntimeError, ValueError, KeyError) as error:
        sys.exit(f"Shader audit failed. {error}")
