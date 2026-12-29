"""Exercise the staged clamped grid queries against an independent floor oracle."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

if __package__:
    from .test_grid_used_cells import ROOT, STAGE, build_library, compile_flags, includes, read
else:
    from test_grid_used_cells import ROOT, STAGE, build_library, compile_flags, includes, read


def run_case(directory, flags, library, header, benchmark=False):
    directory = Path(directory)
    # Both translation units must see the same header, including for mutations.
    shutil.copyfile(STAGE / "wwmath/gridcull.cpp", directory / "gridcull.cpp")
    (directory / "gridcull.h").write_text(header, encoding="latin-1")
    exe = directory / "volume"
    subprocess.run([*compile_flags(flags), *includes(directory),
                    str(ROOT / "tools/grid_volume_test.cpp"), str(directory / "gridcull.cpp"),
                    *library, "-Wl,--gc-sections", "-o", str(exe), "-lpthread"],
                   cwd=ROOT, check=True)
    return subprocess.run([str(exe)] + (["bench"] if benchmark else []), capture_output=True, text=True)


class GridVolumeTests(unittest.TestCase):
    def test_bounds_and_placement(self):
        flags = ("-g", "-fno-fast-math", "-ffp-contract=off", "-no-pie",
                 "-fsanitize=address,undefined,float-cast-overflow", "-fno-sanitize-recover=all")
        with tempfile.TemporaryDirectory(prefix="renegade-volume-") as directory:
            result = run_case(directory, flags, build_library(directory, flags), read("wwmath/gridcull.h"))
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("grid volume PASS", result.stdout)

    def test_original_cost_and_wrong_conversions(self):
        flags = ("-O3", "-fno-fast-math", "-ffp-contract=off")
        header = read("wwmath/gridcull.h")
        with tempfile.TemporaryDirectory(prefix="renegade-volume-") as directory:
            library = build_library(directory, flags)
            result = run_case(directory, flags, library, header, benchmark=True)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("grid volume PASS", result.stdout)
            print(result.stdout, end="")
            for old, new in (
                    ("(grid_max[axis] - Origin[axis])", "(grid_min[axis] - Origin[axis])"),
                    ("return static_cast<int>(scaled);", "return static_cast<int>(scaled + 0.5f);"),
                    ("if (scaled >= 2147483648.0f) return INT32_MAX;", "if (scaled >= 2147483648.0f) return 0;")):
                with self.subTest(mutation=new):
                    self.assertEqual(header.count(old), 1)
                    bad = run_case(directory, flags, library, header.replace(old, new))
                    self.assertNotEqual(bad.returncode, 0)
                    self.assertIn("volume mismatch", bad.stderr)


if __name__ == "__main__":
    unittest.main()
