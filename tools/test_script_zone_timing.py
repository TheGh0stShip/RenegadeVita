"""Exercise the staged zone fallback with real WWMath intersections and varying frame times."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

from tools.test_nearest_first_ray import MATHS, ROOT, STAGE, compile_into, read


class ScriptZoneTimingTests(unittest.TestCase):
    def test_travel_and_consecutive_samples_use_their_own_intervals(self):
        combat = read("combat/combat.cpp")
        start = combat.index("CombatManager::Think()")
        self.assertLess(combat.index("GameObjManager::Think();", start),
                        combat.index("COMBAT_SCENE->Update(", start))
        ticks = re.search(r"^#define\s+TICKS_PER_SECOND\s+(\d+)", read("combat/timemgr.h"), re.M)
        self.assertEqual(ticks[1], "1000")
        header = read("combat/scriptzone.h")
        fields = header[header.index("enum { SWEEP_SAMPLE_COUNT"):].split("\n};", 1)[0]
        source = read("combat/scriptzone.cpp")
        begin = source.index("bool\tScriptZoneGameObj::Update_Sweep_Sample(")
        method = source[begin:source.index("\n}", begin) + 2]
        with tempfile.TemporaryDirectory(prefix="renegade-zone-timing-") as directory:
            target = Path(directory)
            (target / "zone_fields.inc").write_text(fields, encoding="latin-1")
            (target / "zone_method.inc").write_text(method, encoding="latin-1")
            compile_into(target, target / "zone", ROOT / "tools/script_zone_timing_test.cpp",
                         *(STAGE / "wwmath" / (name + ".cpp") for name in (*MATHS, "colmathobbox")),
                         "-Wl,--gc-sections", "-fno-omit-frame-pointer",
                         "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie")
            result = subprocess.run([target / "zone"], check=False, cwd=target,
                                    text=True, capture_output=True, timeout=20)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("PASS", result.stdout)


if __name__ == "__main__":
    unittest.main()
