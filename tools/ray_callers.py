#!/usr/bin/env python3
"""Name the callers in "A4 rays v1" log lines with the ELF file of the same build.

The log gives return addresses relative to Renegade_Frame_Profile_Configure.
Example: ray_callers.py runtime.log RenegadeVita.elf --tools arm-vita-eabi-
"""
import argparse
import re
import subprocess

ANCHOR = "_Z32Renegade_Frame_Profile_Configurev"
LINE = re.compile(r"A4 rays v1: window=(\d+) frames=(\d+) first=(\d+) callers=(\d+) omitted=(\d+) "
                  r"offset:calls:static_us:dynamic_us((?: [+-][0-9A-F]+:\d+:\d+:\d+)*)")


def read_log(text, first=0, last=None):
    """Totals per offset, the frames they cover and the calls beyond the table."""
    totals, frames, omitted = {}, 0, 0
    for match in LINE.finditer(text):
        window, count, start, _, lost = map(int, match.groups()[:5])
        if window < first or (last is not None and window > last):
            continue
        if start == 0:
            frames += count
            omitted += lost
        for entry in match[6].split():
            offset, *values = entry.split(":")
            row = totals.setdefault(int(offset, 16), [0, 0, 0])
            for i, value in enumerate(values):
                row[i] += int(value)
    return totals, frames, omitted


def anchor_address(elf, tools=""):
    for line in subprocess.run([tools + "nm", elf], check=True, capture_output=True, text=True).stdout.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[2] == ANCHOR:
            return int(parts[0], 16) & ~1
    raise ValueError("The ELF file does not contain " + ANCHOR)


def names(elf, offsets, tools=""):
    """Function and source line of the call before each return address."""
    if not offsets:
        return {}
    base = anchor_address(elf, tools)
    out = subprocess.run([tools + "addr2line", "-C", "-f", "-e", elf] + [hex(base + o - 1) for o in offsets],
                         check=True, capture_output=True, text=True).stdout.splitlines()
    return {offset: (out[2 * i], out[2 * i + 1].rsplit("/", 1)[-1].split(" ")[0])
            for i, offset in enumerate(offsets)}


def table(text, elf, tools="", first=0, last=None):
    totals, frames, omitted = read_log(text, first, last)
    where = names(elf, list(totals), tools)
    merged = {}   # an unrolled loop calls from several addresses of one line
    for offset, values in totals.items():
        row = merged.setdefault(where[offset], [0, 0, 0])
        for i, value in enumerate(values):
            row[i] += value
    rows = [dict(function=f, line=l, calls=c, static_us=s, dynamic_us=d)
            for (f, l), (c, s, d) in merged.items()]
    return sorted(rows, key=lambda r: -(r["static_us"] + r["dynamic_us"])), frames, omitted


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log")
    parser.add_argument("elf")
    parser.add_argument("--tools", default="", help="prefix of nm and addr2line")
    parser.add_argument("--first", type=int, default=0, help="first window")
    parser.add_argument("--last", type=int, help="last window")
    args = parser.parse_args()
    with open(args.log, encoding="utf-8", errors="replace") as log:
        rows, frames, omitted = table(log.read(), args.elf, args.tools, args.first, args.last)
    if not frames:
        raise SystemExit("No ray lines in this range")
    print(f"{frames} frames, {omitted} calls beyond the table")
    print(f"{'us/frame':>9} {'static':>8} {'moving':>8} {'calls/f':>8}  caller")
    for r in rows:
        total = r["static_us"] + r["dynamic_us"]
        print(f"{total / frames:9.1f} {r['static_us'] / frames:8.1f} {r['dynamic_us'] / frames:8.1f} "
              f"{r['calls'] / frames:8.2f}  {r['function']} ({r['line']})")


if __name__ == "__main__":
    main()
