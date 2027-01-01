"""Ray casts skip geometry behind the nearest hit without changing a result."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
if not __package__:
    sys.path.insert(0, str(ROOT))

from tools.original_owner_source_replay import replay_to_patch
from tools.test_nearest_first_ray import compile_into, MATHS, STAGE


def build_and_run(directory, header=None, *, triangles=False, original=False):
    executable = Path(directory) / "test"
    command = ["c++", "-std=gnu++17", "-O1", "-fpermissive", "-w",
               "-ffunction-sections", "-fdata-sections", "-DNDEBUG=1",
               "-D_UNIX=1", "-DRENEGADE_HOST_ABI_TEST=1", "-DRENEGADE_VITA_PORT=1",
               "-include", str(ROOT / "port/compatibility/include/msvc_compat.h")]
    if header is not None:
        (Path(directory) / "coltest.h").write_text(header, encoding="latin-1")
        command += ["-I", directory]
    for relative in ("port/compatibility/include", "staging/ww3d2", "staging/wwmath",
                     "staging/wwlib", "staging/wwsaveload",
                     "upstream/CnC_Renegade/Code/wwdebug"):
        command += ["-I", str(ROOT / relative)]
    if triangles:
        command += ["-O3", "-ffp-contract=off", "-fsanitize=address,undefined",
                    "-fno-sanitize-recover=all", "-fno-omit-frame-pointer"]
    driver = "tools/ray_triangle_results.cpp" if triangles else "tools/ray_geometry_cull_test.cpp"
    for source in (driver, "staging/wwmath/colmathaabox.cpp",
                   "staging/wwmath/colmathline.cpp", "staging/wwmath/lineseg.cpp",
                   "staging/wwmath/tri.cpp", "staging/wwmath/wwmath.cpp",
                   "staging/wwmath/matrix3d.cpp"):
        path = ROOT / source
        if original and path.name in ("colmathline.cpp", "tri.cpp"):
            # Both implementations must see the same compatibility headers.
            path = Path(directory) / path.name
            path.write_bytes((ROOT / "upstream/CnC_Renegade/Code/WWMath" / path.name).read_bytes())
        command.append(str(path))
    command += ["-Wl,--gc-sections", "-o", str(executable)]
    subprocess.run(command, cwd=ROOT, check=True)
    return subprocess.run([str(executable)], capture_output=True, text=not triangles)


class RayGeometryCullTests(unittest.TestCase):
    def test_nearest_triangle_result_bytes(self):
        with tempfile.TemporaryDirectory(prefix="renegade-nearest-triangle-") as directory:
            before = build_and_run(directory, triangles=True, original=True)
            after = build_and_run(directory, triangles=True)
            for result in (before, after):
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertEqual(len(result.stdout), 4096 * 8 * 2 * 44)
            self.assertTrue(before.stdout == after.stdout, "triangle hit field changed")

    def test_results_are_the_original_ones(self):
        with tempfile.TemporaryDirectory(prefix="renegade-ray-cull-") as directory:
            result = build_and_run(directory)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("PASS", result.stdout)

    def test_wrong_culling_is_detected(self):
        header = (ROOT / "staging/ww3d2/coltest.h").read_text(encoding="latin-1")
        for old, new in (
                ("Result->Fraction + 0.001f + 0.02f / length", "Result->Fraction * 0.98f"),
                ("extent - WWMath::Min(move,0.0f)", "extent - WWMath::Max(move,0.0f)"),
                ("if (UsefulFor != Result->Fraction) {", "if (UsefulFor < 0.0f) {"),
                ("extent.X + margin", "extent.X"),
                ("extent.Y + margin", "extent.Y"),
                ("extent.Z + margin", "extent.Z"),
                ("if (!UsefulWhole) {", "if (false) {")):
            with self.subTest(new=new), tempfile.TemporaryDirectory(prefix="renegade-ray-cull-") as directory:
                self.assertEqual(header.count(old), 1)
                self.assertNotEqual(build_and_run(directory, header.replace(old, new)).returncode, 0)

    def test_production_callers(self):
        tree = (ROOT / "staging/ww3d2/aabtree.cpp").read_text(encoding="latin-1")
        body = tree.split("bool AABTreeClass::Cast_Ray_Recursive(", 1)[1].split("\n}", 1)[0]
        self.assertIn("if (raytest.Cull_Geometry(node->Min,node->Max)) {", body)
        mesh = (ROOT / "staging/ww3d2/mesh.cpp").read_text(encoding="latin-1")
        body = mesh.split("bool MeshClass::Cast_Ray(", 1)[1].split("\n}", 1)[0]
        self.assertLess(body.index("raytest.Cull_Geometry(center,"), body.index("return Cast_Mesh_Geometry("))
        self.assertNotIn("Get_Orthogonal_Inverse", body)
        self.assertIn("world.Get_Orthogonal_Inverse(world_to_obj);", mesh.split("return Cast_Mesh_Geometry(", 1)[1])
        self.assertIn("raytest.CollisionType != COLLISION_TYPE_ALL", body)

    def test_mesh_model_space_and_hits(self):
        with tempfile.TemporaryDirectory(prefix="renegade-mesh-ray-") as directory:
            d = Path(directory)
            previous, _ = replay_to_patch(d, "ww3d2", ("mesh.cpp",), "ww3d2-mesh-ray-stack.patch")
            stack = (d / "mesh.cpp").read_bytes()
            before_group, _ = replay_to_patch(d, "ww3d2", ("mesh.cpp",), "ww3d2-pose-mesh-rays.patch")
            self.assertEqual(stack, before_group["mesh.cpp"].encode("latin-1"))
            self.assertEqual((d / "mesh.cpp").read_bytes(), (STAGE / "ww3d2/mesh.cpp").read_bytes())
            original = previous["mesh.cpp"].split("bool MeshClass::Cast_Ray(", 1)[1].split("\n}", 1)[0]
            staged = (d / "mesh.cpp").read_text(encoding="latin-1")
            start = staged.index("static bool Cast_Mesh_Geometry(")
            end = staged.index("\n}", staged.index("static __attribute__((noinline)) bool Cast_Mesh_Geometry(", start))
            geometry = (STAGE / "ww3d2/meshgeometry.cpp").read_text(encoding="latin-1")
            bounds = geometry.split("void MeshGeometryClass::Get_Bounding_Sphere(", 1)[1].split("\n}", 1)[0]
            (d / "mesh_ray_under_test.inc").write_text(
                "void MeshModelClass::Get_Bounding_Sphere(" + bounds + "\n}\n" +
                "bool MeshClass::Reference(" + original + "\n}\n" + staged[start:end + 2], encoding="latin-1")
            compile_into(d, d / "test", "-O3", "-ffp-contract=off", "-fsanitize=address,undefined",
                         "-fno-sanitize-recover=all", "-fno-omit-frame-pointer", ROOT / "tools/mesh_ray_test.cpp",
                         *(STAGE / "wwmath" / (name + ".cpp") for name in MATHS), "-Wl,--gc-sections")
            result = subprocess.run([d / "test"], cwd=d, capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("PASS", result.stdout)


if __name__ == "__main__":
    unittest.main()
