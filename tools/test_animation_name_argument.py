"""An animation named without its model gets the model of the object.

Compiles the staged Create_Animation_Name with the original string class. The
release source passes a string object to Format, which reads a char pointer.
"""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / "staging"

MAIN = r"""
#include <cstdio>
#include <cstring>
#include "wwstring.h"
FUNCTION
int main()
{
	const char *const cases[][3] = {
		{ "H_A_A0A0", "S_A_HUMAN", "S_A_HUMAN.H_A_A0A0" },
		{ "S_B_HUMAN.H_B_WALK", "S_A_HUMAN", "S_B_HUMAN.H_B_WALK" },
		{ "always\\anims\\H_A_J04C.w3d", "S_A_HUMAN", "S_A_HUMAN.H_A_J04C" } };
	int wrong = 0;
	for (auto &one : cases) {
		StringClass name;
		Create_Animation_Name(name, one[0], one[1]);
		if (strcmp(name.Peek_Buffer(), one[2])) { ++wrong; printf("%s: expected %s\n", one[0], one[2]); }
	}
	if (!wrong) puts("animation names PASS");
	return wrong;
}
"""


class AnimationNameTests(unittest.TestCase):
    def test_model_is_added(self):
        text = (STAGE / "combat/assets.cpp").read_text(encoding="latin-1").replace("\r\n", "\n")
        start = text.index("void Create_Animation_Name(")
        with tempfile.TemporaryDirectory(prefix="renegade-animation-name-") as folder:
            source = Path(folder) / "test.cpp"
            source.write_text(MAIN.replace("FUNCTION", text[start:text.index("\n}", start) + 3]), encoding="latin-1")
            includes = [ROOT / "port/compatibility/include"] + [STAGE / n for n in ("wwlib", "wwmath", "wwdebug")]
            subprocess.run(["g++", "-std=c++17", "-O1", "-g", "-w", "-fno-strict-aliasing", "-fsanitize=address",
                            "-D_UNIX=1", "-DRENEGADE_VITA_PORT=1", "-DNDEBUG=1", "-pthread",
                            "-include", str(ROOT / "port/compatibility/include/msvc_compat.h"),
                            *(flag for path in includes for flag in ("-I", str(path))),
                            str(source), str(STAGE / "wwlib/wwstring.cpp"), "-o", folder + "/test"], check=True)
            result = subprocess.run([folder + "/test"], capture_output=True, text=True, errors="replace")
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("animation names PASS", result.stdout)


if __name__ == "__main__":
    unittest.main()
