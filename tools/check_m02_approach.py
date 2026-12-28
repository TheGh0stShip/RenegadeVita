"""Compare the last logged M02 objective rows through 405117 in unassisted runs.

Pilot::Report_Objectives suppresses previously seen ID/status pairs. These
observations cannot reconstruct every state transition or certify a win.
"""
import argparse
from dataclasses import dataclass
from pathlib import Path
import re

if __package__:
    from .check_m01_handoff import PILOT, START
else:
    from check_m01_handoff import PILOT, START


@dataclass(frozen=True)
class Approach:
    attempt: int
    position: str
    objectives: dict[int, tuple[int, int]]


# Goal number at 405117 in the full, pre-key and post-key routes respectively.
MARKER_GOAL = {46: 27, 27: 8, 21: 2}
ARRIVAL = re.compile(r"goal_done (\d+) goto (405116|405117) seconds=\d+\.\d+")
EVENT = re.compile(re.escape(PILOT) + r"t=\d+\.\d+ pos=(\S+) (.+)")


def snapshot(text):
    """Use only rows observed in the one attempt that reached the marker."""
    lines = text.splitlines()
    starts = [i for i, line in enumerate(lines) if line.startswith(START)]
    if any(line.startswith(PILOT) and ("class=ASSISTED" in line or " assist " in line)
           for line in lines):
        raise ValueError("Assisted log")
    attempt = 0
    found = None
    for start, end in zip(starts, starts[1:] + [len(lines)]):
        if not lines[start].startswith(START + "M02.mix "):
            continue
        attempt += 1
        begin = re.fullmatch(re.escape(START) + r"M02\.mix goals=(\d+) class=UNASSISTED", lines[start])
        goal = MARKER_GOAL.get(int(begin[1])) if begin else None
        admission = "route_loaded" if attempt == 1 else "restarted"
        if not goal or lines[start + 1:start + 2] != [f"a31.campaign_pilot_{admission}=true"]:
            raise ValueError(f"Unrecognized M02 route or admission on attempt {attempt}")
        rows = {}
        reached_previous = False
        absent = False
        for line in lines[start + 2:end]:
            if line.startswith(PILOT + "end reason="):
                break
            record = EVENT.fullmatch(line)
            if not record:
                if line.startswith(PILOT + "t=") and any(
                        word in line for word in ("objective ", "goal_done ", "goal_target_absent ")):
                    raise ValueError("Malformed M02 event")
                continue
            position, event = record.groups()
            if event.startswith(("restart ", "mission_won ", "star_killed ")):
                break
            if event.startswith("objective "):
                row = re.fullmatch(r"objective id=(\d+) type=(\d+) status=(\d+)", event)
                if not row:
                    raise ValueError("Malformed M02 objective")
                rows[int(row[1])] = (int(row[2]), int(row[3]))
            if event in ("goal_target_absent target=405116", "goal_target_absent target=405117"):
                absent = True
            arrival = ARRIVAL.fullmatch(event)
            if not arrival:
                continue
            if arrival[2] == "405116":
                reached_previous = int(arrival[1]) == goal - 1
                continue
            if found or absent or not reached_previous or int(arrival[1]) != goal:
                raise ValueError("Ambiguous or unverified 405117 arrival")
            if rows.get(203) != (1, 1) or not re.fullmatch(r"-?\d+\.\d+(,-?\d+\.\d+){2}", position):
                raise ValueError("Missing primary 203 completion or position")
            found = Approach(attempt, position, rows.copy())
    if not found:
        raise ValueError("No observed M02 arrival at 405117")
    return found


def differences(reference, other):
    if reference.objectives.keys() != other.objectives.keys():
        raise ValueError("Different sets of observed objective IDs")
    return sorted(k for k, value in reference.objectives.items() if other.objectives[k] != value)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("logs", nargs="+", type=Path)
    args = parser.parse_args()
    reference = None
    for path in [args.reference, *args.logs]:
        try:
            result = snapshot(path.read_text(encoding="utf-8", errors="replace"))
            if reference is None:
                reference = result
            changed = differences(reference, result)
        except (OSError, ValueError) as exc:
            parser.error(f"{path}: {exc}")
        print(f"{path} attempt={result.attempt} pos={result.position} "
              f"observed={len(result.objectives)} changed_ids={changed}")


if __name__ == "__main__":
    main()
