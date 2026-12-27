"""Swept boxes that already touch, in the release source and in the port.

The release code leaves the contact normal of such a sweep undefined.  Filling
unset locals with a pattern makes that visible on every run.
"""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
FLAGS = ["-std=c++17", "-O1", "-g", "-w", "-fpermissive", "-ftrivial-auto-var-init=pattern",
         "-ffunction-sections", "-Wl,--gc-sections", "-DNDEBUG=1", "-D_UNIX=1",
         "-DRENEGADE_HOST_ABI_TEST=1", "-DRENEGADE_VITA_PORT=1",
         "-include", str(ROOT / "port/compatibility/include/msvc_compat.h")]


class TouchingBoxSweepTests(unittest.TestCase):
    def test_every_contact_is_defined(self):
        with tempfile.TemporaryDirectory(prefix="renegade-touching-boxes-") as folder:
            folder = Path(folder)
            output = {}
            for name, source, mode in (("release", "upstream/CnC_Renegade/Code/WWMath", "write"),
                                       ("port", "staging/wwmath", "compare")):
                command = ["c++", *FLAGS]
                for relative in ("port/compatibility/include", "staging/wwmath", "staging/wwlib",
                                 "staging/wwdebug", "staging/wwsaveload"):
                    command += ["-I", str(ROOT / relative)]
                command += [str(ROOT / "tools/host_touching_box_sweep_test.cpp"),
                            str(ROOT / source / "colmathobbobb.cpp"), str(ROOT / source / "colmathaabox.cpp"),
                            "-o", str(folder / name)]
                subprocess.run(command, check=True)
                result = subprocess.run([str(folder / name), mode, str(folder / "release.bin")],
                                        capture_output=True, text=True)
                self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
                output[name] = result.stdout
            undefined = int(re.search(r"undefined results (\d+)", output["release"])[1])
            self.assertGreater(undefined, 10000)
            self.assertIn("touching box sweep PASS", output["port"])


if __name__ == "__main__":
    unittest.main()
