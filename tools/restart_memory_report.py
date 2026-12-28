"""Compare campaign restarts or repeated EVA loads within one launch."""
import argparse
import json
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


def summarize(lines, *, save_reloads=False):
    archive = pending = sample = None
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
        elif "A4 level preparation: complete" in line:
            match = END.search(line)
            if not sample or not match or match.groups()[:2] != pending:
                raise ValueError(f"line {number}: unmatched level completion")
            index = "reload" if save_reloads else "restart"
            rows.append({index: len(rows), "preparation_us": int(match[3]), "bytes": sample})
            pending = sample = None
    if pending or selection or requested or len(rows) < 2:
        repeat = "EVA reload" if save_reloads else "restart"
        raise ValueError(f"need a complete initial load and at least one complete {repeat}")
    mode = "eva-save-reload" if save_reloads else "campaign-restart"
    return dict(mode=mode, archive=archive, samples=rows, change_bytes={
        key: rows[-1]["bytes"][key] - rows[0]["bytes"][key] for key in FIELDS})


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--save-reloads", action="store_true",
                        help="require one save selection followed by EVA reloads of that same slot")
    args = parser.parse_args()
    try:
        with args.log.open(encoding="utf-8", errors="replace") as lines:
            print(json.dumps(summarize(lines, save_reloads=args.save_reloads), indent=2))
    except (OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
