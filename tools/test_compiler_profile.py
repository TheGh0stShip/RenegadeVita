"""Branch counts: dump, store and the files a profile guided build reads."""
import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import compiler_profile as tool

NAME = "/work/build/CMakeFiles/game.dir/work/port/staging/ww3d2/mesh.cpp"


def unit(functions):
    # The compiler's library writes no summary; the tool has to add one.
    body = tool.write_unit(functions, tool.compiler_version("13.3.0"), 0)
    return body[:16] + body[32:]


def dump(path, units, count=None):
    data = b"RVPROF1\n"
    for name, body in units.items():
        name = (name + ".gcda").encode()
        data += b"N" + struct.pack("<I", len(name)) + name
        for at in range(0, len(body), 7):
            part = body[at:at + 7]
            data += b"D" + struct.pack("<I", len(part)) + part
    data += b"E" + struct.pack("<II", 4, len(units) if count is None else count)
    path.write_bytes(data)
    return path


class CompilerProfile(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.source = self.root / "staging/ww3d2/mesh.cpp"
        self.source.parent.mkdir(parents=True)
        self.source.write_text("int a;\n")
        self.functions = [[1, 2, 3, [5, 0, 7]], [4, 5, 6, [0, 0]], [7, 8, 9, []]]

    def test_dumps_add_up_and_reach_the_compiler(self):
        one = dump(self.root / "a.bin", {NAME: unit(self.functions)})
        units = tool.collect(self.root, [one, one])
        self.assertEqual(units["staging/ww3d2/mesh.cpp"]["functions"][0], [1, 2, 3, [10, 0, 14]])
        tool.store(self.root / "frames.prof", units)
        used, changed = tool.use(tool.load(self.root / "frames.prof"), self.root, "/b/game.dir",
                                 self.root / "out", tool.compiler_version("15.2.0"))
        self.assertEqual((used, changed), (["staging/ww3d2/mesh.cpp"], []))
        data = (self.root / "out/#b#game.dir#staging#ww3d2#mesh.cpp.gcda").read_bytes()
        self.assertEqual(data[:8], b"adcg*25B")
        self.assertEqual(struct.unpack_from("<IiII", data, 16), (0xa1000000, 8, 1, 14))
        self.assertEqual(tool.read_unit("x", data[:16] + data[32:])[1][3], [0, 0])

    def test_a_changed_source_gets_no_counts(self):
        units = tool.collect(self.root, [dump(self.root / "a.bin", {NAME: unit(self.functions)})])
        self.source.write_text("int b;\n")
        self.assertEqual(tool.use(units, self.root, "/b", self.root / "out", 0),
                         ([], ["staging/ww3d2/mesh.cpp"]))
        self.assertEqual(list((self.root / "out").iterdir()), [])

    def test_a_dump_that_was_cut_off_is_refused(self):
        whole = dump(self.root / "a.bin", {NAME: unit(self.functions)}).read_bytes()
        for size in (20, len(whole) - 9, len(whole) - 1):
            (self.root / "b.bin").write_bytes(whole[:size])
            with self.assertRaises(tool.BadProfile):
                tool.read_dump(self.root / "b.bin")
        with self.assertRaises(tool.BadProfile):
            tool.read_dump(dump(self.root / "c.bin", {NAME: unit(self.functions)}, 2))

    def test_dumps_of_different_builds_do_not_mix(self):
        one = dump(self.root / "a.bin", {NAME: unit(self.functions)})
        self.functions[0][2] = 99
        two = dump(self.root / "b.bin", {NAME: unit(self.functions)})
        with self.assertRaises(tool.BadProfile):
            tool.collect(self.root, [one, two])


if __name__ == "__main__":
    unittest.main()
