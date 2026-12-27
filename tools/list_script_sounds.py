#!/usr/bin/env python3
"""Lists the sounds that only the mission scripts' code names, as a C++ table."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools import source_notice

OUTPUT = ROOT / 'port/platform/a35_script_sounds.h'
SOURCES = [(f'M{number:02}.mix', f'Mission{number:02}.cpp') for number in range(1, 12)] + [
    ('M13.mix', 'MissionX0.cpp'), ('M13.mix', 'Test_DLS.cpp')]
CALL = re.compile(r'\b(Create_(?:2D_WAV_|2D_|3D_WAV_|3D_|)Sound(?:_At_Bone)?)\s*\(\s*"([^"]+)"')


def names(source):
    text = re.sub(r'/\*.*?\*/', ' ', source, flags=re.S)
    text = re.sub(r'//[^\n]*', ' ', text)
    found = {}
    for call, name in CALL.findall(text):
        found.setdefault(name.strip().lower(), ('WAV' in call, name.strip()))
    return list(found.values())


def table(scripts):
    lines = ['// Written by tools/list_script_sounds.py from the mission scripts.', '#pragma once', '',
             'struct A35ScriptSound { const char *mission; bool file; const char *name; };', '',
             'static const A35ScriptSound A35ScriptSounds[] = {']
    seen = set()
    files = {path.name.lower(): path for path in scripts.glob('*.cpp')}
    for mission, source in SOURCES:
        for is_file, name in names(files[source.lower()].read_text(errors='replace')):
            if (mission, name.lower()) in seen:
                continue
            seen.add((mission, name.lower()))
            lines.append(f'\t{{ "{mission}", {str(is_file).lower()}, "{name}" }},')
    return '\n'.join(lines + ['};', ''])


if __name__ == '__main__':
    text = table(ROOT / 'staging/scripts') + source_notice.kept(OUTPUT)
    if '--check' in sys.argv:
        sys.exit(0 if OUTPUT.read_text() == text else 'a35_script_sounds.h is out of date')
    OUTPUT.write_text(text)
