#!/usr/bin/env python3
"""Take the loading screen's model and animation steps out of the console runtime.

The host engine compiles the result (a31_console_preparation.cpp), so a driven
mission meets the same prepared files as on the console, from the same source.
"""
import argparse
from pathlib import Path
import re

FUNCTIONS = (
    "bool Prepare_Timed_Decoration_Phys(",
    "bool Prepare_Explosion_Choice(",
    "bool Prepare_Explosion_Definition(",
    "static bool Parse_Cinematic_Play_Animation_Name(",
    "static void Add_Tutorial_Prewarm_Name(",
    "static void Add_Tutorial_Prewarm_Model_File(",
    "static void Warm_First_Person_Weapon(",
    "static std::vector<const VehicleGameObjDef *> Warm_Level_Cinematic_Preset_Models(",
    "void Warm_Level_World_Killed_Explosions(",
    "static void Warm_Level_Soldier_Animations(",
    "static void Warm_Campaign_Weapon_Views(",
    "static void Warm_Campaign_First_Use(",
    "static void Warm_Recorded_First_Use(",
)


def function(texts, title):
    """The definition of a function; a declaration ends in a semicolon first."""
    for text in texts:
        for start in (match.start() for match in re.finditer("^" + re.escape(title), text, re.M)):
            if text.index("{", start) < text.index(";", start):
                return text[start:text.index("\n}\n", start) + 3]
    raise ValueError(f"{title} not found")


def table(text, name):
    """The names of one list in Prepare_Original_Level_Loading_Resources."""
    body = re.search(r"\b" + name + r"\[\] = \{(.*?)\n\t\t\};", text, re.S).group(1)
    body = re.sub(r"//[^\n]*", "", body)
    return re.findall(r'"([^"]+)"', body)


def extract(texts):
    text = texts[0]
    parts = {title: function(texts, title) for title in FUNCTIONS}
    start = text.index("static const char *const kM13ScriptSpawnPresets[]")
    end = text.index("\n};\n", text.index("kScriptSpawnPresetSupplements[] = {")) + 4
    prepare = text[text.index("void Prepare_Original_Level_Loading_Resources(A31VitaLoadingPresenter &presenter,\n"):]
    m13 = prepare[prepare.index("\tif (m13) {"):prepare.index("\tif (m01) {")]
    m01 = prepare[prepare.index("\tif (m01) {"):prepare.index("\tif (campaign) {")]
    lists = {"M13Models": table(m13, "prepare_models"), "M13Animations": table(m13, "intro_animations"),
             "M13Explosions": table(m13, "prepare_explosions"), "M01Models": table(m01, "prepare_models")}
    order = list(FUNCTIONS)
    out = ["// Written by tools/extract_level_preparation.py from a31_vita_runtime.cpp.\n"]
    out += [parts[title] for title in order[:3]]
    out.append(text[start:end])
    out += [parts[title] for title in order[3:]]
    out += [f"static const char *const {name}[] = {{ " + ", ".join(f'"{n}"' for n in names) + " };\n"
            for name, names in lists.items()]
    return "\n".join(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("sources", type=Path, nargs="+", help="the runtime, then the files it includes")
    options = parser.parse_args()
    texts = [path.read_text(encoding="latin-1") for path in options.sources]
    options.out.write_text(extract(texts), encoding="latin-1")


if __name__ == "__main__":
    main()
