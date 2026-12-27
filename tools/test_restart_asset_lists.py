"""A restart reads the same asset lists as the first start of a level."""
from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[1]
RUNTIME = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()


class RestartLoadsWhatTheStartLoads(unittest.TestCase):
    def test_always_list_is_not_read_again(self):
        source = (ROOT / 'staging/combat/combat.cpp').read_text(errors='replace')
        self.assertNotIn('Load_Always_Assets()', source)
        self.assertIn('AssetDependencyManager::Load_Level_Assets( lsd_filename );', source)
        self.assertIn('AssetDependencyManager::Load_Level_Assets(selected_archive);', RUNTIME)


if __name__ == '__main__':
    unittest.main()
