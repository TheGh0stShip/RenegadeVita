"""View prewarming should never send truncated keys to the asset manager."""
from pathlib import Path
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
PRELUDE = r"""
#include <cstdio>
#include <cassert>
#include <cstring>
#include <string>
#include <vector>
static std::string model, tree;
static std::vector<std::string> clips, keys;
static unsigned released;
struct StringClass {
    StringClass(bool) {}
    const char *Peek_Buffer() { return ""; }
};
void Get_Render_Obj_Name_From_Filename(StringClass &, const char *) {}
struct HTreeClass {
    const char *Get_Name() const { return tree.c_str(); }
};
struct RenderObjClass {
    const char *Get_Name() { return model.c_str(); }
    HTreeClass *Get_HTree() { static HTreeClass h; return &h; }
    void Release_Ref() { ++released; }
};
struct HAnimClass { void Release_Ref() {} };
struct WW3DAssetManager {
    static WW3DAssetManager *Get_Instance() { static WW3DAssetManager a; return &a; }
    RenderObjClass *Create_Render_Obj(const char *) { static RenderObjClass r; return &r; }
    HAnimClass *Get_HAnim(const char *key) {
        keys.emplace_back(key);
        static HAnimClass h;
        return &h;
    }
};
"""
CASES = r"""
static void Check(size_t size, size_t hierarchy)
{
    model = "F_GM_" + std::string(size - 5, 'A');
    tree = std::string(hierarchy, 'B');
    clips.clear();
    keys.clear();
    unsigned count = 0, animations = 0, misses = 0, before = released;
    auto warm = [](const char *name) { clips.emplace_back(name); return true; };
    assert(Prepare_First_Person_Weapon("sample", count, animations, misses, warm));
    assert(released == before + 1);
    std::vector<std::string> wanted;
    if (size < 64) wanted.push_back("F_CM_" + model.substr(5));
    assert(wanted == clips && count == 1 + wanted.size());
    wanted.clear();
    for (auto prefix : {tree + ".F_GA_", std::string("F_SKELETON.F_HA_")}) {
        for (std::string state : {"IDLE", "FIRE", "RELOD", "ENTER", "EXIT"}) {
            if (state == "ENTER" && prefix[0] == 'B') break;
            const std::string key = prefix + model.substr(5) + "_" + state;
            if (key.size() < 128) wanted.push_back(key);
        }
    }
    assert(keys == wanted && animations == wanted.size() && animations + misses == 8);
}

int main()
{
    for (size_t model_size = 6; model_size < 160; ++model_size) {
        for (size_t tree_size : {1, 15, 63, 64, 85, 127, 128, 256})
            Check(model_size, tree_size);
    }
}
"""


class ViewCacheKeys(unittest.TestCase):
    def test_exact_keys_only(self):
        header = (ROOT / "port/platform/a35_weapon_view_prepare.h").read_text()
        start = header.index("template <typename ClipLoader>")
        function = header[start:header.index("\n}", start) + 2]
        with tempfile.TemporaryDirectory(prefix="renegade-view-cache-") as folder:
            source = Path(folder) / "test.cpp"
            program = Path(folder) / "test"
            source.write_text(PRELUDE + function + CASES)
            subprocess.run(["c++", "-std=c++17", "-O1", "-g", "-no-pie",
                            "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                            source, "-o", program], check=True)
            subprocess.run([program], check=True)


if __name__ == "__main__":
    unittest.main()
