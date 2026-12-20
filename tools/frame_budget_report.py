"""Summarize complete profiled gameplay windows from a single hardware run."""
import argparse
import json
from pathlib import Path
import re


def summarize(text):
    budgets, sounds, frames, worst = {}, {}, {}, {}
    for line in text.splitlines():
        kind = next((table for tag, table in (
            ("A4 budget v1:", budgets), ("A4 sound-load v1:", sounds),
            ("A4 sound-load v2:", sounds),
            ("A3.6 frame-profile: version=2 ", frames),
            ("A3.6 frame-profile-worst:", worst)) if tag in line), None)
        if kind is None:
            continue
        prefix, _, filename = line.partition(" name=")
        values = {k: int(v) for k, v in re.findall(r" (\w+)=(\d+)(?= |$)", prefix)}
        key = values["window"]
        if key in kind:
            raise ValueError("Select one launch before comparing windows")
        if kind is sounds:
            values["name"] = filename
            if "A4 sound-load v2:" in line:
                counts, values["source"] = prefix.split(" slow_phases_us=")[1].split(" source=")
                values["slow_phases_us"] = [int(n) for n in counts.split("/")]
                if len(values["slow_phases_us"]) != 6 or sum(values["slow_phases_us"]) != values["in_slow_us"]:
                    raise ValueError(f"Inconsistent slow load phases in window {key}")
        if kind is worst:
            # Nested estimates overlap. Keep the individual labels and never sum them.
            values["inclusive_scope_estimates_us"] = dict(
                (k, int(v)) for k, v in re.findall(r" (\S+?)=(\d+)", line.partition(" scope_us:")[2]))
        kind[key] = values
    if not budgets or budgets.keys() != frames.keys() or sounds.keys() - budgets.keys():
        raise ValueError("Missing or unmatched frame budget records")
    stages = ("sync_us", "sim_us", "render_us")
    phases = ("open_us", "alloc_us", "read_us", "lock_us", "publish_us", "close_us")
    for i, b in budgets.items():
        f = frames[i]
        if (f["frames"] != 120 or b["worst_index"] != f["worst_frame_index"]
                or sum(b[k] for k in stages) != f["worst_frame_us"]
                or sum(b["slow_" + k] for k in stages) != b["excess_us"] + 33333*b["over_33333"]):
            raise ValueError(f"Frame timing mismatch in window {i}")
        if i in sounds:
            s = sounds[i]
            if (sum(s[k] for k in phases) != s["peak_us"]
                    or not i*120 < s["peak_frame"] <= (i+1)*120
                    or s["peak_us"] > s["frame_us"] or s["in_slow_us"] > s["total_us"]):
                raise ValueError(f"Sound timing mismatch in window {i}")
            s["largest_phase"] = max(phases, key=s.get)
        b["worst_frame"] = i*120 + b["worst_index"] + 1
        if i in worst:
            if (worst[i]["frame_index"] != b["worst_index"]
                    or worst[i]["frame_us"] != f["worst_frame_us"]):
                raise ValueError(f"Scope timing mismatch in window {i}")
            b["inclusive_scope_estimates_us"] = worst[i]["inclusive_scope_estimates_us"]
        if i in sounds and sounds[i]["peak_frame"] == b["worst_frame"]:
            b["sound_peak_same_frame"] = sounds[i]["name"]
    def total(key):
        return sum(b[key] for b in budgets.values())
    return {
        "frames": 120*len(budgets),
        "missing_windows": max(budgets)+1-len(budgets),
        "missed_30fps": total("over_33333"),
        "over_100ms": total("over_100000"),
        "excess_us": total("excess_us"),
        "slow_frame_stages_us": {k: total("slow_"+k) for k in stages},
        "outside_frame_us": total("gaps_us"),
        "largest_gap_us": max(b["peak_gap_us"] for b in budgets.values()),
        "sound_loads": sum(s["calls"] for s in sounds.values()),
        "sound_failures": sum(s["failed"] for s in sounds.values()),
        "sound_inside_slow_frames_us": sum(s["in_slow_us"] for s in sounds.values()),
        "late_sound_phases_us": {
            name: sum(s["slow_phases_us"][i] for s in sounds.values())
            for i, name in enumerate(phases)
        } if sounds and all("slow_phases_us" in s for s in sounds.values()) else None,
        "largest_sound_per_window": sorted(sounds.values(), key=lambda s: -s["peak_us"]),
        "highest_excess_windows": sorted(budgets.values(), key=lambda b: -b["excess_us"])[:10],
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    args = parser.parse_args()
    print(json.dumps(summarize(args.log.read_text(errors="replace")), indent=2))
