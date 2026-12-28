"""Compare completed level preparations in a single campaign restart trace."""
import argparse
import json
from pathlib import Path
import re


BEGIN = re.compile(r"A4 level preparation: begin owner=(\S+) archive=(\S+) campaign=1$")
END = re.compile(r"A4 level preparation: complete owner=(\S+) archive=(\S+) elapsed_us=(\d+)$")
MEMORY = re.compile(
    r"\[LIFECYCLE\] MEMORY point=level-start mission=(\S+) frame=0 "
    r"heap limit/claimed/used/left/lowest=\d+/\d+/\d+/(\d+)/\d+ graphics=1 "
    r"ram/vram/slow/all/lowest=\d+/(\d+)/\d+/(\d+)/\d+ "
    r"textures=(\d+) meshes=(\d+) sounds=(-?\d+) stopped=.* measure_us=\d+$")
FIELDS = ("heap_left", "vram_free", "graphics_free", "textures", "meshes", "sounds")


def summarize(lines):
    archive = pending = sample = None
    rows = []
    for number, raw in enumerate(lines, 1):
        line = raw.rstrip()
        if "[LIFECYCLE] START status=begin" in line and (pending or rows):
            raise ValueError(f"line {number}: new launch within trace")
        if "A4 level preparation: begin" in line:
            match = BEGIN.search(line)
            expected = "campaign-restart" if rows else "initial-load"
            if pending or not match or match[1] != expected:
                raise ValueError(f"line {number}: expected one campaign {expected}")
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
            rows.append(dict(restart=len(rows), preparation_us=int(match[3]), bytes=sample))
            pending = sample = None
    if pending or len(rows) < 2:
        raise ValueError("need a complete initial load and at least one complete restart")
    return dict(archive=archive, samples=rows, change_bytes={
        key: rows[-1]["bytes"][key] - rows[0]["bytes"][key] for key in FIELDS})


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    args = parser.parse_args()
    try:
        with args.log.open(encoding="utf-8", errors="replace") as lines:
            print(json.dumps(summarize(lines), indent=2))
    except (OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
