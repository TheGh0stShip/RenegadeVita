"""Original air steering code at 60 fps and at Vita frame times.

Compiles HumanPhysClass::Ballistic_Move twice, from the release source and from
staging.
"""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SIGNATURE = "bool HumanPhysClass::Ballistic_Move("


def air_code(folder):
    text = (folder / "humanphys.cpp").read_text(encoding="latin1").replace("\r\n", "\n")
    start = text.index("\n" + SIGNATURE) + 1
    constants = re.findall(r"^const float\s+AIR_\w+\s*=.*$", text, re.M)
    return "\n".join(constants) + "\nBODY\n" + text[start:text.index("\n}", start) + 3]


class AirSteeringTests(unittest.TestCase):
    def test_jump_distance_at_vita_frame_times(self):
        with tempfile.TemporaryDirectory(prefix="renegade-air-steering-") as folder:
            folder = Path(folder)
            (folder / "release_air.inc").write_text(air_code(ROOT / "upstream/CnC_Renegade/Code/wwphys"))
            (folder / "port_air.inc").write_text(air_code(ROOT / "staging/wwphys"))
            binary = folder / "air-steering"
            subprocess.run(["c++", "-std=c++17", "-O1", "-g", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-I", str(folder),
                            str(ROOT / "tools/host_air_steering_test.cpp"), "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("air steering PASS", result.stdout)


if __name__ == "__main__":
    unittest.main()
