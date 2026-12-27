"""The search for what a shadow falls on: fewer tests of boxes and triangles, with the published answers."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
UPSTREAM = ROOT / "upstream/CnC_Renegade/Code"
CROSS = "	p0 = Vector3::Dot_Product(context.D,context.TestAxis);"


def read(path):
    return path.read_text(encoding="latin-1").replace("\r\n", "\n")


def methods(source, name):
    """Every definition of AABTreeClass::name, without the class."""
    found = []
    for match in re.finditer(r"^void AABTreeClass::%s\b" % name, source, re.M):
        body = source[match.start():source.index("\n}", match.start()) + 2]
        found.append(body.replace("AABTreeClass::" + name, name))
    return found


def contexts(header):
    begin = header.index("	struct OBBoxAPTContextStruct")
    end = header.index("	void						Generate_OBBox_APT_Recursive", begin)
    return header[begin:end]


def trees(aabtree):
    parts = {}
    for label, source, header in (("Published", read(UPSTREAM / "ww3d2/aabtree.cpp"), read(UPSTREAM / "ww3d2/aabtree.h")),
                                  ("Staged", aabtree, read(ROOT / "staging/ww3d2/aabtree.h"))):
        text = contexts(header) + "\n".join(methods(source, "Generate_OBBox_APT_Recursive") + methods(source, "Generate_APT"))
        text = text.replace("Generate_APT", label + "_APT").replace("CollisionMath::Intersection_Test", label + "_Test")
        parts[label] = re.sub(r"\b(OBBoxAPTContextStruct|OBBoxRayAPTContextStruct|Generate_OBBox_APT_Recursive)\b", label + r"_\1", text)
    return """
struct TreeUnderTest {
	struct CullNodeStruct {
		Vector3 Min, Max;
		bool leaf;
		unsigned first, count, front, back;
		bool Is_Leaf(void) { return leaf; }
		int Get_Poly_Count(void) { return count; }
		int Get_Poly0(void) { return first; }
		int Get_Front_Child(void) { return front; }
		int Get_Back_Child(void) { return back; }
	};
	struct MeshStub {
		const Vector3 *points; const TriIndex *faces; const Vector4 *planes;
		const Vector3 *Get_Vertex_Array(void) { return points; }
		const TriIndex *Get_Polygon_Array(void) { return faces; }
		const Vector4 *Get_Plane_Array(void) { return planes; }
	} mesh, *Mesh;
	CullNodeStruct *Nodes;
	const unsigned *PolyIndices;
	static unsigned long staged_boxes, staged_triangles, published_boxes, published_triangles;
	TreeUnderTest(CullNodeStruct *nodes, const Vector3 *points, const TriIndex *faces, const Vector4 *planes, const unsigned *order)
		: mesh{points, faces, planes}, Mesh(&mesh), Nodes(nodes), PolyIndices(order) {}
	static bool Staged_Test(const OBBoxClass &box, const AABoxClass &node) { ++staged_boxes; return CollisionMath::Intersection_Test(box, node); }
	static bool Staged_Test(const OBBoxClass &box, const TriClass &tri) { ++staged_triangles; return CollisionMath::Intersection_Test(box, tri); }
	static bool Published_Test(const OBBoxClass &box, const AABoxClass &node) { ++published_boxes; return CollisionMath::Intersection_Test(box, node); }
	static bool Published_Test(const OBBoxClass &box, const TriClass &tri) { ++published_triangles; return Published_Box_Triangle(box, tri); }
""" + parts["Published"] + parts["Staged"] + """
};
unsigned long TreeUnderTest::staged_boxes, TreeUnderTest::staged_triangles, TreeUnderTest::published_boxes, TreeUnderTest::published_triangles;
"""


def build_and_run(directory, triangle=None, faces=None, cull=None, aabtree=None):
    directory = Path(directory)
    published = read(UPSTREAM / "WWMath/colmathobbtri.cpp")
    published = published.replace("bool CollisionMath::Intersection_Test(", "bool Published_Box_Triangle(")
    published = published.replace("bool CollisionMath::Collide\n", "bool Published_Collide\n")
    for name, text in (("published", published), ("staged", triangle or read(ROOT / "staging/wwmath/colmathobbtri.cpp"))):
        head, tail = text.split("OBBox-Triangle Intersection", 1)
        assert tail.count(CROSS) == 1
        text = head + "OBBox-Triangle Intersection" + tail.replace(CROSS, "	++g_%s_cross_axes;\n" % name + CROSS)
        (directory / (name + ".cpp")).write_text("extern unsigned long g_%s_cross_axes;\nunsigned long g_%s_cross_axes;\n" % (name, name) + text,
                                                 encoding="latin-1")
    (directory / "renegade_box_faces.h").write_text(faces or read(ROOT / "port/compatibility/include/renegade_box_faces.h"), encoding="latin-1")
    (directory / "aabtreecull.cpp").write_text(cull or read(ROOT / "staging/wwmath/aabtreecull.cpp"), encoding="latin-1")
    (directory / "published_and_staged_trees.inc").write_text(trees(aabtree or read(ROOT / "staging/ww3d2/aabtree.cpp")), encoding="latin-1")
    command = ["c++", "-std=gnu++17", "-O2", "-fpermissive", "-w", "-ffunction-sections", "-fdata-sections",
               "-DNDEBUG=1", "-D_UNIX=1", "-DRENEGADE_HOST_ABI_TEST=1", "-DRENEGADE_VITA_PORT=1",
               "-include", str(ROOT / "port/compatibility/include/msvc_compat.h"), "-I", str(directory)]
    for relative in ("port/compatibility/include", "staging/wwmath", "staging/wwlib", "staging/wwsaveload", "staging/wwdebug",
                     "upstream/CnC_Renegade/Code/wwdebug"):
        command += ["-I", str(ROOT / relative)]
    command += [str(ROOT / "tools/shadow_box_tests.cpp"), *(str(directory / name) for name in ("published.cpp", "staged.cpp", "aabtreecull.cpp"))]
    command += [str(ROOT / "staging/wwmath" / name) for name in
                ("aabox.cpp", "colmath.cpp", "colmathaabox.cpp", "colmathfrustum.cpp", "colmathobbobb.cpp", "colmathobbox.cpp",
                 "colmathplane.cpp", "colmathsphere.cpp", "cullsys.cpp", "frustum.cpp", "matrix3.cpp", "matrix3d.cpp", "wwmath.cpp")]
    command += [str(ROOT / "staging/wwlib/chunkio.cpp")]
    command += ["-Wl,--gc-sections", "-o", str(directory / "test")]
    subprocess.run(command, cwd=ROOT, check=True)
    return subprocess.run([str(directory / "test")], cwd=directory, capture_output=True, text=True, timeout=300)


class ShadowBoxTests(unittest.TestCase):
    def test_answers_are_the_published_ones(self):
        with tempfile.TemporaryDirectory(prefix="renegade-shadow-boxes-") as directory:
            result = build_and_run(directory)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("PASS", result.stdout)
            print(result.stdout)


if __name__ == "__main__":
    unittest.main()
