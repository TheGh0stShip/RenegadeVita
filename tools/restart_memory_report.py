"""Compare campaign restarts or repeated EVA loads within one launch."""
import argparse
import json
import math
from pathlib import Path
import re


BEGIN = re.compile(r"A4 level preparation: begin owner=(\S+) archive=(\S+) campaign=1$")
END = re.compile(r"A4 level preparation: complete owner=(\S+) archive=(\S+) elapsed_us=(\d+)$")
SELECTION = re.compile(
    r"A4 campaign: original selection source=(save[/\\][^/\\]+\.sav) archive=(\S+) save=1 mix_valid=1$", re.I)
REQUEST = re.compile(
    r"A4 load: pause request queued; original session cleanup required source=(save[/\\][^/\\]+\.sav)$", re.I)
MEMORY = re.compile(
    r"\[LIFECYCLE\] MEMORY point=level-start mission=(\S+) frame=0 "
    r"heap limit/claimed/used/left/lowest=\d+/(\d+)/(\d+)/(\d+)/\d+ graphics=1 "
    r"ram/vram/slow/all/lowest=\d+/(\d+)/\d+/(\d+)/\d+ "
    r"textures=(\d+) meshes=(\d+) sounds=(-?\d+) stopped=.* measure_us=\d+$")
FIELDS = ("heap_claimed", "heap_used", "heap_left", "vram_free", "graphics_free", "textures", "meshes", "sounds")
DEPTH_FIELDS = ("purge_cycles", "created", "attached", "bytes", "vram_bytes", "attached_256",
                "vram_bytes_256", "vram_free", "textures", "meshes")
DEPTH = re.compile(r"\[LIFECYCLE\] DEPTH v1 point=(level-start|post-start|play) mission=(\S+) frame=(\d+)" +
                   "".join(rf" {key}=(\d+)" for key in DEPTH_FIELDS) + "$")
POSITION = re.compile(r"A3\.5 effects: reason=(first-visible-frame|checkpoint) frame=(\d+) "
                      r".*?position=\(([-\d.]+),([-\d.]+),[-\d.]+\).*? health=([-\d.]+) ")


def summarize(lines, *, save_reloads=False):
    archive = pending = sample = None
    depth = None
    slot = selection = None
    requested = False
    rows = []
    for number, raw in enumerate(lines, 1):
        line = raw.rstrip()
        if "[LIFECYCLE] START status=begin" in line and (pending or rows or selection):
            raise ValueError(f"line {number}: new launch within trace")
        if save_reloads and "A4 load: pause request queued" in line:
            match = REQUEST.search(line)
            if not rows or requested or pending or selection or not match or match[1] != slot:
                raise ValueError(f"line {number}: expected an EVA request for the same save")
            requested = True
        if save_reloads and "A4 campaign: original selection" in line:
            match = SELECTION.search(line)
            if pending or selection or not match or (rows and (not requested or match[1] != slot)):
                raise ValueError(f"line {number}: expected a matching save selection")
            slot, selection = match.groups()
            requested = False
        if "A4 level preparation: begin" in line:
            match = BEGIN.search(line)
            expected = "campaign-restart" if rows and not save_reloads else "initial-load"
            if pending or not match or match[1] != expected:
                raise ValueError(f"line {number}: expected one campaign {expected}")
            if save_reloads and selection != match[2]:
                raise ValueError(f"line {number}: missing selection or mismatched archive")
            selection = None
            if archive and archive.lower() != match[2].lower():
                raise ValueError(f"line {number}: mission changed")
            archive = match[2]
            pending = match.groups()
        elif "[LIFECYCLE] MEMORY point=level-start" in line:
            match = MEMORY.search(line)
            if not pending or sample or not match or match[1] != archive:
                raise ValueError(f"line {number}: missing, duplicate or invalid memory evidence")
            sample = dict(zip(FIELDS, map(int, match.groups()[1:])))
        elif "[LIFECYCLE] DEPTH " in line:
            match = DEPTH.search(line)
            if not match or not archive or match[2].lower() != archive.lower():
                raise ValueError(f"line {number}: invalid depth record or mission")
            point, at = match[1], int(match[3])
            reading = dict(zip(DEPTH_FIELDS, map(int, match.groups()[3:])), frame=at)
            if not (reading["attached_256"] <= reading["attached"] <= reading["created"] and
                    reading["vram_bytes_256"] <= reading["vram_bytes"] <= reading["bytes"]):
                raise ValueError(f"line {number}: inconsistent depth counts")
            if point == "level-start":
                if not sample or depth or at != 0:
                    raise ValueError(f"line {number}: unmatched initial depth")
                depth = reading
            elif pending or not rows or "depth" not in rows[-1]:
                raise ValueError(f"line {number}: no initial depth reading")
            elif point == "post-start":
                if "post_start" in rows[-1] or reading["purge_cycles"] < rows[-1]["depth"]["purge_cycles"] + 8:
                    raise ValueError(f"line {number}: premature or duplicate depth follow-up")
                rows[-1]["post_start"] = reading
            else:
                rows[-1].setdefault("play_depth", []).append(reading)
        elif "A4 level preparation: complete" in line:
            match = END.search(line)
            if not sample or not match or match.groups()[:2] != pending:
                raise ValueError(f"line {number}: unmatched level completion")
            index = "reload" if save_reloads else "restart"
            rows.append({index: len(rows), "preparation_us": int(match[3]), "bytes": sample})
            if depth:
                rows[-1]["depth"] = depth
            pending = sample = depth = None
    if pending or selection or requested or len(rows) < 2:
        repeat = "EVA reload" if save_reloads else "restart"
        raise ValueError(f"need a complete initial load and at least one complete {repeat}")
    mode = "eva-save-reload" if save_reloads else "campaign-restart"
    return dict(mode=mode, archive=archive, samples=rows, change_bytes={
        key: rows[-1]["bytes"][key] - rows[0]["bytes"][key] for key in FIELDS})


def summarize_death_restarts(lines, *, mission_failure=False):
    """Verify the popup, actual loader inputs and control for each player restart."""
    state = "launch"
    candidate = mission = origin = None
    popup = "197" if mission_failure else "196"
    loader_map = loader_file = None
    frame = 0
    events, lives = [], []

    def require(condition):
        if not condition:
            raise ValueError(f"line {number}: inconsistent restart evidence for dialog {popup} during {state}")

    for number, raw in enumerate(lines, 1):
        line = raw.rstrip()
        if "[LIFECYCLE] START" in line:
            match = re.search(r"START status=begin mode=append candidate=(\S+) ", line)
            require(state == "launch" and match)
            candidate, state = match[1], "selection"
        elif "A4 campaign: original selection" in line:
            match = SELECTION.search(line)
            require(state == "selection" and match)
            mission = match[2].lower()
            require(re.fullmatch(r"m(?:00_tutorial|0[1-9]|1[013])\.mix", mission))
            loader_map = loader_file = match[1].lower()
            state = "loader"
        elif "A3.5 direct loader: phase=thread-entry" in line:
            match = re.fullmatch(r"A3\.5 direct loader: phase=thread-entry map=(.+)", line)
            require(state == "loader" and match and match[1].lower() == loader_map)
            state = "dynamic"
        elif "A3.5 direct loader: phase=load-game-entry" in line:
            match = re.fullmatch(r"A3\.5 direct loader: phase=load-game-entry file=(.+)", line)
            require(state == "dynamic" and match and match[1].lower() == loader_file)
            state = "begin"
        elif "A4 load: pause request queued" in line or "A4 campaign pilot:" in line:
            raise ValueError(f"line {number}: mixed player and pilot or EVA evidence")
        elif "A4 death: original popup active" in line:
            match = re.fullmatch(r"A4 death: original popup active dialogs=[1-9]\d* id=(\d+); entering WWUI pump", line)
            require(state == "play" and match and match[1] == popup)
            state = "popup"
        elif "A4 pause: original death dialog" in line:
            if line.endswith("original death dialog entered; Combat suspended=1; retained WWUI owner"):
                require(state == "popup")
                state = "dialog"
            else:
                require(state == "dialog" and line.endswith("original death dialog left; resumed=1 exit=0"))
                state = "reload"
        elif "A4 campaign-restart: original reload" in line:
            match = re.search(r"original reload begin map=(\S+) frame=(\d+)$", line)
            if match:
                require(state == "reload" and match[1].lower() == mission and int(match[2]) > frame)
                frame, state = int(match[2]), "loader"
                loader_map, loader_file = mission, mission[:-4] + ".ldd"
                origin = None
            else:
                match = re.search(r"original reload returned map=(\S+); spawn/render unverified$", line)
                require(state == "return" and match and match[1].lower() == mission)
                state = "activation"
        elif "A4 level preparation: begin" in line:
            match = BEGIN.search(line)
            require(state == "begin" and match and match[2].lower() == mission)
            lives.append(dict(load_frame=frame, live_samples=0, max_horizontal_m=None))
            events.append(line)
            state = "memory"
        elif "[LIFECYCLE] MEMORY point=level-start" in line:
            require(state == "memory")
            events.append(line)
            state = "complete"
        elif "A4 level preparation: complete" in line:
            require(state == "complete")
            events.append(line)
            state = "return" if frame else "activation"
        elif "gameplay activation: active=1" in line:
            match = re.search(r"\[(\S+) input-route \d+\] gameplay activation: active=1 frame=(\d+) mode=0 ", line)
            require(state == "activation" and match and match[1] == candidate and int(match[2]) >= frame)
            frame = int(match[2])
            state = "control"
        elif "original player control available for route activation" in line:
            match = re.search(r"route activation frame=(\d+) ", line)
            require(state == "control" and match and int(match[1]) == frame)
            lives[-1]["control_frame"] = frame
            state = "play"
        elif "[LIFECYCLE] DEPTH " in line:
            match = DEPTH.search(line)
            require(match)
            if match[1] == "level-start":
                require(state == "complete")
            else:
                require(state in ("activation", "play") and int(match[3]) >= frame)
            events.append(line)
        elif "[LIFECYCLE] END" in line:
            require(state == "play" and line.endswith(
                f"[LIFECYCLE] END status=clean candidate={candidate} recovered_load_failures=0"))
            state = "finished"
        elif state == "play" and (match := POSITION.search(line)) and float(match[5]) > 0:
            at, xy = int(match[2]), (float(match[3]), float(match[4]))
            require(at >= frame and all(map(math.isfinite, xy)))
            if origin is None:
                origin = xy
            life = lives[-1]
            life["live_samples"] += 1
            life["max_horizontal_m"] = max(life["max_horizontal_m"] or 0, math.dist(origin, xy))

    if state != "finished":
        raise ValueError(f"incomplete player session at {state}")
    result = summarize(events)
    result.update(mode="mission-failure-restart" if mission_failure else "player-death-restart",
                  popup_id=int(popup), candidate=candidate)
    initial = result["samples"][0]["bytes"]
    for row, life in zip(result["samples"], lives):
        row.update(life)
        current = row["bytes"]
        # Logical texture and mesh sizes may include storage outside VRAM.
        # This signed difference is a diagnostic comparison, not a leak count.
        row["vram_drop_less_texture_mesh_growth"] = sum(
            initial[k] - current[k] for k in ("vram_free", "textures", "meshes"))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--save-reloads", action="store_true",
                       help="require one save selection followed by EVA reloads of that same slot")
    group.add_argument("--death-restarts", action="store_true",
                       help="verify player death (196), full mission reloads and control returns")
    group.add_argument("--failure-restarts", action="store_true",
                       help="verify mission failure (197), full mission reloads and control returns")
    args = parser.parse_args()
    try:
        with args.log.open(encoding="utf-8", errors="replace") as lines:
            result = (summarize_death_restarts(lines, mission_failure=args.failure_restarts)
                      if args.death_restarts or args.failure_restarts else
                      summarize(lines, save_reloads=args.save_reloads))
            print(json.dumps(result, indent=2))
    except (OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
