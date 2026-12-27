"""What the loading screen prepares leaves the game's random numbers alone."""
import os
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

MAIN = r"""
#include "a35_game_random.h"
#undef NDEBUG
#include <cassert>

int main()
{
	int plain[8];
	srand(7U);
	for (int &value : plain) value = rand();
	srand(7U);
	for (int index = 0; index < 8; ++index) {
		{
			const A35KeepGameRandom keep;
			for (int draws = 0; draws < index * 50; ++draws) rand();
			const A35KeepGameRandom again;
			rand();
		}
		assert(rand() == plain[index]);
	}
}
"""


class GameRandomTests(unittest.TestCase):
    def test_sequence_goes_on_where_it_was(self):
        with tempfile.TemporaryDirectory(prefix="game-random-") as folder:
            source = Path(folder) / "test.cpp"
            source.write_text(MAIN)
            subprocess.run(["g++", "-std=c++17", "-g", "-UNDEBUG", "-fsanitize=address,undefined", "-Wall", "-Wextra",
                            "-Werror", "-I" + str(ROOT / "port/platform"), str(source), "-o", folder + "/test"],
                           check=True)
            subprocess.run([folder + "/test"], check=True)

    def test_console_state_is_the_one_rand_uses(self):
        """In the object code: the guard must ask __getreent for the state, as rand() does."""
        sdk = Path(os.environ.get("VITASDK", ROOT / "vitasdk")) / "bin"
        if not (sdk / "arm-vita-eabi-g++").is_file():
            self.skipTest("the console's compiler is not available")
        with tempfile.TemporaryDirectory(prefix="game-random-") as folder:
            source, built = Path(folder) / "g.cpp", Path(folder) / "g.o"
            source.write_text('#include "a35_game_random.h"\nvoid steps();\n'
                              "void prepare() { const A35KeepGameRandom keep; steps(); }\n")
            subprocess.run([str(sdk / "arm-vita-eabi-g++"), "-O2", "-mcpu=cortex-a9", "-Wall", "-Werror",
                            "-I" + str(ROOT / "port/platform"), "-c", str(source), "-o", str(built)], check=True)

            def state(file):
                code = subprocess.run([str(sdk / "arm-vita-eabi-objdump"), "-dr", str(file)], check=True,
                                      capture_output=True, text=True).stdout
                return "__getreent" in code, "_impure_ptr" in code, re.search(r"strd\s.*\[r\d+, #(\d+)\]", code).group(1)
            library = subprocess.run([str(sdk / "arm-vita-eabi-gcc"), "-mcpu=cortex-a9", "-mfpu=neon", "-mfloat-abi=hard",
                                      "-print-file-name=libc.a"], check=True, capture_output=True, text=True).stdout.strip()
            subprocess.run([str(sdk / "arm-vita-eabi-ar"), "x", library, "lib_a-rand.o"], check=True, cwd=folder)
            self.assertEqual(state(built), state(Path(folder) / "lib_a-rand.o"))

    def test_the_whole_preparation_runs_under_it(self):
        text = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        body = text[text.index("void Prepare_Original_Level_Loading_Resources(A31VitaLoadingPresenter &presenter,\n"):]
        body = body[:body.index("\n}\n")]
        keep = "\n\tconst A35KeepGameRandom keep_random;\n"
        self.assertEqual(body.count(keep), 1)
        self.assertLess(body.index(keep), body.index("Finish_Shared_Files(presenter);"))


if __name__ == "__main__":
    unittest.main()
