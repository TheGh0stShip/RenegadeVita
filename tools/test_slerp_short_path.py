"""The short path of the bone interpolation gives the bits of the original one."""
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
QUATERNIONS = ROOT / "staging/wwmath/quat.cpp"


def run(source, folder, changed=None):
    command = ["c++", "-std=gnu++17", "-O2", "-w", "-fno-strict-aliasing", "-fshort-wchar", "-pthread",
               "-DNDEBUG=1", "-D_UNIX=1", "-DRENEGADE_VITA_PORT=1",
               "-include", str(ROOT / "port/compatibility/include/msvc_compat.h")]
    if changed is not None:
        name, text = changed
        (Path(folder) / name).write_text(text, encoding="latin-1")
        command += ["-I", folder]
    for relative in ("port/compatibility/include", "staging/wwmath", "staging/wwlib", "staging/wwdebug",
                     "upstream/CnC_Renegade/Code/wwdebug"):
        command += ["-I", str(ROOT / relative)]
    program = Path(folder) / "test"
    subprocess.run(command + [str(ROOT / "tools" / source), "-o", str(program)], cwd=ROOT, check=True)
    return subprocess.run([str(program)], capture_output=True, text=True, timeout=300)


class SlerpShortPathTests(unittest.TestCase):
    def test_slerp_gives_the_same_bits(self):
        with tempfile.TemporaryDirectory(prefix="renegade-slerp-") as folder:
            result = run("host_slerp_identity_test.cpp", folder)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("slerp identical", result.stdout)

    def test_a_wrong_slerp_is_noticed(self):
        text = QUATERNIONS.read_text(encoding="latin-1")
        for right, wrong in (("return 2.0f * (df + w);", "return 2.0f * (s + w);"),
                             ("0x3f79999aU", "0x3f79999bU"),
                             ("frac * _FastSinTable[idx+1];", "frac * _FastSinTable[idx];")):
            self.assertIn(right, text)
            with tempfile.TemporaryDirectory(prefix="renegade-slerp-") as folder:
                result = run("host_slerp_identity_test.cpp", folder, ("quat.cpp", text.replace(right, wrong)))
            self.assertEqual(result.returncode, 1, right)


if __name__ == "__main__":
    unittest.main()
