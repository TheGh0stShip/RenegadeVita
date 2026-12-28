"""Compare both native weather draw paths to the original particle stream."""
from pathlib import Path
import subprocess
import tempfile
import unittest

if __package__:
    from .test_nearest_first_ray import ROOT, STAGE, compile_into
else:
    from test_nearest_first_ray import ROOT, STAGE, compile_into


def draw_loop(text):
    method = text.index("void WeatherSystemClass::Render (RenderInfoClass &rinfo)")
    start = text.index("\n{", method)
    return text[start:text.index("\n}", start) + 2]


class WeatherDrawTests(unittest.TestCase):
    def test_vertex_stream(self):
        upstream = ROOT / "upstream/CnC_Renegade/Code/Combat/WeatherMgr.cpp"
        staged = STAGE / "combat/WeatherMgr.cpp"
        vertex = (STAGE / "ww3d2/dx8fvf.h").read_text("latin1")
        start = vertex.index("struct VertexFormatXYZNDUV2\n{")
        with tempfile.TemporaryDirectory(prefix="weather-render-") as tmp:
            work = Path(tmp)
            (work / "weather_vertex.inc").write_text(vertex[start:vertex.index("\n};", start) + 3])
            for name, source in (("original", upstream), ("staged", staged)):
                text = source.read_text("latin1")
                (work / f"weather_{name}.inc").write_text(draw_loop(text), "latin1")
            binary = work / "draw"
            compile_into(work, binary, "-DRENEGADE_VITA_KERNELS_HOST_MODEL=1",
                         "-fno-fast-math", "-ffp-contract=off", "-fsanitize=address,undefined",
                         "-fno-sanitize-recover=all", "-Wl,--gc-sections", "-no-pie",
                         STAGE / "wwmath/colmath.cpp", STAGE / "wwmath/colmathfrustum.cpp",
                         ROOT / "tools/host_weather_render_test.cpp")
            done = subprocess.run([binary], capture_output=True, text=True, timeout=60)
            self.assertEqual(done.returncode, 0, done.stderr[-2500:])
            self.assertIn("PASS scenes=360 particles=664524", done.stdout)
            print(done.stdout.strip())


if __name__ == "__main__":
    unittest.main()
