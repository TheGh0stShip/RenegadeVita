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
    def test_zoom_drag_and_recenter_respect_texture_edges(self):
        control = (ROOT / "staging/wwui/mapctrl.cpp").read_text("latin1")
        methods = "\n".join(method(control, "void\nMapCtrlClass::" + name)
                            for name in ("Clamp_Scroll_Pos", "Center_View_About_Marker",
                                         "On_Frame_Update", "On_Mouse_Move"))
        zoom_rate = next(line for line in control.splitlines() if line.startswith("static const float ZOOM_RATE"))
        with tempfile.TemporaryDirectory(prefix="eva-viewport-") as folder:
            source = Path(folder) / "viewport.cpp"
            exe = Path(folder) / "viewport"
            source.write_text(r"""
#include <algorithm>
#include <cassert>
#include <cmath>
struct Vector2 {
    float X, Y;
    Vector2 operator-(Vector2 v) const { return {X-v.X, Y-v.Y}; }
    Vector2 operator*(float f) const { return {X*f, Y*f}; }
};
struct MapMarkerClass { Vector2 Get_Position() const { return {300, 225}; } };
struct DialogMgrClass { static int Get_Frame_Time() { return 125; } };
struct WWMath { static float Clamp(float v, float a, float b) { return std::clamp(v, a, b); } };
#define ADVISE_NOTIFY(expr) ((void)0)
struct MapCtrlClass {
    struct { float Width() {return 600;} float Height() {return 300;} } Rect;
    MapMarkerClass MarkerList[1];
    Vector2 MapSize{600,450}, MapCenterPoint{300,225}, MapScale{1,1}, ScrollPos{};
    Vector2 InitialScrollPos{}, InitialMousePos{};
    bool HasFocus = true, IsDragging = true, IsZoomingIn = false, IsZoomingOut = false;
    float Zoom = 1;
    int paints = 0;
    void Set_Dirty() { ++paints; }
    int Marker_From_Pos(Vector2) { return -1; }
    void Clamp_Scroll_Pos();
    void Center_View_About_Marker(int);
    void On_Frame_Update();
    void On_Mouse_Move(const Vector2 &);
    void check(float x, float y) {
        assert(std::abs(ScrollPos.X - x) < 0.001f && std::abs(ScrollPos.Y - y) < 0.001f);
    }
};
""" + zoom_rate + "\n" + methods + r"""
int main() {
    MapCtrlClass m;
    m.Center_View_About_Marker(0);
    m.check(0,-75);
    m.IsZoomingIn = true;
    m.On_Frame_Update();
    m.On_Frame_Update();
    m.On_Frame_Update();
    assert(m.Zoom == 1.5f);
    m.Center_View_About_Marker(0);
    m.check(100,-125);
    m.On_Mouse_Move({45,-90});
    m.check(-30,60);
    m.On_Mouse_Move({5000,-5000});
    m.check(-100,125);
    m.IsZoomingIn = false;
    m.IsZoomingOut = true;
    m.On_Frame_Update();
    m.check(-60,105);
    m.On_Frame_Update();
    m.check(0,75);
    m.On_Frame_Update();
    m.check(0,25);
    m.On_Frame_Update();
    m.check(0,0);
    assert(m.Zoom == 0.5f && m.paints == 11);
    m.On_Mouse_Move({-5000,5000});
    m.check(0,0);
}
""")
            subprocess.run(["g++", "-std=c++17", "-O1", "-g", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-no-pie", str(source), "-o", str(exe)],
                           check=True, timeout=60)
            subprocess.run([str(exe)], check=True, timeout=10)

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
