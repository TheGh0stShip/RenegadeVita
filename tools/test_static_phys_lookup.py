"""Exercise the staged static-instance index against the original list order."""
import re
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / "staging/wwphys"


def body(source, signature):
    start = source.index("\n{", source.index(signature))
    return source[start:source.index("\n}", start) + 2]


class StaticLookupTest(unittest.TestCase):
    def test_mutation_sites(self):
        scene = (STAGE / "pscene.cpp").read_text("latin1")
        self.assertEqual(re.findall(r"StaticObjList\.(Add\w*|Remove\w*|Reset\w*)\(", scene),
                         ["Add", "Remove"])
        for op in ("Add", "Remove"):
            self.assertRegex(scene, rf"StaticPhysLookup::Invalidate\(\);\s+StaticObjList\.{op}\(")
        load = (STAGE / "phys.cpp").read_text("latin1")
        variables = load.split("case PHYS_CHUNK_VARIABLES:", 1)[1]
        self.assertLess(variables.index("StaticPhysLookup::Invalidate();"),
                        variables.index("PHYS_VARIABLE_INSTANCEID,InstanceID"))
        destructor = body((STAGE / "staticphys.cpp").read_text("latin1"),
                          "StaticPhysClass::~StaticPhysClass(void)")
        self.assertIn("StaticPhysLookup::Invalidate();", destructor)

    def test_real_lookup_and_id_changes(self):
        header = (STAGE / "phys.h").read_text("latin1")
        start = header.index("class StaticPhysLookup\n")
        index = header[start:header.index("\n};", start) + 3]
        setter = header.index("Set_ID(uint32 id)")
        setter = header[setter:header.index("\n\t}", setter) + 3]
        query = body((STAGE / "pscene.cpp").read_text("latin1"),
                     "StaticPhysClass * PhysicsSceneClass::Find_Static_Object(")
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)
            (path / "lookup.inc").write_text(index)
            (path / "setter.inc").write_text("void " + setter)
            (path / "query.inc").write_text(query)
            exe = path / "lookup"
            subprocess.run(["g++", "-std=c++17", "-O1", "-g", "-no-pie",
                            "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                            "-I", str(path), str(ROOT / "tools/static_phys_lookup_test.cpp"),
                            "-o", str(exe)], check=True)
            subprocess.run([exe], check=True, timeout=20)


if __name__ == "__main__":
    unittest.main()
