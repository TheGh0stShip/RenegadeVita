"""Retail-free positive and negative controls for the Vita script link gate."""
from dataclasses import replace
from pathlib import Path
import struct
import tempfile
import unittest

from tools.check_campaign_script_link import (
    ArmImage, ENTRY_POINTS, SLOTS, Script, Symbols, compare, compile_owners,
    registry, surface_hash, verify_link,
)


class OriginalRegistryTests(unittest.TestCase):
    def row(self, name="Example", body='{ void Created(GameObject *) {} }'):
        return dict(name=name, owner="Example.cpp", body=body, descriptor="p:int", compiled=True)

    def test_active_body_and_literal_descriptors(self):
        src = self.row(body='{"void Destroyed()"; /* void Custom() */ REGISTER_VARIABLES() {} }')
        scripts, excluded = registry([src, dict(self.row("Other"), compiled=False)])
        self.assertEqual(scripts["Example"].callbacks, {"Register_Auto_Save_Variables"})
        self.assertEqual(excluded, [["Example.cpp", "Other"]])
        with self.assertRaisesRegex(ValueError, "literal"):
            registry([dict(src, descriptor=None)])
        with self.assertRaisesRegex(ValueError, "duplicate"):
            registry([src, self.row("eXample")])

    def test_non_override_cannot_be_silently_promoted(self):
        row = self.row("DLS_SSM_Test", "{ void Damaged(GameObject*, GameObject*) {} }")
        self.assertFalse(registry([row])[0]["DLS_SSM_Test"].callbacks)
        with self.assertRaisesRegex(ValueError, "overload"):
            registry([dict(row, body="{ void Damaged(GameObject*, GameObject*, float) {} }")])

    def test_delta_accounting(self):
        original = registry([self.row()])[0]
        item = original["Example"]
        for change in (dict(owner="Other.cpp"), dict(descriptor="q:int"), dict(callbacks=frozenset())):
            with self.assertRaises(ValueError):
                compare(original, {"Example": replace(item, **change)}, {})
        added = {"Example": replace(item, callbacks=item.callbacks | {"Save"})}
        self.assertEqual(compare(original, added, {}), {"Example": ["Save"]})
        self.assertNotEqual(surface_hash(original), surface_hash(added))
        with self.assertRaisesRegex(ValueError, "registration"):
            compare(original, {}, {})

    def test_only_the_listed_port_script_may_be_added(self):
        original = registry([self.row()])[0]
        own = replace(original["Example"], descriptor="")
        port = {"Port_Hints": ""}
        self.assertEqual(compare(original, {**original, "Port_Hints": own}, port), {})
        for staged in (original, {"Port_Hints": own}, {**original, "Port_Hints": own, "Port_Hints_2": own},
                       {**original, "port_hints": own},
                       {**original, "Port_Hints": replace(own, descriptor="Text:int")}):
            with self.assertRaises(ValueError):
                compare(original, staged, port)
        with self.assertRaisesRegex(ValueError, "original name"):
            compare(original, original, {"Example": own.descriptor})

    def test_real_target_commands_and_case_collisions(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            scripts = root / "staging/scripts"
            record = dict(directory=folder, file="staging/scripts/Example.cpp",
                          command="arm-vita-eabi-g++ -o CMakeFiles/RenegadeVitaA31.dir/Example.cpp.obj")
            other = dict(record, output="CMakeFiles/unrelated.dir/Example.cpp.obj")
            compile_owners([other, record], scripts, {"Example.cpp"})
            for records in ([other], [record, record],
                            [dict(record, file="upstream/Scripts/Example.cpp")],
                            [record, dict(record, file="staging/scripts/example.cpp",
                                          output="CMakeFiles/RenegadeVitaA31.dir/example.cpp.obj")]):
                with self.assertRaises(ValueError):
                    compile_owners(records, scripts, {"Example.cpp"})


class LinkedArmTests(unittest.TestCase):
    def setUp(self):
        # Tiny in-memory two-segment image. Registrant storage is in BSS.
        self.raw = bytearray(0x700)
        struct.pack_into("<16sHHIIIIIHHHHHH", self.raw, 0, b"\x7fELF\x01\x01\x01", 2, 40, 1,
                         0, 52, 0, 0x05000400, 52, 32, 2, 0, 0, 0)
        struct.pack_into("<8I", self.raw, 52, 1, 0x100, 0x1000, 0, 0x400, 0x400, 5, 4)
        struct.pack_into("<8I", self.raw, 84, 1, 0x500, 0x3000, 0, 0x200, 0x300, 6, 4)
        self.lines = ["1: 00000000 0 FILE LOCAL DEFAULT ABS Example.cpp"]
        self.scripts = {"Example": Script("Example.cpp", "", frozenset({"Created"}))}
        self.symbol("_GLOBAL__sub_I__ExampleRegistrant", 0x1001)
        self.symbol("__init_array_start", 0x3000, "NOTYPE", 0)
        self.symbol("__init_array_end", 0x3004, "NOTYPE", 0)
        self.write(0x500, 0x1001)
        for i, name in enumerate(ENTRY_POINTS):
            self.symbol(name, 0x1011 + i * 4)
        self.symbol("_ExampleRegistrant", 0x3200, "OBJECT", 16)
        self.symbol("vtable for ScriptRegistrant<Example>", 0x3020, "OBJECT", 20)
        self.symbol("ScriptRegistrant<Example>::Create()", 0x1031)
        self.write(0x530, 0x1031)
        self.symbol("vtable for ScriptImpClass", 0x3080, "OBJECT", 116)
        self.symbol("vtable for Example", 0x3100, "OBJECT", 116)
        for i, signature in enumerate(SLOTS, 4):
            pointer = 0x1101 + i * 4
            self.symbol("ScriptImpClass::" + signature, pointer)
            self.write(0x580 + i * 4, pointer)
            if signature.startswith("Created("):
                pointer = 0x1201
                self.symbol("Example::" + signature, pointer)
            self.write(0x600 + i * 4, pointer)

    def symbol(self, name, addr, kind="FUNC", size=2):
        self.lines.append(f"2: {addr:08x} {size} {kind} GLOBAL DEFAULT 2 {name}")

    def write(self, offset, pointer):
        struct.pack_into("<I", self.raw, offset, pointer)

    def check(self):
        return verify_link(ArmImage(self.raw), Symbols(self.lines), self.scripts)

    def test_full_dispatch_and_bss(self):
        self.assertEqual(self.check(), 1)
        with self.assertRaisesRegex(ValueError, "file-backed"):
            ArmImage(self.raw).words(0x3200, 16)

    def test_reject_missing_initializer_factory_and_wrong_slots(self):
        for offset, value, error in (
            (0x500, 0, "init_array"), (0x530, 0x1001, "factory dispatch"),
            (0x580 + 7 * 4, 0x1201, "base slot"), (0x600 + 7 * 4, 0x1200, "wrong slot"),
            (0x600 + 7 * 4, 0x111d, "wrong slot"), (0x600 + 8 * 4, 0x1201, "wrong slot"),
        ):
            with self.subTest(offset=offset, value=value):
                before = self.raw[:]
                self.write(offset, value)
                with self.assertRaisesRegex(ValueError, error):
                    self.check()
                self.raw = before

    def test_undefined_missing_extra_or_ambiguous_symbols(self):
        original = self.lines
        for suffix in ("_ExampleRegistrant", "ScriptRegistrant<Example>::Create()",
                       "Example::Created(ScriptableGameObj*)", ENTRY_POINTS[0]):
            self.lines = [line for line in original if not line.endswith(" " + suffix)]
            self.lines.append("3: 00000000 0 FUNC GLOBAL DEFAULT UND " + suffix)
            with self.assertRaises(ValueError):
                self.check()
        self.lines = original[:]
        self.symbol("_ExtraRegistrant", 0x3210, "OBJECT", 16)
        with self.assertRaisesRegex(ValueError, "factory drift"):
            self.check()
        self.lines = original[:]
        self.symbol(ENTRY_POINTS[0], 0x1001)
        with self.assertRaisesRegex(ValueError, "ambiguous"):
            self.check()

    def test_reject_abi_mismatch_and_truncation(self):
        for offset, value in ((4, 2), (5, 2), (18, 62), (37, 2)):
            image = self.raw[:]
            image[offset] = value
            with self.assertRaises(ValueError):
                ArmImage(image)
        with self.assertRaisesRegex(ValueError, "truncated"):
            ArmImage(self.raw[:-1])


if __name__ == "__main__":
    unittest.main()
