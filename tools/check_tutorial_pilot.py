"""Check one complete English M00 host pilot log against the unassisted route."""
import argparse
from pathlib import Path
import re

ROUTE = Path(__file__).with_name("campaign_pilot") / "M00.route"
PREFIX = "A4 campaign pilot: "
LESSONS = {
    "400015": "jumping and climbing.",
    "400021": "This is the Infantry Barracks.",
    "400037": "This is the Tiberium Refinery.",
}
HEALTH = "one for health and one for armor."


def route_events(route):
    result = []
    for line in route.splitlines():
        words = line.partition("#")[0].split()
        if not words or words[0] == "keys-not":
            continue
        goal = " ".join(w for w in words if not w.startswith(("limit=", "value=")))
        number = len(result) // 2 + 1
        result.extend([("begin", number, goal), ("done", number, goal)])
    return result


def verify(lines, route):
    expected = route_events(route)
    count = len(expected) // 2
    start = f"begin mission=M00_Tutorial.mix goals={count} class=UNASSISTED"
    ending = [f"mission_won goal={count+1}/{count}", "a31.campaign_pilot_deaths=0",
              "a31.campaign_pilot_mission_won=true", "A3.1 original M00_Tutorial.mix pilot runtime: PASS"]
    events, objectives, results = [], [], []
    seen = set()
    lifts = health = 0
    started = loaded = False
    for number, raw in enumerate(lines, 1):
        line = raw.rstrip()
        if line.startswith("a31.campaign_pilot_route_loaded="):
            if not started or loaded or line != "a31.campaign_pilot_route_loaded=true":
                raise ValueError(f"line {number}: invalid route load")
            loaded = True
        if line.startswith(("a31.campaign_pilot_deaths=", "a31.campaign_pilot_mission_won=")) or " pilot runtime: " in line:
            results.append(line)
        if not line.startswith(PREFIX):
            continue
        row = line[len(PREFIX):]
        if row.startswith("begin "):
            if started or row != start:
                raise ValueError(f"line {number}: expected one full unassisted tutorial")
            started = True
            continue
        event = re.sub(r"^t=\S+ pos=\S+ ", "", row)
        if not started or (results and event.startswith(("message ", "objective ", "lift_moves "))):
            raise ValueError(f"line {number}: evidence outside the tutorial")
        if event.startswith(("assist ", "goal_blocked", "restart ", "star_killed")):
            raise ValueError(f"line {number}: assistance, blocker or restart")
        if event.startswith("goal_target_absent "):
            target = event.partition("target=")[2]
            if target not in seen:
                raise ValueError(f"line {number}: absent target {target} without its lesson")
        if event.startswith('message "'):
            for target, text in LESSONS.items():
                if text in event:
                    seen.add(target)
            health += HEALTH in event
        if event.startswith("lift_moves "):
            lifts += 1
        if event.startswith("objective id=6 "):
            objectives.append(event)
        if event.startswith(("goal_begin ", "goal_done ")):
            match = re.fullmatch(r"goal_(begin|done) (\d+) (?:line=\d+ )?(.+?) +(?:#.*|seconds=\S+)", event)
            if not loaded or results or not match:
                raise ValueError(f"line {number}: unexpected goal")
            events.append((match[1], int(match[2]), match[3]))
        if event.startswith("mission_won "):
            results.append(" ".join(event.split()[:2]))
    if not expected or events != expected:
        raise ValueError("incomplete or out-of-order route")
    if results != ending:
        raise ValueError("missing or conflicting mission result")
    if objectives != [f"objective id=6 type=1 status={s}" for s in (3, 0, 1)]:
        raise ValueError("expected objective 6 hidden, pending and completed")
    if seen != set(LESSONS) or health != 1 or lifts != 6:
        raise ValueError(f"missing lessons {sorted(LESSONS.keys() - seen)}, health lessons {health}, lifts {lifts}")
    return count


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", nargs="+", type=Path)
    args = parser.parse_args()
    route = ROUTE.read_text(encoding="utf-8")
    failed = False
    for path in args.logs:
        try:
            with path.open(encoding="utf-8", errors="replace") as stream:
                count = verify(stream, route)
        except (OSError, ValueError) as error:
            print(f"{path}: FAIL {error}")
            failed = True
        else:
            print(f"{path}: PASS {count} unassisted goals and selected tutorial messages")
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())

# Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
# GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
