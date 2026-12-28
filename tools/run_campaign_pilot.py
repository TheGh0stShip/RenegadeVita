#!/usr/bin/env python3
"""Play one mission on the host through ordinary controller input."""
import argparse
import os
import re
import signal
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CAMPAIGN = ["M13"] + [f"M{n:02}" for n in range(1, 12)]


def verify_progress(log, mission, missions):
    """A successful engine exit can still hide rejected score writes."""
    if mission not in CAMPAIGN:
        return  # The tutorial and custom maps have no campaign rank contract.
    start = CAMPAIGN.index(mission)
    route = CAMPAIGN[start:start + missions]
    expected, scored = [], []
    for i, name in enumerate(route):
        expected.append(f"a31.mission_ranks_loaded=true,count={len(scored)},error=0")
        if i:
            expected.append("a31.campaign_handoff_state_restored=true")
        expected.append("a31.campaign_pilot_mission_won=true")
        if i + 1 < len(route):
            expected.extend(["a31.stage=campaign_original_score_movie_level_handoff",
                             f"a31.campaign_handoff_next_archive={route[i+1]}.mix",
                             "a31.campaign_pilot_handed_off=true"])
            scored.append(name)
        elif name == "M11":
            expected.extend(["a31.stage=campaign_original_m11_finale", "a31.campaign_finale_score_boundary=true",
                             "a31.campaign_finale_terminal_state_reset=true", "a31.campaign_finale_main_menu=true",
                             "a31.campaign_pilot_campaign_finished=true"])
            scored.append(name)
        expected.append(f"A3.1 original {name}.mix pilot runtime: PASS")

    markers = ("a31.mission_ranks_loaded=", "a31.campaign_handoff_state_restored=",
               "a31.campaign_pilot_mission_won=", "a31.stage=campaign_original_score_movie_level_handoff",
               "a31.campaign_handoff_next_archive=", "a31.campaign_pilot_handed_off=",
               "a31.stage=campaign_original_m11_finale", "a31.campaign_finale_score_boundary=",
               "a31.campaign_finale_terminal_state_reset=", "a31.campaign_finale_main_menu=",
               "a31.campaign_pilot_campaign_finished=")
    seen = 0
    with log.open(errors="replace") as stream:
        for number, line in enumerate(stream, 1):
            if "Renegade mission ranks: user-config" in line:
                raise ValueError(f"line {number}: mission rank write failed")
            if line.startswith(markers) or " pilot runtime: " in line:
                if seen >= len(expected) or line.rstrip() != expected[seen]:
                    raise ValueError(f"line {number}: unexpected mission, score or handoff result")
                seen += 1
    if seen != len(expected) or not expected:
        raise ValueError("incomplete campaign progress evidence")
    if scored:
        # Each process has a new profile. Check every scored mission in order,
        # including M11, whose final score has no subsequent level to reload it.
        path = log.parent / "user/config/mission-ranks-v1.cfg"
        pattern = f"RVRANK1\nCOUNT {len(scored)}\n" + "".join(f"{name} [1-5]\n" for name in scored) + "END\n"
        if not re.fullmatch(pattern.encode("ascii"), path.read_bytes()):
            raise ValueError("rank file does not match completed score screens")


def play(options, step):
    folder = options.output / f"{options.mission}-{'assisted-' if options.assist else ''}{step}ms-{time.strftime('%H%M%S')}"
    user = folder / "user"
    # Original score screens persist mission ranks between host sessions.
    for path in (user / "save", user / "config", folder / "cache", folder / "mods"):
        path.mkdir(parents=True)
    # Inherited A31_HOST_* switches can change what a run does.
    env = {key: value for key, value in os.environ.items() if not key.startswith("A31_HOST_")}
    route = options.route or ROOT / "tools/campaign_pilot" / f"{options.mission}.route"
    env.update(A31_HOST_PILOT_ROUTE=str(route.resolve()), A31_HOST_REPLAY_FRAME_MS=str(step),
               A31_HOST_PILOT_SECONDS=str(options.seconds), ASAN_OPTIONS="detect_leaks=0:handle_abort=1:alloc_dealloc_mismatch=0")
    env["A31_HOST_PILOT_RESTARTS"] = str(options.restarts)
    env["A31_HOST_PILOT_MISSIONS"] = str(options.missions)
    if options.clock_start:
        env["A31_HOST_CLOCK_START_MS"] = str(options.clock_start)
    if options.assist:
        env["A31_HOST_PILOT_ASSIST"] = "1"
    if options.survey:
        env["A31_HOST_PILOT_SURVEY"] = "1"
    if options.walk:
        env["A31_HOST_PILOT_WALK"] = options.walk
    if options.walkers:
        env["A31_HOST_PILOT_WALKERS"] = options.walkers
    if options.paths:
        env["A31_HOST_PILOT_PATHS"] = options.paths
    if options.floors:
        env["A31_HOST_PILOT_FLOORS"] = options.floors
    if options.random_start:
        env["A31_HOST_RANDOM_START"] = str(options.random_start)
    if options.steps:
        env["A31_HOST_PILOT_STEPS"] = options.steps
    if options.slides:
        env["A31_HOST_SLIDE_WATCH"] = "1"
    if options.slide_trace is not None:
        env["A31_HOST_SLIDE_TRACE"] = str(options.slide_trace)
    if options.play_storage:
        env["A31_HOST_PLAY_STORAGE"] = options.play_storage
    log = folder / "run.log"
    print(f"{step} ms: {log}", flush=True)
    with log.open("w") as stream:
        return subprocess.Popen(
            [options.binary.resolve(), options.retail.absolute(), user, folder / "cache", folder / "mods",
             "M00_Tutorial.mix" if options.mission == "M00" else f"{options.mission}.mix", "CAMPAIGN_PILOT"],
            env=env, cwd=folder, stdout=stream, stderr=subprocess.STDOUT), log


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mission", help="M13, M01, ... or M00 for the tutorial")
    parser.add_argument("--step", type=int, action="append", choices=(16, 33, 50),
                        help="simulation step in ms; repeat to run several side by side")
    parser.add_argument("--seconds", type=int, default=1800, help="game time limit")
    parser.add_argument("--restarts", type=int, default=10,
                        help="restarts from the original death and failure popups before giving up")
    parser.add_argument("--missions", type=int, default=1,
                        help="missions to play in campaign order, through the original score screen")
    parser.add_argument("--timeout", type=int, default=3600, help="wall clock limit")
    parser.add_argument("--clock-start", type=int, metavar="MS",
                        help="game clock at the start; it seeds the choice of sound variants, so another value is another run")
    parser.add_argument("--route", type=Path)
    parser.add_argument("--assist", action="store_true",
                        help="assisted run: full health and ammunition, teleport past goals that block")
    parser.add_argument("--survey", action="store_true", help="list objects, zones and spawners first")
    parser.add_argument("--walk", metavar="PRESET;GOAL;START;START...", help="send a soldier to GOAL from each START and say whether he arrives; a leading * repeats the order every second")
    parser.add_argument("--walkers", metavar="NAME", help="every two seconds, where soldiers of this preset want to go and who blocks them")
    parser.add_argument("--paths", metavar="X,Y,Z;X,Y,Z", help="ask the path solver for every pair of these points, by key card")
    parser.add_argument("--floors", metavar="X0,Y0,X1,Y1,STEP,TOP,BOTTOM", help="list the floors under a grid")
    parser.add_argument("--random-start", type=int, metavar="N", help="draw N free random numbers first; idle movements and variants then come at other times")
    parser.add_argument("--steps", metavar="MS,MS,...", help="these steps in turn instead of --step, for uneven frame times as on the console")
    parser.add_argument("--slides", action="store_true", help="report soldiers who move over the ground while their animation shows them standing")
    parser.add_argument("--slide-trace", type=int, metavar="ID", help="with --slides, every change of this soldier's state; -1 for all who are carried by a film")
    parser.add_argument("--play-storage", choices=("on", "off"),
                        help="report what play reads from the archives, with the shared files in memory or without them")
    parser.add_argument("--binary", type=Path,
                        default=ROOT / "build/host-a31-asan/a31_m00_interactive_runtime")
    parser.add_argument("--retail", type=Path, default=ROOT / "retail-pc")
    parser.add_argument("--output", type=Path, default=ROOT / "build/campaign-pilot")
    options = parser.parse_args()
    if options.missions < 1:
        parser.error("--missions must be positive")
    options.output = options.output.resolve()
    runs = [play(options, step) for step in (options.step or [33])]
    deadline = time.monotonic() + options.timeout
    won = True
    for process, log in runs:
        try:
            status = process.wait(max(1, deadline - time.monotonic()))
        except subprocess.TimeoutExpired:
            process.send_signal(signal.SIGABRT)  # leaves the stack of a hang in the log
            try:
                status = process.wait(60)
            except subprocess.TimeoutExpired:
                process.kill()
                status = process.wait()
            print(f"{log}: wall clock limit")
        won = won and status == 0
        if status == 0:
            try:
                verify_progress(log, options.mission, options.missions)
            except (OSError, ValueError) as error:
                print(f"{log}: progress verification failed: {error}", file=sys.stderr)
                won = False
        with log.open(errors="replace") as stream:
            last = [line.rstrip() for line in stream if line.startswith("A4 campaign pilot: ")][-3:]
        print(f"{log}: exit {status}", *last, sep="\n  ")
    return 0 if won else 1


if __name__ == "__main__":
    sys.exit(main())
