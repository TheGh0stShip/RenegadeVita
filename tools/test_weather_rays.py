"""Compare the engine's weather ray scans, refreshes and spawned lists."""
from pathlib import Path
import subprocess
import tempfile
import unittest

if __package__:
    from .test_nearest_first_ray import ROOT, STAGE, compile_into
else:
    from test_nearest_first_ray import ROOT, STAGE, compile_into


def weather(name, path):
    header = path.with_suffix(".h").read_text("latin1")
    source = path.read_text("latin1")

    def body(method):
        first = source.index("\n{", source.index("WeatherSystemClass::" + method + " ("))
        return source[first:source.index("\n}", first) + 2]

    nodes = header.index("struct RayStruct : public AutoPoolClass")
    if "class ParticlePages" in header:
        stop = header.index("\n\tprotected:", nodes)
        storage = "ParticlePages Particles;"
        cleanup = "_GlobalParticleCount -= ParticleCount;"
        release = pool = ""
    else:
        stop = header.index("};", header.index("struct ParticleStruct :", nodes)) + 2
        storage = "ParticleStruct *ParticleHead = nullptr;"
        cleanup = "while (ParticleHead) Kill(ParticleHead);"
        release = "void Kill(ParticleStruct *particleptr) " + body("Kill")
        pool = f"DEFINE_AUTO_POOL({name}::ParticleStruct, Inputs::GROWTH_STEP);"
    helpers = header.index("float Spawn_Count (float time)", stop)
    cache = "\n".join(line for line in header.splitlines() if "RayStartsClean" in line or "CheckedEmitterSize" in line)
    update = body("Update")
    marker = "// Calculate a bounding box for the render object"
    assert update.count(marker) == 1
    update = update.replace(marker, "if (rays_only) return true;\n\t" + marker)
    return f"""
struct {name} : Inputs {{
    {header[nodes:stop]}
    {header[helpers:header.index("bool Spawn (", helpers)]}
    {cache}
    RayStruct *RayHead = nullptr, *RaySpawnPtr = nullptr, *RayUpdatePtr = nullptr;
    {storage}
    void Set_Density(float density) {body("Set_Density")}
    bool Spawn(RayStruct *suppliedrayptr = nullptr) {body("Spawn")}
    {release}
    bool Update(WindClass *wind, const Vector3 &cameraposition, bool rays_only = false) {update}
    ~{name}() {{
        Set_Density(0.f);
        {cleanup}
    }}
}};
DEFINE_AUTO_POOL({name}::RayStruct, Inputs::GROWTH_STEP);
{pool}
"""


class WeatherRayTests(unittest.TestCase):
    def test_dynamic_groups_after_static_callbacks(self):
        root = STAGE / "wwphys"
        header = (root / "phys.h").read_text("latin1")
        scene = (root / "pscene_collision.cpp").read_text("latin1")
        proof = header.index("class WeatherRayBatch\n")
        group = header.index("Set_Collision_Group(unsigned")
        group = header.rindex("\n", 0, group)
        end = header.index("}", header.index("Get_Collision_Group(void)", group)) + 1
        methods = scene[scene.index("const PhysicsSceneClass *WeatherRayBatch::"):
                        scene.index("void PhysicsSceneClass::Set_Collision_Region")]
        cast = scene.index("bool PhysicsSceneClass::Cast_Ray(")
        methods += scene[cast:scene.index("\n}", cast)+2]
        for path in ("pscene.cpp", "pscene_saveload.cpp"):
            text = (root / path).read_text("latin1")
            self.assertEqual(text.count("DynamicCullingSystem->Add_Object("), 1)
            self.assertRegex(text, r"WeatherRayBatch::Invalidate\(\);\s+DynamicCullingSystem->Add_Object\(")
        impl = (root / "phys.cpp").read_text("latin1")
        self.assertRegex(impl, r"WeatherRayBatch::Invalidate\(\);\s+Flags = DEFAULT_FLAGS")
        self.assertRegex(impl, r"case PHYS_CHUNK_VARIABLES:\s+WeatherRayBatch::Invalidate\(\);")
        with tempfile.TemporaryDirectory() as folder:
            work = Path(folder)
            (work / "proof.inc").write_text("class PhysicsSceneClass;\n" +
                                            header[proof:header.index("\n};", proof)+3])
            (work / "group.inc").write_text(header[group:end])
            (work / "scene.inc").write_text(methods)
            binary = work / "groups"
            subprocess.run(["g++", "-std=c++17", "-O2", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-no-pie", "-I", work,
                            ROOT / "tools/weather_dynamic_groups_test.cpp", "-o", binary], check=True)
            subprocess.run([binary], check=True, timeout=10)

    def test_ray_and_particle_order(self):
        old = ROOT / "upstream/CnC_Renegade/Code/Combat/WeatherMgr.cpp"
        new = STAGE / "combat/WeatherMgr.cpp"
        self.assertEqual(new.with_name("weathermgr.h").read_bytes(), new.with_suffix(".h").read_bytes())
        reference = weather("Original", old)
        candidate = weather("Candidate", new)
        with tempfile.TemporaryDirectory(prefix="weather-rays-") as directory:
            work = Path(directory)

            def run(text, *flags, timed=False):
                (work / "weather_rays.inc").write_text(reference + text, "latin1")
                exe = work / "rays"
                compile_into(work, exe, *flags, "-fno-fast-math", "-ffp-contract=off",
                             "-Wl,--gc-sections", ROOT / "tools/host_weather_rays_test.cpp")
                return subprocess.run([exe] + (["time"] if timed else []),
                                      text=True, capture_output=True, timeout=60)

            for flags in (("-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie"),
                          ("-O3",)):
                result = run(candidate, *flags, timed=flags == ("-O3",))
                self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
                self.assertIn("weather rays PASS", result.stdout)
                print(result.stdout, end="")
            for before, after in (("Particles[kept] = *particleptr", "Particles[kept] = Particles[kept]"),
                                  ("RayStartsClean && stationary", "RayStartsClean"),
                                  ("RayStartsClean = false;\n\t\traystartposition.Set",
                                   "RayStartsClean = true;\n\t\traystartposition.Set"),
                                  ("&& EmitterSize == CheckedEmitterSize", ""),
                                  ("if (RayStartsClean && !(start.X", "if (false && !(start.X")):
                self.assertEqual(candidate.count(before), 1)
                result = run(candidate.replace(before, after))
                self.assertNotEqual(result.returncode, 0)
                self.assertIn("weather mismatch", result.stderr)


if __name__ == "__main__":
    unittest.main()
