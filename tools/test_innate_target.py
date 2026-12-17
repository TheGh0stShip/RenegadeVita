"""Run the original and staged soldier target callbacks against identical events."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def callbacks(source):
    start = source.find("static bool Is_Live_Innate_Target(")
    if start < 0:
        start = source.index("void SoldierObserverClass::Damaged(")
    damage = source[start:source.index("void SoldierObserverClass::Sound_Heard(")]
    sight = source[source.index("void SoldierObserverClass::Enemy_Seen("):]
    sight = sight[:sight.index("void", sight.index("\n}"))]
    attack = source.split("void\tSoldierObserverClass::State_Act_Attack(", 1)[1]
    guard = attack[attack.index("PhysicalGameObj* enemy ="):attack.index("Vector3 enemy_pos;")]
    state = source[source.index("bool SoldierObserverClass::Set_State("):
                   source.index("void SoldierObserverClass::Notify_Neighbors_Sound(")]
    think = source[source.index("void SoldierObserverClass::Think("):]
    think = think[:think.index("//\tAllow this unit to start a conversation")] + "\n}\n"
    return (damage + sight + state + think +
            "\nvoid SoldierObserverClass::attack() {\n" + guard + "\n++issued;\n}\n")


class InnateTargetTests(unittest.TestCase):
    def test_events(self):
        original = ROOT / "upstream/CnC_Renegade/Code/Combat/soldierobserver.cpp"
        fixture = (ROOT / "tools/innate_target_test.cpp").read_text()
        with tempfile.TemporaryDirectory() as directory:
            # Canonical checks may run before staging. Apply just this change
            # in isolation so an old staged tree cannot mask a regression.
            staged = Path(directory) / original.name
            patch = ROOT / "port/patches/combat-a35-innate-live-target.patch"
            subprocess.run(["patch", "--batch", "--fuzz=0", "-o", str(staged),
                            str(original), str(patch)], check=True, cwd=directory)
            binary = Path(directory) / "observer"
            for path, fixed in [(original, 0), (staged, 1)]:
                with self.subTest(path=path):
                    script = callbacks(path.read_text(encoding="latin1"))
                    program = fixture.replace("// OBSERVER_CALLBACKS", script)
                    subprocess.run(["g++", "-std=c++17", "-O1", "-fno-omit-frame-pointer",
                                    "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                                    "-no-pie", f"-DFIXED={fixed}", "-x", "c++", "-", "-o", str(binary)],
                                   check=True, input=program, text=True)
                    subprocess.run([binary], check=True)
