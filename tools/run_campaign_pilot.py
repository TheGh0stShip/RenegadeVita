#!/usr/bin/env python3
"""Play campaign routes or verify an original-format checkpoint on the host."""
import argparse
import hashlib
import os
import re
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

if __package__:
    from .check_m02_dam import inspect as inspect_m02, player_keys, verify as verify_m02
    from .check_m02_approach import zone_entry
else:
    from check_m02_dam import inspect as inspect_m02, player_keys, verify as verify_m02
    from check_m02_approach import zone_entry

ROOT = Path(__file__).resolve().parents[1]
CAMPAIGN = ["M13"] + [f"M{n:02}" for n in range(1, 12)]
START_SAVE = ["a31.campaign_checkpoint_present=true", "a31.campaign_resume_archive_admitted=true",
              "a31.campaign_checkpoint_restored=true"]


def mission_sequence(mission, missions):
    if missions < 1:
        raise ValueError("--missions must be positive")
    if mission in CAMPAIGN:
        start = CAMPAIGN.index(mission)
        route = CAMPAIGN[start:start + missions]
    else:
        route = ["M00_Tutorial" if mission == "M00" else mission]
    if len(route) != missions:
        raise ValueError("--missions exceeds the remaining campaign")
    return route


def verify_attempts(lines, route, assisted, restarts, step, steps):
    """Match every original start and retry to the requested run."""
    classification = "ASSISTED" if assisted else "UNASSISTED"
    start = "A4 campaign pilot: begin mission="
    admission = ("a31.campaign_pilot_route_loaded=", "a31.campaign_pilot_restarted=")
    cadence = []
    index, retries, pending = -1, 0, None
    finished = 0
    for raw in lines:
        line = raw.rstrip()
        if line.startswith("a31.host_replay_frame_ms="):
            if step is not None:
                cadence.append(line)
        elif line.startswith("a31.campaign_pilot_steps_ms="):
            cadence.append(line)
        elif line.startswith(start):
            match = re.fullmatch(r"(.+)\.mix goals=[1-9]\d* class=" + classification, line[len(start):])
            if not match or pending is not None:
                raise ValueError("wrong assistance class or unmatched pilot start")
            pending = match[1]
        elif line.startswith(admission):
            if line == admission[0] + "true":
                index += 1
                retries = 0
                cadence.append(line)
            elif line == admission[1] + "true":
                retries += 1
            else:
                raise ValueError("pilot rejected route or restart")
            if index != finished or index >= len(route) or pending != route[index] or retries > restarts:
                raise ValueError("unexpected pilot mission or restart")
            pending = None
        elif line.startswith("a31.campaign_pilot_deaths="):
            # A successful map reports one death total after its last attempt.
            # Missing begin/restart pairs must not reduce the observed budget.
            if index != finished or pending is not None or line != f"a31.campaign_pilot_deaths={retries}":
                raise ValueError("pilot death count differs from admitted restarts")
            finished += 1
        elif line.startswith(("a31.campaign_pilot_checkpoint_goal=", "a31.campaign_pilot_mission_won=")):
            if not finished or finished != index + 1 or pending is not None:
                raise ValueError("missing pilot death count before result")
        elif not assisted and line.startswith("A4 campaign pilot: ") and " assist " in line:
            raise ValueError("assistance recorded in an unassisted run")
    if pending is not None or index + 1 != len(route) or finished != len(route):
        raise ValueError("missing pilot start or route")
    expected = [f"a31.host_replay_frame_ms={step} native_timing_changed=0"] if step is not None else []
    expected.append(admission[0] + "true")
    if steps:
        expected.append(f"a31.campaign_pilot_steps_ms={steps}")
    if cadence != expected * len(route):
        raise ValueError("simulation steps differ from the requested sequence")


def verify_progress(log, mission, missions, from_save=False, *, assisted=False, restarts=10,
                    step=None, steps=None, checkpoint_goal=None, prior_ranks=None):
    """A successful engine exit can still hide rejected score writes."""
    route = mission_sequence(mission, missions)
    with log.open(errors="replace") as stream:
        verify_attempts(stream, route, assisted, restarts, step, steps)
    if mission not in CAMPAIGN:
        return  # The tutorial and custom maps have no campaign rank contract.
    prior_ranks = prior_ranks or {}
    expected, scored = [], list(prior_ranks)
    for i, name in enumerate(route):
        expected.append(f"a31.mission_ranks_loaded=true,count={len(scored)},error=0")
        if from_save and not i:
            expected.extend(START_SAVE)
        if i:
            expected.extend(["a31.campaign_handoff_state_restored=true",
                             "a31.campaign_handoff_vitals restored=1",
                             "a31.campaign_handoff_inventory_restored=true"])
        if checkpoint_goal and i == len(route) - 1:
            expected.extend([f"a31.campaign_pilot_checkpoint_goal={checkpoint_goal}",
                             "a31.campaign_resume_written=true",
                             "a31.campaign_resume_fresh_process_written=true"])
            break
        expected.append("a31.campaign_pilot_mission_won=true")
        if i + 1 < len(route):
            expected.extend(["a31.stage=campaign_original_score_movie_level_handoff",
                             "a31.campaign_handoff_original_end_game=true",
                             f"a31.campaign_handoff_next_archive={route[i+1]}.mix",
                             "a31.campaign_handoff_state_saved=true",
                             "a31.campaign_pilot_handed_off=true"])
            scored.append(name)
        elif name == "M11":
            expected.extend(["a31.stage=campaign_original_m11_finale", "a31.campaign_finale_score_boundary=true",
                             "a31.campaign_finale_terminal_state_reset=true", "a31.campaign_finale_main_menu=true",
                             "a31.campaign_pilot_campaign_finished=true"])
            scored.append(name)
        expected.append(f"A3.1 original {name}.mix pilot runtime: PASS")

    markers = ("a31.campaign_pilot_checkpoint_goal=", "a31.campaign_resume_written=",
               "a31.campaign_resume_fresh_process_written=",
               "a31.mission_ranks_loaded=", "a31.campaign_handoff_state_restored=",
               "a31.campaign_handoff_original_end_game=", "a31.campaign_handoff_state_saved=",
               "a31.campaign_handoff_vitals ", "a31.campaign_handoff_inventory_restored=",
               "a31.campaign_checkpoint_present=", "a31.campaign_resume_archive_admitted=",
               "a31.campaign_checkpoint_restored=",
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
                if line.startswith("a31.campaign_handoff_vitals "):
                    if not re.fullmatch(r"a31\.campaign_handoff_vitals health=\S+/\S+ shield=\S+/\S+ restored=1", line.rstrip()):
                        raise ValueError(f"line {number}: player vitals not restored")
                    line = "a31.campaign_handoff_vitals restored=1"
                if seen >= len(expected) or line.rstrip() != expected[seen]:
                    raise ValueError(f"line {number}: unexpected mission, score or handoff result")
                seen += 1
    if seen != len(expected) or not expected:
        raise ValueError("incomplete campaign progress evidence")
    if scored:
        # Each process has a new profile. Check every scored mission in order,
        # including M11, whose final score has no subsequent level to reload it.
        path = log.parent / "user/config/mission-ranks-v1.cfg"
        pattern = f"RVRANK1\nCOUNT {len(scored)}\n" + "".join(
            f"{name} {prior_ranks[name] if name in prior_ranks else '[1-5]'}\n" for name in scored) + "END\n"
        if not re.fullmatch(pattern.encode("ascii"), path.read_bytes()):
            raise ValueError("rank file does not match completed score screens")


def host_environment():
    # Inherited A31_HOST_* switches can change what a run does.
    env = {key: value for key, value in os.environ.items() if not key.startswith("A31_HOST_")}
    env["ASAN_OPTIONS"] = "detect_leaks=0:handle_abort=1:alloc_dealloc_mismatch=0"
    return env


def verify_player_keys(lines, samples):
    """Check the pre-simulation player against the native save, not just another log."""
    expected = []
    for phase, path in samples:
        player, keys = player_keys(path.read_bytes())
        expected.append(f"a31.resume_keys phase={phase} player={player} ring={keys}")
    observed = []
    restored = began = False
    for i, line in enumerate(lines):
        if line == START_SAVE[-1]:
            restored = True
        elif line.startswith("A4 campaign pilot: begin mission="):
            began = True
        elif line.startswith("a31.resume_keys "):
            if line.startswith("a31.resume_keys phase=start ") and (not restored or began):
                raise ValueError("starting checkpoint key ring sampled outside the restore window")
            observed.append((i, line))
    if [line for _, line in observed] != expected:
        raise ValueError("missing or mismatched campaign player or key ring")
    return [i for i, _ in observed]


def verify_dam_transition(prefix, tail, goal, save):
    """Check the two actions spanning primary 203 against both original saves."""
    before = inspect_m02(save.read_bytes())
    after = inspect_m02(save.with_name("hostafter.sav").read_bytes())
    verify_m02(before, after)
    objective = "objective id=203 "
    pending = [line for line in prefix if line.startswith("A4 campaign pilot: t=")
               and objective in line]
    if len(pending) != 1 or not pending[0].endswith(" objective id=203 type=1 status=0"):
        raise ValueError("missing or ambiguous pending objective 203 before checkpoint")
    events = []
    for line in tail:
        if not line.startswith("A4 campaign pilot: t="):
            continue
        match = re.fullmatch(r"A4 campaign pilot: t=\d+\.\d+ pos=\S+ (.+)", line)
        if not match:
            raise ValueError("invalid event during objective 203")
        event = match[1]
        if event.startswith("goal_begin "):
            events.append(re.sub(r" line=\d+ ", " ", event.partition("#")[0].strip(), count=1))
        elif event.startswith("goal_done "):
            events.append(event.partition(" seconds=")[0])
        elif event.startswith(objective):
            events.append(event)
    if events != [
            f"goal_begin {goal + 1} disable 1111116", "objective id=203 type=1 status=1",
            f"goal_done {goal + 1} disable 1111116", f"goal_begin {goal + 2} take-key 1111116",
            f"goal_done {goal + 2} take-key 1111116"]:
        raise ValueError("missing or misordered M02 objective 203 and key grant")
    verify_player_keys(prefix + tail, [("save", save), ("after", save.with_name("hostafter.sav"))])


def observation_route(path):
    """Read logged actions and the key numbers omitted from their text."""
    actions = []
    keys = {}
    for line in path.read_text().splitlines():
        words = line.partition("#")[0].split()
        if not words or words[0] == "keys-not":
            continue
        actions.append(" ".join(word for word in words
                                if word not in ("direct", "no-pickups") and not word.startswith(("limit=", "value="))))
        if words[0] == "take-key":
            values = [float(w[6:]) for w in words[1:] if w.startswith("value=")]
            if len(values) != 1 or not values[0].is_integer() or not 1 <= values[0] <= 30:
                raise ValueError("expected one key number from 1 to 30")
            keys[len(actions)] = int(values[0])
    return actions, keys


def verify_observation(attempt, goal, through, step, save, *, route_file=None):
    """Separate the in-process continuation from the prefix that made the save."""
    indices = [i for i, line in enumerate(attempt) if line.startswith("a31.pilot_snapshot")]
    outcomes = [line for line in attempt if line.startswith("a31.pilot_observation_reached")]
    if through is None:
        if indices or outcomes:
            raise ValueError("unexpected live observation")
        return attempt, True
    if len(indices) != 1 or len(outcomes) != 1:
        raise ValueError("missing or repeated live observation")
    split = indices[0]
    marker = re.fullmatch(rf"a31\.pilot_snapshot goal={goal} through={through} frame=(\d+) elapsed_ms=(\d+) retries=(\d+)",
                          attempt[split])
    if (not marker or (int(marker[1]) + 1) * step != int(marker[2]) or
            f"a31.campaign_pilot_deaths={marker[3]}" not in attempt[split:] or
            not any(line.startswith("a31.resume_keys phase=save ") for line in attempt[:split])):
        raise ValueError("wrong live observation boundary")
    tail = attempt[split + 1:]
    terminal = [line for line in attempt if line.startswith("A4 campaign pilot: end reason=")]
    if (len(terminal) != 1 or terminal[0] not in tail or outcomes[0] not in tail or
            tail.index(terminal[0]) >= tail.index(outcomes[0])):
        raise ValueError("missing or misordered observation result")
    start = re.fullmatch(r"A4 campaign pilot: begin mission=(\S+) goals=(\d+) class=UNASSISTED", attempt[0])
    result = re.fullmatch(r"A4 campaign pilot: end reason=(\w+) mission=(\S+) goal=(\d+)/(\d+)", terminal[0])
    if (not start or not result or result[2] != start[1] or result[4] != start[2] or
            through > int(start[2]) or result[1] not in
            ("observation", "blocked", "time_limit", "star_killed", "mission_failed", "mission_won")):
        raise ValueError("observation result differs from the admitted mission")
    planned, keys = observation_route(route_file) if route_file else (None, {})
    if planned is not None and len(planned) != int(start[2]):
        raise ValueError("observation length differs from the requested route")
    end = tail.index(terminal[0])
    actions = []
    entries = {}
    opened = None
    for i, line in enumerate(tail):
        if not line.startswith("A4 campaign pilot: t="):
            continue
        begin = re.search(r" goal_begin (\d+) line=\d+ (.+?)\s*#.*$", line)
        done = re.search(r" goal_done (\d+) (.+?)\s+seconds=\d+\.\d+$", line)
        if not begin and not done and (" goal_begin " in line or " goal_done " in line):
            raise ValueError("malformed observation action")
        if (begin or done) and i >= end:
            raise ValueError("goal after observation end")
        if begin:
            opened = begin[2].strip()
            if planned is not None and (not 1 <= int(begin[1]) <= len(planned) or
                                        opened != planned[int(begin[1]) - 1]):
                raise ValueError("observation action differs from the requested route")
            actions.append(("goal_begin", int(begin[1])))
        elif done:
            if opened != done[2].strip():
                raise ValueError("observed goal changed before completion")
            number = int(done[1])
            if start[1] == "M02.mix" and opened in ("goto 405116", "goto 405117"):
                zone = opened.split()[1]
                entry = zone_entry(tail, number, zone)
                if entry.player != player_keys(save.read_bytes())[0]:
                    raise ValueError("observation entrant differs from the saved player")
                entries[zone] = entry
            opened = None
            actions.append(("goal_done", number))
        elif opened and opened.startswith("goto ") and " goal_target_absent " in line:
            raise ValueError("absent waypoint during observation")
    if len(entries) == 2:
        first, last = entries["405116"], entries["405117"]
        if (first.entry_row >= min(last.entry_row, last.done_row) or
                first.time >= last.time or first.position == last.position):
            raise ValueError("misordered observation entries")
    expected = [(kind, number) for number in range(goal + 1, through + 1)
                for kind in ("goal_begin", "goal_done")]
    reached = actions == expected
    if (not actions or actions != expected[:len(actions)] or int(result[3]) != actions[-1][1] or
            outcomes[0] != f"a31.pilot_observation_reached={str(reached).lower()}" or
            (result[1] == "observation") != reached):
        raise ValueError("inconsistent live observation progression")
    # A pickup can disappear even if its grant failed. Prove possession
    # at the save boundary without calling a previously held key new.
    for number, key in keys.items():
        if number == goal:
            sample = save
        elif reached and goal < number <= through:
            sample = save.with_name("hostafter.sav")
        else:
            continue
        if not player_keys(sample.read_bytes())[1] & (1 << key):
            raise ValueError(f"saved player lacks key {key} required by goal {number}")
    if reached and start[1] == "M02.mix" and through == goal + 2:
        # For standalone logs count back from the end. The vehicle detour
        # moved the terminal two goals later without changing its suffix.
        # Older full routes and their checkpoint starts are still readable.
        terminal = ["disable 1111116", "take-key 1111116"]
        if planned is not None:
            dam = planned[goal:through] == terminal
        else:
            current, _ = observation_route(ROOT / "tools/campaign_pilot/M02.route")
            count = int(start[2])
            offset = current.index(terminal[0])
            dam = (count - goal in (46 - 23, 65 - 23, len(current) - offset) or
                   (count == 27 and goal == 23))
        if dam:
            verify_dam_transition(attempt[:split], tail, goal, save)
    return attempt[:split], reached


def check_checkpoint(options, step, log, timeout):
    """Check the write, then let a separate, pilot-free process restore it."""
    folder = log.parent
    save = folder / "user/save/hostresume.sav"
    notes = save.with_suffix(".txt")
    goal = options.checkpoint_goal
    lines = log.read_text(errors="replace").splitlines()
    route = mission_sequence(options.mission, options.missions)
    if len(route) > 1 or options.prior_ranks:
        verify_progress(log, options.mission, options.missions, bool(options.load_save),
                        assisted=options.assist, restarts=options.restarts, step=step,
                        steps=options.steps, checkpoint_goal=goal, prior_ranks=options.prior_ranks)
    else:
        verify_attempts(lines, route, options.assist, 0, step, options.steps)
    # Earlier maps reuse the same goal numbers. Only the last attempt can
    # establish arrival. A previous death cannot supply a missing marker.
    final = max(i for i, line in enumerate(lines) if line.startswith("A4 campaign pilot: begin mission="))
    attempt = lines[final:]
    route_file = None
    if options.observe_through_goal:
        first = options.route or ROOT / "tools/campaign_pilot" / f"{options.mission}.route"
        route_file = first if len(route) == 1 else first.with_name(route[-1] + ".route")
    prefix, reached = verify_observation(attempt, goal, options.observe_through_goal, step, save,
                                         route_file=route_file)
    required = [f"a31.campaign_pilot_checkpoint_goal={goal}", "a31.campaign_resume_written=true",
                "a31.campaign_resume_fresh_process_written=true"]
    events = [line for line in prefix if line.startswith("A4 campaign pilot: t=")]
    done = [i for i, line in enumerate(events) if f" goal_done {goal} " in line]
    if (any(lines.count(marker) != 1 for marker in required) or len(done) != 1 or
            any(line.startswith("a31.campaign_pilot_mission_won=") for line in attempt) or
            not save.stat().st_size or not notes.stat().st_size):
        raise ValueError("missing or inconsistent checkpoint write")
    if any(" goal_begin " in line or " goal_done " in line for line in events[done[0] + 1:]):
        raise ValueError(f"pilot advanced past checkpoint goal {goal}, see {log}")
    if options.load_save:
        # A successful write alone cannot establish which save was played.
        markers = tuple(s.partition("=")[0] + "=" for s in START_SAVE)
        observed = [line for line in lines if line.startswith(markers)]
        start = save.with_name("pilotstart.sav")
        if (observed != START_SAVE or not start.is_file() or
                not start.stat().st_size or start.read_bytes() != options.load_save.read_bytes()):
            raise ValueError(f"starting checkpoint was not restored intact, see {log}")
    # A one-shot zone can disappear before the pilot reaches its turn in
    # the route. Continuing play is useful, but absence cannot prove entry.
    if f" goal_done {goal} goto " in events[done[0]]:
        begins = [i for i, line in enumerate(events[:done[0]]) if f" goal_begin {goal} " in line]
        if len(begins) != 1 or any(" goal_target_absent " in line for line in events[begins[0]:done[0]]):
            raise ValueError(f"cannot verify arrival at checkpoint waypoint {goal}, see {log}")
        marker = re.search(r" goto (405116|405117) seconds=", events[done[0]])
        if route[-1] == "M02" and marker:
            entry = zone_entry(prefix, goal, marker[1])
            if entry.player != player_keys(save.read_bytes())[0]:
                raise ValueError(f"zone entrant differs from the saved player, see {log}")
    deadline = time.monotonic() + timeout
    samples = [("start", options.load_save)] if options.load_save else []
    samples.append(("save", save))
    paired = options.observe_through_goal is not None and reached
    after = save.with_name("hostafter.sav")
    if paired:
        samples.append(("after", after))
    positions = verify_player_keys(lines, samples)
    saved_at = positions[-2 if paired else -1]
    if not final + attempt.index(events[done[0]]) < saved_at < lines.index(required[0]):
        raise ValueError(f"checkpoint key ring sampled outside the final goal, see {log}")
    markers = [i for i, line in enumerate(lines) if line.startswith("a31.pilot_observation_saved=")]
    if paired:
        last = next(i for i, line in enumerate(attempt) if line.startswith("A4 campaign pilot: end reason="))
        done_at = max(i for i, line in enumerate(attempt) if " goal_done " in line)
        if (len(markers) != 1 or lines[markers[0]] != "a31.pilot_observation_saved=true" or
                not final + done_at < positions[-1] < markers[0] < final + last or
                player_keys(save.read_bytes())[0] != player_keys(after.read_bytes())[0]):
            raise ValueError("missing or misplaced second checkpoint or changed player")
    elif markers or after.exists() or after.with_suffix(".txt").exists():
        raise ValueError("unexpected second checkpoint")
    expected_count = len(options.prior_ranks) + len(route) - 1
    ranks = folder / "user/config/mission-ranks-v1.cfg"
    original_ranks = ranks.read_bytes() if expected_count else None
    check_cold_checkpoint(options, step, folder, deadline, route[-1], expected_count,
                          original_ranks, lines, "save")
    if not reached:
        raise ValueError(f"checkpoint verified but live run stopped before goal {options.observe_through_goal}")
    if paired:
        # Give the second process a separate profile containing only the
        # later save. Both reloads use the same original loader and path.
        other = folder / "after"
        other.mkdir()
        for sub in ("user/save", "user/config", "cache", "mods"):
            (other / sub).mkdir(parents=True)
        for ext in (".sav", ".txt"):
            shutil.copyfile(after.with_suffix(ext), other / "user/save" / save.with_suffix(ext).name)
        if original_ranks is not None:
            (other / "user/config/mission-ranks-v1.cfg").write_bytes(original_ranks)
        check_cold_checkpoint(options, step, other, deadline, route[-1], expected_count,
                              original_ranks, lines, "after")


def check_cold_checkpoint(options, step, folder, deadline, mission, expected_count, original_ranks, lines, phase):
    save = folder / "user/save/hostresume.sav"
    notes = save.with_suffix(".txt")
    digest = hashlib.sha256(save.read_bytes()).hexdigest()
    note_digest = hashlib.sha256(notes.read_bytes()).digest()
    if not notes.stat().st_size:
        raise ValueError("empty checkpoint comparison record")
    ranks = folder / "user/config/mission-ranks-v1.cfg"
    timeout = deadline - time.monotonic()
    if timeout <= 0:
        raise ValueError("checkpoint reload exceeded the run deadline")
    env = host_environment()
    env.update(A31_HOST_REPLAY_FRAME_MS=str(step), A31_HOST_FRESH_PROCESS="load", A31_HOST_RESUME_TERMINAL="1",
               A31_HOST_LOAD_FRAMES=str(options.load_frames))
    cold = folder / "reload.log"
    with cold.open("xb") as stream:
        result = subprocess.run(
            [options.binary.resolve(), options.retail.absolute(), folder / "user", folder / "cache",
             folder / "mods", mission + ".mix", "CAMPAIGN_RESUME"],
            env=env, cwd=folder, stdout=stream, stderr=subprocess.STDOUT, timeout=timeout)
    loaded = cold.read_text(errors="replace").splitlines()
    if expected_count and (ranks.read_bytes() != original_ranks or
            [line for line in loaded if line.startswith("a31.mission_ranks_loaded=")] !=
            [f"a31.mission_ranks_loaded=true,count={expected_count},error=0"]):
        raise ValueError(f"campaign ranks changed or failed to load, see {cold}")
    timing = [line for line in loaded if line.startswith(("a31.host_replay_frame_ms=",
                                                         "a31.campaign_pilot_", "A4 campaign pilot: "))]
    if timing != [f"a31.host_replay_frame_ms={step} native_timing_changed=0"]:
        raise ValueError(f"expected a pilot-free reload at {step} ms, see {cold}")
    required = ["a31.campaign_resume_archive_admitted=true", "a31.campaign_resume_loaded=true",
                f"a31.hardware_equivalent_complete_frames={options.load_frames}",
                "a31.campaign_resume_later_player_outcome_valid=true"]
    if (result.returncode or any(loaded.count(marker) != 1 for marker in required)
            or note_digest != hashlib.sha256(notes.read_bytes()).digest()
            or digest != hashlib.sha256(save.read_bytes()).hexdigest()):
        raise ValueError(f"cold checkpoint verification failed, see {cold}")
    loaded_at, = verify_player_keys(loaded, [("load", save)])
    if not loaded.index(required[0]) < loaded_at < loaded.index(required[1]):
        raise ValueError(f"checkpoint key ring sampled outside the cold load, see {cold}")
    if options.require_vehicle:
        # The probe records zero unless the vehicle also lists the player as an occupant.
        moments = [line for line in loaded if line.startswith("a31.resume_moment ")]
        pair = re.fullmatch(r"a31\.resume_moment conversations=\d+ vehicle=([1-9]\d*)/\1 cinematic=[01]",
                            moments[0]) if len(moments) == 1 else None
        if not pair:
            raise ValueError(f"expected the same occupied vehicle before and after reload, see {cold}")

        def seat(records, phase):
            rows = [line for line in records if line.startswith(f"a31.resume_seat phase={phase} ")]
            expected = (rf"a31\.resume_seat phase={phase} vehicle={pair[1]} seat=(\d+) "
                        r"driver=([01]) seated=1 human=1 control=([01])")
            match = re.fullmatch(expected, rows[0]) if len(rows) == 1 else None
            if not match:
                raise ValueError(f"missing or inconsistent vehicle seat at {phase}, see {folder}")
            return match.groups()

        if seat(lines, phase) != seat(loaded, "load"):
            raise ValueError(f"vehicle seat, driver or control changed across reload, see {folder}")
    terminal = [line for line in loaded if line.startswith("a31.resume_terminal")]
    # The observer reports the first terminal callback at most once. A
    # surviving player alone cannot rule out a failed mission.
    if terminal:
        won = re.fullmatch(r"a31\.resume_terminal frame=([1-9]\d*) completion=1 success=1 star_killed=0",
                           terminal[0])
        if len(terminal) != 1 or not won or int(won[1]) > options.load_frames:
            raise ValueError(f"failed or inconsistent terminal event on cold reload, see {cold}")
    if loaded.count("a31.campaign_resume_survived=true") != 1:
        raise ValueError(f"restored checkpoint did not keep the player alive, see {cold}")
    print(f"{save}: verified cold reload for {options.load_frames} frames at {step} ms, sha256={digest}")


def play(options, step):
    cadence = f"variable-base{step}ms" if options.steps else f"{step}ms"
    folder = options.output / f"{options.mission}-{'assisted-' if options.assist else ''}{cadence}-{time.strftime('%H%M%S')}"
    user = folder / "user"
    # Original score screens persist mission ranks between host sessions.
    for path in (user / "save", user / "config", folder / "cache", folder / "mods"):
        path.mkdir(parents=True)
    env = host_environment()
    route = options.route or ROOT / "tools/campaign_pilot" / f"{options.mission}.route"
    # The host opens each following map beside the named route. Resolving a
    # symlink here would silently switch to the target's set of routes.
    env.update(A31_HOST_PILOT_ROUTE=str(route.absolute()), A31_HOST_REPLAY_FRAME_MS=str(step),
               A31_HOST_PILOT_SECONDS=str(options.seconds))
    if options.checkpoint_goal:
        env["A31_HOST_PILOT_CHECKPOINT_GOAL"] = str(options.checkpoint_goal)
    if options.observe_through_goal:
        env["A31_HOST_PILOT_OBSERVE_THROUGH"] = str(options.observe_through_goal)
    if options.load_save:
        shutil.copyfile(options.load_save, user / "save/pilotstart.sav")
        env["A31_HOST_PILOT_SAVE"] = "save\\pilotstart.sav"
        if options.prior_ranks:
            (user / "config/mission-ranks-v1.cfg").write_bytes(options.rank_bytes)
    env["A31_HOST_PILOT_RESTARTS"] = str(options.restarts)
    env["A31_HOST_PILOT_MISSIONS"] = str(options.missions)
    if options.clock_start:
        env["A31_HOST_CLOCK_START_MS"] = str(options.clock_start)
    if options.assist:
        env["A31_HOST_PILOT_ASSIST"] = "1"
    if options.easy:
        env["A31_HOST_PILOT_EASY"] = "1"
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
    print(f"{options.steps or step} ms: {log}", flush=True)
    with log.open("w") as stream:
        return subprocess.Popen(
            [options.binary.resolve(), options.retail.absolute(), user, folder / "cache", folder / "mods",
             "M00_Tutorial.mix" if options.mission == "M00" else f"{options.mission}.mix", "CAMPAIGN_PILOT"],
            env=env, cwd=folder, stdout=stream, stderr=subprocess.STDOUT), log


def parse_options(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mission", help="M13, M01, ... or M00 for the tutorial")
    parser.add_argument("--step", type=int, action="append", choices=(16, 33, 50),
                        help="simulation step in ms; repeat to run several side by side")
    parser.add_argument("--seconds", type=int, default=1800, help="game time limit")
    parser.add_argument("--restarts", type=int,
                        help="restarts before giving up (10 by default, zero for checkpoint checks)")
    parser.add_argument("--checkpoint-goal", type=int, metavar="N",
                        help="stop after goal N of the final map and verify the checkpoint in a new process")
    parser.add_argument("--observe-through-goal", type=int, metavar="N",
                        help="keep playing through goal N and cold-check both saves on success")
    parser.add_argument("--load-save", type=Path, metavar="FILE",
                        help="start the first mission from a copy of this save, using a matching route")
    parser.add_argument("--carry-ranks", action="store_true",
                        help="with --load-save, copy the matching profile's previous campaign ranks")
    parser.add_argument("--load-frames", type=int, metavar="N",
                        help="frames to survive without pilot input after --checkpoint-goal (default 600)")
    parser.add_argument("--require-vehicle", action="store_true",
                        help="check the occupied vehicle, seat, driver and control when reloading a --checkpoint-goal save")
    parser.add_argument("--missions", type=int, default=1,
                        help="missions to play in campaign order, through the original score screen")
    parser.add_argument("--timeout", type=int, default=3600, help="wall clock limit")
    parser.add_argument("--clock-start", type=int, metavar="MS",
                        help="game clock at the start; it seeds the choice of sound variants, so another value is another run")
    parser.add_argument("--route", type=Path)
    parser.add_argument("--easy", action="store_true",
                        help="start a fresh campaign route on the game's original easy difficulty")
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
    parser.add_argument("--binary", type=Path)
    parser.add_argument("--retail", type=Path)
    parser.add_argument("--output", type=Path)
    options = parser.parse_args(argv)
    if options.easy and (options.mission not in CAMPAIGN or options.assist or options.load_save):
        parser.error("--easy requires a fresh campaign route without --assist")
    try:
        mission_sequence(options.mission, options.missions)
    except ValueError as error:
        parser.error(str(error))
    if options.restarts is not None and not 0 <= options.restarts <= 2147483647:
        parser.error("--restarts must be a nonnegative signed integer")
    if not 1 <= options.seconds <= 4294967:
        parser.error("--seconds must fit a positive 32-bit millisecond duration")
    if options.step and len(set(options.step)) != len(options.step):
        parser.error("duplicate --step")
    if options.steps is not None:
        if options.step and len(options.step) > 1:
            parser.error("--steps replaces the fixed cadence and accepts only one nominal --step")
        if any(not re.fullmatch(r"[0-9]{1,3}", token) or not 1 <= int(token) <= 200
               for token in options.steps.split(",")):
            parser.error("--steps requires comma-separated milliseconds from 1 to 200")
    if options.require_vehicle and options.checkpoint_goal is None:
        parser.error("--require-vehicle requires --checkpoint-goal")
    if options.observe_through_goal is not None and (
            not options.checkpoint_goal or not options.checkpoint_goal < options.observe_through_goal <= 128 or
            options.assist or options.steps):
        parser.error("--observe-through-goal requires an earlier checkpoint and unassisted fixed steps")
    if options.load_frames is not None and (options.checkpoint_goal is None or not 1 <= options.load_frames <= 36000):
        parser.error("--load-frames requires --checkpoint-goal and 1 to 36000 frames")
    if options.checkpoint_goal is not None and not 1 <= options.checkpoint_goal <= 128:
        parser.error("--checkpoint-goal requires a goal from 1 to 128")
    if options.load_save and not options.load_save.is_file():
        parser.error("--load-save requires a saved game file")
    options.prior_ranks = {}
    if options.carry_ranks:
        if not options.load_save or options.mission not in CAMPAIGN[1:]:
            parser.error("--carry-ranks requires --load-save and a campaign mission after M13")
        names = CAMPAIGN[:CAMPAIGN.index(options.mission)]
        ranks = options.load_save.parent.parent / "config/mission-ranks-v1.cfg"
        try:
            if not ranks.is_file() or ranks.is_symlink() or ranks.stat().st_size > 512:
                parser.error("expected a regular mission rank file next to the save directory")
            options.rank_bytes = ranks.read_bytes()
        except OSError as exc:
            parser.error(str(exc))
        pattern = f"RVRANK1\nCOUNT {len(names)}\n" + "".join(f"{name} ([1-5])\n" for name in names) + "END\n"
        match = re.fullmatch(pattern.encode("ascii"), options.rank_bytes)
        if not match:
            parser.error("rank file must cover the campaign in order up to this mission")
        options.prior_ranks = dict(zip(names, map(int, match.groups())))
    if options.checkpoint_goal or options.load_save:
        if options.mission not in CAMPAIGN:
            parser.error("checkpoint checks require a campaign mission")
        if options.restarts and (options.load_save or options.missions == 1):
            parser.error("starting saves and single-map checkpoint checks require zero restarts")
        options.restarts = options.restarts or 0
    elif options.restarts is None:
        options.restarts = 10
    options.load_frames = options.load_frames or 600
    return options


def main():
    options = parse_options()
    options.binary = options.binary or ROOT / "build/host-a31-asan/a31_m00_interactive_runtime"
    options.retail = options.retail or ROOT / "retail-pc"
    options.output = (options.output or ROOT / "build/campaign-pilot").resolve()
    runs = [(step, *play(options, step)) for step in (options.step or [33])]
    deadline = time.monotonic() + options.timeout
    won = True
    for step, process, log in runs:
        timed_out = False
        try:
            status = process.wait(max(1, deadline - time.monotonic()))
        except subprocess.TimeoutExpired:
            timed_out = True
            process.send_signal(signal.SIGABRT)  # leaves the stack of a hang in the log
            try:
                status = process.wait(60)
            except subprocess.TimeoutExpired:
                process.kill()
                status = process.wait()
            print(f"{log}: wall clock limit")
        passed = status == 0 and not timed_out
        if passed:
            try:
                if options.easy:
                    with log.open(errors="replace") as stream:
                        modes = [line.strip() for line in stream if line.startswith("a31.campaign_pilot_difficulty=")]
                    if modes != ["a31.campaign_pilot_difficulty=0"] * options.missions:
                        raise ValueError("The game did not confirm easy difficulty for each mission")
                if options.checkpoint_goal:
                    check_checkpoint(options, step, log, max(1, deadline - time.monotonic()))
                else:
                    if options.load_save:
                        with log.open(errors="replace") as stream:
                            verify_player_keys((line.rstrip() for line in stream), [("start", options.load_save)])
                    verify_progress(log, options.mission, options.missions, bool(options.load_save),
                                    assisted=options.assist, restarts=options.restarts,
                                    step=step, steps=options.steps, prior_ranks=options.prior_ranks)
            except (OSError, ValueError, subprocess.TimeoutExpired) as error:
                print(f"{log}: progress verification failed: {error}", file=sys.stderr)
                passed = False
        won = won and passed
        with log.open(errors="replace") as stream:
            last = [line.rstrip() for line in stream if line.startswith("A4 campaign pilot: ")][-3:]
        print(f"{log}: exit {status}, run {'PASS' if passed else 'FAIL'}", *last, sep="\n  ")
    return 0 if won else 1


if __name__ == "__main__":
    sys.exit(main())
