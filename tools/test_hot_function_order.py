"""The order list for the linker: which functions, in which order."""
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOL = Path(__file__).resolve().with_name("hot_function_order.py")
MAP = """Linker script and memory map
 .text._Z3hotj  0x81000100       0x40 game.o
 .text.unlikely._Z4coldv
                0x81000200       0x80 game.o
 .text._Z6helperv.part.0
                0x81000300       0x20 game.o
 .text._Z4mainv 0x81000400      0x900 game.o
 .text._Z5neverv
                0x81000d00       0x40 game.o
 .text          0x81000e00       0x40 lib.a(memcpy.o)
"""
COUNTS = """events: Ir
fn=(1) main()
1 100
cfn=(2) hot(unsigned long)
calls=50 3
2 5000
cfn=(4) far()
calls=1 3
2 7
fn=(2)
3 5000
cfn=(3) helper() [clone .part.0]
calls=50 9
4 900
fn=(3)
9 900
fn=(4)
9 7
"""


class HotFunctionOrder(unittest.TestCase):
    def test_order(self):
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder)
            (folder / "map").write_text(MAP)
            (folder / "counts").write_text(COUNTS)
            (folder / "extra").write_text("# library\n*lib.a:memcpy.o\nsinf\n")
            done = subprocess.run([sys.executable, TOOL, "--map", folder / "map", "--extra", folder / "extra",
                                   "--output", folder / "out", folder / "counts"],
                                  capture_output=True, text=True, check=True)
            text = (folder / "out").read_text()
        at = [text.index(name) for name in ("_Z4mainv ", "_Z3hotj ", "_Z6helperv ", "*lib.a:memcpy.o(", ".text.sinf ")]
        self.assertEqual(at, sorted(at))
        self.assertNotIn("_Z5neverv", text)
        self.assertNotIn("_Z4coldv", text)
        self.assertIn("3 counted functions, 2400 bytes", done.stdout)
        self.assertIn("far()", done.stdout)

    def test_stored_list_is_whole_and_holds_every_extra_entry(self):
        text = re.sub(r"/\*.*?\*/\n", "", (TOOL.parents[1] / "cmake/hot_functions.ld").read_text(), flags=re.S)
        lines = text.splitlines()
        self.assertEqual((lines[0], lines[-1]), (".text : {", "}"))
        entries = []
        for line in lines[1:-1]:
            function = re.fullmatch(r"  \*\(\.text\.(\S+) \.text\.\*\.(\S+) \.text\.(\S+)\.\*\)", line)
            library = re.fullmatch(r"  (\*lib\w+\.a:\w+(?:-\w+)?\.o)\(\.text \.text\.\*\)", line)
            self.assertTrue(function or library, line)
            if function:
                self.assertEqual(len(set(function.groups())), 1, line)
            entries.append((function or library)[1])
        self.assertEqual(len(entries), len(set(entries)))
        extra = [line.split("#")[0].strip() for line in (TOOL.with_name("hot_function_extra.txt")).read_text().splitlines()]
        self.assertEqual([name for name in extra if name and name not in entries], [])
        self.assertGreater(len(entries), len([name for name in extra if name]) + 1000)


if __name__ == "__main__":
    unittest.main()
