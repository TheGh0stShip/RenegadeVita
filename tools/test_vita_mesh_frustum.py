"""Compare the render-only cull with the complete WWMath box classifier."""
import subprocess
import tempfile
import unittest
from pathlib import Path

if __package__:
    from .test_nearest_first_ray import ROOT, STAGE, compile_into
else:
    from test_nearest_first_ray import ROOT, STAGE, compile_into


class MeshFrustumTests(unittest.TestCase):
    def test_mesh_cull(self):
        mesh = (STAGE / "ww3d2/mesh.cpp").read_text("latin-1")
        self.assertEqual(mesh.count("RenegadeVitaRenderer::Mesh_Outside_Frustum("), 1)
        self.assertRegex(mesh, r"Model->Get_Flag\(MeshGeometryClass::SKIN\)\s*\|\|\s*"
                               r"#if defined\(RENEGADE_VITA_PORT\)\s*"
                               r"!RenegadeVitaRenderer::Mesh_Outside_Frustum\(frustum, Get_Bounding_Box\(\)\)")
        with tempfile.TemporaryDirectory(prefix="mesh-frustum-") as tmp:
            work = Path(tmp)
            exe = work / "frustum"
            compile_into(work, exe, "-I", ROOT / "port/renderer/vita", "-fno-fast-math",
                         "-ffp-contract=off", "-fsanitize=address,undefined",
                         "-fno-sanitize-recover=all", "-Wl,--gc-sections", "-no-pie",
                         *(STAGE / f"wwmath/{name}.cpp" for name in
                           ("colmath", "colmathfrustum", "frustum", "matrix3", "matrix3d", "wwmath")),
                         ROOT / "tools/vita_mesh_frustum_test.cpp")
            result = subprocess.run([exe], check=True, capture_output=True, text=True, timeout=45)
            self.assertIn("mesh frustum PASS cases=209260 ", result.stdout)
            print(result.stdout.strip())


if __name__ == "__main__":
    unittest.main()
