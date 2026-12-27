"""The loading screen knows every soldier and vehicle that scripts create."""
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools import list_script_presets as tool

DATA = ROOT / "retail-pc/Data"

SOURCE = '''
	Commands->Create_Object("Nod_Apache", pos);
	const char *who[] = { "Civ_Resist_v0a", "Civ_Not_There" };	// chosen by number
	Commands->Create_Sound("GDI_Thanks_Twiddler", pos, obj);
	// Commands->Create_Object("Nod_Commented", pos);
	Commands->Attach_Script(scene, "Test_Cinematic", "Shared_Drop.txt");
	Commands->Attach_Script(scene, "Test_Cinematic", "Own_Drop.txt");
'''
SCENE = ('-1\tCreate_Real_Object,\t1, "nod_rocketsoldier_1off", 0\n'
         ';-1\tCreate_Real_Object,\t2, "nod_unused", 0\n'
         '0\tCreate_Object,\t3, "XG_Rope"\n5\tcreate_real_object, 4, "NOD_Apache", 0\n')


class ScriptPresetTests(unittest.TestCase):
    def test_sources(self):
        known = {"nod_apache", "civ_resist_v0a", "gdi_thanks_twiddler", "nod_commented", "nod_rocketsoldier_1off",
                 "nod_unused"}
        found = tool.presets(SOURCE, {"shared_drop.txt": SCENE}.get, lambda name: name.lower() in known)
        self.assertEqual([name.lower() for name in found], ["civ_resist_v0a", "nod_apache", "nod_rocketsoldier_1off"])

    def test_shipped_table_is_complete(self):
        if not DATA.is_dir():
            self.skipTest("retail data is not available")
        found = tool.table(DATA)
        self.assertEqual(tool.HEADER.read_text(), tool.header(found) + tool.source_notice.kept(tool.HEADER))
        self.assertIn("nod_rocketsoldier_1off", [name.lower() for name in found["M05.mix"]])

    def test_the_loading_screen_uses_it(self):
        text = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        walk = text[text.index("static std::vector<const VehicleGameObjDef *> Warm_Level_Cinematic_Preset_Models("):]
        walk = walk[:walk.index("\n}\n")]
        use = walk.index("for (const ScriptPreset &entry : ScriptPresets)")
        self.assertLess(use, walk.index("for (const std::string &preset : presets) {\n\t\tif (Loading_Must_Stop("))


if __name__ == "__main__":
    unittest.main()
