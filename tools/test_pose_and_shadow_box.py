"""Poses and shadow boxes nobody uses are not computed, and nothing else changes."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

ANIMOBJ = (
    "void Animatable3DObjClass::Set_Transform(const Matrix3D &m)",
    "void Animatable3DObjClass::Set_Position(const Vector3 &v)",
    "const Matrix3D &	Animatable3DObjClass::Get_Bone_Transform(int boneindex)",
    "void Animatable3DObjClass::Capture_Bone(int boneindex)",
    "void Animatable3DObjClass::Release_Bone(int boneindex)",
    "void Animatable3DObjClass::Control_Bone(",
    "void Animatable3DObjClass::Update_Sub_Object_Transforms(void)",
    "bool Animatable3DObjClass::Simple_Evaluate_Bone(int boneindex, Matrix3D *tm) const",
    "void Animatable3DObjClass::Set_HTree(HTreeClass * new_htree)",
    "void Animatable3DObjClass::Validate_Pose(void)",
    "bool Animatable3DObjClass::Has_Blended_Animation_Sounds(void) const",
)
HLOD = (
    "void HLodClass::Get_Obj_Space_Bounding_Box(AABoxClass & box) const",
    "void HLodClass::Play_Bounding_Box_Sounds(void)",
)

def function(source, signature):
    start = source.index("\n" + signature) + 1
    return source[start:source.index("\n}", start) + 2]


def sources(models):
    read = lambda path: path.read_text(encoding="latin-1")
    animobj, hlod = read(models / "animobj.cpp"), read(models / "hlod.cpp")
    parts = [function(animobj, signature) for signature in ANIMOBJ if "\n" + signature in animobj]
    setters = animobj.split("\nvoid Animatable3DObjClass::Set_Animation\n")
    for body in setters[1:]:
        if "HAnimClass * motion1" in body.split(")", 1)[0] or "HAnimComboClass" in body.split(")", 1)[0]:
            parts.append("void Animatable3DObjClass::Set_Animation\n" + body[:body.index("\n}") + 2])
    parts += [function(hlod, signature) for signature in HLOD if "\n" + signature in hlod]
    return "\n".join(parts), shadow_decision(read(ROOT / "staging/wwphys/dynamicshadowmanager.cpp"))


def shadow_decision(source):
    """Update_Shadow up to the point where the shadow is certain."""
    body = function(source.replace("\r\n", "\n"), "void DynamicShadowManagerClass::Update_Shadow(void)")
    head = body[:body.index("	/*\n	** Find dominant light source.")]
    return head.replace("#if SINGLE_SHADOW_CODE	", "") + "	Shadow = &projector;\n}\n"


def original(directory):
    """The files as they are without the change."""
    folder = Path(directory) / "original"
    folder.mkdir()
    for name in ("animobj.cpp", "animobj.h", "hlod.cpp", "hlod.h"):
        shutil.copy(ROOT / "staging/ww3d2" / name, folder)
    subprocess.run(["patch", "--batch", "-R", "-F0", "-p1", "-d", str(folder), "-i",
                    str(ROOT / "port/patches/ww3d2-a36-valid-pose-reuse.patch")], check=True, capture_output=True)
    pose = sources(folder)[0]
    assert "Validate_Pose" not in pose and "Update_Sub_Object_Transforms();" in pose
    return pose


FLAGS = ["c++", "-std=gnu++17", "-O1", "-fpermissive", "-w", "-ffunction-sections",
         "-fdata-sections", "-DNDEBUG=1", "-D_UNIX=1", "-DRENEGADE_HOST_ABI_TEST=1",
         "-DRENEGADE_VITA_PORT=1",
         "-include", str(ROOT / "port/compatibility/include/msvc_compat.h")]
for folder in ("port/compatibility/include", "staging/wwmath", "staging/wwlib",
               "staging/wwsaveload", "upstream/CnC_Renegade/Code/wwdebug"):
    FLAGS += ["-I", str(ROOT / folder)]


def run(source, objects):
    with tempfile.TemporaryDirectory(prefix="renegade-pose-") as directory:
        (Path(directory) / "staged.inc").write_text(source, encoding="latin-1")
        executable = Path(directory) / "test"
        subprocess.run(FLAGS + ["-I", directory, str(ROOT / "tools/pose_and_shadow_box_test.cpp")]
                       + objects + ["-Wl,--gc-sections", "-o", str(executable)], cwd=ROOT, check=True)
        result = subprocess.run([str(executable)], capture_output=True, text=True, timeout=60)
        if result.returncode:
            raise AssertionError(result.stderr)
        return result.stdout, int(result.stderr)


class PoseAndShadowBoxTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.folder = tempfile.TemporaryDirectory(prefix="renegade-pose-math-")
        cls.addClassCleanup(cls.folder.cleanup)
        cls.objects = []
        for name in ("wwmath", "matrix3d", "quat"):
            cls.objects.append(str(Path(cls.folder.name) / (name + ".o")))
            subprocess.run(FLAGS + ["-c", str(ROOT / "staging/wwmath" / (name + ".cpp")),
                                    "-o", cls.objects[-1]], cwd=ROOT, check=True)
        cls.pose, cls.shadow = sources(ROOT / "staging/ww3d2")
        cls.original_shadow = shadow_decision(
            (ROOT / "upstream/CnC_Renegade/Code/wwphys/dynamicshadowmanager.cpp").read_text(encoding="latin-1"))
        cls.expected, cls.original_poses = run(original(cls.folder.name) + cls.original_shadow, cls.objects)

    def same(self, source):
        return run(source, self.objects)[0] == self.expected

    def test_nothing_a_player_notices_changes(self):
        output, poses = run(self.pose + self.shadow, self.objects)
        self.assertGreater(output.count("sound "), 1000)
        self.assertGreater(output.count("shadow removed"), 100)
        self.assertTrue(output == self.expected)
        self.assertLess(poses, self.original_poses * 0.95)

    def test_a_missing_part_is_detected(self):
        for old, new in (
                ("if (Get_Container() != NULL || PoseOutdated || !Is_Hierarchy_Valid() || Are_Sub_Object_Transforms_Dirty()) {\n		Update_Sub",
                 "if (false) {\n		Update_Sub"),
                ("Get_Container() != NULL || ", ""),
                ("PoseOutdated || !Is", "!Is"),
                ("Capture_Bone(boneindex); \n		PoseOutdated = true;", "Capture_Bone(boneindex); "),
                ("Release_Bone(boneindex); \n		PoseOutdated = true;", "Release_Bone(boneindex); "),
                ("	// the new tree has not been posed yet\n	PoseOutdated = true;\n", "")):
            with self.subTest(old=old):
                self.assertEqual(self.pose.count(old), 1)
                self.assertFalse(self.same(self.pose.replace(old, new) + self.original_shadow))

    def test_a_shadow_exit_before_the_box_keeps_the_sounds(self):
        box = "	AABoxClass objbox;\n"
        self.assertEqual(self.original_shadow.count(box), 1)
        exit_early = """	if ((shadow_mode == PhysicsSceneClass::SHADOW_MODE_NONE) && (model != NULL)) {
		%s
		Release_Shadow();
		return;
	}
"""
        sounds = "if (!ForceUseBlobBox) ((HLodClass *)model)->Play_Bounding_Box_Sounds();"
        silent = self.pose + self.original_shadow.replace(box, exit_early % "" + box)
        self.assertFalse(self.same(silent))
        self.assertTrue(self.same(self.pose + self.original_shadow.replace(box, exit_early % sounds + box)))
        half = self.pose.replace("ModeInterp.Motion1->Has_Embedded_Sounds())", "false)")
        self.assertNotEqual(half, self.pose)
        self.assertFalse(self.same(half + self.original_shadow.replace(box, exit_early % sounds + box)))


if __name__ == "__main__":
    unittest.main()
