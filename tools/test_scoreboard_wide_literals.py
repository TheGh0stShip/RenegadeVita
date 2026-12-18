"""Keep original scoreboard placeholders on the Windows UTF-16 ABI."""
from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[1]


class ScoreboardWideLiterals(unittest.TestCase):
    def test_optional_rank_column_matches_heading(self):
        for name in ("player.cpp", "playermanager.cpp"):
            source = (ROOT / "staging/commando" / name).read_text("latin1")
            self.assertNotIn('GameModeManager::Find("WOL")->', source)
            self.assertIn("wol_mode != NULL && wol_mode->Is_Active() && is_verbose", source)

    def test_player_and_team_placeholders_are_utf16(self):
        for relative in ("staging/commando/player.cpp", "staging/commando/team.cpp"):
            source = (ROOT / relative).read_text("latin1")
            self.assertEqual(source.count('substring.Format(L"%-8s", L"-");'), 2)
            self.assertNotIn('substring.Format(L"%-8s", "-");', source)


if __name__ == "__main__":
    unittest.main()
