"""The loading screen knows every objective marker that the scripts show."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "port/platform/a35_objective_markers.h"
RUNTIME = ROOT / "port/platform/vita/a31_vita_runtime.cpp"


class ObjectiveMarkerTests(unittest.TestCase):
    def test_table_is_what_the_scripts_name(self):
        used = set()
        for path in (ROOT / "staging/scripts").glob("*.cpp"):
            used |= {n.upper() for n in re.findall(r'"(POG_M\d\d_[^"]*\.tga)"', path.read_text(encoding="latin-1"), re.I)}
        listed = re.findall(r'\t"([^"]+)",', HEADER.read_text())
        self.assertGreater(len(used), 90)
        self.assertEqual(listed, sorted(used))

    def test_markers_taken_from_other_missions(self):
        used = set()
        for path in (ROOT / "staging/scripts").glob("*.cpp"):
            mission = re.fullmatch(r"mission(\d\d)", path.stem, re.I)
            if mission and int(mission[1]) <= 11:
                used |= {("M" + mission[1], n.upper()) for n in re.findall(
                    r'"(POG_M\d\d_[^"]*\.tga)"', path.read_text(encoding="latin-1"), re.I) if n[5:7] != mission[1]}
        listed = re.findall(r'\{ "(M\d\d)", "([^"]+)" \}', HEADER.read_text())
        self.assertGreater(len(used), 5)
        self.assertEqual(listed, sorted(used))

    def test_only_the_markers_of_the_mission(self):
        program = """
#include <cassert>
#include <string>
#include <strings.h>
#define strnicmp strncasecmp
#include "a35_objective_markers.h"
int main() {
    for (const char *archive : { "M01.mix", "m10.MIX", "M00_Tutorial.mix" }) {
        std::string all; unsigned n = 0;
        const unsigned count = For_Each_Objective_Marker(archive, [&](const char *name) { all += name; ++n; });
        assert(count > 5 && n == count + 1 && all.find("HUD_STAR.TGA") != std::string::npos);
        for (size_t p = all.find("POG_"); p != std::string::npos; p = all.find("POG_", p + 4))
            assert(!strncasecmp(all.c_str() + p + 4, archive, 3) ||
                (!strncasecmp(archive, "M01", 3) && !strncasecmp(all.c_str() + p, "POG_M02_2_01.TGA", 16)) ||
                (!strncasecmp(archive, "M10", 3) && !strncasecmp(all.c_str() + p, "POG_M03_1_02.TGA", 16)));
    }
    assert(For_Each_Objective_Marker("C&C_Field.mix", [](const char *) { assert(false); }) == 0);
}
"""
        with tempfile.TemporaryDirectory() as folder:
            binary = folder + "/markers"
            subprocess.run(["g++", "-std=c++17", "-Wall", "-Werror", "-I" + str(HEADER.parent),
                            "-x", "c++", "-", "-o", binary], input=program, text=True, check=True)
            subprocess.run([binary], check=True)

    def test_loaded_the_way_the_hud_asks(self):
        render2d = (ROOT / "staging/ww3d2/render2d.cpp").read_text(encoding="latin-1")
        self.assertIn("Get_Texture( filename, TextureClass::MIP_LEVELS_1 )", render2d)
        text = RUNTIME.read_text()
        body = text[text.index("static void Warm_Objective_Markers("):]
        body = body[:body.index("\n}\n")]
        self.assertIn("Get_Texture(name, TextureClass::MIP_LEVELS_1)", body)
        self.assertIn("texture->Init();", body)
        self.assertEqual(text.count("\n\tWarm_Objective_Markers(label, archive);\n"), 1)


if __name__ == "__main__":
    unittest.main()
