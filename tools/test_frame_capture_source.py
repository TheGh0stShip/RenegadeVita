"""Exercise production readback with distinct presented and pending buffers."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class FrameCaptureSourceTests(unittest.TestCase):
    def test_camera_pose_survives_delayed_capture(self):
        cmake = (ROOT / "CMakeLists.txt").read_text()
        diagnostic_sources = cmake.split(
            'RENEGADE_VITA_DEVELOPMENT_CHECKPOINT=$<BOOL:', 1)[0].rsplit('set_property(SOURCE ', 1)[1]
        self.assertIn('port/platform/a31_gameplay_boundary.cpp', diagnostic_sources.split())
        self.assertIn('port/platform/vita/a31_vita_runtime.cpp', diagnostic_sources.split())
        boundary = (ROOT / "port/platform/a31_gameplay_boundary.cpp").read_text()
        pose = boundary.split("trace.camera_z = camera_position.Z;", 1)[1].split("#endif", 1)[0]
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        copy = runtime[runtime.index("state.camera.player_owned ="):runtime.index("state.camera.position[0]")]
        program = """
#include <cassert>
#include <cstring>
#include "a31_interactive_runtime_policy.h"
using Matrix3D = float[3][4];
struct Vector3 { float X, Y, Z; };
struct Camera {
    Matrix3D pose = {{0,-1,0,14},{1,0,0,23},{0,0,1,8}};
    bool cinematic = false;
    const Matrix3D &Get_Transform() const { return pose; }
    bool Is_In_Cinematic() const { return cinematic; }
};
struct Player {
    bool control = true;
    bool Is_Control_Enabled() const { return control; }
    Vector3 Get_Targeting_Pos() const { return {7,8,9}; }
};
A31InteractiveRenderTrace observe(Camera *camera, Player *star) {
    A31InteractiveRenderTrace trace = {};
""" + pose + """
#endif
    return trace;
}
int main() {
    Camera camera;
    Player player;
    auto trace = observe(&camera, &player);
    camera.pose[0][3] = 50;
    struct { struct { bool player_owned; float transform[12], target[3]; } camera; } state{};
""" + copy + """
    assert(state.camera.player_owned && state.camera.transform[3] == 14);
    assert(state.camera.transform[1] == -1 && state.camera.transform[4] == 1);
    assert(state.camera.transform[7] == 23 && state.camera.transform[11] == 8);
    assert(state.camera.target[0] == 7 && state.camera.target[2] == 9);
    assert(!observe(&camera, nullptr).camera_player_owned);
    player.control = false;
    assert(!observe(&camera, &player).camera_player_owned);
    player.control = true;
    camera.cinematic = true;
    assert(!observe(&camera, &player).camera_player_owned);
}
"""
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / "capture-pose"
            subprocess.run(["g++", "-std=c++17", "-DRENEGADE_VITA_DEVELOPMENT_CHECKPOINT=1",
                            "-I", str(ROOT / "port/platform"), "-x", "c++", "-", "-o", str(exe)],
                           input=program, text=True, check=True)
            subprocess.run([str(exe)], check=True)

    def test_session_capture_is_opt_in(self):
        source = (ROOT / "port/platform/renegade_directinput.cpp").read_text()
        start = source.index("bool Renegade_Vita_Session_Capture_Enabled()")
        function = source[start:source.index("\n}", start) + 2]
        program = """
#include <cassert>
namespace RenegadeVitaInputRoute { enum { MODE_PASSTHROUGH, MODE_RECORD, MODE_REPLAY, MODE_REJECTED }; }
bool g_select_capture_enabled = false;
unsigned g_route_mode = 0;
""" + function + """
int main() {
    using namespace RenegadeVitaInputRoute;
    assert(!Renegade_Vita_Session_Capture_Enabled());
    g_route_mode = MODE_REJECTED;
    assert(!Renegade_Vita_Session_Capture_Enabled());
    g_route_mode = MODE_RECORD;
    assert(Renegade_Vita_Session_Capture_Enabled());
    g_route_mode = MODE_REPLAY;
    assert(Renegade_Vita_Session_Capture_Enabled());
    g_route_mode = MODE_PASSTHROUGH;
    g_select_capture_enabled = true;
    assert(Renegade_Vita_Session_Capture_Enabled());
}
"""
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / "capture-policy"
            subprocess.run(["g++", "-std=c++17", "-x", "c++", "-", "-o", str(exe)],
                           input=program, text=True, check=True)
            subprocess.run([str(exe)], check=True)
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        for marker in ('Render_Original_Progress("level_ready", true, 7)',
                       'const uint64_t exit_us = sceKernelGetProcessTimeWide()'):
            block = runtime.split(marker, 1)[1].split("Capture_Resolved_Frame_RGBA", 1)[0]
            self.assertIn("if (Renegade_Vita_Session_Capture_Enabled())", block)

    def test_presented_pending_and_failed_readback(self):
        source = (ROOT / "port/renderer/vita/ww3d_vita_renderer.cpp").read_text()
        # The renderer puts the function's closing brace at column zero.
        # Neighbouring diagnostic functions have their own dependencies.
        start = source.index("bool Capture_Resolved_Frame_RGBA(")
        function = source[start:source.index("\n}", start) + 2]
        program = r'''
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cassert>
#include "internal_resolution.h"
#define __vita__ 1
using GLenum = unsigned; using GLsizei = int;
constexpr unsigned GL_FRONT=1, GL_BACK=2, GL_RGBA=3, GL_UNSIGNED_BYTE=4, GL_NO_ERROR=0;
constexpr unsigned DISPLAY_WIDTH=2, DISPLAY_HEIGHT=1;
uint32_t g_physical_display_width=DISPLAY_WIDTH, g_physical_display_height=DISPLAY_HEIGHT;
struct { bool initialized=true; unsigned backend_errors=0; } g_statistics;
unsigned selected=GL_BACK, error=0; bool fail=false;
unsigned reads=0;
void glReadBuffer(unsigned value) { selected=value; }
unsigned glGetError() { unsigned result=error; error=0; return result; }
void glReadPixels(int,int,int w,int h,unsigned,unsigned,void* out) {
    ++reads;
    if (fail) { error=99; return; }
    // The previous presentation has pixels; the new back buffer is empty.
    std::memset(out, selected == GL_FRONT ? 123 : 0, size_t(w) * size_t(h) * 4U);
}
FUNCTION
int main() {
    uint8_t pixels[8] = {};
    assert(Capture_Resolved_Frame_RGBA(pixels, sizeof(pixels), true));
    for (auto p: pixels) assert(p == 123);
    assert(selected == GL_BACK);
    assert(Capture_Resolved_Frame_RGBA(pixels, sizeof(pixels), false));
    for (auto p: pixels) assert(p == 0);
    fail=true;
    assert(!Capture_Resolved_Frame_RGBA(pixels, sizeof(pixels), true));
    assert(selected == GL_BACK && g_statistics.backend_errors == 1);
    assert(!Capture_Resolved_Frame_RGBA(nullptr, 8, true));
    assert(!Capture_Resolved_Frame_RGBA(pixels, 7, true));
    assert(reads == 3);
    // Reduced internal resolution: half-width physical buffer is read and
    // expanded to the logical layout.
    fail=false;
    g_physical_display_width=1;
    assert(Capture_Resolved_Frame_RGBA(pixels, sizeof(pixels), true));
    for (auto p: pixels) assert(p == 123);
    assert(reads == 4);
    g_physical_display_width=DISPLAY_WIDTH;
    g_statistics.initialized=false;
    assert(!Capture_Resolved_Frame_RGBA(pixels, 8, true));
    assert(reads==4 && selected==GL_BACK);
}
'''.replace("FUNCTION", function)
        with tempfile.TemporaryDirectory(prefix="frame-source-") as directory:
            main, exe = Path(directory) / "main.cpp", Path(directory) / "probe"
            main.write_text(program)
            subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                            "-I", str(ROOT / "port/renderer/vita"),
                            str(main), "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    unittest.main()
