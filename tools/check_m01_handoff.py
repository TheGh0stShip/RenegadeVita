"""Verify the unassisted M13 and M01 wins and arrival in M02, independently of its outcome."""
import argparse
from pathlib import Path
import re


PILOT = "A4 campaign pilot: "
START = PILOT + "begin mission="
RANK = "a31.mission_ranks_loaded="
MILESTONES = (106, 107, 108, 113)


def verify(log, ranks):
    """Check a fresh three-mission run, including every attempt before the first M02 goal."""
    lines = log.splitlines()
    loads = [i for i, line in enumerate(lines) if line.startswith(RANK)]
    if len(loads) != 3 or not re.fullmatch(rb"RVRANK1\nCOUNT 2\nM13 [1-5]\nM01 [1-5]\nEND\n", ranks):
        raise ValueError("expected one three-mission run and both saved ranks")
    rejected = ("a31.campaign_checkpoint_", "a31.campaign_resume_archive_admitted=",
                "a31.campaign_pilot_restarted=false", "a31.campaign_pilot_route_loaded=false")
    if any("Renegade mission ranks: user-config" in line or line.startswith(rejected)
           or (line.startswith(PILOT) and (" assist " in line or "class=ASSISTED" in line))
           for line in lines):
        raise ValueError("assistance, checkpoint, rank error or rejected restart")
    retries = []
    for i, name in enumerate(("M13", "M01", "M02")):
        section = lines[loads[i]:loads[i + 1] if i < 2 else len(lines)]
        if section[0] != f"{RANK}true,count={i},error=0":
            raise ValueError(f"incorrect ranks on arrival in {name}")
        starts = [j for j, line in enumerate(section) if line.startswith(START)]
        if not starts:
            raise ValueError(f"missing {name} start")
        if i < 2 and (section.count("a31.campaign_pilot_route_loaded=true") != 1
                      or section.count("a31.campaign_pilot_restarted=true") != len(starts) - 1):
            raise ValueError(f"incorrect restart count for {name}")
        arrival = section[:starts[0]]
        if i:
            require_order(arrival, ["a31.campaign_handoff_state_restored=true",
                                    "a31.campaign_handoff_inventory_restored=true"])
            vitals = [line for line in arrival if line.startswith("a31.campaign_handoff_vitals ")]
            if len(vitals) != 1 or not vitals[0].endswith(" restored=1"):
                raise ValueError(f"missing vitals on arrival in {name}")
        for j, start in enumerate(starts):
            end = starts[j + 1] if j + 1 < len(starts) else len(section)
            attempt = section[start:end]
            pattern = re.escape(START + name) + r"\.mix goals=[1-9]\d* class=UNASSISTED"
            if not re.fullmatch(pattern, attempt[0]):
                raise ValueError(f"wrong mission or assistance class for {name}")
            admission = "restarted" if j else "route_loaded"
            if attempt[1:2] != [f"a31.campaign_pilot_{admission}=true"]:
                raise ValueError(f"missing {name} attempt admission")
            if i == 2:
                # Later failure in M02 is separate. Require control and movement
                # to the first route marker on the initial arrival, before a retry.
                controlled = next((n for n, line in enumerate(attempt)
                                   if line.startswith(PILOT + "t=") and " status goal=1/" in line
                                   and " control=1 cinematic=0 " in line), None)
                if controlled is None or not any(
                        line.startswith(PILOT + "t=") and " goal_done 1 goto 405119 " in line
                        for line in attempt[controlled + 1:]):
                    raise ValueError("missing M02 control or first route marker")
                return tuple(retries)
            outcomes = [(n, match[1]) for n, line in enumerate(attempt) if line.startswith(PILOT + "t=")
                        and (match := re.search(r" (restart|restart_failed_mission|mission_won) goal=", line))]
            if len(outcomes) != 1:
                raise ValueError(f"ambiguous {name} result")
            result_at, result = outcomes[0]
            if j + 1 < len(starts):
                if result not in ("restart", "restart_failed_mission"):
                    raise ValueError(f"unmatched restart in {name}")
                continue
            if result != "mission_won":
                raise ValueError(f"missing final win in {name}")
            if name == "M01":
                events = {key: [] for key in MILESTONES}
                for line in attempt[:result_at]:
                    match = re.fullmatch(r"A4 campaign pilot: t=\S+ pos=\S+ objective id=(\d+) type=1 status=(\d+)", line)
                    if match and int(match[1]) in events:
                        events[int(match[1])].append(int(match[2]))
                if any(states != [0, 1] for states in events.values()):
                    raise ValueError("incomplete primary objectives on the winning M01 attempt")
            dest = "M01" if i == 0 else "M02"
            require_order(section, [
                f"a31.campaign_pilot_deaths={j}", "a31.campaign_pilot_mission_won=true",
                "a31.stage=campaign_original_score_movie_level_handoff",
                "a31.campaign_handoff_original_end_game=true",
                f"a31.campaign_handoff_next_archive={dest}.mix",
                "a31.campaign_handoff_state_saved=true", "a31.campaign_pilot_handed_off=true",
                f"A3.1 original {name}.mix pilot runtime: PASS",
            ])
            if f"a31.campaign_pilot_deaths={j}" not in attempt[result_at + 1:]:
                raise ValueError(f"premature {name} result")
            retries.append(j)
    raise ValueError("missing M02 arrival")


def require_order(lines, expected):
    keys = tuple(event if event.startswith("a31.stage=") else event.partition("=")[0].partition(":")[0]
                 for event in expected)
    if [line for line in lines if line.startswith(keys)] != expected:
        raise ValueError("missing, duplicate or out-of-order handoff evidence")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path, help="M13 --missions 3 run.log with its original profile")
    args = parser.parse_args()
    try:
        restarts = verify(args.log.read_text(errors="replace"),
                          (args.log.parent / "user/config/mission-ranks-v1.cfg").read_bytes())
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
    print(f"Unassisted wins with {restarts[0]} M13 and {restarts[1]} M01 restarts. "
          "M02 control and first route marker verified. M02 completion was not checked.")


if __name__ == "__main__":
    main()
