"""Exercise actual campaign callbacks and action updates before and after staging."""
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def section(source, start, end):
    i = source.index(start)
    return source[i:source.index(end, i + len(start))]


def program(fixed):
    root = ROOT / ("staging" if fixed else "upstream/CnC_Renegade/Code")

    def read(folder, name):
        return (root / (folder.lower() if fixed else folder) / name).read_text(encoding="latin1")

    action = read("Combat", "action.cpp")
    soldier = read("Combat", "soldierobserver.cpp")
    m02 = read("Scripts", "Mission02.cpp")
    mission = m02.split("DECLARE_SCRIPT (M02_Nod_Soldier,", 1)[1]
    tank = read("Scripts", "mission08.cpp").split("DECLARE_SCRIPT(M08_PetraA25_Tank,", 1)[1]
    attack = action.split("class\tAttackActionCodeClass : public GotoActionCodeClass", 1)[1]
    goto = action.split("class\tGotoActionCodeClass : public BaseActionCodeClass", 1)[1]
    movement = (section(goto, "bool Modify_Movement(", "virtual\tbool\tIs_Busy(")
                if fixed else "void Modify_Parameters(const Params&,bool,bool) {}")
    code = (ROOT / "tools/squad_movement_test.cpp").read_text()
    for marker, body in {
        "MOVEMENT": movement,
        "ATTACK": section(attack, "virtual\tvoid\tModify_Parameters(", "virtual\tActResult\tAct("),
        "STEP": section(goto, "if ( UseMoveObject )", "#if 0"),
        "SCRIPT": section(mission, "void Created (GameObject *obj)", "void Timer_Expired"),
        "SPAWN": section(m02, "bool Use_Spawners (int area_id)", "void Custom ("),
        "TANK": section(tank, "void Enemy_Seen(", "void Killed ("),
        "COVER": section(read("Combat", "cover.cpp"), "CoverEntryClass * CoverManager::Request_Cover(",
                         "bool\tCoverManager::Is_Cover_Safe("),
        "RELEASE": section(soldier, "void\tSoldierObserverClass::Release_Cover_Position(", "/*"),
        "KILLED": section(soldier, "void SoldierObserverClass::Killed(", "\n}") + "\n}",
        "COMPLETE": section(soldier, "void SoldierObserverClass::Action_Complete(", "\n}") + "\n}",
    }.items():
        code = code.replace("// " + marker, body)
    return code


class SquadMovementTests(unittest.TestCase):
    def test_squad_orders(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "squad"
            for fixed in (0, 1):
                with self.subTest(fixed=fixed):
                    subprocess.run(["g++", "-std=c++17", "-O1", "-no-pie",
                                    "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                                    f"-DFIXED={fixed}", "-x", "c++", "-", "-o", str(out)],
                                   input=program(fixed), text=True, check=True)
                    subprocess.run([out], check=True)

    def test_home_slot(self):
        for name in ("Mission02.cpp", "MissionDemo.cpp"):
            src = (ROOT / "staging/scripts" / name).read_text(encoding="latin1")
            self.assertRegex(src, r"SAVE_VARIABLE\s*\(\s*my_home_point, 1\)")
            self.assertIn("my_home_point = Commands->Get_Position(obj);", src)
            self.assertNotIn("Vector3 my_home_point =", src)
