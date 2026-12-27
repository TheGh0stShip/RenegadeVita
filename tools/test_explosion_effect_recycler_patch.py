import unittest
import subprocess
import tempfile
from pathlib import Path
from tools.original_owner_source_replay import replay_to_patch

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / "tools/stage_sources.sh"
RUNTIME = ROOT / "port/platform/vita/a31_vita_runtime.cpp"
ORIGINAL = ROOT / "upstream/CnC_Renegade/Code/Combat/explosion.cpp"
STAGED = ROOT / "staging/combat/explosion.cpp"


def spawn_code(path):
    """Return everything the original explosion manager defines."""
    text = path.read_text(encoding="latin1")
    return text[text.index("ExplosionManager::Create_Explosion_At("):].rstrip()


class ExplosionEffectRecyclerPatchTests(unittest.TestCase):
    def test_preload_and_spawn_share_the_physics_prototype_name(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            replay_to_patch(root, 'combat', ('effectrecycler.cpp',),
                            'combat-a36-effect-prototype-name.patch')
            source = (root / 'effectrecycler.cpp').read_text(encoding='latin1')
            self.assertIn('Preload_Effect(Effect_Prototype_Name(def),tm,count);', source)
            self.assertIn('Spawn_Effect(Effect_Prototype_Name(def),tm,def->Get_Lifetime());', source)
            begin = source.index('static StringClass Effect_Prototype_Name(')
            helper = source[begin:source.index('\n}', begin)+2]
            program = r"""
#include <cassert>
#include <cstring>
#include <strings.h>
#include <string>
#define stricmp strcasecmp
struct TimedDecorationPhysDefClass {
    const char *name;
    const char *Get_Model_Name() { return name; }
};
struct StringClass : std::string {
    using std::string::string;
    int Get_Length() const { return int(size()); }
    void Erase(int start, int count) { erase(start, count); }
};
""" + helper + r"""
int main() {
    auto check = [](const char *raw, const char *expected) {
        TimedDecorationPhysDefClass def{raw};
        assert(Effect_Prototype_Name(&def) == expected);
        assert(def.name == raw);
    };
    check("always\\explosions\\nod_light_tank\\ag_ltank_exp1.w3d", "ag_ltank_exp1");
    check("folder.with.dots/effects\\ring.W3D", "ring");
    check("fire.w3D", "fire");
    check("tank.turret", "tank.turret");
    check("E_SMOKE", "E_SMOKE");
    check("foo.w3d.other", "foo.w3d.other");
    check(".w3d", ".w3d");
    check("", "");
}
"""
            path = root / 'lookup.cpp'
            path.write_text(program)
            subprocess.run(['g++', '-std=c++17', '-Wall', '-Werror', str(path),
                            '-o', str(root / 'lookup')], check=True)
            subprocess.run([str(root / 'lookup')], check=True)

    def test_campaign_effects_keep_original_spawn_and_fresh_emitter_paths(self):
        stage = STAGE.read_text()
        runtime = RUNTIME.read_text()
        self.assertNotIn("combat-a35-prepared-effect-cache.patch", stage)
        self.assertNotIn("combat-a35-explosion-effect-recycler.patch", stage)
        self.assertNotIn("Prepare_Explosion_Render_Objects", runtime)
        self.assertIn("original_spawn_path=1", runtime)
        # The reuse pool marks every object as pre-lit and restarts emitters
        # that the original keeps hidden, so explosions must not use it.
        self.assertEqual(spawn_code(STAGED), spawn_code(ORIGINAL))
        self.assertNotIn("EffectRecycler", STAGED.read_text(encoding="latin1"))


if __name__ == "__main__":
    unittest.main()
