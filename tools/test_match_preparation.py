"""Bounded match loading, original model ownership and the two-round storage check."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.run_match_bot_matrix import LEVELS, preparation

ROOT = Path(__file__).resolve().parents[1]


class MatchPreparationTests(unittest.TestCase):
    def test_original_loader_selection_and_stops(self):
        probe = r"""
#include "a35_match_preparation.h"
#include <cassert>
#include <cstring>
#include <set>
#include <string>

struct Object { int releases = 0; void Release_Ref() { ++releases; } };
struct Assets {
    std::set<std::string> names;
    Object model;
    bool fail = false;
    bool Load_3D_Assets(const char *name) {
        assert(strstr(name, ".w3d") && names.emplace(name).second);
        return !fail;
    }
    Object *Create_Render_Obj(const char *name) {
        assert(name[strlen(name)-1] == '_' && !strchr(name, '.') && names.emplace(name).second);
        return fail ? nullptr : &model;
    }
};

int main(int argc, char **argv)
{
    using namespace A35MatchPreparation;
    const auto absent = [](const char *) { return false; };
    const auto allow = [] { return true; };
    unsigned all = 0;
    assert(argc == 15);
    for (int i = 1; i < argc; ++i) {
        const unsigned map = Select(argv[i]);
        assert(map && !(all & map) && (map & (map - 1)) == 0);
        all |= map;
        Assets assets;
        const Result r = Prepare(map, assets, absent, allow);
        assert(!r.stopped && !r.missing && !r.present && r.named == r.loaded);
        assert(r.loaded == assets.names.size() && r.named >= 2 && r.named <= 40);
        int parents = 0;
        for (auto &name : assets.names) parents += name.back() == '_';
        assert(parents == assets.model.releases);
        assert((assets.names.count("v_nod_hrvstr.w3d") != 0) == (map == GlacierFlying));
        unsigned logos = 0, effects = 0;
        const auto count = Pictures(map, [&](const char *s) { assert(!strncmp(s, "hud_", 4)); ++logos; },
            [&](const char *s) { assert(strncmp(s, "hud_", 4)); ++effects; });
        assert(logos == 2 && count == logos + effects && effects <= 2);
        if (map == Field) assert(count == 4);
        if (map == Practice) assert(count == 2);
    }
    assert(Select("sKiRmIsH00.MiX") == Practice && Select("C&c_fIeLd.mix") == Field);
    for (const char *level : {"", "M09.mix", "C&C_Field_X.mix", "C&C_Field.mix/extra"}) assert(!Select(level));
    assert(!Select(nullptr));
    Assets assets;
    const auto never = [] { assert(false); return false; };
    assert(!Prepare(0, assets, absent, never).named);
    const auto no_picture = [](const char *) { assert(false); };
    assert(!Pictures(0, no_picture, no_picture));
    unsigned calls = 0;
    const auto stopped = Prepare(GlacierFlying, assets, absent, [&] { return ++calls <= 3; });
    assert(stopped.named == 40 && stopped.loaded == 3 && stopped.stopped && calls == 4);
    Assets cached;
    auto seen = [](const char *file) { assert(strstr(file, ".w3d")); return true; };
    auto r = Prepare(Field, cached, seen, allow);
    assert(r.named == 3 && r.present == 2 && r.loaded == 1 && cached.model.releases == 1);
    Assets failing;
    failing.fail = true;
    r = Prepare(Field, failing, absent, allow);
    assert(r.missing == r.named && !r.loaded && !failing.model.releases);
}
"""
        names = ["Skirmish00.mix" if level == "Practice" else f"C&C_{level}.mix" for level in LEVELS]
        with tempfile.TemporaryDirectory() as d:
            test = Path(d) / "match"
            subprocess.run(["c++", "-std=c++17", "-I", str(ROOT / "port/platform"),
                            "-fsanitize=address,undefined", "-x", "c++", "-", "-o", test],
                           input=probe, text=True, check=True)
            subprocess.run([test, *names], check=True)

    def test_each_round_requires_its_own_evidence(self):
        class MemberNames:
            def find(self, archive, start, length):
                return {1: "a.wav", 2: "b.w3d", 3: "c.dds", 4: "d.tga"}.get(start, "unknown@offset")

        def check(text):
            return preparation(text, "Field", MemberNames())["passed"]

        block = ("a31.match_preparation map=C&C_Field.mix named=3 present=1 loaded=2 missing=0 "
                 "random_and_objects_unchanged=1\n"
                 "a31.shared_files map=C&C_Field.mix left_out=0 failed=0 waited_ms=8\n"
                 "a31.play_storage frame=3 archive=always.dat start=1 length=100\n"
                 "a31.play_trace members=1 opens=9\n")
        first = "a31.hardware_equivalent_cycle=1\n" + block
        both = first + "a31.hardware_equivalent_cycle=2\n"
        self.assertTrue(check(both + block))
        for bad in [first, both, both + block + block, both + block + "a31.play_picture frame=7 name=x.tga\n"]:
            self.assertFalse(check(bad))
        for before, after in [("Field", "City"), ("members=1", "members=2"), ("opens=9", "opens=0"),
                              ("missing=0", "missing=1"), ("unchanged=1", "unchanged=0"),
                              ("loaded=2", "loaded=1"), ("failed=0", "failed=4"),
                              ("play_trace", "absent"), ("length=100", "length=")]:
            self.assertFalse(check(both + block.replace(before, after)), before)
        for n in range(2, 6):
            self.assertFalse(check(both + block.replace("start=1", f"start={n}")))


if __name__ == "__main__":
    unittest.main()
