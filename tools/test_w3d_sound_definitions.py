"""W3D sound objects embed a sound definition that no manager registers."""
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
SAVELOAD = ROOT / "staging/wwsaveload"


class W3DSoundDefinitionTests(unittest.TestCase):
    def test_unregistered_definition_with_id_zero_loads(self):
        # All ten sound objects in the retail archives carry ID 0: the A10,
        # C-130, Chinook and Orca loops and the M01 and M03 intro aircraft.
        text = (SAVELOAD / "definition.cpp").read_text(encoding="latin1")
        body = text[text.index("DefinitionClass::Load_Variables"):]
        body = body[:body.index("\n}")]
        self.assertIn("fields_seen == 0x03U", body)
        self.assertNotIn("loaded_id != 0", body)

    def test_manager_still_rejects_id_zero(self):
        text = (SAVELOAD / "definitionmgr.cpp").read_text(encoding="latin1")
        body = text[text.index("DefinitionMgrClass::Load_Objects"):]
        body = body[:body.index("\n}")]
        self.assertIn("definition->Get_ID() == 0 ||", body)


if __name__ == "__main__":
    unittest.main()
