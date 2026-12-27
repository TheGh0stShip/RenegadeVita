"""Everything the nine M01 flights can load is on the mission's loading screen.

The flights start together 60 seconds into the mission and choose among many
control files. Their aircraft and paths used to load in that one frame.
"""
from pathlib import Path
import re
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools import merge_play_loads as tool

DATA = ROOT / "retail-pc/Data"


@unittest.skipUnless((DATA / "always.dat").is_file(), "retail archives are not installed")
class FlightPreparationTests(unittest.TestCase):
    def test_every_flight_is_prepared(self):
        archives = tool.Archives(DATA)
        archives.request("", "M01.mix")
        files = {**archives.members, **archives.missions["M01.mix"]}
        script = (ROOT / "upstream/CnC_Renegade/Code/Scripts/Mission01.cpp").read_text(encoding="latin1")
        controllers = re.findall(r"^DECLARE_SCRIPT\(M01_FP_\w+.*?^\};", script, re.S | re.M)
        self.assertEqual(len(controllers), 9)
        flights = {name.lower() for body in controllers
                   for name in re.findall(r'^\s*"(X1A_\w+\.txt)"', body, re.M)}
        self.assertGreater(len(flights), 100)
        needed = set()
        for flight in flights:
            path, offset, size = files[flight]
            with open(path, "rb") as archive:
                archive.seek(offset)
                text = re.sub(r"(?m)^\s*;.*$", "", archive.read(size).decode("latin1"))
            # A path is created by its model name, an aircraft by its preset.
            for name in re.findall(r"Create_Object\s*,?\s*[-\d]+\s*,\s*\"?(X1A_\w+)", text, re.I):
                needed.add(name.upper())
            for name in re.findall(r"Play_Animation\s*,?\s*[-\d]+\s*,\s*\"?[^.\",]+\.([^\",\r\n]+)", text, re.I):
                needed.add(name.strip().upper())
        self.assertGreater(len(needed), 30)
        prepared = {name for mission, kind, name in tool.read_list(tool.LIST.read_text()) if mission == "M01.mix"}
        self.assertFalse(needed - prepared)


if __name__ == "__main__":
    unittest.main()
