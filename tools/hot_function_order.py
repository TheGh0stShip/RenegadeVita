#!/usr/bin/env python3
"""Write the linker's order list (cmake/hot_functions.ld) from counted frames.

  hot_function_order.py --map LINK_MAP --output FILE CALLGRIND_OUT...

The counts come from the host engine under valgrind (A31_HOST_COUNT_FRAMES and
--tool=callgrind --demangle=no --instr-atstart=no). Functions that exist only on
the console (renderer, graphics library, C library) come from the list in
tools/hot_function_extra.txt. The linker map of the same console build tells
which sections exist and how large they are.

Functions that call each other often become neighbours: each function joins the
group of its most frequent caller while the group stays below one page, then the
groups follow each other by instructions per byte (Ottoni and Maher, Optimizing
Function Placement for Large-Scale Data-Center Applications, 2017)."""
import argparse
import collections
import re
import subprocess
import sys
from pathlib import Path

SECTION = re.compile(r"^ (\.text\S*)[ \t]*(?:\n[ \t]+)?[ \t]+0x([0-9a-f]+)[ \t]+0x([0-9a-f]+)[ \t]+(\S.*)$", re.M)
PREFIX = re.compile(r"^\.text\.(?:hot\.|unlikely\.|startup\.|exit\.|sorted\.\d+\.)?")
PAGE = 4096


def read_map(path):
    text = Path(path).read_text(errors="replace")
    text = text[text.index("Linker script and memory map"):]
    sections = []
    for name, address, size, owner in SECTION.findall(text):
        if int(address, 16) >= 0x81000000 and int(size, 16):
            sections.append((name, int(address, 16), int(size, 16), owner.strip()))
    return sections


def read_counts(path):
    """self cost and calls between functions, by symbol name"""
    names, cost, calls = {}, collections.Counter(), collections.Counter()

    def name(text):
        number, _, rest = text.partition(" ")
        if re.fullmatch(r"\(\d+\)", number):
            if rest:
                names[number] = rest
            return names[number]
        return text
    here = target = None
    skip = False
    for line in open(path, errors="replace"):
        line = line.rstrip("\n")
        if line.startswith("fn="):
            here = name(line[3:])
        elif line.startswith("cfn="):
            target = name(line[4:])
        elif line.startswith("calls="):
            calls[here, target] += int(line[6:].split()[0])
            skip = True
        elif line[:1].isdigit() or line[:1] in "+-*":
            if skip:
                skip = False
            elif here:
                part = line.split()
                if len(part) > 1:
                    cost[here] += int(part[1])
    return cost, calls


def plain(name):
    """symbol without the compiler's clone suffixes and callgrind's cycle marks"""
    name = re.sub(r"'\d+$", "", name)
    name = re.sub(r"( \[clone [^\]]*\])+$", "", name)
    return re.sub(r"(\.(isra|part|constprop|cold|lto_priv|llvm)(\.\d+)?)+$", "", name)


def demangle(names, tool):
    names = list(names)
    out = subprocess.run([tool], input="\n".join(names), capture_output=True, text=True, check=True).stdout.split("\n")
    return dict(zip(names, out))


def loose(text):
    """same function on both sides although size_t differs in its signature"""
    text = re.sub(r"\bunsigned (long|int)\b", "U", text)
    return re.sub(r"\blong\b", "int", text)


def groups(cost, calls, size):
    caller = {}
    for (a, b), n in calls.items():
        if a != b and a in size and b in size and n > caller.get(b, ("", 0))[1]:
            caller[b] = (a, n)
    member = {f: [f] for f in size}
    total = {f: size[f] for f in size}
    home = {f: f for f in size}
    for f in sorted(size, key=lambda f: (-cost[f] / size[f], f)):
        if f not in caller:
            continue
        a, b = home[caller[f][0]], home[f]
        if a == b or total[a] + total[b] > PAGE:
            continue
        for x in member[b]:
            home[x] = a
        member[a] += member.pop(b)
        total[a] += total.pop(b)
    density = {g: sum(cost[f] for f in m) / total[g] for g, m in member.items()}
    return [f for g in sorted(member, key=lambda g: (-density[g], g)) for f in member[g]]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("counts", nargs="+")
    parser.add_argument("--map", required=True)
    parser.add_argument("--extra", default=Path(__file__).with_name("hot_function_extra.txt"))
    parser.add_argument("--filter", default="c++filt", help="demangler")
    parser.add_argument("--share", type=float, default=0.9995, help="share of all counted instructions to cover")
    parser.add_argument("--output", required=True)
    options = parser.parse_args()

    sections = read_map(options.map)
    by_name = collections.defaultdict(list)
    for section, _, size, owner in sections:
        if PREFIX.sub("", section) and section != ".text":
            by_name[plain(PREFIX.sub("", section))].append((section, size))
    cost, calls = collections.Counter(), collections.Counter()
    for path in options.counts:
        one, edges = read_counts(path)
        whole = sum(one.values()) or 1
        for f, n in one.items():
            cost[plain(f)] += n / whole
        for (a, b), n in edges.items():
            calls[plain(a), plain(b)] += n / whole
    text = demangle(set(cost) | set(by_name), options.filter)
    console = collections.defaultdict(list)
    for f in by_name:
        console[loose(text[f])].append(f)
    known = {}
    for f in cost:
        if f in by_name:
            known[f] = f
        elif console.get(loose(text[f])):
            known[f] = console[loose(text[f])][0]
    hot, edges = collections.Counter(), collections.Counter()
    for f, n in cost.items():
        if f in known:
            hot[known[f]] += n
    for (a, b), n in calls.items():
        if a in known and b in known:
            edges[known[a], known[b]] += n
    ranked, covered = [], 0.0
    everything = sum(hot.values())
    for f, n in hot.most_common():
        if covered > options.share * everything:
            break
        ranked.append(f)
        covered += n
    size = {f: sum(s for _, s in by_name[f]) for f in ranked}
    order = groups(hot, edges, size)

    lines, done = [], set()
    for f in order:
        lines.append(f"*(.text.{f} .text.*.{f} .text.{f}.*)")
        done.add(f)
    extra = 0
    for line in Path(options.extra).read_text().splitlines():
        line = line.split("#")[0].strip()
        if not line:
            continue
        if ":" in line:
            lines.append(f"{line}(.text .text.*)")
        elif line not in done:
            lines.append(f"*(.text.{line} .text.*.{line} .text.{line}.*)")
        extra += 1
    body = "\n".join("  " + line for line in lines)
    Path(options.output).write_text(
        "/* Functions that run in most frames, in calling order. Written by\n"
        "   tools/hot_function_order.py; used through RENEGADE_VITA_HOT_ORDER. */\n"
        ".text : {\n" + body + "\n}\n")
    print(f"{len(order)} counted functions, {sum(size.values())} bytes, "
          f"{100 * sum(hot[f] for f in order) / sum(cost.values()):.1f} % of the counted instructions; "
          f"{extra} further entries; not on the console: "
          f"{100 * sum(n for f, n in cost.items() if f not in known) / sum(cost.values()):.1f} %")
    missing = sorted((f for f in cost if f not in known), key=lambda f: -cost[f])[:12]
    for f in missing:
        print(f"  {100 * cost[f] / sum(cost.values()):5.2f} % {text[f][:110]}")


if __name__ == "__main__":
    sys.exit(main())
