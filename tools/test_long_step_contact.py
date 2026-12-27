"""Original character contact code at 60 fps and at Vita frame times.

Compiles Phys3Class::Apply_Move, Collide_Move, Clip_Move and Snap_To_Ground and
HumanPhysClass::Normal_Move twice, from the release source and from staging.
"""
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
FUNCTIONS = (("phys3.cpp", "bool Phys3Class::Collide_Move("), ("phys3.cpp", "bool Phys3Class::Apply_Move\n"),
             ("phys3.cpp", "void Phys3Class::Snap_To_Ground("), ("phys3.cpp", "void Phys3Class::Clip_Move("),
             ("humanphys.cpp", "bool HumanPhysClass::Normal_Move("))


def contact_code(folder):
    texts = {name: (folder / name).read_text(encoding="latin1").replace("\r\n", "\n")
             for name in ("phys3.cpp", "humanphys.cpp")}
    parts = re.findall(r"^(?:static )?const float\s+(?:STEP_HEIGHT|GROUND_\w+|WALL_\w+)\s*=.*$",
                       texts["phys3.cpp"], re.M)
    for name, signature in FUNCTIONS:
        start = texts[name].index("\n" + signature) + 1
        parts.append(texts[name][start:texts[name].index("\n}", start) + 3])
    # The release relied on Visual C++ 6 keeping a loop variable after its loop.
    return "\n".join(parts).replace("for (int j=0; j<contact_count; j++) {", "int j=0;\n\t\tfor (; j<contact_count; j++) {") + "\n"


def build(folder):
    folder = Path(folder)
    (folder / "release_phys3.inc").write_text(contact_code(ROOT / "upstream/CnC_Renegade/Code/wwphys"))
    (folder / "port_phys3.inc").write_text(contact_code(ROOT / "staging/wwphys"))
    (folder / "scenarios.inc").write_text((ROOT / "tools/host_long_step_contact_scenarios.inc").read_text())
    binary = folder / "long-step-contact"
    subprocess.run(["c++", "-std=c++17", "-O2", "-g", "-fpermissive", "-w", "-fsanitize=address,undefined",
                    "-fno-sanitize-recover=all", "-I", str(folder),
                    str(ROOT / "tools/host_long_step_contact_test.cpp"), "-o", str(binary)], check=True)
    return binary


class LongStepContactTests(unittest.TestCase):
    def test_contacts_at_vita_frame_times(self):
        with tempfile.TemporaryDirectory(prefix="renegade-long-step-") as folder:
            result = subprocess.run([str(build(folder))], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("long-step contact PASS", result.stdout)


if __name__ == "__main__":
    if sys.argv[1:] == ["report"]:
        with tempfile.TemporaryDirectory(prefix="renegade-long-step-") as folder:
            subprocess.run([str(build(folder)), "report"], check=True)
    else:
        unittest.main()
