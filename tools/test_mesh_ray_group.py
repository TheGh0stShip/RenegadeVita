"""Replay the complete mesh group patch, then exercise its actual HLOD traversal."""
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

OWNERS = ("coltest.h", "hlod.h", "hlod.cpp", "mesh.cpp", "meshgeometry.h",
          "meshgeometry.cpp", "meshmdlio.cpp", "rendobj.h", "rendobj.cpp")


def implementation(source, signature):
    start = source.index(signature)
    return source[start:source.index("\n}", start) + 2] + "\n"


def prepare(d):
    before, _ = replay_to_patch(d, "ww3d2", OWNERS, "ww3d2-pose-mesh-rays.patch")
    # Team visibility also changes RenderObj. Require its patch to consume
    # the exact ray-group output and still compare the result to staging.
    render_owners = ("rendobj.cpp", "rendobj.h")
    expected = {name: (d / name).read_bytes() for name in render_owners}
    intermediate, _ = replay_to_patch(d, "ww3d2", render_owners, "combat-tt-team-visibility.patch")
    if any(intermediate[name].encode("latin-1") != data for name, data in expected.items()):
        raise AssertionError("unexpected RenderObj change between ray grouping and team visibility")
    files = {}
    for name in OWNERS:
        path = d / name
        data = path.read_bytes()
        if data != (STAGE / "ww3d2" / name).read_bytes():
            raise AssertionError(f"unexpected staged {name}")
        files[name] = data.decode("latin-1")
        path.unlink()

    render = files["rendobj.h"]
    begin = render.index("void Invalidate_Parent_Mesh_Rays(")
    end = render.index("\n\t}", render.index("void Track_Mesh_Ray_Child(", begin)) + 3
    (d / "mesh_invalidate.inc").write_text(render[begin:end] + "\n", encoding="latin-1")
    shape = files["meshgeometry.h"]
    begin = shape.index("void Set_Flag(FlagsType")
    (d / "mesh_flags.inc").write_text(shape[begin:shape.index("\n\t}", begin) + 3] + "\n")
    body = files["rendobj.cpp"]
    hlod = files["hlod.cpp"]
    cast = "bool HLodClass::Cast_Ray("
    (d / "mesh_group.inc").write_text(
        implementation(body, "static inline bool Check_Is_Transform_Identity(")
        + implementation(body, "void RenderObjClass::Set_Container(")
        + implementation(body, "void RenderObjClass::Set_Transform(")
        + implementation(body, "void RenderObjClass::Set_Position(")
        + implementation(hlod, "static inline bool Refresh_Part_For_Ray(")
        + implementation(hlod, "unsigned HLodClass::Missed_Mesh_Parts(")
        + implementation(before["hlod.cpp"], cast).replace(cast, "bool HLodClass::Reference(")
        + implementation(hlod, cast), encoding="latin-1")


class MeshRayGroupTests(unittest.TestCase):
    def test_groups_match_leaves_and_visit_survivors_in_order(self):
        with tempfile.TemporaryDirectory(prefix="renegade-mesh-groups-") as directory:
            d = Path(directory)
            prepare(d)
            compile_into(d, d / "check", "-O3", "-ffp-contract=off", "-fno-strict-aliasing",
                         "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                         "-fno-omit-frame-pointer", ROOT / "tools/mesh_ray_group_test.cpp",
                         *(STAGE / "wwmath" / (name + ".cpp") for name in MATHS), "-Wl,--gc-sections")
            result = subprocess.run([d / "check"], cwd=d, capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("PASS", result.stdout)


if __name__ == "__main__":
    unittest.main()
