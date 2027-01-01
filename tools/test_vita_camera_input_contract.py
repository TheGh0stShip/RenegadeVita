#!/usr/bin/env python3
from __future__ import annotations

import pathlib
import re
import subprocess
import tempfile
import textwrap
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[1]


class VitaCameraInputContractTests(unittest.TestCase):
    def test_stick_travel_in_busy_scenes_and_single_frame_stalls(self) -> None:
        source = r"""
            #include "renegade_vita_input_contract.h"
            #include <cassert>
            #include <cmath>

            int main() {
                using namespace RenegadeVitaInput;
                const int intervals[] = {16, 17, 33, 48, 50, 51, 64, 67, 82, 94, 100};
                for (int i = -64; i <= 64; ++i) {
                    const float stick = i / 64.f;
                    for (int sign = 0; sign != 2; ++sign) {
                        double seconds = 0, total = 0;
                        const double rate = To_Camera_Mouse_Delta(stick, .025f, .75f, sign) * 40.;
                        for (int ms : intervals) {
                            const float dt = ms * .001f;
                            const float delta = To_Camera_Mouse_Delta(stick, dt, .75f, sign);
                            assert(std::abs(delta - rate * dt) < .00002);
                            total += delta;
                            seconds += dt;
                        }
                        assert(std::abs(total - seconds * rate) < .0001);
                        assert(To_Camera_Mouse_Delta(stick, -.1f, .75f, sign) == 0);
                        assert(To_Camera_Mouse_Delta(stick, .75f, .75f, sign) ==
                               To_Camera_Mouse_Delta(stick, .100f, .75f, sign));
                    }
                }
            }
        """
        with tempfile.TemporaryDirectory(prefix="renegade-stick-rate-") as folder:
            exe = pathlib.Path(folder) / "rate"
            subprocess.run(["g++", "-std=c++17", "-O2", "-Wall", "-Werror",
                            "-I", str(ROOT / "port/platform"), "-x", "c++", "-", "-o", exe],
                           input=source, text=True, check=True)
            subprocess.run([exe], cwd=folder, check=True)

    def test_combat_view_keeps_vertical_framing_and_square_pixels(self) -> None:
        # Use the three production call sites and the original WW3D view-plane
        # setters. The old camera selftest supplies its own aspect ratio.
        combat = (ROOT / "staging/combat/ccamera.cpp").read_text()
        camera = (ROOT / "staging/ww3d2/camera.cpp").read_text()
        matrix = (ROOT / "staging/wwmath/matrix4.h").read_text()

        def method(source, signature):
            start = source.index(signature)
            return source[start:source.index("\n}", start) + 2]

        setup = re.findall(r"^\t(Set_(?:Combat_)?View_Plane\(.*?\);)", combat, re.M)
        self.assertEqual(len(setup), 3)
        helper = ("static void Set_Combat_View_Plane" in combat and
                  method(combat, "static void Set_Combat_View_Plane")) or ""
        fixture = r'''
#include <cassert>
#include <cmath>
#include <cstdio>
#include "ww3d_vita_renderer.h"
#define DEG_TO_RAD(n) ((n) * 0.017453292519943295)
struct Vector2 {
    float X, Y;
    Vector2(float x=0, float y=0): X(x), Y(y) {}
    void Set(float x, float y) { X=x; Y=y; }
};
struct Matrix4 {
    float Row[4][4] = {};
    void Make_Identity() { for (int i=0;i<4;i++) Row[i][i]=1; }
    void Init_Perspective(float,float,float,float,float,float);
};
struct CameraClass {
    struct {Vector2 Min, Max;} ViewPlane;
    float AspectRatio=4.0f/3.0f;
    bool FrustumValid=true;
    void Set_View_Plane(float, float=-1);
    void Set_View_Plane(const Vector2 &, const Vector2 &);
    void run(int mode, float fov);
};
''' + method(camera, "void CameraClass::Set_View_Plane(const Vector2") + "\n" + \
            method(camera, "void CameraClass::Set_View_Plane(float hfov") + "\n" + \
            method(matrix, "void Matrix4::Init_Perspective\n(") + "\n" + helper + r'''
void CameraClass::run(int mode, float fov) {
    struct Profile {float FOV;} profile{fov}, *CurrentProfile=&profile;
    if (mode==0) { INIT_CALL }
    else if (mode==1) { HOST_CALL }
    else { PLAYER_CALL }
}
int main() {
    CameraClass c;
    for (int m : {0, 2, 1, 2}) {
        for (float v : {1.57079633f, 1.30899694f, .02f, 2.6f, .8f}) {
            const float fov=m==0 ? static_cast<float>(DEG_TO_RAD(90.0)) : v;
            c.FrustumValid=true;
            c.run(m, v);
            const auto lo=c.ViewPlane.Min, hi=c.ViewPlane.Max;
            assert(!c.FrustumValid && lo.X==-hi.X && lo.Y==-hi.Y);
            const float reference=std::tan(fov/2.0f);
            assert(std::abs(hi.Y-reference*.75f) < 1.e-5f);
            Matrix4 p;
            p.Init_Perspective(lo.X*.26f,hi.X*.26f,lo.Y*.26f,hi.Y*.26f,.26f,300.f);
            const float ratio=960*p.Row[0][0]/(544*p.Row[1][1]);
            if (std::abs(ratio-1.f)>1.e-5f) {
                std::fprintf(stderr,"mode %d: projected square is %.6f times as wide as tall\n",m,ratio);
                return 1;
            }
            assert(hi.X>reference && std::abs(c.AspectRatio-960.f/544.f)<1.e-5f);
        }
    }
}
'''
        for key, call in zip(("INIT_CALL", "HOST_CALL", "PLAYER_CALL"), setup):
            fixture = fixture.replace(key, call)
        with tempfile.TemporaryDirectory(prefix="renegade-combat-camera-") as folder:
            exe = pathlib.Path(folder) / "camera"
            subprocess.run(["g++", "-std=c++17", "-O1", "-D__vita__", "-include", "initializer_list",
                            "-I", str(ROOT / "port/renderer/vita"), "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", str(exe)],
                           input=fixture, text=True, check=True)
            run = subprocess.run([str(exe)], text=True, capture_output=True)
            self.assertEqual(run.returncode, 0, run.stderr)

    def test_original_combat_suspend_before_viewer_initialization(self) -> None:
        source = (ROOT / "staging/commando/combatgmode.cpp").read_text()
        start = source.index("void\tCombatGameModeClass::Suspend(void)")
        method = source[start:source.index("\n}", start) + 2]
        fixture = r'''
        #include <cstdlib>
        int hides=0, suspends=0, message_hides=0;
        struct MessageWindow { void Force_Display(bool on) { if(on) std::abort(); ++message_hides; } };
        MessageWindow message;
        struct CombatManager { static MessageWindow *Get_Message_Window() { return &message; } };
        struct ObjectiveManager {
            static bool visible, initialized;
            static bool Is_Viewer_Displayed() { return visible; }
            static void Display_Viewer(bool on) { if (!initialized || on) std::abort(); visible=false; ++hides; }
        };
        bool ObjectiveManager::visible=false, ObjectiveManager::initialized=false;
        struct GameMajorModeClass { void Suspend() { ++suspends; } };
        struct CombatGameModeClass : GameMajorModeClass { void Suspend(); };
        ''' + method + r'''
        int main() {
            CombatGameModeClass mode;
            mode.Suspend();
            if (hides || suspends!=1 || message_hides!=1) return 1;
            ObjectiveManager::initialized=true; ObjectiveManager::visible=true;
            mode.Suspend(); mode.Suspend();
            if (hides!=1 || suspends!=3 || message_hides!=3) return 2;
        }
        '''
        with tempfile.TemporaryDirectory(prefix="renegade-suspend-viewer-") as temporary:
            cpp = pathlib.Path(temporary) / "suspend.cpp"
            binary = pathlib.Path(temporary) / "suspend"
            cpp.write_text(fixture)
            subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", str(cpp), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)

    def test_original_secondary_fire_coupling_survives_vita_bindings(self) -> None:
        original = (ROOT / "staging/combat/input.cpp").read_text()
        boundary = (ROOT / "port/platform/a31_gameplay_boundary.cpp").read_text()
        start = boundary.index("Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ACTION, DIK_E)")
        bindings = boundary[start:boundary.index("\n}", start)]
        setter_start = original.index("Input::Set_Primary_Key_For_Function (int function_id, int key_id)")
        setter = original[setter_start:original.index("\n}", setter_start) + 2]
        tokens = sorted(set(re.findall(r"\b(?:INPUT_FUNCTION_\w+|DIK_\w+)\b", bindings + setter)))
        declarations = ",".join(tokens)
        source = f"""
        enum {{ {declarations}, KEY_COUNT }};
        struct DirectInput {{ enum {{ BUTTON_JOYSTICK_A=1001, BUTTON_JOYSTICK_B=1002 }}; }};
        int FunctionPrimaryKeys[KEY_COUNT]={{}}, secondary[KEY_COUNT]={{}};
        struct Input {{
            static void Set_Primary_Key_For_Function(int,int);
            static void Set_Secondary_Key_For_Function(int f,int k) {{ secondary[f]=k; }}
        }};
        void {setter}
        int main() {{
            {bindings}
            if (FunctionPrimaryKeys[INPUT_FUNCTION_USE_WEAPON] != DirectInput::BUTTON_JOYSTICK_A) return 1;
            if (FunctionPrimaryKeys[INPUT_FUNCTION_ACTION] != DIK_E) return 2;
            if (secondary[INPUT_FUNCTION_USE_WEAPON] != 0) return 3;
            if (FunctionPrimaryKeys[INPUT_FUNCTION_ZOOM_IN] != DIK_UP) return 4;
            if (FunctionPrimaryKeys[INPUT_FUNCTION_ZOOM_OUT] != DIK_DOWN) return 5;
            return 0;
        }}
        """
        with tempfile.TemporaryDirectory(prefix="renegade-scope-binding-") as temporary:
            cpp = pathlib.Path(temporary) / "binding.cpp"
            binary = pathlib.Path(temporary) / "binding"
            cpp.write_text(source)
            subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", str(cpp), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)

    def test_default_camera_y_sign_matches_latest_physical_feedback(self) -> None:
        source = textwrap.dedent(
            r"""
            #include "renegade_vita_input_contract.h"

            int main() {
                using namespace RenegadeVitaInput;
	                if (!DEFAULT_CAMERA_RESPONSE.invert_y) return 1;
                const StickSample physical_up = Sample_Device_Stick(128U, 0U);
                const StickSample physical_down = Sample_Device_Stick(128U, 255U);
                const float up_dy = To_Camera_Mouse_Delta(
                    physical_up.y.normalized,
                    1.0f / 60.0f,
                    DEFAULT_CAMERA_RESPONSE.vertical_scale,
                    DEFAULT_CAMERA_RESPONSE.invert_y);
                const float down_dy = To_Camera_Mouse_Delta(
                    physical_down.y.normalized,
                    1.0f / 60.0f,
                    DEFAULT_CAMERA_RESPONSE.vertical_scale,
                    DEFAULT_CAMERA_RESPONSE.invert_y);
	                if (up_dy <= 0) return 2;
	                if (down_dy >= 0) return 3;
                if (To_Camera_Mouse_Delta(0.6f, 1.0f / 60.0f, 1.0f, true) !=
                    -To_Camera_Mouse_Delta(0.6f, 1.0f / 60.0f)) return 4;
                return 0;
            }
            """
        )
        with tempfile.TemporaryDirectory(prefix="renegade-vita-camera-") as temporary:
            root = pathlib.Path(temporary)
            cpp = root / "camera_input_contract.cpp"
            binary = root / "camera_input_contract"
            cpp.write_text(source, encoding="utf-8")
            subprocess.run(
                [
                    "g++",
                    "-std=c++17",
                    "-Wall",
                    "-Wextra",
                    "-Werror",
                    "-I",
                    str(ROOT / "port/platform"),
                    str(cpp),
                    "-o",
                    str(binary),
                ],
                cwd=ROOT,
                check=True,
            )
            subprocess.run([str(binary)], cwd=ROOT, check=True)

    def test_directinput_boundary_uses_the_default_camera_response(self) -> None:
        source = (ROOT / "port/platform/renegade_directinput.cpp").read_text(
            encoding="utf-8"
        )
        self.assertIn(
            "RenegadeVitaInput::DEFAULT_CAMERA_RESPONSE.horizontal_scale", source
        )
        self.assertIn(
            "RenegadeVitaInput::DEFAULT_CAMERA_RESPONSE.vertical_scale", source
        )
        self.assertIn("RenegadeVitaInput::DEFAULT_CAMERA_RESPONSE.invert_y", source)
        self.assertNotIn("To_Camera_Mouse_Delta(\n\t\tright.y.normalized, frame_seconds,\n\t\t1.0f, true", source)


if __name__ == "__main__":
    unittest.main()
