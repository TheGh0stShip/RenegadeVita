"""The grid of moving objects opens the cells which hold something and no others."""
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / "staging"
if not __package__:
    sys.path.insert(0, str(ROOT))
LEAF = re.compile(r"(void GridCullSystemClass::collect_objects_in_leaf\([^)]*\)\s*\{)")
SOURCES = ("wwmath/cullsys.cpp", "wwmath/colmath.cpp", "wwmath/colmathobbobb.cpp",
           "wwmath/colmathfrustum.cpp", "wwmath/colmathaabox.cpp", "wwmath/colmathobbox.cpp",
           "wwmath/colmathplane.cpp", "wwmath/frustum.cpp", "wwmath/obbox.cpp", "wwmath/aabox.cpp",
           "wwmath/matrix3.cpp", "wwmath/matrix3d.cpp", "wwmath/matrix4.cpp", "wwmath/quat.cpp",
           "wwmath/lineseg.cpp", "wwmath/tri.cpp", "wwmath/wwmath.cpp",
           "wwlib/refcount.cpp", "wwlib/chunkio.cpp", "wwlib/ramfile.cpp", "wwlib/wwfile.cpp")


COUNTED = '''#include "colmath.h"
extern int g_grid_box_tests;
static CollisionMath::OverlapType Counted_Overlap_Test(const OBBoxClass &obbox,const AABoxClass &box)
{
	g_grid_box_tests++;
	return CollisionMath::Overlap_Test(obbox,box);
}
'''


# Faults are injected only in the private copy. No engine-wide allocator hook.
def instrument_box_lists(source):
    allocations = (
        ("new (std::nothrow) GridBoxList;", "fail_list ? NULL : new (std::nothrow) GridBoxList;"),
        ("capacity <= MaxEntries ?", "!fail_rows && capacity <= MaxEntries ?"),
    )
    for old, new in allocations:
        assert source.count(old) == 1, old
        source = source.replace(old, new)
    visit = "if (CollisionMath::Overlap_Test(box,bounds) != CollisionMath::OUTSIDE)"
    assert source.count(visit) == 1
    source = source.replace(visit, "++g_grid_aa_tests;\n\t\t" + visit)
    return "extern int g_grid_aa_tests;\nbool fail_list = false, fail_rows = false;\n" + source + r"""
bool Check_List(CullableClass *object, unsigned live, unsigned capacity)
{
    GridLinkClass *link = GridBoxList::Link(object);
    const GridBoxList *list = link->Boxes;
    if (!capacity) return !list && !link->Prev && link->BoxIndex == live;
    if (!list || list->Live != live || list->Capacity != capacity ||
        list->Used > capacity || list->Used > 2 * live) return false;
    unsigned found = 0;
    for (unsigned i = 0; i < list->Used; ++i) {
        if (CullableClass *p = list->Rows[i].Object) {
            auto member = GridBoxList::Link(p);
            if (member->Boxes != list || member->BoxIndex != i) return false;
            ++found;
        }
    }
    return found == live;
}
"""


def compile_flags(flags):
    command = ["c++", "-std=gnu++17", "-O1", "-fpermissive", "-w", *flags,
               "-ffunction-sections", "-fdata-sections", "-DNDEBUG=1",
               "-D_UNIX=1", "-DRENEGADE_HOST_ABI_TEST=1", "-DRENEGADE_VITA_PORT=1",
               "-include", str(ROOT / "port/compatibility/include/msvc_compat.h")]
    return command


def includes(first):
    folders = [str(first)] + [str(ROOT / name) for name in (
        "port/compatibility/include", "staging/wwmath", "staging/wwlib",
        "staging/wwsaveload", "upstream/CnC_Renegade/Code/wwdebug")]
    return [part for folder in folders for part in ("-I", folder)]


def build_library(directory, flags=()):
    """The files every variant links, which do not know the grid."""
    objects = []
    for name in SOURCES:
        target = Path(directory) / (Path(name).stem + ".o")
        subprocess.run([*compile_flags(flags), *includes(directory), "-c", str(STAGE / name),
                        "-o", str(target)], cwd=ROOT, check=True, stderr=subprocess.DEVNULL)
        objects.append(str(target))
    return objects


def build_and_run(directory, library, source=None, header=None, flags=()):
    """Build the test with a copy of the grid which counts the cells it opens."""
    directory = Path(directory)
    source = source or (STAGE / "wwmath/gridcull.cpp").read_text(encoding="latin-1")
    counted, leaves = LEAF.subn(r"\1 extern int g_grid_leaf_calls; g_grid_leaf_calls++;", source)
    assert leaves == 4, leaves
    assert counted.count("CollisionMath::Overlap_Test(obbox,") == 1
    counted = counted.replace("CollisionMath::Overlap_Test(obbox,",
                              "Counted_Overlap_Test(obbox,")
    counted = counted.replace('#include "gridcull.h"', '#include "gridcull.h"\n' + COUNTED, 1)
    assert COUNTED in counted
    if "-DGRID_TEST_MIRRORS" in flags:
        counted = instrument_box_lists(counted)
        # Exercise both real PVS leaf bodies on the same objects. The test
        # table records every lookup, including objects outside the frustum.
        marker = "inline void PhysGridCullClass::collect_visible_objects_in_leaf\n"
        for name, base in (("original", ROOT / "upstream/CnC_Renegade/Code"), ("current", STAGE)):
            text = (base / "wwphys/physgridcull.cpp").read_text(encoding="latin-1")
            assert text.count(marker) == 1
            begin = text.index("\n{", text.index(marker))
            end = text.index("\n}", begin) + 2
            (directory / f"leaf-{name}.inc").write_text(text[begin:end] + "\n", encoding="latin-1")
    (directory / "gridcull.cpp").write_text(counted, encoding="latin-1")
    if header is not None:
        (directory / "gridcull.h").write_text(header, encoding="latin-1")
    executable = directory / "test"
    subprocess.run([*compile_flags(flags), *includes(directory),
                    str(ROOT / "tools/grid_used_cells_test.cpp"), str(directory / "gridcull.cpp"),
                    *library, "-Wl,--gc-sections", "-o", str(executable), "-lpthread"],
                   cwd=ROOT, check=True)
    return subprocess.run([str(executable)], capture_output=True, text=True)


def read(relative):
    return (STAGE / relative).read_text(encoding="latin-1")


class GridUsedCellsTests(unittest.TestCase):
    def test_grid_patch_replays_against_upstream(self):
        from tools.original_owner_source_replay import replay_to_patch
        files = ("gridcull.cpp", "gridcull.h", "cullsys.cpp", "cullsys.h")
        with tempfile.TemporaryDirectory(prefix="renegade-grid-") as directory:
            replay_to_patch(directory, "wwmath", files, "wwmath-grid-box-lists.patch")
            old = {name: (Path(directory) / name).read_bytes() for name in files}
        patch = "wwmath-grid-frustum-rejection.patch"
        # The later ray patch also touches colmath.h. Verify both sides of
        # that change so the grid replay still checks its exact output.
        with tempfile.TemporaryDirectory(prefix="ray-header-") as directory:
            header, _ = replay_to_patch(directory, "wwmath", ("colmath.h",), "wwphys-static-ray-boxes.patch")
            self.assertEqual((Path(directory) / "colmath.h").read_bytes(), (STAGE / "wwmath/colmath.h").read_bytes())
        with tempfile.TemporaryDirectory(prefix="grid-growth-") as directory:
            growing, _ = replay_to_patch(directory, "wwmath", ("gridcull.cpp", "gridcull.h"),
                                         "wwmath-growing-grid-bounds.patch")
            for name in growing:
                self.assertEqual((Path(directory) / name).read_bytes(),
                                 (STAGE / "wwmath" / name).read_bytes())
        with tempfile.TemporaryDirectory(prefix="grid-bounds-") as directory:
            grid, _ = replay_to_patch(directory, "wwmath", ("gridcull.cpp",), "wwmath-grid-list-bounds.patch")
            self.assertEqual((Path(directory) / "gridcull.cpp").read_bytes(),
                             growing["gridcull.cpp"].encode("latin-1"))
            header["gridcull.h"] = growing["gridcull.h"]
            header.update(grid)
        for component, names in (("wwmath", (*files, "colmath.h", "colmathfrustum.h")),
                                 ("wwphys", ("physgridcull.cpp",))):
            with tempfile.TemporaryDirectory(prefix="frustum-replay-") as directory:
                before, _ = replay_to_patch(directory, component, names, patch)
                for name in names:
                    if name in old:
                        self.assertEqual(before[name].encode("latin-1"), old[name])
                    expected = header[name].encode("latin-1") if name in header else (STAGE / component / name).read_bytes()
                    self.assertEqual((Path(directory) / name).read_bytes(), expected)

    def test_same_objects_in_the_same_order(self):
        with tempfile.TemporaryDirectory(prefix="renegade-grid-") as directory:
            flags = ("-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
                     "-DGRID_TEST_MIRRORS")
            result = build_and_run(directory, build_library(directory, flags), flags=flags)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("PASS growing grid", result.stdout)
            self.assertIn("PASS dense grid", result.stdout)
            self.assertIn("PASS cells=", result.stdout)

    def test_wrong_lookups_are_detected(self):
        source, header = read("wwmath/gridcull.cpp"), read("wwmath/gridcull.h")
        row = "for (int cell=next_used_cell(address,row_end); cell<row_end; cell=next_used_cell(cell+1,row_end)) {"
        self.assertEqual(source.count(row), 4)
        self.assertEqual(header.count("address = (address | 31) + 1;"), 1)
        common = tempfile.TemporaryDirectory(prefix="renegade-grid-")
        self.addCleanup(common.cleanup)
        library = build_library(common.name)
        with tempfile.TemporaryDirectory(prefix="renegade-grid-") as directory:
            self.assertEqual(build_and_run(directory, library).returncode, 0)
        for old, new, expected in (
                # the walk over every cell
                (row, "for (int cell=address; cell<row_end; cell++) {", "FAIL only cells"),
                # a cell stays in use when its last object has left
                ("if (Cells[address] == NULL) {", "if (false) {", "FAIL only cells"),
                # a cell is empty when one of its objects has left
                ("if (Cells[address] == NULL) {", "if (true) {", "FAIL "),
                # every object near the box takes the full test
                ("if (finite && (sum - sum == 0.0f)) {", "if (false) {", "FAIL a gap along"),
                # an object whose place is not a number
                ("if (finite && (sum - sum == 0.0f)) {", "if (true) {", "FAIL same objects"),
                # sides which meet are no gap
                ("(WWMath::Fabs(dx) > reach.X + box.Extent.X)", "(WWMath::Fabs(dx) >= reach.X + box.Extent.X)",
                 "FAIL same objects")):
            with self.subTest(new=new), tempfile.TemporaryDirectory(prefix="renegade-grid-") as directory:
                self.assertIn(old, source)
                result = build_and_run(directory, library, source.replace(old, new))
                self.assertNotEqual(result.returncode, 0)
                self.assertIn(expected, result.stdout)
        with tempfile.TemporaryDirectory(prefix="renegade-grid-") as directory:
            result = build_and_run(directory, library, header=header.replace(
                "address = (address | 31) + 1;", "address += 32;"))
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("FAIL ", result.stdout)

    def test_every_change_of_a_cell_is_noted(self):
        source = read("wwmath/gridcull.cpp")
        self.assertEqual(source.count("link_object_to_list(&(Cells[address]),obj);"), 1)
        self.assertEqual(source.count("unlink_object_from_list(&(Cells[address]),obj);"), 1)
        self.assertEqual(source.count("&(Cells["), 2)
        self.assertEqual(source.count("allocate_cells();"), 2)
        self.assertEqual(source.count("Cells = new CullableClass"), 1)
        for path in sorted(STAGE.rglob("*")):
            if path.suffix.lower() in (".cpp", ".h") and path.name.lower() != "gridcull.cpp":
                text = path.read_text(encoding="latin-1")
                if "GridCullSystemClass" in text:
                    self.assertIsNone(re.search(r"(?<!\w)Cells\s*(\[[^\]]*\])?\s*=(?!=)|&\s*\(?\s*Cells\b", text), path)

    def test_visible_objects_use_the_same_walk(self):
        text = read("wwphys/physgridcull.cpp")
        body = text.split("const FrustumClass & frustum,VisTableClass * pvs)\n", 1)[1].split("\n}", 1)[0]
        self.assertIn("for (int cell=next_used_cell(address,row_end); cell<row_end; "
                      "cell=next_used_cell(cell+1,row_end)) {\n"
                      "\t\t\t\t\tcollect_visible_objects_in_leaf(frustum,*pvs,cell);", body)
        self.assertLess(body.index("next_used_cell"), body.index("address += CellCount[0];"))


if __name__ == "__main__":
    unittest.main()
