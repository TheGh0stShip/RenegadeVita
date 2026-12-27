#!/usr/bin/env python3
"""List the soldiers and vehicles that each mission's scripts can create.

The level data does not name them, so the loading screen would not know their
models. A mission's script source names them itself, or starts one of the scenes
that always.dat holds, whose control file does. Writes the table that the
loading screen adds to its scan, port/platform/a35_script_presets.h.
"""
import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools import source_notice
from tools.merge_play_loads import Archives

HEADER = ROOT / "port/platform/a35_script_presets.h"
SCRIPTS = ROOT / "staging/scripts"
SOURCES = {"M01.mix": "Mission01.cpp", "M02.mix": "Mission02.cpp", "M03.mix": "Mission03.cpp",
           "M04.mix": "Mission04.cpp", "M05.mix": "Mission05.cpp", "M06.mix": "Mission06.cpp",
           "M07.mix": "Mission07.cpp", "M08.mix": "Mission08.cpp", "M09.mix": "Mission09.cpp",
           "M10.mix": "Mission10.cpp", "M11.mix": "Mission11.cpp", "M13.mix": "MissionX0.cpp"}
# Definitions of the same database that are no soldier and no vehicle by name.
OTHER = re.compile(r"_SND$|twiddler|sound|^(EVA|SFX|POW|Weapon|Explosion|H_A|EMOT)[_.]|DSGN|keycard|"
                   r"screen|hologram|\.mp3$|\.txt$", re.I)
KIND = re.compile(r"^(GDI|Nod|Civ|Mutant|M\d\d|MX\d|Sakura|Mendoza|Petrova|Raveshaw|Visceroid)", re.I)


def strings(source):
    source = re.sub(r"(?m)^\s*//[^\n]*", "", re.sub(r"/\*.*?\*/", "", source, flags=re.S))
    return set(re.findall(r'"([A-Za-z][^"\n\\]{2,60})"', source))


def scene_presets(control):
    """What the Create_Real_Object lines of a scene's control file create."""
    found = set()
    for line in control.splitlines():
        if not line.strip().startswith(";"):
            found |= set(re.findall(r'Create_Real_Object[^"]*"([^"]+)"', line, re.I))
    return found


def presets(source, shared_scene, is_definition):
    """shared_scene(name) is the text of a scene of always.dat, or None."""
    names = strings(source)
    found = {name for name in names if KIND.match(name) and not OTHER.search(name) and is_definition(name)}
    for name in names:
        control = shared_scene(name.lower()) if name.lower().endswith(".txt") else None
        if control:
            found |= {preset for preset in scene_presets(control) if is_definition(preset)}
    unique = {}
    for name in sorted(found):
        unique.setdefault(name.lower(), name)
    return [unique[key] for key in sorted(unique)]


def table(data):
    archives = Archives(data)
    path, offset, size = archives.index("always.dbs")["objects.ddb"]
    with open(path, "rb") as f:
        f.seek(offset)
        database = f.read(size).lower()
    sources = {path.name.lower(): path for path in SCRIPTS.iterdir()}
    result = {}
    for mission, source in SOURCES.items():
        own = archives.index(mission)
        result[mission] = presets(
            sources[source.lower()].read_text(encoding="latin-1"),
            lambda name: archives.read(name).decode("latin-1") if name in archives.members and name not in own else None,
            lambda name: name.lower().encode("latin-1") + b"\0" in database)
    return result


def header(found):
    rows = "".join(f'\t{{ "{mission}", "{name}" }},\n' for mission, names in found.items() for name in names)
    return ("// Written by tools/list_script_presets.py from the mission scripts, the scenes\n"
            "// they start and the definition database.\n#pragma once\n\n"
            "struct ScriptPreset { const char *mission; const char *preset; };\n\n"
            "static const ScriptPreset ScriptPresets[] = {\n" + rows + "};\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--data", type=Path, default=ROOT / "retail-pc/Data")
    options = parser.parse_args()
    found = table(options.data)
    HEADER.write_text(header(found) + source_notice.kept(HEADER))
    print(", ".join(f"{mission[:3]} {len(names)}" for mission, names in found.items()))


if __name__ == "__main__":
    main()
