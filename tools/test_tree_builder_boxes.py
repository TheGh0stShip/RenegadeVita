"""Collision trees built from the extents of each triangle are the original trees."""
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUILDER = ROOT / "staging/ww3d2/aabtreebuilder.cpp"


def run(folder, text=None):
    command = ["c++", "-std=gnu++17", "-O2", "-w", "-fpermissive", "-fno-strict-aliasing", "-fshort-wchar",
               "-ffunction-sections", "-fdata-sections", "-DNDEBUG=1", "-D_UNIX=1", "-DRENEGADE_VITA_PORT=1",
               "-include", str(ROOT / "port/compatibility/include/msvc_compat.h")]
    if text is not None:
        (Path(folder) / "aabtreebuilder.cpp").write_text(text, encoding="latin-1")
        command += ["-I", folder]
    for relative in ("port/compatibility/include", "staging/ww3d2", "staging/wwmath", "staging/wwlib",
                     "staging/wwdebug", "upstream/CnC_Renegade/Code/wwdebug"):
        command += ["-I", str(ROOT / relative)]
    program = Path(folder) / "test"
    command += [str(ROOT / "tools/host_tree_builder_identity_test.cpp"), "-Wl,--gc-sections", "-o", str(program)]
    subprocess.run(command, cwd=ROOT, check=True)
    return subprocess.run([str(program)], capture_output=True, text=True, timeout=300)


class TreeBuilderBoxesTests(unittest.TestCase):
    def test_trees_are_the_original_ones(self):
        with tempfile.TemporaryDirectory(prefix="renegade-tree-") as folder:
            result = run(folder)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("trees identical", result.stdout)

    def test_wrong_trees_are_noticed(self):
        text = BUILDER.read_text(encoding="latin-1")
        for right, wrong in (("[axis] - dist < -COINCIDENCE_EPSILON);", "[axis] - dist < 0.0f);"),
                             ("if (box.Max.Z > high.Z)", "if (box.Max.Z > high.X)"),
                             ("point.Y - point.Y == 0.0f && ", ""),
                             ("Plane_Random() % polycount", "rand() % polycount"),
                             ("switch(Plane_Random() % 3)", "switch(rand() % 3)"),
                             ("\tPlaneRandom = 1;\n", "\tPlaneRandom = rand();\n")):
            self.assertEqual(text.count(right), 1, right)
            with tempfile.TemporaryDirectory(prefix="renegade-tree-") as folder:
                result = run(folder, text.replace(right, wrong))
            self.assertNotEqual(result.returncode, 0, right)


if __name__ == "__main__":
    unittest.main()
