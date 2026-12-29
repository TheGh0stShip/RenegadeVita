"""Logs of played missions become the lists the loading screen prepares."""
from pathlib import Path
import struct
import sys
import tempfile
import unittest
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools import merge_play_loads as tool


def chunk(kind, body, nested=True):
    return struct.pack("<II", kind, len(body) | (0x80000000 if nested else 0)) + body


def animation(name, hierarchy):
    header = struct.pack("<I16s16sII", 0x40001, name.encode(), hierarchy.encode(), 10, 30)
    return chunk(0x200, chunk(0x201, header, False))


def archive(path, members):
    data, entries, names = b"", b"", b""
    for name, body in members.items():
        entries += struct.pack("<III", zlib.crc32(name.upper().encode()), 16 + len(data), len(body))
        data += body
        names += bytes([len(name) + 1]) + name.encode() + b"\0"
    table = 16 + len(data)
    path.write_bytes(struct.pack("<4sIII", b"MIX1", table, table + 4 + len(entries), 0) + data +
                     struct.pack("<I", len(members)) + entries + struct.pack("<I", len(members)) + names)


LOG = """A4 level preparation: begin owner=initial-load archive=M13.mix campaign=1
A4 M13 soldier animation preparation: soldiers=13 styles=0011000000 named=131
A4 play-load v1: window=0 first=0 omitted=0 4:m:300:sfx_orca.w3d 5:m:900:H_A_D3B4.w3d 6:m:800:h_a_j04c.w3d 7:m:700:Boom.w3d
A4 play-load v1: window=1 first=0 omitted=0 130:m:600:H_A_F2A0.w3d 130:a:650:VF_A10.VF A10 131:s:500:Bang.wav 131:s:70:Always.dat 131:m:90:gone.w3d
A4 play-load v1: window=1 first=5 omitted=0 132:m:400:f_gm_c4-r.w3d
pilot: assist all_weapons
A4 play-load v1: window=2 first=0 omitted=0 300:m:9000:f_gm_ionc.w3d 301:m:950:boom.w3d
A4 level preparation: begin owner=restart archive=M01.mix campaign=1
A4 w3d-load v1: window=9 calls=2 frame_us=1 peak_us=70 lookup_us=2 worst_calls=1 worst_peak_us=60 worst_member=boom.w3d name=f_gm_ionc.w3d
A4 play-load v1: window=0 first=0 omitted=0 0:a:0:S_A_HUMAN.H_A_J04C 0:a:0:S_B_HUMAN.NOT_THERE
"""


def dependency_list(*names):
    names = b"".join(b"\x01" + bytes([len(name) + 1]) + name.encode() + b"\0" for name in names)
    return struct.pack("<II", 0x04020527, len(names)) + names


class MergePlayLoadsTests(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.addCleanup(self.folder.cleanup)
        folder = Path(self.folder.name)
        archive(folder / "always.dat", {
            "rig.w3d": chunk(0x100, chunk(0x101, struct.pack("<I16s", 1, b"RIG"), False)),
            "mixed.w3d": chunk(0x100, chunk(0x101, struct.pack("<I16s", 1, b"MIXED"), False)) + chunk(0x700, b""),
            "H_A_D3B4.w3d": animation("H_A_D3B4", "S_A_HUMAN"),
            "H_A_J04C.w3d": animation("H_A_J04C", "S_A_HUMAN"),
            "H_A_F2A0.w3d": animation("H_A_F2A0", "S_A_HUMAN"),
            "VF A10.w3d": animation("VF A10", "VF_A10"),
            "boom.w3d": chunk(0x700, b"") + animation("boom", "boom"),
            "always.dep": dependency_list("TRACER.w3d", "h_b_x01.W3D"),
            "tracer.w3d": chunk(0, b""), "h_b_x01.w3d": animation("h_b_x01", "S_B_HUMAN"),
            "p_armor.w3d": chunk(0, b"")})
        archive(folder / "Always2.dat", {"f_gm_ionc.w3d": chunk(0, b""), "f_gm_c4-r.w3d": chunk(0, b"")})
        archive(folder / "M13.mix", {"sfx_orca.w3d": chunk(0xA00, b"")})
        self.archives = tool.Archives(folder)

    def test_merge(self):
        known = tool.merge({}, LOG, self.archives)
        self.assertEqual(known, {
            ("M13.mix", "a", "S_A_HUMAN.H_A_J04C"): 800,
            # Style F is not in the level, so nothing prepares it.
            ("M13.mix", "a", "S_A_HUMAN.H_A_F2A0"): 600,
            ("M13.mix", "a", "VF_A10.VF A10"): 650,
            ("M13.mix", "m", "BOOM"): 950,
            ("M13.mix", "m", "SFX_ORCA"): 300,  # from the mission's own archive
            ("M13.mix", "s", "bang.wav"): 500,
            ("M01.mix", "m", "BOOM"): 60,
            ("M01.mix", "a", "S_A_HUMAN.H_A_J04C"): 0})
        self.assertEqual(tool.merge(dict(known), LOG, self.archives), known)
        text = tool.write_list(known)
        self.assertEqual(tool.read_list(text), known)
        self.assertLess(text.index("BOOM"), text.index("S_A_HUMAN"))
        header = tool.write_header(known)
        self.assertIn('{ "M13.mix", RecordedFirstUse::Animation, "S_A_HUMAN.H_A_J04C" }', header)
        self.assertNotIn("bang.wav", header)

    def test_standalone_hierarchy_and_mixed_model(self):
        log = "RVFIRST1 M11.mix\nm 17 RiG.w3d\nm 31 mixed.w3d\nEND 2\n"
        known = tool.merge({}, log, self.archives)
        self.assertEqual(known, {("M11.mix", "h", "RIG"): 17, ("M11.mix", "m", "MIXED"): 31})
        self.assertIn("RecordedFirstUse::Hierarchy", tool.write_header(known))
        self.assertEqual(tool.read_list(tool.write_list(known)), known)

    def test_shared_files_need_no_entry(self):
        log = ("A4 level preparation: begin owner=initial-load archive=M13.mix campaign=1\n"
               "A4 play-load v1: window=0 first=0 omitted=0 4:m:300:tracer.w3d 5:m:9:H_B_X01.w3d "
               "6:a:8:S_B_HUMAN.H_B_X01 7:m:7:p_armor.w3d 8:m:6:sfx_orca.w3d 9:m:5:p_gone.w3d\n")
        self.assertEqual(tool.merge({}, log, self.archives), {("M13.mix", "m", "SFX_ORCA"): 6})
        self.assertIn("xg_ionc", tool.shared_families())

    def test_a_list_kept_by_a_console(self):
        kept = ("RVFIRST1 M13.mix\nm 300 sfx_orca.w3d\nm 800 H_A_J04C.w3d\n"
                "m 5 gone.w3d\ns 0 Bang two.wav\nEND 4\n")
        self.assertEqual(tool.merge({}, kept, self.archives), {
            ("M13.mix", "m", "SFX_ORCA"): 300,
            ("M13.mix", "a", "S_A_HUMAN.H_A_J04C"): 800,
            ("M13.mix", "s", "bang two.wav"): 0})

    def test_limit(self):
        known = {("M01.mix", "m", f"N{i}"): i for i in range(300)}
        header = tool.write_header(known)
        self.assertEqual(header.count("M01.mix"), tool.PER_MISSION)
        self.assertIn('"N299"', header)
        self.assertNotIn('"N100"', header)

    def test_shipped_table_matches_its_list(self):
        known = tool.read_list(tool.LIST.read_text())
        self.assertEqual(tool.LIST.read_text(), tool.write_list(known))
        self.assertEqual(tool.HEADER.read_text(),
                         tool.write_header(known) + tool.source_notice.kept(tool.HEADER))
        always = tool.prepared_animations("")
        self.assertGreater(len(always), 60)
        self.assertFalse([k for k in known if k[2] in always])


if __name__ == "__main__":
    unittest.main()
