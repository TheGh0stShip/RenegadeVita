"""Compares the four-lane arithmetic kernels with the scalar code they replace.

The scalar side is the staged engine source and the functions of the renderer
itself; the kernels run on a lane-exact model of the vector unit. Every wrong
kernel below must be noticed, otherwise the comparison would prove nothing.
"""

from pathlib import Path
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
KERNELS = ROOT / "port/platform/vita/renegade_vita_kernels.cpp"
RENDERER = ROOT / "port/renderer/vita/ww3d_vita_renderer.cpp"
SCALAR = (
    "Vector3 Normalize_Or_Default(Vector3 value", "float Clamp01(float value)",
    "Vector3 Multiply_Color(", "Vector3 Scale_Color(", "Vector3 Clamp_Color(",
    "Vector3 Decode_DX8_ARGB_Color(", "float Decode_DX8_ARGB_Alpha(",
    "struct MaterialVertexColor {", "struct MaterialLightDirections {",
    "struct PreparedMaterialColor {",
    "inline MaterialVertexColor Evaluate_Prepared_Material_Color(",
    "uint32_t Float_Bits(float value)", "void Prune_Redundant_Lights(",
    "void Prepare_Kernel_Light(",
    "bool Kernel_Pass_Colors(",
)
# name: (text in the kernel file, wrong replacement, group that must differ)
WRONG = {
    "zero added to the rotation": (
        "r0 = vbslq_f32(fourth, vaddq_f32(r0, a0), r0);",
        "r0 = vaddq_f32(r0, vreinterpretq_f32_u32(vandq_u32(fourth, vreinterpretq_u32_f32(a0))));",
        "Matrix3D"),
    "matrix sum in another order": (
        "r1 = vmlaq_lane_f32(r1, b1, vget_low_f32(a1), 1);\n\tr2 = vmlaq_lane_f32(r2, b1, vget_low_f32(a2), 1);\n"
        "\tr0 = vmlaq_lane_f32(r0, b2, vget_high_f32(a0), 0);\n\tr1 = vmlaq_lane_f32(r1, b2, vget_high_f32(a1), 0);\n"
        "\tr2 = vmlaq_lane_f32(r2, b2, vget_high_f32(a2), 0);\n\tStore3",
        "r1 = vmlaq_lane_f32(r1, b2, vget_high_f32(a1), 0);\n\tr2 = vmlaq_lane_f32(r2, b1, vget_low_f32(a2), 1);\n"
        "\tr0 = vmlaq_lane_f32(r0, b2, vget_high_f32(a0), 0);\n\tr1 = vmlaq_lane_f32(r1, b1, vget_low_f32(a1), 1);\n"
        "\tr2 = vmlaq_lane_f32(r2, b2, vget_high_f32(a2), 0);\n\tStore3",
        "Matrix3 "),
    "normals without the zero translation": (
        "out.val[1] = vaddq_f32(out.val[1], zero);", "",
        "skin normal"),
    "float reciprocal of the determinant": (
        "lanes[row][lane] = (float)((double)lanes[row][lane] * reciprocal);",
        "lanes[row][lane] = lanes[row][lane] * (float)reciprocal;", "light"),
    "light times material first": (
        "vmlaq_f32(lit.g, diffuse.g, green)",
        "vmlaq_f32(lit.g, dot, vmulq_f32(diffuse.g, vld1q_dup_f32(color + 1)))", "light"),
    "colour bytes times one factor": (
        "vmlaq_n_f32(vmulq_n_f32(v, 0x1.01p-8f), v, 0x1.010102p-24f)", "vmulq_n_f32(v, 1.0f / 255.0f)", "light"),
    "skin alpha taken from red": (
        "vshrq_n_u32(vld1q_u32(argb + index), 24)",
        "vshrq_n_u32(vld1q_u32(argb + index), 16)", "skin colour"),
    "skin tail loses opacity": (
        "out[3] = argb != NULL ?", "out[3] = false ?", "skin colour"),
    "incorrect negative exponent scale": (
        "vshrq_n_s32(vreinterpretq_s32_u32(d), 2)", "vshrq_n_s32(vreinterpretq_s32_u32(d), 1)", "light"),
    "short normals normalised": (
        "Greater(squared, vdupq_n_f32(0.000001f))", "Greater(squared, vdupq_n_f32(0.0f))", "light"),
    "cross axis with a swapped extent": (
        "vabsq_f32(vmulq_f32(dir_yzx, Rotate_ZXY(extent)))", "vabsq_f32(vmulq_f32(dir_yzx, Rotate_YZX(extent)))",
        "segment box"),
    "touching counted as outside": (
        "const uint32x4_t end_out = Greater(vabsq_f32(end), extent);",
        "const uint32x4_t end_out = vcgeq_f32(vabsq_f32(end), extent);", "segment box"),
}


def scalar_functions():
    source = RENDERER.read_text()
    parts = ["#include <cmath>\nclass VertexMaterialClass;\n"]
    for start in SCALAR:
        if start == "bool Kernel_Pass_Colors(":
            # Keep the real dispatcher. Supply a pass whose material sources
            # have already been resolved by the original renderer.
            parts.append("""
struct RenderInfoClass { PreparedMaterialColor prepared; };
static uint64_t g_material_skin_rgb_skips, g_skin_constant_vertices, g_skin_argb_vertices;
static struct { uint64_t material_color_cache_hits, material_color_evaluations; } g_statistics;
static const PreparedMaterialColor &Prepared_Material_Color(VertexMaterialClass *,
    const unsigned *, const unsigned *, const Vector3 *, const RenderInfoClass &info)
{ return info.prepared; }
""")
        first = source.index(start)
        end = source.index("{", first)
        depth = 0
        while True:
            depth += (source[end] == "{") - (source[end] == "}")
            end += 1
            if depth == 0:
                break
        parts.append(source[first:end] + (";" if start.startswith("struct") else "") + "\n")
    return "\n".join(parts)


class VitaKernelTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temporary = tempfile.TemporaryDirectory(prefix="renegade-kernels-")
        cls.directory = Path(cls.temporary.name)
        (cls.directory / "kernel_light_original.inc").write_text(scalar_functions())
        cls.objects = []
        for source in ["tools/host_vita_kernels_test.cpp"] + [
                f"staging/wwmath/{name}.cpp" for name in
                ("wwmath", "quat", "matrix3d", "matrix3", "vp", "colmathaabox")]:
            cls.objects.append(cls.compile(ROOT / source, Path(source).stem))

    @classmethod
    def tearDownClass(cls):
        cls.temporary.cleanup()

    @classmethod
    def compile(cls, source, name, extra=()):
        target = cls.directory / f"{name}.o"
        command = ["c++", "-std=gnu++17", "-O2", "-ffp-contract=off", "-fpermissive", "-w",
                   "-ffunction-sections", "-fdata-sections", "-DNDEBUG=1", "-D_UNIX=1",
                   "-DRENEGADE_HOST_ABI_TEST=1", "-DRENEGADE_VITA_PORT=1",
                   "-DRENEGADE_VITA_KERNELS_HOST_MODEL=1", *extra,
                   "-include", str(ROOT / "port/compatibility/include/msvc_compat.h"),
                   "-I", str(cls.directory)]
        for include in ("tools/host_neon_model", "port/compatibility/include", "port/renderer/vita",
                        "staging/wwmath", "staging/wwlib", "upstream/CnC_Renegade/Code/wwdebug"):
            command += ["-I", str(ROOT / include)]
        result = subprocess.run(command + ["-c", str(source), "-o", str(target)],
                                capture_output=True, text=True)
        if result.returncode:
            raise AssertionError(result.stderr[-4000:])
        return target

    def run_kernels(self, text, name, rounds):
        source = self.directory / f"{name}.cpp"
        source.write_text(text)
        executable = self.directory / name
        kernels = self.compile(source, name)
        link = subprocess.run(["c++", "-Wl,--gc-sections", *map(str, self.objects), str(kernels),
                               "-o", str(executable)], capture_output=True, text=True)
        self.assertEqual(link.returncode, 0, link.stderr[-4000:])
        return subprocess.run([str(executable), str(rounds)], capture_output=True, text=True, timeout=600)

    def test_near_normal_scale(self):
        # An integer unit here is 2^-24. Prove both strict midpoint
        # inequalities independently. No ties, doubles or libm involved.
        def fixed(d):
            return (1 << 24) + (d if d < 0 else 2*d)
        for d in range(-2048, 2048):
            root = d // 2
            result = -max(d & ~1, d // 4)
            self.assertTrue((fixed(root-1)+fixed(root))**2 < fixed(d) << 26 <
                            (fixed(root)+fixed(root+1))**2, d)
            self.assertTrue((fixed(result-1)+fixed(result))*fixed(root) < 1 << 49 <
                            (fixed(result)+fixed(result+1))*fixed(root), d)

        # Exercise the actual helper in each lane. One outlier must send
        # all four values through the existing sqrt/divide.
        main = r"""
#include <string.h>
int main() {
    if (!Renegade_Kernel_Check_Normal_Scale()) return 3;
    const uint32_t one = 0x3f800000U;
    const uint32_t bad[] = {one-2049, one+2048, one-8191, one+2898,
        0U, 1U, 0x80000000U, 0x7f800000U, 0x7fc12345U, 0x7f7fffffU};
    for (int d=-2048; d<2048; ++d) for (unsigned lane=0; lane<4; ++lane) {
        uint32_t x[] = {one-2048, one+2047, one+2, one-1};
        x[lane] = one+d;
        auto check = [&](unsigned expected) {
            unsigned used=0;
            const auto input=vreinterpretq_f32_u32(vld1q_u32(x));
            const auto actual=Normal_Scale(input, used);
            const auto original=Inverse_Square_Root(input);
            return used==expected && !memcmp(&actual, &original, sizeof(original));
        };
        if (!check(1)) return 1;
        for (uint32_t v : bad) {
            x[(lane+1)%4]=v;
            if (!check(0)) return 2;
        }
    }
    return 0;
}
"""
        source = self.directory / "scale.cpp"
        source.write_text(KERNELS.read_text() + "\n" + main)
        obj = self.compile(source, "scale")
        subprocess.run(["c++", str(obj), "-o", str(self.directory / "scale")], check=True)
        subprocess.run([str(self.directory / "scale")], check=True)


    def test_kernels_equal_scalar_code(self):
        result = self.run_kernels(KERNELS.read_text(), "kernels", 60000)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("PASS failures=0", result.stdout)
        self.assertIn("skin colour cases=4180", result.stdout)
        self.assertIn("light filtering cases=5850", result.stdout)

    def test_wrong_kernels_are_noticed(self):
        text = KERNELS.read_text()
        for number, (name, (right, wrong, group)) in enumerate(WRONG.items()):
            with self.subTest(name):
                self.assertEqual(text.count(right), 1, name)
                result = self.run_kernels(text.replace(right, wrong), f"wrong{number}", 60000)
                self.assertEqual(result.returncode, 1, result.stdout)
                self.assertIn(f"DIFFERENT {group}", result.stdout)

    def test_only_the_console_build_uses_kernels(self):
        header = (ROOT / "port/compatibility/include/renegade_vita_kernels.h").read_text()
        self.assertIn("#if defined(__ARM_NEON) || defined(RENEGADE_VITA_KERNELS_HOST_MODEL)", header)
        cmake = (ROOT / "CMakeLists.txt").read_text()
        for name in ("renegade_vita_kernels.cpp", "renegade_vita_kernel_start.cpp"):
            self.assertIn("port/platform/vita/" + name, cmake)
        self.assertNotIn("-funsafe-math", cmake)
        self.assertNotIn("-ffast-math", cmake)


if __name__ == "__main__":
    unittest.main()
