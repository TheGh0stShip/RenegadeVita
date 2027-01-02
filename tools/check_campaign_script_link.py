"""Verify the static original script factories and ARM dispatch tables in a Vita ELF.

This checks linked bytes before SELF conversion. It does not execute constructors,
prove retail event delivery, or admit unregistered authored script names.
"""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
from dataclasses import dataclass
import hashlib
import json
from pathlib import Path
import re
import shlex
import struct
import subprocess

from tools.audit_campaign_script_closure import PORT_SCRIPTS, brace_body, masked, scan_registrations
from tools.audit_campaign_source_surface import dsp_sources

ROOT = Path(__file__).resolve().parents[1]
# Read-only comparison against the stock Steam Scripts.dll. Retain fingerprints
# only. The independent reference includes names, parameter strings and the set
# of overridden event/save methods for each registered class.
STEAM_DLL = "2c7c08525af4446ca3f5d851d12027ab885928d61a7806e827cdb8987517ef0f"
STEAM_SURFACE = "09bb7483924c3273c3aaa756c37f9d80cb9e660daee3b2737e17118f8bf1520a"
OVERLOADS = {
    ("DLS_SSM_Test", "Damaged"),
    ("M00_Trigger_When_Action_Complete_RMV", "Action_Complete"),
    ("MX0_KillNotify", "Damaged"),
}
# GCC ARM EABI, -fno-rtti. The first four words are offset, RTTI and two
# destructors. Pin the original observer / ScriptClass / ScriptImpClass order.
SLOTS = (
    "Get_Name()", "Attach(ScriptableGameObj*)", "Detach(ScriptableGameObj*)",
    "Created(ScriptableGameObj*)", "Destroyed(ScriptableGameObj*)",
    "Killed(ScriptableGameObj*, ScriptableGameObj*)",
    "Damaged(ScriptableGameObj*, ScriptableGameObj*, float)",
    "Custom(ScriptableGameObj*, int, int, ScriptableGameObj*)",
    "Sound_Heard(ScriptableGameObj*, CombatSound const&)",
    "Enemy_Seen(ScriptableGameObj*, ScriptableGameObj*)",
    "Action_Complete(ScriptableGameObj*, int, ActionCompleteReason)",
    "Timer_Expired(ScriptableGameObj*, int)", "Animation_Complete(ScriptableGameObj*, char const*)",
    "Poked(ScriptableGameObj*, ScriptableGameObj*)",
    "Entered(ScriptableGameObj*, ScriptableGameObj*)", "Exited(ScriptableGameObj*, ScriptableGameObj*)",
    "Owner()", "Get_Owner_Ptr()", "Set_Parameters_String(char const*)",
    "Get_Parameters_String(char*, unsigned int)", "Save(ScriptSaver&)", "Load(ScriptLoader&)",
    "Save_Data(ScriptSaver&)", "Load_Data(ScriptLoader&)", "Register_Auto_Save_Variables()",
)
CALLBACKS = {s.partition("(")[0] for s in SLOTS[3:16] + SLOTS[20:]}
ENTRY_POINTS = (
    "ScriptRegistrar::CreateScript(char const*)", "ScriptRegistrar::RegisterScript(ScriptFactory*)",
    "Create_Script(char const*)", "Set_Script_Commands(ScriptCommandsClass*)",
)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def compile_owners(commands, scripts: Path, expected: set[str]):
    """Check real CMake compilation entries, excluding unrelated targets."""
    owners = []
    for entry in commands:
        directory = Path(entry["directory"])
        source = (directory / entry["file"]).resolve()
        if source.parent.name.lower() != "scripts":
            continue
        output = entry.get("output")
        if not output:
            args = entry.get("arguments") or shlex.split(entry["command"])
            output = args[args.index("-o") + 1]
        obj = (directory / output).resolve()
        if "RenegadeVitaA31.dir" not in obj.parts:
            continue
        require(source.parent == scripts.resolve(), f"unexpected script source path {source}")
        require(obj.name in (source.name + ".obj", source.name + ".o"), f"unexpected object {obj}")
        owners.append(source.name)
    require(len(set(n.lower() for n in owners)) == len(owners), "duplicate script object")
    require(set(owners) == expected, f"script owner drift {sorted(set(owners) ^ expected)}")


@dataclass(frozen=True)
class Script:
    owner: str
    descriptor: str
    callbacks: frozenset[str]


def registration(row):
    name = row["name"]
    require(row["descriptor"] is not None, f"{name} needs a literal descriptor")
    text = masked(row["body"], strings=True)
    start = text.index("{")
    body = text[start:brace_body(text, start)]
    require(body.endswith("}"), f"{name} unterminated body")
    methods = set(re.findall(r"\bvoid\s+(\w+)\s*\(", body)) & CALLBACKS
    if re.search(r"\bREGISTER_VARIABLES\s*\(", body):
        methods.add("Register_Auto_Save_Variables")
    # Two arguments instead of three. These methods hide, but do not
    # override, the original virtual. Steam also dispatches to the base.
    for script, method in OVERLOADS:
        if name == script:
            parameters = re.findall(rf"\bvoid\s+{method}\s*\(([^)]*)\)", body)
            require(len(parameters) == 1 and parameters[0].count(",") == 1,
                    f"review original overload {script}::{method}")
            methods.remove(method)
    return Script(row["owner"], row["descriptor"], frozenset(methods))


def registry(rows):
    scripts, folded, excluded = {}, set(), []
    for row in rows:
        name = row["name"]
        if not row["compiled"]:
            excluded.append([row["owner"], name])
            continue
        require(name.lower() not in folded, f"duplicate script name {name}")
        folded.add(name.lower())
        scripts[name] = registration(row)
    return scripts, sorted(excluded)


def surface_hash(scripts):
    records = sorted([name, item.descriptor, sorted(item.callbacks)] for name, item in scripts.items())
    return hashlib.sha256(json.dumps(records, separators=(",", ":")).encode("ascii")).hexdigest()


def compare(original, staged, port_scripts=PORT_SCRIPTS):
    """Original scripts unchanged; only the port's own listed ones are added."""
    staged = dict(staged)
    for name, descriptor in port_scripts.items():
        require(name not in original, f"port script {name} has an original name")
        own = staged.pop(name, None)
        require(own is not None and own.descriptor == descriptor, f"port script {name} is not as listed")
    require(original.keys() == staged.keys(), f"registration drift {sorted(original.keys() ^ staged.keys())}")
    added = {}
    for name, ref in original.items():
        candidate = staged[name]
        require(ref.owner == candidate.owner, f"owner changed for {name}")
        require(ref.descriptor == candidate.descriptor, f"descriptor changed for {name}")
        missing = ref.callbacks - candidate.callbacks
        require(not missing, f"missing callbacks in {name} {sorted(missing)}")
        if candidate.callbacks != ref.callbacks:
            added[name] = sorted(candidate.callbacks - ref.callbacks)
    return added


class ArmImage:
    """Translate linked virtual addresses only within file-backed PT_LOAD bytes."""
    def __init__(self, data):
        self.data = data
        ident, kind, machine, _, _, phoff, _, flags, _, stride, count, *_ = struct.unpack_from(
            "<16sHHIIIIIHHHHHH", data)
        require(ident[:7] == b"\x7fELF\x01\x01\x01" and kind == 2 and machine == 40,
                "expected a little-endian ARM ELF32 executable")
        require(flags & 0xff000600 == 0x05000400, "expected ARM EABI5 hard-float")
        require(stride == 32 and phoff + stride * count <= len(data), "invalid program header table")
        self.loads = []
        for i in range(count):
            kind, offset, address, _, size, memory, permissions, _ = struct.unpack_from(
                "<8I", data, phoff + i * stride)
            if kind == 1:
                require(size <= memory and offset + size <= len(data), "truncated load segment")
                self.loads.append((address, offset, size, memory, permissions))

    def words(self, address, size):
        require(address % 4 == size % 4 == 0 and size > 0, "invalid word array bounds")
        for base, offset, length, _, _ in self.loads:
            if base <= address and address + size <= base + length:
                return struct.unpack_from(f"<{size // 4}I", self.data, offset + address - base)
        raise ValueError(f"no file-backed table at {address:#x}")

    def contains(self, address, size, permission):
        return any(base <= address and address + size <= base + (length if permission == 1 else memory)
                   and flags & permission for base, _, length, memory, flags in self.loads)


class Symbols:
    def __init__(self, lines):
        self.by_name = defaultdict(list)
        self.initializers = defaultdict(list)
        owner = None
        for line in lines:
            fields = line.split(None, 7)
            if len(fields) != 8 or not fields[0].endswith(":"):
                continue
            _, value, size, kind, _, _, section, name = fields
            if kind == "FILE":
                owner = name
            if kind not in ("FUNC", "OBJECT", "NOTYPE") or not section.isdecimal():
                continue
            address = int(value, 16)
            self.by_name[name].append((kind, address, int(size, 0)))
            if kind == "FUNC" and name.startswith("_GLOBAL__sub_I_"):
                self.initializers[owner].append(address)

    def lookup(self, name, kind, size=None):
        matches = self.by_name.get(name, ())
        require(len(matches) == 1, f"missing or ambiguous {name}")
        actual, address, length = matches[0]
        require(actual == kind and (size is None or size == length), f"wrong type or size for {name}")
        return address

    def names(self, pattern, kind):
        expression = re.compile(pattern)
        return {match[1] for name, symbols in self.by_name.items()
                if (match := expression.fullmatch(name)) and any(s[0] == kind for s in symbols)}


@dataclass(frozen=True)
class SharedFactory:
    owner: str
    storage: str
    count: int
    stride: int
    factory: str
    instance: str
    implementation: str
    callbacks: frozenset[str]


# Independent ABI expectations. Each array has one ScriptFactory-derived
# object per public name but the kinds in that array share one vtable.
EVENT_GROUPS = {
    "Cue": (21, "Register_Auto_Save_Variables Created Custom Entered Poked Timer_Expired Damaged"),
    "Timer": (7, "Created Timer_Expired"),
    "Relay": (26, "Register_Auto_Save_Variables Created Poked Entered Exited Killed Enemy_Seen Damaged Custom"),
    "Control": (6, "Custom"),
    "Weather": (6, "Custom Timer_Expired"),
    "Scene": (9, "Register_Auto_Save_Variables Created Timer_Expired Entered Killed Custom"),
    "Animation": (3, "Register_Auto_Save_Variables Custom"),
    "Briefing": (12, "Created Custom"),
    "Objective": (11, "Register_Auto_Save_Variables Created Entered Killed Poked Custom Timer_Expired"),
}


def shared_factories():
    local = "(anonymous namespace)::"
    for group, (count, callbacks) in EVENT_GROUPS.items():
        instance = local + group
        yield SharedFactory("renegade_tt_events.cpp", local + group.lower() + "Bindings",
                            count, 20, local + "Binding<" + instance + ">", instance,
                            instance, frozenset(callbacks.split()))
    ns = "RenegadeMapPoints::" + local
    for index, storage in enumerate(("patrol", "rally")):
        instance = ns + f"RoutePoint<(RenegadeMapPoints::Kind){index}>"
        yield SharedFactory("renegade_tt_map_points.cpp", ns + storage, 1, 16,
                            f"ScriptRegistrant<{instance} >", instance, ns + "Point",
                            frozenset({"Destroyed"}))


def include_cinematic_alias(scripts, source):
    """REGISTER_SCRIPT on a derived type is not a DECLARE_SCRIPT."""
    source = masked(source)
    descriptor = "ControlFilename=:string,StartPaused=0:int"
    registrations = re.findall(r'\bREGISTER_SCRIPT\s*\(\s*JFW_Cinematic\s*,\s*"([^"]*)"\s*\)', source)
    require(registrations == [descriptor], "JFW_Cinematic descriptor or registration drift")
    name = "JFW_Cinematic"
    owner = "Test_Cinematic.cpp"
    require(name not in scripts and "Test_Cinematic" in scripts and scripts["Test_Cinematic"].owner == owner,
            "cinematic owner drift")
    match = re.search(r'\bclass\s+JFW_Cinematic\s+final\s*:\s*public\s+Test_Cinematic\s*(?=\{)', source)
    require(match, "cinematic inheritance drift")
    alias = registration(dict(name=name, owner=owner, descriptor=descriptor, body=source[match.end():]))
    require(alias.callbacks == {"Created"}, "cinematic override drift")
    return {**scripts, name: alias}


def verify_link(image, symbols, scripts, shared=()):
    def function(name):
        # readelf preserves the Thumb state bit. Compare exact pointer values.
        address = symbols.lookup(name, "FUNC")
        require(address & 1 and image.contains(address - 1, 2, 1), f"invalid Thumb function {name}")
        return address

    def table(name, count):
        address = symbols.lookup("vtable for " + name, "OBJECT", count * 4)
        return image.words(address, count * 4)

    for entry in ENTRY_POINTS:
        function(entry)
    for pattern, kind in ((r"_(\w+)Registrant", "OBJECT"), (r"vtable for ScriptRegistrant<(\w+)>", "OBJECT"),
                          (r"ScriptRegistrant<(\w+)>::Create\(\)", "FUNC")):
        names = symbols.names(pattern, kind)
        require(names == scripts.keys(), f"linked factory drift {sorted(names ^ scripts.keys())}")

    start = symbols.lookup("__init_array_start", "NOTYPE")
    end = symbols.lookup("__init_array_end", "NOTYPE")
    constructors = Counter(image.words(start, end - start))
    owners = {s.owner for s in scripts.values()} | {group.owner for group in shared}
    for owner in sorted(owners):
        initializers = symbols.initializers.get(owner, [])
        require(len(initializers) == 1 and constructors[initializers[0]] == 1,
                f"missing or duplicate .init_array entry for {owner}")

    base = table("ScriptImpClass", len(SLOTS) + 4)
    for index, signature in enumerate(SLOTS, 4):
        require(base[index] == function("ScriptImpClass::" + signature), f"base slot {index} {signature}")
    storage = set()

    def check_storage(symbol, size):
        address = symbols.lookup(symbol, "OBJECT", size)
        require(address % 4 == 0 and image.contains(address, size, 2), f"registrant storage {symbol}")
        words = set(range(address, address + size, 4))
        require(storage.isdisjoint(words), f"overlapping registrant storage {symbol}")
        storage.update(words)

    def check_dispatch(factory, name, implementation, callbacks):
        require(table(factory, 5)[4] == function(factory + "::Create()"), f"factory dispatch {name}")
        extended = name in ("Test_Cinematic", "JFW_Cinematic")
        dispatch = table(name, len(SLOTS) + 4 + int(extended))
        for index, signature in enumerate(SLOTS, 4):
            method = signature.partition("(")[0]
            if method in callbacks:
                expected = function(implementation + "::" + signature)
            elif name == "JFW_Cinematic" and method in scripts["Test_Cinematic"].callbacks:
                expected = function("Test_Cinematic::" + signature)
            else:
                expected = base[index]
            require(dispatch[index] == expected, f"wrong slot {index} for {name}::{signature}")
        if extended:
            require(dispatch[-1] == function(name + "::Extended_Command(char*)"),
                    f"wrong extended command slot for {name}")

    for name, script in sorted(scripts.items()):
        check_storage("_" + name + "Registrant", 16)
        check_dispatch("ScriptRegistrant<" + name + ">", name, name, script.callbacks)
    for group in shared:
        check_storage(group.storage, group.count * group.stride)
        check_dispatch(group.factory, group.instance, group.implementation, group.callbacks)
    return len(owners)


def check(root, commands, elf, readelf):
    source = root / "upstream/CnC_Renegade/Code/Scripts"
    staged = root / "staging/scripts"
    selected = set(dsp_sources(source / "Scripts.dsp")) - {"DLLmain.cpp"}
    compile_owners(json.loads(commands.read_text()), staged, selected)
    original, excluded = registry(scan_registrations(source, selected))
    require(surface_hash(original) == STEAM_SURFACE, "source no longer matches the calibrated Steam surface")
    candidate, skipped = registry(scan_registrations(staged, selected))
    require(skipped == excluded, "off-manifest script registration drift")
    additions = compare(original, candidate)
    candidate = include_cinematic_alias(candidate, (staged / "Test_Cinematic.cpp").read_text(encoding="latin1"))
    shared = tuple(shared_factories())
    data = elf.read_bytes()
    image = ArmImage(data)
    result = subprocess.run([readelf, "-W", "-s", "--demangle", elf], check=True,
                            stdout=subprocess.PIPE, encoding="latin1", timeout=120)
    count = verify_link(image, Symbols(result.stdout.splitlines()), candidate, shared)
    return {
        "evidence_class": "static native ARM link", "elf_sha256": hashlib.sha256(data).hexdigest(),
        "compile_commands_sha256": hashlib.sha256(commands.read_bytes()).hexdigest(),
        "steam_scripts_dll_sha256": STEAM_DLL, "steam_surface_sha256": STEAM_SURFACE,
        "staged_surface_sha256": surface_hash(candidate),
        "compiled_script_files": sorted(selected), "registration_initializers": count,
        "registrations": len(candidate) + sum(g.count for g in shared),
        "named_registrants": len(candidate), "shared_factories": {g.storage: g.count for g in shared},
        "slots_per_script": len(SLOTS), "extended_command_slots_checked": 2,
        "dispatch_slots_checked": (len(candidate) + len(shared)) * len(SLOTS),
        "original_overrides": sum(len(item.callbacks) for item in original.values()),
        "staged_overrides": sum(len(item.callbacks) for item in candidate.values()),
        "staged_additions_for_review": additions, "original_non_overrides": sorted(OVERLOADS),
        "off_manifest": skipped, "port_scripts": sorted([*PORT_SCRIPTS, "JFW_Cinematic"]),
        "limits": "Shared storage counts verify compiled array sizes. No public names in those arrays, "
                  "runtime registration, data binding, callback behavior or hardware acceptance inferred.",
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--compile-commands", type=Path, required=True)
    parser.add_argument("--readelf", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    try:
        result = check(ROOT, args.compile_commands, args.elf, args.readelf)
    except (ValueError, OSError, struct.error, subprocess.SubprocessError) as error:
        parser.error(str(error))
    args.output.write_text(json.dumps(result, indent=2, sort_keys=True) + "\n")
    print("Campaign script link PASS | {registrations} factories, {registration_initializers} "
          "owner initializers, {dispatch_slots_checked} slots, {staged_overrides} overrides | "
          "ELF SHA256 {elf_sha256}".format(**result))


if __name__ == "__main__":
    main()
