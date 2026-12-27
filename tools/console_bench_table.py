#!/usr/bin/env python3
"""Tables from the console measurements and the frame load lines of a runtime log.

    python3 tools/console_bench_table.py LOG [LOG ...]
        The results of "RVBN1 ..." (port/developer/console_bench.cpp): one row
        per measurement with minimum, median and maximum, and MB/s for copies.
        With several logs: the medians side by side and the last one relative
        to the first.
    python3 tools/console_bench_table.py --load LOG [LOG ...]
        The "A4 frame-load v1" windows: CPU, wait, GPU, missed vblanks and what
        missed them, then the time of each thread and core.
    --csv writes comma separated values, --group NAME keeps one group.

A log may hold several runs; the last complete one counts. Times are
nanoseconds per unit in the log and are printed in ns, us or ms.
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

BENCH = "A4 bench v1: "
LOAD = "A4 frame-load v1: "
THREAD_LOAD = "A4 thread-load v1: "
THREAD = "A4 thread v1: "
FIELD = re.compile(r"(\S+?)=(\S+)")


def fields(text: str) -> dict[str, str]:
    return dict(FIELD.findall(text))


def after(line: str, head: str) -> str | None:
    at = line.find(head)
    return line[at + len(head):].strip() if at >= 0 else None


def read_bench(text: str) -> dict:
    """The last run of a log: {"results": {name: row}, "skipped": {...}, ...}."""
    runs, run = [], None
    threads: list[dict] = []
    for line in text.splitlines():
        body = after(line, THREAD)
        if body is not None:
            threads.append(fields(body))
            continue
        body = after(line, BENCH)
        if body is None:
            continue
        row = fields(body)
        if "begin" in row:
            run = {"results": {}, "skipped": {}, "notes": [], "groups": [], "complete": False}
            runs.append(run)
        elif run is None:
            continue
        elif "end" in row:
            run["complete"] = True
            run["elapsed_us"] = int(row["elapsed_us"])
        elif "group" in row:
            run["groups"].append(row["group"])
        elif "note" in row:
            run["notes"].append(row)
        elif "skipped" in row:
            run["skipped"][row["name"]] = row
        elif "name" in row:
            for key in ("min", "median", "max", "reps", "ops", "bytes"):
                row[key] = int(row[key])
            run["results"][row["name"]] = row
    if not runs:
        return {"results": {}, "skipped": {}, "notes": [], "groups": [], "complete": False, "threads": threads}
    chosen = next((r for r in reversed(runs) if r["complete"]), runs[-1])
    chosen["threads"] = threads
    return chosen


def time_text(ns: float) -> str:
    if ns < 10000:
        return f"{ns:.0f} ns"
    if ns < 10000000:
        return f"{ns / 1000:.1f} us"
    return f"{ns / 1000000:.2f} ms"


def rate(row: dict) -> str:
    """MB/s (1 MB = 1,000,000 bytes) from the median, when bytes are known."""
    if not row["bytes"] or not row["median"]:
        return ""
    return f"{row['bytes'] * 1000 / row['median']:.0f}"


def print_table(rows: list[list[str]], csv: bool) -> None:
    if csv:
        for row in rows:
            print(",".join(cell.replace(",", ";") for cell in row))
        return
    width = [max(len(row[i]) for row in rows) for i in range(len(rows[0]))]
    for number, row in enumerate(rows):
        print("  ".join(cell.ljust(width[i]) if i == 0 else cell.rjust(width[i])
                        for i, cell in enumerate(row)).rstrip())
        if number == 0:
            print("  ".join("-" * w for w in width))


def draw_shares(results: dict) -> list[str]:
    """What each kind of change adds to a draw, from the runs of 100."""
    def median(name: str) -> int | None:
        row = results.get(name)
        return row["median"] if row else None
    base = median("draw.gl.draw.100")
    lines = []
    if base is None:
        return lines
    for part in ("state", "attributes", "uniform"):
        value = median(f"draw.gl.{part}+draw.100")
        if value is not None:
            lines.append(f"{part}: +{time_text(max(0, value - base))} on a draw of {time_text(base)}")
    everything = median("draw.gl.state+attributes+uniform+draw.100")
    direct = median("draw.gxm.all.100")
    if everything and direct:
        lines.append(f"all of it through vitaGL {time_text(everything)}, directly through sceGxm "
                     f"{time_text(direct)}: at most {time_text(everything - direct)} per draw to gain")
    return lines


def bench_report(paths: list[Path], group: str | None, csv: bool) -> int:
    runs = [read_bench(path.read_text(errors="replace")) for path in paths]
    if not any(run["results"] or run["skipped"] for run in runs):
        print("no bench lines found", file=sys.stderr)
        return 1
    names = []
    for run in runs:
        names += [name for name in run["results"] if name not in names]
    if group:
        names = [name for name in names if name.split(".")[0] == group]
    if len(runs) == 1:
        rows = [["measurement", "per", "min", "median", "max", "reps", "MB/s"]]
        for name in names:
            row = runs[0]["results"][name]
            rows.append([name, row["per"], time_text(row["min"]), time_text(row["median"]),
                         time_text(row["max"]), str(row["reps"]), rate(row)])
    else:
        rows = [["median of", "per", *[path.stem[-24:] for path in paths], "last/first"]]
        for name in names:
            found = [run["results"].get(name) for run in runs]
            relative = f"{found[-1]['median'] / found[0]['median']:.2f}" \
                if found[0] and found[-1] and found[0]["median"] else ""
            rows.append([name, next(row["per"] for row in found if row),
                         *[time_text(row["median"]) if row else "-" for row in found], relative])
    print_table(rows, csv)
    if csv:
        return 0
    for path, run in zip(paths, runs):
        print(f"\n{path.name}: {len(run['results'])} results, {len(run['skipped'])} skipped, "
              + (f"{run['elapsed_us'] / 1e6:.1f} s" if run["complete"] else "NOT COMPLETE, stopped in group "
                 + (run["groups"][-1] if run["groups"] else "?")))
        for name, row in run["skipped"].items():
            print(f"  skipped {name}: {row['skipped']} rc={row.get('rc', '-')}")
        for row in run["notes"]:
            print("  note " + " ".join(f"{k}={v}" for k, v in row.items() if k != "note") + f" ({row['note']})")
        if not group or group == "draw":
            for line in draw_shares(run["results"]):
                print("  " + line)
        if run["threads"] and (not group or group == "threads"):
            print("  threads (FPSCR at start; FZ flush to zero, DN default NaN, rmode 0 nearest):")
            for row in run["threads"]:
                print(f"    {row.get('name', '?'):28} priority={row.get('priority')} mask={row.get('mask')} "
                      f"fpscr={row.get('fpscr')} FZ={row.get('FZ')} DN={row.get('DN')} rmode={row.get('rmode')}")
    return 0


def read_load(text: str) -> tuple[list[dict], dict[str, int], list[int], int]:
    windows, threads, idle, wall = [], {}, [0, 0, 0, 0], 0
    for line in text.splitlines():
        body = after(line, LOAD)
        if body is not None:
            row = fields(body)
            if "window" in row:
                windows.append({key: int(value) for key, value in row.items() if value.isdigit()})
            continue
        body = after(line, THREAD_LOAD)
        if body is None:
            continue
        head, _, tail = body.partition(" run_us:")
        row = fields(head)
        # The first window counts from the start of the process.
        if row.get("window") == "0":
            continue
        wall += int(row["wall_us"])
        for core, value in enumerate(row["idle_us"].split("/")):
            idle[core] += int(value)
        for name, value in FIELD.findall(tail):
            threads[name] = threads.get(name, 0) + int(value)
    return windows, threads, idle, wall


def load_report(paths: list[Path], csv: bool) -> int:
    status = 1
    for path in paths:
        windows, threads, idle, wall = read_load(path.read_text(errors="replace"))
        if not windows:
            print(f"{path.name}: no frame load lines", file=sys.stderr)
            continue
        status = 0
        if not csv:
            print(f"{path.name}: {len(windows)} windows")
        rows = [["window", "frame", "cpu ms", "max", "wait ms", "gpu ms", "max", "missed",
                 "cpu", "gpu", "both", "other", "early", "early ms", "stalls"]]
        ms = lambda value: f"{value / 1000:.1f}"
        for row in windows:
            rows.append([str(row["window"]), str(row["frame"]), ms(row["cpu_busy_us"]), ms(row["cpu_max_us"]),
                         ms(row["wait_us"]), ms(row["gpu_busy_us"]) if row["gpu_frames"] else "-",
                         ms(row["gpu_max_us"]) if row["gpu_frames"] else "-", str(row["missed_vblanks"]),
                         str(row["late_cpu"]), str(row["late_gpu"]), str(row["late_both"]), str(row["late_other"]),
                         str(row["shown_early"]), ms(row["early_max_us"]), str(row["stalls"])])
        print_table(rows, csv)
        if csv or not wall:
            continue
        frames = sum(row["frames"] for row in windows if row["window"] != 0) or 1
        print(f"\n  cores busy: " + ", ".join(f"core {core} {100 - 100 * value / wall:.0f} %"
                                               for core, value in enumerate(idle[:3])))
        for name, value in sorted(threads.items(), key=lambda item: -item[1]):
            print(f"  {name:30} {value / frames / 1000:7.2f} ms per frame  {100 * value / wall:5.1f} %")
        print()
    return status


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("logs", nargs="+", type=Path)
    parser.add_argument("--load", action="store_true", help="frame load windows instead of measurements")
    parser.add_argument("--group", help="only this group of measurements")
    parser.add_argument("--csv", action="store_true")
    options = parser.parse_args()
    if options.load:
        return load_report(options.logs, options.csv)
    return bench_report(options.logs, options.group, options.csv)


if __name__ == "__main__":
    sys.exit(main())
