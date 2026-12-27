"""Dirty bits that every client already holds are not written again; all clients see the same bits."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "staging/wwnet/networkobject.cpp"


def build_and_run(directory, source):
    directory = Path(directory)
    (directory / "networkobject.cpp").write_text(source, encoding="latin-1")
    executable = directory / "test"
    command = ["c++", "-std=gnu++17", "-O1", "-fpermissive", "-w", "-ffunction-sections", "-fdata-sections",
               "-DNDEBUG=1", "-D_UNIX=1", "-DRENEGADE_HOST_ABI_TEST=1", "-DRENEGADE_VITA_PORT=1",
               "-include", str(ROOT / "port/compatibility/include/msvc_compat.h")]
    for relative in ("port/platform", "port/compatibility/include", "staging/wwnet", "staging/wwmath",
                     "staging/wwlib", "staging/wwsaveload", "staging/wwbitpack",
                     "upstream/CnC_Renegade/Code/wwutil", "upstream/CnC_Renegade/Code/wwdebug"):
        command += ["-I", str(ROOT / relative)]
    command += [str(ROOT / "tools/known_dirty_bits_test.cpp"), str(directory / "networkobject.cpp"),
                "-Wl,--gc-sections", "-o", str(executable)]
    subprocess.run(command, cwd=ROOT, check=True)
    return subprocess.run([str(executable)], cwd=directory, capture_output=True, text=True)


class KnownDirtyBitsTests(unittest.TestCase):
    def test_every_client_holds_the_original_bits(self):
        with tempfile.TemporaryDirectory(prefix="renegade-dirty-bits-") as directory:
            result = build_and_run(directory, SOURCE.read_text(encoding="latin-1"))
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("PASS", result.stdout)

    def test_a_forgotten_writer_is_detected(self):
        source = SOURCE.read_text(encoding="latin-1")
        for old, new in (
                ("if (client_id != 0) KnownDirtyBits &= bits;", ""),
                ("if (client_id != 0) KnownDirtyBits &= (~dirty_bit);", ""),
                ("	KnownDirtyBits = 0;\n", ""),
                ("(KnownDirtyBits & dirty_bit) == dirty_bit", "(KnownDirtyBits & dirty_bit) != 0"),
                ("	} else {\n		KnownDirtyBits &= (~dirty_bit);\n	}", "	}")):
            with self.subTest(old=old), tempfile.TemporaryDirectory(prefix="renegade-dirty-bits-") as directory:
                self.assertEqual(source.count(old), 1)
                self.assertNotEqual(build_and_run(directory, source.replace(old, new)).returncode, 0)

    def test_no_other_code_writes_the_bits(self):
        writers = [path.relative_to(ROOT / "staging").as_posix()
                   for folder in ("wwnet", "commando", "combat")
                   for path in sorted((ROOT / "staging" / folder).glob("*.*"))
                   if "ClientStatus[" in path.read_text(encoding="latin-1")]
        self.assertEqual(writers, ["wwnet/networkobject.cpp", "wwnet/networkobject.h"])
        header = (ROOT / "staging/wwnet/networkobject.h").read_text(encoding="latin-1")
        for line in header.splitlines():
            if "ClientStatus[" in line and "BYTE" not in line:
                self.assertIn("return", line)


if __name__ == "__main__":
    unittest.main()
