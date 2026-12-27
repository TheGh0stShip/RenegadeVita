"""The protected value store: same values, no re-keying while playing alone.

Compiles the staged data safe with a clock that the test moves.
"""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / "staging"

CLOCK = """#pragma once
#define TIMEGETTIME SystemTime.Get
struct TestClock { unsigned now = 1000000; unsigned Get() { return now; } };
inline TestClock SystemTime;
"""


class DataSafeSoloTests(unittest.TestCase):
    def test_values_and_guarding(self):
        with tempfile.TemporaryDirectory(prefix="renegade-datasafe-") as folder:
            folder = Path(folder)
            # Copies, so that the test clock is found before the original one.
            for name in ("datasafe.cpp", "datasafe.h"):
                (folder / name).write_bytes((STAGE / "commando" / name).read_bytes())
            (folder / "systimer.h").write_text(CLOCK)
            binary = folder / "datasafe"
            includes = [folder, ROOT / "port/compatibility/include", ROOT / "port/platform"] + [
                STAGE / name for name in ("combat", "wwlib", "wwmath", "wwdebug", "commando", "wwsaveload")]
            subprocess.run(["g++", "-std=c++17", "-O1", "-g", "-w", "-fpermissive", "-fno-strict-aliasing",
                            "-fsanitize=address", "-D_UNIX=1", "-DRENEGADE_VITA_PORT=1",
                            "-DRENEGADE_HOST_ABI_TEST=1", "-DNDEBUG=1",  # 32-bit words, as on the console
                            "-include", str(ROOT / "port/compatibility/include/msvc_compat.h"),
                            *(flag for path in includes for flag in ("-I", str(path))),
                            str(ROOT / "tools/host_datasafe_solo_test.cpp"), str(folder / "datasafe.cpp"),
                            str(STAGE / "combat/crandom.cpp"), str(STAGE / "wwlib/random.cpp"),
                            str(STAGE / "combat/gametype.cpp"),
                            str(ROOT / "port/platform/renegade_optional_services.cpp"),
                            "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], capture_output=True, text=True, timeout=300)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("datasafe solo PASS", result.stdout)


if __name__ == "__main__":
    unittest.main()
