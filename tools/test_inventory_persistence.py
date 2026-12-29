"""Original inventory serialization, optional explicit-empty tag and legacy files."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.original_owner_source_replay import ROOT, replay_to_patch

SOURCE = ROOT / "staging/combat/weapons.cpp"


class InventoryPersistenceTests(unittest.TestCase):
    def test_source_replay(self):
        with tempfile.TemporaryDirectory() as directory:
            replay_to_patch(directory, "combat", [SOURCE.name],
                            "combat-inventory-empty-save.patch")
            self.assertEqual((Path(directory) / SOURCE.name).read_bytes(), SOURCE.read_bytes())

    def test_optional_field_round_trip(self):
        source = SOURCE.read_text(encoding="latin1")

        def span(begin, end):
            pos = source.index(begin)
            return source[pos:source.index(end, pos)]

        tags = span("enum\t{\n\tCHUNKID_VARIABLES", "bool\tWeaponClass::Save")
        save = span("WRITE_SAFE_MICRO_CHUNK( csave, MICROCHUNKID_CLIP_ROUNDS",
                    "WRITE_SAFE_MICRO_CHUNK( csave, MICROCHUNKID_BURST_TIMER")
        mark = span("// Old saves use this pair", "csave.End_Chunk();")
        read = span("case MICROCHUNKID_CLIP_ROUNDS:", "READ_SAFE_MICRO_CHUNK( cload, MICROCHUNKID_BURST_TIMER")
        check = span("// The optional field", "// In an unknown state")
        migration = span("// Preserve the original migration", "return loaded && variables_seen")
        code = r"""
#include <cassert>
#include <cstring>
#include <vector>
#include <algorithm>
@tags@
static_assert(MICROCHUNKID_CLIP_ROUNDS == 18 && MICROCHUNKID_INVENTORY_ROUNDS == 19);
static_assert(XXXMICROCHUNKID_OWNER_ERROR_ANGLE == 32 && MICROCHUNKID_EXPLICIT_EMPTY == 33);
struct Field {
    int id;
    int value;
    unsigned width;
    bool short_read = false;
    int Cur_Micro_Chunk_ID() {return id;}
    unsigned Cur_Micro_Chunk_Length() {return width;}
    unsigned Read(void *p, unsigned n) {
        assert(n == width && n <= sizeof(value));
        if (short_read) return 0;
        std::memcpy(p, &value, n);
        return n;
    }
};
using Fields = std::vector<Field>;
#define WRITE_SAFE_MICRO_CHUNK(out,id,value,type) out.push_back({id,value,sizeof(type)})
#define WRITE_MICRO_CHUNK(out,id,value) out.push_back({id,value,sizeof(value)})
Fields save(int ClipRounds, int InventoryRounds) {
    Fields csave;
    @save@
    @mark@
    return csave;
}
int load(Fields fields, bool old_reader = false) {
    struct Def {int ClipSize;} def{31}, *Definition=&def;
    int ClipRounds = 0, InventoryRounds = 0;
    bool loaded = true, clip_seen = false, inventory_seen = false, explicit_empty = false;
    for (auto cload : fields) {
        if (old_reader && cload.id == 33) continue;
        switch (cload.id) {
            @read@
            default: break;
        }
    }
    @check@
    @migration@
    return loaded ? ClipRounds : -999;
}
int main() {
    for (int n : {0, 1, 2, 99}) for (int r : {-3, -1, 0, 4}) {
        Fields f = save(n, r);
        const bool ambiguous = n == 0 && r < 0;
        assert(f.size() == (ambiguous ? 3u : 2u));
        assert(f[0].id == 18 && f[0].value == n && f[0].width == 4);
        assert(f[1].id == 19 && f[1].value == r && f[1].width == 4);
        if (ambiguous) assert(f[2].id == 33 && f[2].value == 1 && f[2].width == 1);
        assert(load(f) == n);
        assert(load(f, true) == (ambiguous ? 31 : n));
        std::reverse(f.begin(), f.end());
        f.push_back({210, 0, 1});
        assert(load(f) == n);
    }
    Field a{18,0,4}, b{19,-1,4}, marker{33,1,1};
    assert(load({a,b}) == 31);
    assert(load({{245,1,1},a,b}) == 31);
    assert(load({a,marker}) == -999 && load({b,marker}) == -999);
    assert(load({a,b,marker,marker}) == -999);
    assert(load({{18,1,4},b,marker}) == -999 && load({a,{19,1,4},marker}) == -999);
    for (int version : {0, 2, 255}) assert(load({a,b,{33,version,1}}) == -999);
    for (int i : {0,1,2}) {
        Fields f{a,b,marker};
        f.push_back(f[i]);
        assert(load(f) == -999);
        f.pop_back();
        f[i].short_read = true;
        assert(load(f) == -999);
        f[i].short_read = false;
        for (unsigned width : {0u, 2u, 5u}) {
            f[i].width = width;
            assert(load(f) == -999);
        }
    }
}
"""
        for token, fragment in {"tags": tags, "save": save, "mark": mark,
                                "read": read, "check": check, "migration": migration}.items():
            code = code.replace("@" + token + "@", fragment)
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / "roundtrip"
            subprocess.run(["g++", "-std=c++17", "-O1", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", exe],
                           input=code, text=True, check=True)
            subprocess.run([exe], check=True, timeout=10)


if __name__ == "__main__":
    unittest.main()
