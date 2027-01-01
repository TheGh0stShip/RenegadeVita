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
    """Compile the engine's pool nodes, list operations and per-frame particle loop."""
    header = source.with_suffix(".h").read_text("latin1")
    text = source.read_text("latin1")

    def body(signature):
        start = text.index("\n{", text.index(signature))
        return text[start:text.index("\n}", start) + 2]

    nodes = header.index("struct RayStruct : public AutoPoolClass")
    particle = header.index("struct ParticleStruct : public AutoPoolClass", nodes)
    end_nodes = header.index("};", particle) + 2
    can_spawn = header.index("Can_Spawn (const RayStruct", end_nodes)
    order = next((line for line in header.splitlines() if "ParticleOrder;" in line), "")
    update = text.index("particleptr = ParticleHead;", text.index("bool WeatherSystemClass::Update ("))
    end = text.index("\n\t}", text.index("while (particleptr != NULL)", update)) + 3
    loop = text[update:end]
    if order:
        # Equal final states can hide a stale permutation after external kills.
        read = "ParticleStruct *nextparticleptr = order.Next(particleptr);"
        assert loop.count(read) == 1
        loop = loop.replace(read, read + "\n\t\tWWASSERT(nextparticleptr == particleptr->Next);")
    return f"""
struct {name} : ListInputs {{
    {header[nodes:end_nodes]}
    {order}
    bool {header[can_spawn:header.index(chr(10), can_spawn)]}
    ParticleStruct *ParticleHead = nullptr;
    RayStruct *RaySpawnPtr = nullptr, *RayHead = nullptr;
    bool Spawn(RayStruct *suppliedrayptr = nullptr) {body('bool WeatherSystemClass::Spawn (')}
    void Kill(ParticleStruct *particleptr) {body('void WeatherSystemClass::Kill (')}
    void Step(float time) {{
        ParticleStruct *particleptr;
        {loop}
    }}
}};
DEFINE_AUTO_POOL({name}::ParticleStruct, ListInputs::GROWTH_STEP);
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
