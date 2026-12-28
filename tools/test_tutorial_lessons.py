"""The tutorial's scripts, run as they are: a lesson cannot wait for ever, a
stuck player gets the hint again, and a normal run is the one of retail."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PROGRAM = "tools/host_tutorial_lesson_test.cpp"


def run(folder, *defines):
    executable = Path(folder) / ("port" if defines else "retail")
    command = ["c++", "-std=c++17", "-O0", "-g", "-fpermissive", "-fno-access-control", "-w",
               "-fsanitize=address,undefined", "-fno-sanitize-recover=all", *defines,
               "-include", str(ROOT / "port/compatibility/include/msvc_compat.h"),
               "-include", str(ROOT / "port/compatibility/include/renegade_script_call_defaults.h")]
    for relative in ("staging/scripts", "staging/wwmath", "staging/wwlib", "staging/combat",
                     "port/platform", "port/compatibility/include"):
        command += ["-I", str(ROOT / relative)]
    command.append(str(ROOT / PROGRAM))
    for source in ("scripts.cpp", "ScriptFactory.cpp", "ScriptRegistrar.cpp", "strtrim.cpp"):
        command.append(str(ROOT / "staging/scripts" / source))
    built = subprocess.run([*command, "-o", str(executable)], cwd=ROOT, capture_output=True, text=True)
    if built.returncode:
        raise AssertionError(built.stderr[-4000:])
    # The fixture keeps its scripts until the end.
    return subprocess.run([str(executable)], cwd=ROOT, capture_output=True, text=True,
                          env={"ASAN_OPTIONS": "detect_leaks=0", "PATH": "/usr/bin:/bin"})


class TutorialLessonTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory(prefix="tutorial-lessons-") as folder:
            cls.retail = run(folder)
            cls.port = run(folder, "-DRENEGADE_VITA_PORT=1")

    def test_no_step_waits_for_ever(self):
        self.assertEqual(self.port.returncode, 0, self.port.stderr)
        # Retail opens the gate only for a conversation that ended, and goes
        # on after Sydney's shot only when it hit.
        self.assertIn("gate ended=1 interrupted=0 silent=0 late=1", self.retail.stderr)
        self.assertIn("sydney hit=4 missed=0 late=4", self.retail.stderr)
        self.assertIn("gate ended=1 interrupted=1 silent=1 late=1", self.port.stderr)
        self.assertIn("sydney hit=4 missed=4 late=4 speeches=6 attacks=2", self.port.stderr)

    def test_normal_run_does_what_retail_does(self):
        # Every conversation, order, door, power-up and change of health.
        self.assertIn("attack 400007", self.retail.stdout)
        self.assertEqual(self.port.stdout, self.retail.stdout)

    def test_hints_follow_the_player(self):
        self.assertIn("lessons and saves PASS", self.port.stderr)

    def test_completed_objective_stays_closed_after_dialogue_and_reload(self):
        self.assertIn("final objective and reloads PASS", self.port.stderr)


if __name__ == "__main__":
    unittest.main()
