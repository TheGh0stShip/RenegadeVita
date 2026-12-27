"""What the game searches for in the middle of a fight.

Scripts and definitions are found by name, protected values get a place in the
data safe, a scene reads its control text, a door looks for people beside it:
each with the result of the original, and none by a walk through the whole list.
"""
from pathlib import Path
import subprocess
import tempfile
import unittest

from test_datasafe_solo import CLOCK

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / "staging"
COUNTED = """int Counted_Compare(const char *, const char *);
#define stricmp Counted_Compare
"""


class CombatNameSearchTests(unittest.TestCase):
    def run_host(self, folder, test, sources, flags=(), includes=()):
        folder = Path(folder)
        binary = folder / "test"
        paths = [folder, ROOT / "port/compatibility/include", ROOT / "port/platform", *includes]
        subprocess.run(["g++", "-std=c++17", "-O1", "-g", "-w", "-fpermissive", "-fno-strict-aliasing",
                        "-fsanitize=address", "-D_UNIX=1", "-DRENEGADE_VITA_PORT=1",
                        "-DRENEGADE_HOST_ABI_TEST=1", "-DNDEBUG=1",  # 32-bit words, as on the console
                        "-include", str(ROOT / "port/compatibility/include/msvc_compat.h"), *flags,
                        *(flag for path in paths for flag in ("-I", str(path))),
                        str(ROOT / "tools" / test), *map(str, sources), "-o", str(binary)], check=True)
        result = subprocess.run([str(binary)], capture_output=True, text=True, timeout=300)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("PASS", result.stdout)

    def test_scripts(self):
        with tempfile.TemporaryDirectory(prefix="renegade-names-") as folder:
            count = Path(folder) / "count.h"
            count.write_text(COUNTED)
            self.run_host(folder, "host_script_names_test.cpp",
                          [STAGE / "scripts/ScriptFactory.cpp", STAGE / "scripts/ScriptRegistrar.cpp"],
                          ["-include", str(count)], [STAGE / "scripts", STAGE / "wwlib"])

    def test_definitions(self):
        with tempfile.TemporaryDirectory(prefix="renegade-names-") as folder:
            count = Path(folder) / "count.h"
            count.write_text(COUNTED)
            self.run_host(folder, "host_definition_names_test.cpp",
                          [STAGE / "wwsaveload/definitionmgr.cpp", STAGE / "wwsaveload/definition.cpp",
                           STAGE / "wwsaveload/saveloadsubsystem.cpp", STAGE / "wwlib/chunkio.cpp",
                           STAGE / "wwlib/wwstring.cpp", STAGE / "wwlib/realcrc.cpp", STAGE / "wwlib/systimer.cpp"],
                          ["-include", str(count)],
                          [STAGE / name for name in ("wwsaveload", "wwlib", "wwmath", "wwdebug", "combat")])

    def test_data_safe(self):
        with tempfile.TemporaryDirectory(prefix="renegade-names-") as folder:
            # Copies, so that the test clock is found before the original one.
            for name in ("datasafe.cpp", "datasafe.h"):
                (Path(folder) / name).write_bytes((STAGE / "commando" / name).read_bytes())
            (Path(folder) / "systimer.h").write_text(CLOCK)
            self.run_host(folder, "host_datasafe_lists_test.cpp",
                          [Path(folder) / "datasafe.cpp", STAGE / "combat/crandom.cpp", STAGE / "wwlib/random.cpp",
                           STAGE / "combat/gametype.cpp", ROOT / "port/platform/renegade_optional_services.cpp"],
                          (), [STAGE / name for name in
                               ("combat", "wwlib", "wwmath", "wwdebug", "commando", "wwsaveload")])

    def test_script_text_and_track_names(self):
        def cut(name, first, after):
            text = (STAGE / name).read_text(encoding="latin1")
            begin = text.index(first)
            return text[begin:text.index(after, begin)]
        with tempfile.TemporaryDirectory(prefix="renegade-names-") as folder:
            lines = cut("combat/scriptcommands.cpp", "bool	Text_File_Get_String(", "\n/*\n**\n*/\nvoid	Enable_Vehicle")
            if "Text_File_Get_Char( file" in lines:
                lines = cut("combat/scriptcommands.cpp", "static struct {\n	FileClass * File;", "bool	Text_File_Get_String(") + lines
            (Path(folder) / "script_text.inc").write_text(lines)
            (Path(folder) / "track_names.inc").write_text(cut(
                "wwphys/trackedvehicle.cpp", "static bool _has_track_token(", "\n/****"))
            subprocess.run(["g++", "-std=c++17", "-O1", "-g", "-w", "-fsanitize=address", "-I", folder,
                            str(ROOT / "tools/host_script_text_test.cpp"), "-o", str(Path(folder) / "test")], check=True)
            result = subprocess.run([str(Path(folder) / "test")], capture_output=True, text=True, timeout=300)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("script text PASS", result.stdout)

    def test_doors(self):
        text = (STAGE / "combat/doors.cpp").read_text(encoding="latin1")
        begin = text.index("static bool Is_Near(") if "static bool Is_Near(" in text else text.index(
            "int DoorPhysClass::Can_Open_Door(")
        with tempfile.TemporaryDirectory(prefix="renegade-names-") as folder:
            (Path(folder) / "door_checks.inc").write_text(
                text[begin:text.index("void DoorPhysClass::Set_Precision(")], encoding="latin1")
            self.run_host(folder, "host_door_near_test.cpp",
                          [STAGE / "wwmath" / (name + ".cpp") for name in
                           ("colmath", "colmathobbobb", "colmathobbox", "matrix3", "matrix3d", "wwmath")],
                          ["-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections"],
                          [STAGE / name for name in ("wwmath", "wwlib", "wwsaveload", "wwdebug")])


if __name__ == "__main__":
    unittest.main()
