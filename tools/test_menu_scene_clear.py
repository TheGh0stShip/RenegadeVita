"""Exercise the native scene clear after a depth-masked HUD draw."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.test_vita_render_state_shadow import RENDERER, function_body


class MenuSceneClear(unittest.TestCase):
    def test_clear_and_restore(self):
        clear = function_body(RENDERER.read_text(), "void Clear_Scene(")
        source = r"""
#include <cassert>
#define __vita__ 1
using GLboolean = unsigned char;
enum {GL_FALSE=0, GL_TRUE=1, GL_DEPTH_WRITEMASK=9,
      GL_COLOR_BUFFER_BIT=1, GL_DEPTH_BUFFER_BIT=2};
struct { bool initialized; } g_statistics;
GLboolean depth;
unsigned calls, bits, barriers, colors;
void Opaque_Sort_Barrier() {++barriers;}
void glGetBooleanv(int name, GLboolean *out) {
    assert(name==GL_DEPTH_WRITEMASK); *out=depth;
}
void Shadow_Depth_Mask(GLboolean value) {depth=value;}
void glClearColor(float r,float g,float b,float a) {
    assert(r==.25f && g==.5f && b==.75f && a==1.f); ++colors;
}
void glClear(unsigned mask) {
    assert(barriers==1 && (!(mask&2) || depth));
    ++calls; bits=mask;
}
""" + clear + r"""
int main() {
    for (int i=0;i<16;++i) {
        g_statistics.initialized=(i&8)!=0;
        depth=(i&4)!=0;
        calls=bits=barriers=colors=0;
        Clear_Scene(i&1,i&2,.25f,.5f,.75f);
        unsigned expected=(i&8) ? i&3 : 0;
        assert(bits==expected && calls==(expected!=0) && barriers==calls);
        assert(colors==(expected&1) && depth==((i&4)!=0));
    }
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp) / "scene_clear"
            subprocess.run(["g++", "-std=c++17", "-fsanitize=address,undefined",
                            "-x", "c++", "-", "-o", binary], input=source, text=True, check=True)
            subprocess.run([binary], check=True)
