"""An oriented box against an aligned one: a gap along a face axis is found first, with the same answer."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "staging/wwmath/colmathobbobb.cpp"


def build_and_run(directory, source):
    directory = Path(directory)
    (directory / "colmathobbobb.cpp").write_text(source, encoding="latin-1")
    executable = directory / "test"
    command = ["c++", "-std=gnu++17", "-O2", "-fpermissive", "-w", "-ffunction-sections", "-fdata-sections",
               "-DNDEBUG=1", "-D_UNIX=1", "-DRENEGADE_HOST_ABI_TEST=1", "-DRENEGADE_VITA_PORT=1",
               "-include", str(ROOT / "port/compatibility/include/msvc_compat.h")]
    for relative in ("port/compatibility/include", "staging/wwmath", "staging/wwlib", "staging/wwsaveload",
                     "upstream/CnC_Renegade/Code/wwdebug"):
        command += ["-I", str(ROOT / relative)]
    command += [str(ROOT / "tools/box_face_axes_test.cpp"), str(directory / "colmathobbobb.cpp"),
                str(ROOT / "staging/wwmath/matrix3.cpp"), str(ROOT / "staging/wwmath/wwmath.cpp"),
                "-Wl,--gc-sections", "-o", str(executable)]
    subprocess.run(command, cwd=ROOT, check=True)
    return subprocess.run([str(executable)], cwd=directory, capture_output=True, text=True)


class BoxFaceAxesTests(unittest.TestCase):
    def test_answers_are_the_original_ones(self):
        with tempfile.TemporaryDirectory(prefix="renegade-box-axes-") as directory:
            result = build_and_run(directory, SOURCE.read_text(encoding="latin-1"))
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("PASS", result.stdout)

    def test_wrong_bounds_are_detected(self):
        source = SOURCE.read_text(encoding="latin-1")
        for old, new in (
                ("WWMath::Fabs(extent.Y*basis[0][1])", "extent.Y*basis[0][1]"),
                ("WWMath::Fabs(extent.Z*basis[1][2])", "WWMath::Fabs(extent.Z*basis[2][1])"),
                ("(WWMath::Fabs(dz) > rz + other.Z)", "(WWMath::Fabs(dz) >= rz + other.Z)"),
                ("if ((other.X > 0.0f) && (WWMath::Fabs(dx)", "if ((WWMath::Fabs(dx)"),
                ("WWMath::Fabs(other.Y*basis[1][i])", "WWMath::Fabs(other.Y*basis[i][1])"),
                ("dz*basis[2][i];", "dz*basis[i][2];"),
                ("if ((extent[i] > 0.0f) && (WWMath::Fabs(u)", "if ((WWMath::Fabs(u)"),
                ("(WWMath::Fabs(u) > extent[i] + reach)", "(WWMath::Fabs(u) >= extent[i] + reach)"),
                ("if (!(sum - sum == 0.0f)) return FACES_UNKNOWN;", ""),
                ("context.AB[i][j] = box0.Basis[j][i];", "context.AB[i][j] = box0.Basis[i][j];"),
                ("context.AB[i][j] = box1.Basis[i][j];", "context.AB[i][j] = box1.Basis[j][i];"),
                ("	return FACES_NO_GAP;\n}", "	return FACES_GAP;\n}")):
            with self.subTest(new=new), tempfile.TemporaryDirectory(prefix="renegade-box-axes-") as directory:
                self.assertEqual(source.count(old), 1)
                self.assertNotEqual(build_and_run(directory, source.replace(old, new)).returncode, 0)


if __name__ == "__main__":
    unittest.main()
