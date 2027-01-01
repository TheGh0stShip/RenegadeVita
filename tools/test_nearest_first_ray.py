"""Rays of rain and snow search the nearer branch first and find what the original order finds."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / "staging"


def read(relative):
    return (STAGE / relative).read_text(encoding="latin-1")


def ray_class():
    text = read("wwphys/physcoltest.h")
    first = text.index("class PhysRayCollisionTestClass : public")
    return text[first:text.index("\n};", first) + 4]


def search():
    text = read("wwphys/physaabtreecull.cpp")
    first = text.index("static inline bool Has_Pose(")
    last = text.index("bool PhysAABTreeCullClass::Cast_Ray_Recursive", first)
    return text[first:text.index("\n}", last) + 3]


MATHS = ("colmathaabox", "colmathline", "lineseg", "tri", "wwmath", "matrix3", "matrix3d")


def compile_into(directory, output, *arguments):
    command = ["c++", "-std=gnu++17", "-O1", "-fpermissive", "-w",
               "-ffunction-sections", "-fdata-sections", "-DNDEBUG=1",
               "-D_UNIX=1", "-DRENEGADE_HOST_ABI_TEST=1", "-DRENEGADE_VITA_PORT=1",
               "-include", str(ROOT / "port/compatibility/include/msvc_compat.h"),
               "-I", str(directory)]
    for relative in ("port/platform", "port/compatibility/include", "staging/ww3d2", "staging/wwmath",
                     "staging/wwlib", "staging/wwsaveload", "upstream/CnC_Renegade/Code/wwdebug"):
        command += ["-I", str(ROOT / relative)]
    subprocess.run(command + [str(a) for a in arguments] + ["-o", str(output)], cwd=ROOT, check=True)


class NearestFirstRayTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.maths = tempfile.TemporaryDirectory(prefix="renegade-nearest-first-")
        cls.objects = []
        for name in MATHS:
            cls.objects.append(Path(cls.maths.name) / (name + ".o"))
            compile_into(cls.maths.name, cls.objects[-1], "-c", STAGE / "wwmath" / (name + ".cpp"))

    @classmethod
    def tearDownClass(cls):
        cls.maths.cleanup()

    def build_and_run(self, directory, source):
        directory = Path(directory)
        (directory / "ray_class_under_test.inc").write_text(ray_class(), encoding="latin-1")
        (directory / "ray_search_under_test.inc").write_text(source, encoding="latin-1")
        compile_into(directory, directory / "test", ROOT / "tools/nearest_first_ray_test.cpp",
                     *self.objects, "-Wl,--gc-sections")
        return subprocess.run([str(directory / "test")], cwd=directory, capture_output=True, text=True)

    def test_answers_are_the_original_ones(self):
        with tempfile.TemporaryDirectory(prefix="renegade-nearest-first-") as directory:
            result = self.build_and_run(directory, search())
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("PASS", result.stdout)

    def test_faults_are_detected(self):
        source = search()
        for old, new in (
                # an equal hit of the back loses
                ("nextafterf(nearest,1.0f)", "nearest"),
                # the next larger fraction stays behind
                ("raytest.Result->Fraction = nearest;", ""),
                # the farther branch first
                ("Vector3::Dot_Product(center,dir) < ", "Vector3::Dot_Product(center,dir) > "),
                # Lose one child, discard a hit or cut off pose updates.
                ("node = node->Front ? node->Front : node->Back;", "node = node->Front;"),
                ("res |= Cast_Ray_Recursive(node->Back,raytest);", "res |= false;"),
                ("res |= Cast_Node_Objects(Scene,node,raytest);", "res = Cast_Node_Objects(Scene,node,raytest);"),
                ("(!raytest.Is_Enough() || Has_Pose(obj))", "!raytest.Is_Enough()"),
                ("node = back ? back : front;", "node = front;"),
                ("node = back ? back : front;", "node = back;"),
                ("if (!node) return res;", "if (!node) return false;"),
                ("raytest.Cull_Box(front->Box)",
                 "raytest.Cull_Geometry(front->Box.Center - front->Box.Extent,"
                 "front->Box.Center + front->Box.Extent)")):
            with self.subTest(new=new), tempfile.TemporaryDirectory(prefix="renegade-nearest-first-") as directory:
                self.assertEqual(source.count(old), 1)
                self.assertNotEqual(self.build_and_run(directory, source.replace(old, new)).returncode, 0)

    def test_box_separation_faults_are_detected(self):
        header = read("ww3d2/coltest.h")
        for old, new in (
                ("offset > extent - WWMath::Min", "offset >= extent - WWMath::Min"),
                ("-offset > extent + WWMath::Max", "-offset >= extent + WWMath::Max"),
                ("Separated(offset.Y,extent.Y,move.Y)", "Separated(offset.Y,extent.Y,move.X)")):
            with self.subTest(old=old), tempfile.TemporaryDirectory(prefix="renegade-ray-box-") as directory:
                self.assertEqual(header.count(old), 1)
                (Path(directory) / "coltest.h").write_text(header.replace(old, new), encoding="latin-1")
                result = self.build_and_run(directory, search())
                self.assertNotEqual(result.returncode, 0)
                self.assertIn("ray.Cull_Box(box) == ray.Cull(box)", result.stderr)

    def test_only_the_weather_asks_for_it(self):
        users = {path.relative_to(STAGE).as_posix(): path.read_text(encoding="latin-1").count("NearestFirst = true;")
                 for folder in ("combat", "commando", "scripts", "wwphys", "ww3d2")
                 for path in sorted((STAGE / folder).glob("*.cpp"))
                 if "NearestFirst = " in path.read_text(encoding="latin-1")}
        self.assertEqual(users, {"combat/WeatherMgr.cpp": 2})
        self.assertEqual(read("combat/WeatherMgr.cpp").count("Scene->Cast_Ray (raytest);"), 2)
        # They begin a metre above the level, so no box can hold their start. In a box
        # (StartBad) the order of the search would decide the answer.
        weather = read("combat/WeatherMgr.cpp")
        extents = weather.index("scene->Get_Level_Extents (SceneMin, SceneMax);")
        self.assertIn("SceneMax.Z += 1.0f;", weather[extents:extents + 400])
        self.assertEqual(weather.count("raycaststartpoint (raystartposition + scenemaxoffset);"), 2)

    def test_rays_and_drops_are_timed_apart(self):
        update = read("combat/WeatherMgr.cpp").split("bool WeatherSystemClass::Update", 1)[1].split("\n}\n", 1)[0]
        self.assertEqual(update.count('WWPROFILE("Weather Rays");'), 2)
        self.assertEqual(update.count('WWPROFILE("Weather Drops");'), 1)
        profile = (ROOT / "port/platform/vita/renegade_vita_frame_profile.cpp").read_text(encoding="utf-8")
        watched = profile.split("static const char *const fixed[] = {", 1)[1].split("};", 1)[0]
        for name in ("Weather Rays", "Weather Drops"):
            self.assertIn('"%s"' % name, watched)


if __name__ == "__main__":
    unittest.main()
