#!/usr/bin/env python3
"""Merge what runs loaded during play into the per-mission preparation lists.

Reads runtime logs of either console or the host engine, and the lists that the
consoles keep themselves (user/cache/<mission>.first-use), adds the names to
port/platform/recorded_first_use.txt and writes the table that the loading
screen uses, port/platform/a35_recorded_first_use.h. Only names and load times
are kept. Merging a log twice changes nothing.

Left out: soldier animations that the loading screen always prepares, names
that no retail archive holds, first-person and ion cannon files after the
test help handed out all weapons, and models and animations that every loading
screen reads from the shared files (always.dep and the families beside it).
"""
import argparse
import os
from pathlib import Path
import re
import struct
import sys
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools import source_notice

LIST = ROOT / "port/platform/recorded_first_use.txt"
HEADER = ROOT / "port/platform/a35_recorded_first_use.h"
RUNTIME = ROOT / "port/platform/vita/a31_vita_runtime.cpp"
STORE = ROOT / "port/filesystem/renegade_asset_store.h"
ARCHIVES = ("always.dat", "Always2.dat")
PER_MISSION = 192
HANDED_OUT = re.compile(r"(f_|w_|xg_ion)", re.I)


def prepared_animations(styles, source=None):
    """The names Warm_Level_Soldier_Animations takes from its tables."""
    text = RUNTIME.read_text() if source is None else source
    text = text[text.index("static void Warm_Level_Soldier_Animations("):]
    text = text[:text.index("\n}\n")]

    def table(name):
        body = re.search(name + r"\[[^\]]*\] = \{(.*?)\};", text, re.S).group(1)
        return re.findall(r'"([^"]+)"', body)
    legs = table("primary_legs") + table("secondary_legs") + table("remaining_legs")
    names = {n.upper() for n in table("wound_names") + table("state_names")}
    for style, torso in enumerate(table("torso_names")):
        always = torso in ("A0", "B0")
        if not always and not (style < len(styles) and styles[style] == "1"):
            continue
        for part in [torso] if torso[1] != "2" else [torso[0] + tilt for tilt in "123"]:
            names |= {f"S_A_HUMAN.H_A_{part}{leg}" for leg in legs}
    return names


def shared_families():
    """The name families RenegadeAssetStore::Is_Met_Anywhere adds to always.dep."""
    text = STORE.read_text()
    text = text[text.index("static bool Is_Met_Anywhere("):]
    return tuple(re.findall(r'"([^"]+)"', re.search(r"families\[\] = \{(.*?)\};", text, re.S).group(1)))


def dependency_list(data):
    """The names in "always.dep": one chunk, in it a small chunk (1, length) for each name."""
    at = 8
    while at + 2 <= len(data):
        kind, length = data[at], data[at + 1]
        if kind == 1:
            yield data[at + 2:at + 2 + length].split(b"\0")[0].decode("latin1").lower()
        at += 2 + length


class Archives:
    def __init__(self, folder):
        self.folder = Path(folder)
        self.missions = {}
        self.members = {}
        for archive in ARCHIVES:
            self.members.update(self.index(archive))
        self.families = shared_families()
        self.shared = set(dependency_list(self.read("always.dep")))

    def read(self, leaf):
        if leaf not in self.members:
            return b""
        path, offset, size = self.members[leaf]
        with open(path, "rb") as f:
            f.seek(offset)
            return f.read(size)

    def is_shared(self, leaf):
        leaf = leaf.lower()
        return leaf in self.members and (leaf in self.shared or leaf.startswith(self.families))

    def index(self, archive):
        path, members = self.folder / archive, {}
        with open(path, "rb") as f:
            signature, table, names, _ = struct.unpack("<4sIII", f.read(16))
            if signature != b"MIX1":
                raise ValueError(f"{path}: not a MIX1 archive")
            f.seek(table)
            entries = {}
            for _ in range(struct.unpack("<I", f.read(4))[0]):
                crc, offset, size = struct.unpack("<III", f.read(12))
                entries[crc] = (path, offset, size)
            f.seek(names)
            for _ in range(struct.unpack("<I", f.read(4))[0]):
                name = f.read(f.read(1)[0]).rstrip(b"\0").decode("latin1")
                entry = entries.get(zlib.crc32(name.upper().encode("latin1")))
                if entry:
                    members[name.lower()] = entry
        return members

    def request(self, leaf, mission):
        """(asset kind, name) that makes the game load this file, or None."""
        if mission not in self.missions:
            exists = (self.folder / mission).is_file()
            self.missions[mission] = self.index(mission) if exists else {}
        entry = self.missions[mission].get(leaf.lower()) or self.members.get(leaf.lower())
        if entry is None:
            return None
        path, offset, size = entry
        with open(path, "rb") as f:
            f.seek(offset)
            data = f.read(size)
        position, animation, other = 0, None, False
        hierarchy = None
        while position + 8 <= len(data):
            kind, length = struct.unpack_from("<II", data, position)
            length &= 0x7FFFFFFF
            if position + 8 + length > len(data):
                return None
            if kind == 0x100 and position == 0 and length >= 28 and length + 8 == len(data):
                # A standalone hierarchy has no render prototype. The original
                # manager finds it on demand only if the name matches the leaf.
                child, size = struct.unpack_from("<II", data, 8)
                name = data[20:36].split(b"\0")[0].decode("latin1")
                if child == 0x101 and 20 <= size <= length - 8 and name.lower() + ".w3d" == leaf.lower():
                    hierarchy = name
            if kind in (0x200, 0x280, 0x2C0):  # animation, compressed, morph
                # The first sub-chunk is the header: version, name, hierarchy.
                fields = data[position + 20:position + 20 + 32]
                if kind != 0x2C0:
                    animation = ".".join(part.split(b"\0")[0].decode("latin1")
                                         for part in (fields[16:32], fields[:16]))
            else:
                other = True
            position += 8 + length
        if hierarchy:
            return "h", hierarchy
        if animation and not other:
            return "a", animation
        return "m", os.path.splitext(leaf)[0]


def read_log(text):
    """Yield (mission, styles, handed_out, kind, name, us) for loads in play."""
    mission, styles, handed_out = None, "", False
    kept = re.match(r"RVFIRST1 (\S+)\n", text)
    if kept:
        for kind, us, name in re.findall(r"^([ms]) (\d+) (.+)$", text, re.M):
            yield kept.group(1), "", False, kind, name, int(us)
        return
    for line in text.splitlines():
        found = re.search(r"A4 level preparation: begin owner=\S+ archive=(\S+)", line)
        if found:
            mission, styles, handed_out = found.group(1), "", False
            continue
        found = re.search(r"soldier animation preparation: .*styles=([01]+)", line)
        if found:
            styles = found.group(1)
        elif "assist all_weapons" in line:
            handed_out = True
        if mission is None:
            continue
        if "A4 play-load v1:" in line:
            for kind, us, name in re.findall(r" \d+:([mas]):(\d+):(.+?)(?= \d+:[mas]:|\s*$)", line):
                yield mission, styles, handed_out, kind, name, int(us)
        elif "A4 w3d-load v1:" in line:  # builds that only named the longest
            found = re.search(r" peak_us=(\d+) .* name=(\S+)", line)
            if found:
                yield mission, styles, handed_out, "m", found.group(2), int(found.group(1))
            found = re.search(r" worst_peak_us=(\d+) worst_member=(\S+)", line)
            if found and found.group(2) != "-":
                yield mission, styles, handed_out, "m", found.group(2), int(found.group(1))


def merge(known, text, archives):
    """Add the loads of one log to known[(mission, kind, name)] = longest us."""
    prepared = {}
    for mission, styles, handed_out, kind, name, us in read_log(text):
        if kind == "m":
            request = archives.request(name, mission)
            if request is None or archives.is_shared(name):
                continue
            kind, name = request
        elif kind == "a" and (archives.request(name.split(".", 1)[-1] + ".w3d", mission) is None or
                              archives.is_shared(name.split(".", 1)[-1] + ".w3d")):
            continue
        elif kind == "s":
            name = name.lower()
            if not name.endswith(".wav"):  # read straight from an archive: only its name is known
                continue
        if kind != "s":
            name = name.upper()
        if handed_out and HANDED_OUT.match(name):
            continue
        if styles not in prepared:
            prepared[styles] = prepared_animations(styles)
        if kind == "a" and name in prepared[styles]:
            continue
        key = (mission.upper().replace(".MIX", ".mix"), kind, name)
        known[key] = max(known.get(key, 0), us)
    return known


def read_list(text):
    known = {}
    for line in text.splitlines():
        if line and not line.startswith("#"):
            mission, kind, us, name = line.split(None, 3)
            known[mission, kind, name] = int(us)
    return known


def ordered(known):
    return sorted(known.items(), key=lambda item: (item[0][0], item[0][1] == "s", -item[1], item[0]))


def write_list(known):
    return ("# Files that play still loaded, by mission: kind (a animation, h hierarchy, m model, s sound),\n"
            "# longest load in microseconds, name. Kept by tools/merge_play_loads.py.\n" +
            "".join(f"{m} {k} {us} {n}\n" for (m, k, n), us in ordered(known)))


def write_header(known):
    counts, rows = {}, []
    for (mission, kind, name), _ in ordered(known):
        if kind == "s":
            continue
        counts[mission] = counts.get(mission, 0) + 1
        if counts[mission] <= PER_MISSION:
            asset = {"a": "Animation", "h": "Hierarchy", "m": "Model"}[kind]
            rows.append(f'\t{{ "{mission}", RecordedFirstUse::{asset}, "{name}" }},\n')
    return ("// Written by tools/merge_play_loads.py from recorded_first_use.txt.\n#pragma once\n\n"
            "struct RecordedFirstUse {\n\tconst char *mission;\n"
            "\tenum Kind { Model, Animation, Hierarchy } kind;\n\tconst char *name;\n};\n\n"
            "// By mission, the longest load first.\n"
            "static const RecordedFirstUse RecordedFirstUseNames[] = {\n" + "".join(rows) + "};\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("logs", nargs="*")
    parser.add_argument("--no-sounds", action="store_true", help="add models and animations only")
    parser.add_argument("--data", default=str(ROOT / "retail-pc/Data"), help="folder of the retail archives")
    options = parser.parse_args()
    known = read_list(LIST.read_text()) if LIST.exists() else {}
    if options.logs:
        archives = Archives(options.data)
        for log in options.logs:
            before = dict(known)
            merge(known, Path(log).read_text(errors="replace"), archives)
            if options.no_sounds:
                known = {key: us for key, us in known.items() if key[1] != "s" or key in before}
            print(f"{log}: {len(known) - len(before)} new names")
    LIST.write_text(write_list(known))
    HEADER.write_text(write_header(known) + source_notice.kept(HEADER))


if __name__ == "__main__":
    main()
