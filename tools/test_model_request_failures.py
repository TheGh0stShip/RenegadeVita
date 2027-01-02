"""A model file that never loads is read twice at most.

Compiles the staged render object request against small stand-ins.
"""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def function(path, head):
    text = (ROOT / path).read_text(encoding="latin-1").replace("\r\n", "\n")
    start = text.index(head)
    return text[start:text.index("\n}\n", start) + 3]


def run(source):
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / "test.cpp"
        path.write_text(source, encoding="latin-1")
        subprocess.run(["g++", "-std=c++17", "-g", "-w", "-fsanitize=address,undefined",
                        "-I", str(ROOT / "port/compatibility/include"), str(path), "-o", folder + "/test"], check=True)
        subprocess.run([folder + "/test"], check=True)


REQUEST = r"""
#define RENEGADE_VITA_PORT 1
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <strings.h>
#include "renegade_parsed_lod_files.h"
static const int factory = 1;
static auto _TheFileFactory = &factory;
#include <vector>
#define WWPROFILE(x)
#define WWMEMLOG(x)
#define MAX_PATH 260
#define stricmp strcasecmp
static void lstrcpyn(char *to, const char *from, int n) { snprintf(to, n, "%s", from); }
static void lstrcat(char *to, const char *from) { strcat(to, from); }
struct StringClass {
	std::string text; StringClass(const char *t = "", bool = false) : text(t) {}
	const char *Peek_Buffer() const { return text.c_str(); }
	void operator+=(const char *t) { text += t; } operator const char *() const { return text.c_str(); }
};
template <typename T> struct DynamicVectorClass : std::vector<T> {
	int Count() const { return int(this->size()); } void Add(const T &t) { this->push_back(t); }
	void Delete_All() { this->clear(); }
};
struct RenderObjClass { void Set_Name(const char *) {} };
struct PrototypeClass { RenderObjClass object; RenderObjClass *Create() { return &object; } };
struct AssetStatusClass { static AssetStatusClass *Peek_Instance() { static AssetStatusClass one; return &one; }
	void Report_Load_On_Demand_RObj(const char *) {} void Report_Missing_RObj(const char *) { ++missing; } int missing = 0; };
struct WW3DAssetManager {
	bool WW3D_Load_On_Demand = true; PrototypeClass proto; std::string known; int loads = 0, good_from = 1000;
	PrototypeClass *Find_Prototype(const char *n) { return known == n ? &proto : nullptr; }
	int parents = 0;
	bool Load_3D_Assets(const char *n) {
		if (n[0] == '.') {
			++parents;
			if (!strcmp(n,"..\\RIG_L1.w3d") && parents == 2) { known = "RIG_L1.B"; return true; }
			return false;
		}
		++loads;
		if (!strcmp(n, "late.w3d") && loads >= good_from) { known = "late"; return true; } return false; }
	RenderObjClass *Create_Render_Obj_For_LOD(const char *name, StringClass *parsed_file);
};
"""

REQUEST_MAIN = r"""
int main()
{
	WW3DAssetManager assets;
	for (int i = 0; i < 9; ++i) assert(!assets.Create_Render_Obj_For_LOD(i & 1 ? "e_19_Aflame1" : "E_19_AFLAME1", nullptr));
	assert(assets.loads == 2 && AssetStatusClass::Peek_Instance()->missing == 9);
	// One failed read is tried again.
	assets.loads = 0; assets.good_from = 2;
	assert(!assets.Create_Render_Obj_For_LOD("late", nullptr) && assets.Create_Render_Obj_For_LOD("late", nullptr));
	// Somebody else brought the object: it is found, whatever failed before.
	assets.known = "e_19_Aflame1";
	assert(assets.Create_Render_Obj_For_LOD("e_19_Aflame1", nullptr));
	// Earlier successful dependency read, missing child and a parent-directory hit.
	auto &files = RenegadeParsedLodFiles::Get();
	files.Remember(&assets, _TheFileFactory, "RIG_L1.w3d");
	assets.loads = assets.parents = 0;
	StringClass parsed;
	assert(!assets.Create_Render_Obj_For_LOD("RIG_L1.A", &parsed));
	assert(assets.Create_Render_Obj_For_LOD("RIG_L1.B", &parsed));
	assert(assets.loads == 0 && assets.parents == 2);
	// Detached and non-hierarchical requests are not suppressed.
	assert(!assets.Create_Render_Obj_For_LOD("RIG_L1.C", nullptr));
	assert(!assets.Create_Render_Obj_For_LOD("RIG_L1", &parsed));
	assert(assets.loads == 2);
	files.Clear();
	parsed.text.clear();
	assert(!assets.Create_Render_Obj_For_LOD("RIG_L1.D", &parsed) && assets.loads == 3);
	// Only exact bare model names from the same reader can hit.
	for (const char *f : {"A_L1.w3d", "C_NOD_SNIPER_L1.w3d"}) {
		files.Remember(&assets, &factory, f);
		assert(files.Has(&assets, &factory, f));
		assert(!files.Has(&assets, &files, f) && !files.Has(&files, &factory, f));
	}
	for (const char *f : {"", "C_NOD_SNIPER_L1.W3D", "..\\A_L1.w3d", "x/A_L1.w3d", "ANIM.w3d",
			"TOO_LONG_FOOO_L2.w3d", "L1", "A_L0", "a_La.w3d", "a_L0.w3d.xyz"}) {
		files.Remember(&assets, &factory, f);
		assert(!files.Has(&assets, &factory, f));
	}
	for (int i = 0; i < 420; ++i) {
		char name[20];
		snprintf(name, sizeof(name), "RING%d_L1.w3d", i);
		files.Remember(&assets, &factory, name);
	}
	assert(files.Has(&assets, &factory, "A_L1.w3d"));
	assert(!files.Has(&assets, &factory, "RING419_L1.w3d"));
}
"""


class ModelRequestFailureTests(unittest.TestCase):
    def test_failed_file_is_read_twice_at_most(self):
        text = (ROOT / "staging/ww3d2/assetmgr.cpp").read_text(encoding="latin-1").replace("\r\n", "\n")
        start = text.index("static DynamicVectorClass<StringClass> s_unresolved_loaded_prototypes;")
        state = text[start:text.index("#endif", start)]
        run(REQUEST + state + function("staging/ww3d2/assetmgr.cpp",
            "RenderObjClass * WW3DAssetManager::Create_Render_Obj_For_LOD(") + REQUEST_MAIN)
        self.assertIn("s_failed_prototype_loads.Delete_All();",
                      function("staging/ww3d2/assetmgr.cpp", "void WW3DAssetManager::Free_Assets("))


if __name__ == "__main__":
    unittest.main()
