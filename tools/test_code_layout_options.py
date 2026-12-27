"""The code layout module changes nothing by default and touches only its folders."""
import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FILES = ("staging/ww3d2/mesh.cpp", "staging/wwmath/matrix3d.cpp", "staging/wwphys/pscene.cpp",
         "staging/combat/soldier.cpp", "staging/wwlib/random.cpp", "staging/commando/cnetwork.cpp",
         "staging/scripts/toolkit.cpp", "port/renderer/vita/renderer.cpp", "port/audio/vita/mixer.cpp")
HARNESS = """cmake_minimum_required(VERSION 3.16)
project(CodeLayoutTest NONE)
add_library(game OBJECT EXCLUDE_FROM_ALL %s)
set_target_properties(game PROPERTIES LINKER_LANGUAGE CXX)
include("${MODULE}")
renegade_code_layout(game "${CMAKE_CURRENT_SOURCE_DIR}")
foreach(file IN ITEMS %s)
  get_source_file_property(options ${CMAKE_CURRENT_SOURCE_DIR}/${file} COMPILE_OPTIONS)
  message(STATUS "OPTS ${file}=${options}")
endforeach()
get_target_property(definitions game COMPILE_DEFINITIONS)
message(STATUS "DEFS=${definitions}")
get_target_property(link game LINK_OPTIONS)
get_target_property(needs game LINK_DEPENDS)
message(STATUS "LINK=${link} NEEDS=${needs}")
"""


@unittest.skipUnless(shutil.which("cmake"), "cmake is not installed")
class CodeLayoutOptions(unittest.TestCase):
    def configure(self, *options):
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder)
            for name in FILES + ("port/developer/compiler_profile.cpp",):
                (folder / name).parent.mkdir(parents=True, exist_ok=True)
                (folder / name).write_text("int value;\n")
            for name, text in (("ld-new", "  --section-ordering-file FILE"), ("ld-old", "  --gc-sections")):
                (folder / name).write_text(f"#!/bin/sh\necho '{text}'\n")
                (folder / name).chmod(0o755)
            options = [option.replace("FOLDER", str(folder)) for option in options]
            (folder / "CMakeLists.txt").write_text(HARNESS % (
                " ".join("${CMAKE_CURRENT_SOURCE_DIR}/" + name for name in FILES), " ".join(FILES)))
            done = subprocess.run(["cmake", "-S", folder, "-B", folder / "build",
                                   f"-DMODULE={ROOT}/cmake/RenegadeCodeLayout.cmake", *options],
                                  capture_output=True, text=True, env={**os.environ, "LC_ALL": "C"})
        flags = dict(line[8:].split("=", 1) for line in done.stdout.splitlines() if line.startswith("-- OPTS "))
        return done, flags

    def test_default_changes_no_unit(self):
        done, flags = self.configure()
        self.assertIn("DEFS=definitions-NOTFOUND", done.stdout, done.stderr)
        self.assertEqual(set(flags), set(FILES))
        self.assertEqual({value for value in flags.values()}, {"NOTFOUND"})

    def test_order_list_reaches_the_console_linker(self):
        console = ("-DCMAKE_SYSTEM_NAME=Generic", "-DCMAKE_LINKER=FOLDER/ld-new")
        done, flags = self.configure(*console)
        self.assertRegex(done.stdout, r"LINK=-Wl,--section-ordering-file=\S+/cmake/hot_functions\.ld "
                                      r"NEEDS=\S+/cmake/hot_functions\.ld\n", done.stderr)
        self.assertEqual(set(flags.values()), {"NOTFOUND"})
        for options in ((*console, "-DRENEGADE_VITA_HOT_ORDER=OFF"),
                        (console[0], "-DCMAKE_LINKER=FOLDER/ld-old"), ()):
            done, _ = self.configure(*options)
            self.assertIn("LINK=link-NOTFOUND NEEDS=needs-NOTFOUND", done.stdout, done.stderr)

    def test_vectoriser_option_reaches_three_folders(self):
        _, flags = self.configure("-DRENEGADE_VITA_VECT_VERY_CHEAP=ON")
        changed = {name for name, value in flags.items() if value != "NOTFOUND"}
        self.assertEqual(changed, set(FILES[:3]))
        self.assertEqual({flags[name] for name in changed}, {"-fvect-cost-model=very-cheap"})

    def test_counting_build(self):
        done, flags = self.configure("-DRENEGADE_VITA_PGO=generate")
        changed = {name for name, value in flags.items() if "-fprofile-generate" in value}
        self.assertEqual(changed, set(FILES[:5]) | {FILES[7]})
        self.assertTrue(all("-fno-profile-values" in flags[name] for name in changed))
        self.assertIn("DEFS=RENEGADE_COMPILER_PROFILE=1", done.stdout)

    def test_unknown_value_is_refused(self):
        done, _ = self.configure("-DRENEGADE_VITA_PGO=yes")
        self.assertNotEqual(done.returncode, 0)
        self.assertIn("must be empty, generate or use", done.stderr)


if __name__ == "__main__":
    unittest.main()
