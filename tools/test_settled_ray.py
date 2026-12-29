"""Sight checks and lamps end their ray once the answer is settled, with the original answer."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / "staging"


def read(relative):
    return (STAGE / relative).read_text(encoding="latin-1")


def ray_box_source():
    text = read("ww3d2/hlod.cpp")
    first = text.index("static bool Axes_Are_Square(")
    last = text.index("bool HLodClass::Add_Ray_Box(", first)
    return text[first:text.index("\n}", last) + 2] + "\n"


def build_and_run(directory, source, header=None):
    directory = Path(directory)
    executable = directory / "test"
    source = "class HLodClass;\nstatic bool Add_Part_Ray_Box(RenderObjClass *,int,Vector3 &,Vector3 &);\n" + source
    (directory / "ray_box_under_test.inc").write_text(source, encoding="latin-1")
    if header is not None:
        (directory / "coltest.h").write_text(header, encoding="latin-1")
    command = ["c++", "-std=gnu++17", "-O1", "-fpermissive", "-w",
               "-ffunction-sections", "-fdata-sections", "-DNDEBUG=1",
               "-D_UNIX=1", "-DRENEGADE_HOST_ABI_TEST=1", "-DRENEGADE_VITA_PORT=1",
               "-include", str(ROOT / "port/compatibility/include/msvc_compat.h"),
               "-I", str(directory)]
    for relative in ("port/platform", "port/compatibility/include", "staging/ww3d2", "staging/wwmath",
                     "staging/wwlib", "staging/wwsaveload",
                     "upstream/CnC_Renegade/Code/wwdebug"):
        command += ["-I", str(ROOT / relative)]
    for name in ("tools/settled_ray_test.cpp", "staging/wwmath/colmathaabox.cpp",
                 "staging/wwmath/colmathline.cpp", "staging/wwmath/lineseg.cpp",
                 "staging/wwmath/tri.cpp", "staging/wwmath/wwmath.cpp",
                 "staging/wwmath/matrix3.cpp", "staging/wwmath/matrix3d.cpp"):
        command.append(str(ROOT / name))
    command += ["-Wl,--gc-sections", "-o", str(executable)]
    subprocess.run(command, cwd=ROOT, check=True)
    return subprocess.run([str(executable)], cwd=directory, capture_output=True, text=True)


def body(relative, name):
    return read(relative).split(name, 1)[1].split("\n}", 1)[0]


class SettledRayTests(unittest.TestCase):
    def test_answers_are_the_original_ones(self):
        with tempfile.TemporaryDirectory(prefix="renegade-settled-ray-") as directory:
            result = build_and_run(directory, ray_box_source())
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("PASS", result.stdout)

    def test_wrong_boxes_are_detected(self):
        source = ray_box_source()
        for old, new in (
                ("const float ALLOWANCE = 0.05f;", "const float ALLOWANCE = -0.05f;"),
                ("WWMath::Fabs(axes[row][1]) * box.Extent.Y", "axes[row][1] * box.Extent.Y"),
                ("i < AdditionalModels.Count()", "i < 0"),
                ("Matrix3D::Transform_Vector(tm,sphere.Center,&center);", "center = sphere.Center;"),
                ("if (Are_Sub_Object_Transforms_Dirty ()) return false;", ""),
                ("model->Get_Flag(MeshModelClass::SKIN)", "false")):
            with self.subTest(new=new), tempfile.TemporaryDirectory(prefix="renegade-settled-ray-") as directory:
                self.assertEqual(source.count(old), 1)
                self.assertNotEqual(build_and_run(directory, source.replace(old, new)).returncode, 0)

    def test_wrong_entries_are_detected(self):
        header = read("ww3d2/coltest.h")
        for old, new in (
                ("enter = WWMath::Max(enter,WWMath::Min(t0,t1));", "enter = WWMath::Max(enter,WWMath::Max(t0,t1));"),
                ("return WWMath::Max(enter - 0.001f - 0.02f / length,0.0f);", "return WWMath::Max(leave,0.0f);"),
                ("return Result->Fraction < EnoughBelow;", "return Result->Fraction < 1.0f && EnoughBelow > 0.0f;")):
            with self.subTest(new=new), tempfile.TemporaryDirectory(prefix="renegade-settled-ray-") as directory:
                self.assertEqual(header.count(old), 1)
                self.assertNotEqual(build_and_run(directory, ray_box_source(), header.replace(old, new)).returncode, 0)

    def test_every_pose_is_still_refreshed(self):
        cast = body("ww3d2/hlod.cpp", "bool HLodClass::Cast_Ray(")
        self.assertLess(cast.index("Update_Sub_Object_Transforms"), cast.index("raytest.Is_Enough()"))
        self.assertEqual(cast.count("Refresh_Part_For_Ray("), 2)
        tree = "wwphys/physaabtreecull.cpp"
        objects = body(tree, "static inline bool Cast_Node_Objects(")
        self.assertIn("(!raytest.Is_Enough() || Has_Pose(obj))", objects)
        walk = body(tree, "bool PhysAABTreeCullClass::Cast_Ray_Recursive")
        weather = body(tree, "static bool Cast_Weather_Node(")
        self.assertIn("Cast_Node_Objects(Scene,node,raytest)", walk)
        self.assertIn("Cast_Weather_Ray(Scene,node,raytest)", walk)
        start = body(tree, "bool Cast_Weather_Ray(")
        self.assertIn("Cast_Weather_Node(scene,node,raytest,sweep)", start)
        self.assertNotIn("Is_Enough", start)
        self.assertIn("Cast_Node_Objects(scene,node,raytest)", weather)
        self.assertNotIn("Is_Enough", walk + weather)
        for relative in ("wwphys/physgridcull.cpp", "wwphys/pscene_collision.cpp"):
            self.assertNotIn("Is_Enough", read(relative))

    def test_only_two_callers_ask_for_it(self):
        users = [path.relative_to(STAGE).as_posix()
                 for folder in ("combat", "commando", "wwphys", "ww3d2")
                 for path in sorted((STAGE / folder).glob("*.cpp"))
                 if "EnoughBelow" in path.read_text(encoding="latin-1")]
        self.assertEqual(users, ["combat/combatdazzle.cpp", "combat/smartgameobj.cpp"])
        sight = read("combat/smartgameobj.cpp")
        self.assertLess(sight.index("raytest.EnoughBelow = raytest.Entry_Fraction(box_min,box_max);"),
                        sight.index("PhysicsSceneClass::Get_Instance()->Cast_Ray(raytest);"))
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text(encoding="utf-8")
        self.assertEqual(runtime.count("g_renegade_ray_options = Renegade_Ray_Options_Read("), 1)

    def test_no_wheel_ray_uses_the_region(self):
        update = body("wwphys/vehiclephys.cpp", "void VehiclePhysClass::Update_Wheels (void)")
        self.assertLess(update.index("if (!(g_renegade_ray_options & RAY_OPTION_WHEEL_RAYS))"),
                        update.index("Set_Stationary_Collision_Region();"))
        # The list is emptied all the same, as everything after the update has seen it.
        self.assertLess(update.index("Update_Model();"), update.index("Release_Collision_Region();"))
        wheel = read("wwphys/wheel.cpp")
        casts = [line.strip() for line in wheel.splitlines() if "Get_Instance()->Cast_" in line]
        self.assertEqual(casts, ["PhysicsSceneClass::Get_Instance()->Cast_Ray(raytest,false);"])
        self.assertNotIn("Collision_Region", wheel)


if __name__ == "__main__":
    unittest.main()
