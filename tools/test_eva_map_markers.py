"""Exercise the staged EVA callbacks without a game, map, renderer or retail data."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def method(source, signature):
    """Extract a full out-of-line method with its return type and outer braces."""
    start = source.index(signature)
    return source[start:source.index("\n}\n", start) + 3]


class EvaMapMarkers(unittest.TestCase):
    def test_current_marker_leads_the_original_objectives_list(self):
        stage = ROOT / "staging"
        ctrl = (stage / "wwui/listctrl.cpp").read_text("latin1")
        tab = (stage / "commando/dlgevaobjectivestab.cpp").read_text("latin1")
        body = "\n".join((method(ctrl, "void\nListCtrlClass::Sort ("),
                          method(ctrl, "void\nListCtrlClass::Quick_Sort\n"),
                          method(tab, "int CALLBACK\nEvaObjectivesTabClass::ListSortCallback")))
        with tempfile.TemporaryDirectory(prefix="eva-rows-") as folder:
            work = Path(folder)
            (work / "eva_sort.inc").write_text(body)
            subprocess.run([
                "g++", "-std=c++17", "-O1", "-g", "-fshort-wchar", "-fshort-enums",
                "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie",
                "-I", folder, str(ROOT / "tools/host_eva_objective_list_test.cpp"),
                "-o", str(work / "eva-sort"),
            ], check=True, timeout=90)
            subprocess.run([str(work / "eva-sort")], check=True, timeout=10)

    def test_original_callbacks_with_recording_controls(self):
        stage = ROOT / "staging"
        header = (stage / "commando/dlgevamaptab.h").read_text(encoding="latin1")
        tab = (stage / "commando/dlgevamaptab.cpp").read_text(encoding="latin1")
        control = (stage / "wwui/mapctrl.cpp").read_text(encoding="latin1")
        body = "\n".join((
            header[header.index("class EvaMapTabClass :"):header.index("\n};") + 3],
            method((stage / "combat/objectives.cpp").read_text("latin1"), "Vector3\tObjective::Get_Position("),
            method(control, "int\nMapCtrlClass::Add_Marker"),
            method(control, "uint32\nMapCtrlClass::Get_Marker_Data"),
            method(control, "void\nMapCtrlClass::Set_Marker_Data"),
            method(tab, "void\nEvaMapTabClass::On_Init_Dialog"),
            method(tab, "void\nEvaMapTabClass::On_MapCtrl_Marker_Hilighted"),
        ))
        with tempfile.TemporaryDirectory(prefix="eva-map-") as folder:
            directory = Path(folder)
            (directory / "eva_callbacks.inc").write_text(body)
            binary = directory / "eva-test"
            compiled = subprocess.run([
                "g++", "-std=c++17", "-O1", "-g", "-fshort-wchar", "-fshort-enums",
                "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                "-fno-omit-frame-pointer", "-fno-pie", "-no-pie", "-I", folder,
                str(ROOT / "tools/host_eva_map_marker_test.cpp"), "-o", str(binary),
            ], capture_output=True, text=True, timeout=90)
            self.assertEqual(compiled.returncode, 0, compiled.stdout + compiled.stderr)
            result = subprocess.run([str(binary)], capture_output=True, text=True, timeout=10)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("EVA marker callbacks PASS", result.stdout)


if __name__ == "__main__":
    unittest.main()
