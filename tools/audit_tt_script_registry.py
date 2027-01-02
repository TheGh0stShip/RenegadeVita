#!/usr/bin/env python3
"""Compare TT source declarations with the linked host script provider, offline.

No TT code is extracted or executed. Neither a shared name nor a parameter
match demonstrates script behavior. The Win32 Release project, optional
projects and inactive translation units are reported separately.
"""
import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path
import re
import xml.etree.ElementTree as ET
import zipfile

if __package__:
    from .audit_tt_reference import TT_ARCHIVE_SHA256, TT_REVISION, digest, safe_archive_members
else:
    from audit_tt_reference import TT_ARCHIVE_SHA256, TT_REVISION, digest, safe_archive_members


_STRING = r'"(?:\\.|[^"\\])*"'
_LEX = re.compile(_STRING + r"|\'(?:\\.|[^\'\\\r\n])*\'|//[^\r\n]*|/\*.*?\*/", re.S)
_REG = re.compile(r"\b(?:ScriptRegistrant\s*<|REGISTER_SCRIPT\s*\()")
_DIRECT = re.compile(r'ScriptRegistrant\s*<[^>]+>\s*\w+\s*\(\s*"([^"\r\n]+)"\s*,')
_MACRO = re.compile(r"REGISTER_SCRIPT\s*\(\s*(\w+)\s*,")
_PARAMS = re.compile(r"\s*((?:" + _STRING + r"\s*)+)\)")


def script_declarations(text, source):
    """Enumerate explicit registrants and TT's stringized-name macro.

    A new declaration style fails the audit instead of disappearing. This is
    a source census, not a C++ preprocessor or a PC runtime export list.
    """
    def hide(match):
        s = match.group()
        return re.sub(r"[^\n]", " ", s) if s[0] == "/" else s

    code = _LEX.sub(hide, text)
    code = re.sub(r"(?m)^[ \t]*#\s*define\s+REGISTER_SCRIPT\b[^\n]*", "", code)
    masked = _LEX.sub(lambda m: re.sub(r"[^\n]", " ", m.group()), code)
    for m in _REG.finditer(masked):
        line = 1 + code.count("\n", 0, m.start())
        reg = _DIRECT.match(code, m.start()) or _MACRO.match(code, m.start())
        if not reg:
            raise ValueError(f"Unknown registrar at {source}:{line}")
        params = _PARAMS.match(code, reg.end())
        values = None
        if params:
            strings = re.findall(_STRING, params.group(1))
            # Leave escaped literals unresolved rather than applying the
            # wrong escape rules to a C++ literal.
            if all("\\" not in part for part in strings):
                values = "".join(part[1:-1] for part in strings)
        yield reg[1], values, line


def linked_provider(text):
    """Validate contiguous rows and the provider's final count."""
    entries = {}
    count = None
    for line in text.splitlines():
        if line.startswith("a31.script_factories="):
            if count is not None:
                raise ValueError("duplicate count")
            count = int(line.partition("=")[2])
        if not line.startswith("a31.script_factory "):
            continue
        row = re.fullmatch(r"a31\.script_factory (\d+) ([a-f0-9]+) ([a-f0-9]*)", line)
        if count is not None or not row or int(row[1]) != len(entries):
            raise ValueError("invalid script order")
        name = bytes.fromhex(row[2]).decode("ascii").lower()
        params = bytes.fromhex(row[3]).decode("latin1")
        if not name or name in entries:
            raise ValueError(f"empty or duplicated live name {name!r}")
        entries[name] = params
    if not count or count != len(entries):
        raise ValueError("incomplete live registry")
    return entries


def selected_units(project):
    units = set()
    for node in ET.fromstring(project).iter():
        if node.tag.split("}")[-1] != "ClCompile" or "Include" not in node.attrib:
            continue
        if any(s.tag.split("}")[-1] == "ExcludedFromBuild" and s.text == "true"
               and ("Condition" not in s.attrib or "Release|Win32'" in s.attrib["Condition"])
               for s in node):
            continue
        units.add("source/scripts/" + node.attrib["Include"].replace("\\", "/").lower())
    return units


def inventory(archive, registry):
    if digest(archive, "sha256") != TT_ARCHIVE_SHA256:
        raise ValueError("TT archive digest mismatch")
    linked = linked_provider(registry.read_text(encoding="ascii"))
    groups = defaultdict(list)
    with zipfile.ZipFile(archive) as z:
        paths = safe_archive_members(z)
        present = {p.lower() for p in paths}
        units = selected_units(z.read("source/scripts/scripts.vcxproj"))
        if len(paths) != len(present) or not units or not units <= present:
            raise ValueError("missing or ambiguous TT source paths")
        for path in sorted(paths):
            p = path.lower()
            if not p.endswith((".cpp", ".h")):
                continue
            kind = ("core" if p in units else "header" if p.endswith(".h")
                    else "inactive" if p.startswith("source/scripts/") else "optional")
            for name, params, line in script_declarations(z.read(path).decode("latin1"), path):
                status = ("absent" if name.lower() not in linked else "unknown parameters" if params is None
                          else "same parameters" if linked[name.lower()] == params
                          else "separator whitespace" if [v.strip() for v in params.split(",")] ==
                          [v.strip() for v in linked[name.lower()].split(",")] else "different parameters")
                groups[kind].append({"name": name, "source": path, "line": line, "lookup": status})

    result = {}
    for key in ("core", "optional", "header", "inactive"):
        rows = groups[key]
        counts = Counter(r["name"].lower() for r in rows)
        result[key] = {
            "declarations": len(rows),
            "names": len(counts),
            "unique_names_absent": len(counts.keys() - linked.keys()),
            "duplicates": {name: n for name, n in sorted(counts.items()) if n > 1},
            "lookup_counts": dict(Counter(r["lookup"] for r in rows)),
            "by_source": dict(sorted(Counter(r["source"] for r in rows).items())),
            "shared": [r for r in rows if r["lookup"] != "absent"],
        }
    return {"schema": 1, "tt_revision": TT_REVISION, "archive_sha256": TT_ARCHIVE_SHA256,
            "archive_members": len(paths), "release_units": len(units),
            "live_registry_sha256": digest(registry, "sha256"), "live_names": len(linked),
            "project_groups": result, "behavior_verified": False}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", type=Path, required=True)
    parser.add_argument("--registry", type=Path, required=True,
                        help="stdout of the host interactive runtime --script-registry")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    result = inventory(args.archive, args.registry)
    args.output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(f"{result['live_names']} host names, {result['release_units']} TT Release units")
    for name, group in result["project_groups"].items():
        print(name, group["names"], group["lookup_counts"])


if __name__ == "__main__":
    main()
