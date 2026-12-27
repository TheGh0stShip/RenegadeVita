"""The atomic flag around list nodes and strings keeps threads apart like the mutex."""
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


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


class ListLockTests(unittest.TestCase):
    def test_list_lock_holds_between_threads(self):
        with tempfile.TemporaryDirectory(prefix="renegade-lock-") as folder:
            result = run("host_list_lock_test.cpp", folder)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_a_lock_that_does_not_wait_is_noticed(self):
        header = ROOT / "port/compatibility/include/mutex.h"
        text = header.read_text()
        waiting = "!= 0) CriticalSection.Wait();"
        self.assertIn(waiting, text)
        with tempfile.TemporaryDirectory(prefix="renegade-lock-") as folder:
            result = run("host_list_lock_test.cpp", folder, ("mutex.h", text.replace(waiting, "!= 0) {}")))
        self.assertNotEqual(result.returncode, 0)


if __name__ == "__main__":
    unittest.main()
