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


def particle_list(name, source):
    """Compile both layouts and their own per-frame particle loops."""
    header = source.with_suffix(".h").read_text("latin1")
    text = source.read_text("latin1")

    def body(signature):
        start = text.index("\n{", text.index(signature))
        return text[start:text.index("\n}", start) + 2]

    nodes = header.index("struct RayStruct : public AutoPoolClass")
    paged = "class ParticlePages" in header
    end_nodes = header.index("\n\tprotected:", nodes) if paged else header.index(
        "};", header.index("struct ParticleStruct :", nodes)) + 2
    can_spawn = header.index("Can_Spawn (const RayStruct", end_nodes)
    if paged:
        update = text.index("unsigned kept = 0;", text.index('WWPROFILE("Weather Drops");'))
        end = text.index("\n\t}", text.index("ParticleCount = kept;", update))
        storage, release, pool = "ParticlePages Particles;", "", ""
        trim = "Particles.Trim(ParticleCount);"
    else:
        update = text.index("particleptr = ParticleHead;", text.index("bool WeatherSystemClass::Update ("))
        end = text.index("\n\t}", text.index("while (particleptr != NULL)", update)) + 3
        storage = "ParticleStruct *ParticleHead = nullptr;"
        release = "void Kill(ParticleStruct *particleptr) " + body("void WeatherSystemClass::Kill (")
        pool = f"DEFINE_AUTO_POOL({name}::ParticleStruct, ListInputs::GROWTH_STEP);"
        trim = ""
    return f"""
struct {name} : ListInputs {{
    {header[nodes:end_nodes]}
    bool {header[can_spawn:header.index(chr(10), can_spawn)]}
    {storage}
    RayStruct *RaySpawnPtr = nullptr, *RayHead = nullptr;
    bool Spawn(RayStruct *suppliedrayptr = nullptr) {body('bool WeatherSystemClass::Spawn (')}
    {release}
    void Step(float time) {{
        ParticleStruct *particleptr;
        {text[update:end]}
        {trim}
    }}
}};
{pool}
"""


class WeatherDrawTests(unittest.TestCase):
    def test_vertex_stream(self):
        upstream = ROOT / "upstream/CnC_Renegade/Code/Combat/WeatherMgr.cpp"
        staged = STAGE / "combat/WeatherMgr.cpp"
        alias = staged.with_name("weathermgr.h")
        self.assertEqual(alias.read_bytes(), staged.with_suffix(".h").read_bytes())
        vertex = (STAGE / "ww3d2/dx8fvf.h").read_text("latin1")
        start = vertex.index("struct VertexFormatXYZNDUV2\n{")
        with tempfile.TemporaryDirectory(prefix="weather-render-") as tmp:
            work = Path(tmp)
            (work / "weather_vertex.inc").write_text(vertex[start:vertex.index("\n};", start) + 3])
            for name, source in (("original", upstream), ("staged", staged)):
                text = source.read_text("latin1")
                (work / f"weather_{name}.inc").write_text(draw_loop(text), "latin1")
            (work / "weather_lists.inc").write_text(
                particle_list("OriginalList", upstream) + particle_list("StagedList", staged), "latin1")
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
