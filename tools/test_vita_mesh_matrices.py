"""Compare mesh conversions against the existing general DX8 matrix path."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RENDERER = ROOT / "port/renderer/vita"

CHECK = r"""
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <random>
#include "ww3d_vita_mesh_matrices.h"

namespace RenegadeVitaRenderer {
unsigned g_active_render_target_width, g_active_render_target_height;
#include "indexed.inc"
}
using namespace RenegadeVitaRenderer;

int main() {
    MeshMatrixCache cache;
    Matrix3D w(true), v(true);
    Matrix4 p(true);
    std::mt19937 gen(963250);
    auto sample = [&]() {return std::ldexp(float(int(gen() % 200001) - 100000), int(gen()%40)-25);};
    auto check = [&](bool offscreen) {
        g_active_render_target_width = offscreen ? 1024 : 0;
        g_active_render_target_height = offscreen ? 512 : 0;
        const Matrix4 W = Matrix4(w).Transpose();
        const Matrix4 V = Matrix4(v).Transpose();
        const Matrix4 P = p.Transpose();
        IndexedTransformMatrices expected, actual;
        std::memset(&expected, 0x5b, sizeof(expected));
        std::memset(&actual, 0x5b, sizeof(actual));
        bool ok = Build_Indexed_Transform_Matrices(&W[0][0], &V[0][0], &P[0][0], expected);
        assert(cache.Prepare(w, v, p, offscreen, actual) == ok);
        assert(std::memcmp(&actual, &expected, sizeof(expected)) == 0);
        // Overwriting a draw's snapshot must not mutate either cached matrix.
        std::memset(&actual, 0xaa, sizeof(actual));
        assert(cache.Prepare(w, v, p, offscreen, actual) == ok);
        if (ok) assert(std::memcmp(&actual, &expected, sizeof(expected)) == 0);
    };
    check(false);
    check(true);
    check(false);
    // An in-place edit, including the sign of a zero, must invalidate the key.
    p[1][2] = -0.0f;
    check(false);
    p[1][2] = 0.0f;
    check(false);
    for (int i=0; i<4; ++i) for (int k=0; k<4; ++k) p[i][k] = -0.0f;
    check(false);
    check(true);
    p[3][3] = 1.0f;
    check(true);
    for (int i=0; i<10000; ++i) {
        if (i % 53 == 0) cache.Reset();
        switch (i % 5) {
        case 0: w[gen()%3][gen()%4] = sample(); break;
        case 1: v[gen()%3][gen()%4] = sample(); break;
        case 2: p[gen()%4][gen()%4] = sample(); break;
        case 3: w[2][3] = sample(); v[0][1] = sample(); break;
        default: break;
        }
        check(i % 7 < 3);
    }
    // The implied fourth row participates even if the affine rows are zero.
    for (int i=0; i<3; ++i) for (int k=0; k<4; ++k) v[i][k] = w[i][k] = 0;
    check(false);
    w[0][1] = std::numeric_limits<float>::infinity();
    check(false);
    w[0][1] = std::numeric_limits<float>::quiet_NaN();
    check(true);
    w[0][1] = 1.0f;
    v[0][3] = std::numeric_limits<float>::infinity();
    check(false);
}
"""


class MeshMatrices(unittest.TestCase):
    def test_mesh_matrices_match_indexed_path(self):
        source = (RENDERER / "ww3d_vita_renderer.cpp").read_text()
        first = source.index("bool Is_Zero_Matrix(")
        second = source.index("bool Build_Indexed_Transform_Matrices(")
        reference = source[first:source.index("uint32_t Float_Bits(", first)]
        reference += source[second:source.index("bool Map_Native_Pixel_To_Logical(", second)]
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            (folder / "indexed.inc").write_text(reference)
            (folder / "test.cpp").write_text(CHECK)
            exe = folder / "check"
            for flags in (["-O3"], ["-O1", "-fsanitize=address,undefined",
                                   "-fno-sanitize-recover=all"]):
                subprocess.run(["g++", "-std=c++17", "-fpermissive", "-w", "-D_UNIX=1",
                                "-DRENEGADE_VITA_PORT=1", "-D__cdecl=", "-ffp-contract=off",
                                "-ffunction-sections", "-Wl,--gc-sections", *flags,
                                "-I", RENDERER, "-I", ROOT / "staging/wwmath",
                                "-I", ROOT / "staging/wwlib", "-I", ROOT / "staging/wwdebug",
                                "-I", ROOT / "port/compatibility/include", folder / "test.cpp",
                                "-o", exe], check=True)
                subprocess.run([exe], check=True, timeout=30)


if __name__ == "__main__":
    unittest.main()
