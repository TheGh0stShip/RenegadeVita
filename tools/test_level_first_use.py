"""The campaign loading screen prepares what the level's weapons show first.

Compiles the production plan (port/platform/a35_level_first_use.h) and the
production loader against small definitions, and checks the roots, twiddler
choices, use counts, order and the time and memory stops.
"""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "port/platform/vita/a31_vita_runtime.cpp"

STUBS = r"""
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <strings.h>
#include <vector>
#define stricmp strcasecmp
typedef uint32_t uint32;
enum { CLASSID_PHYSICS = 100, CLASSID_TWIDDLERS = 1, CLASSID_GAME_OBJECT_DEF_POWERUP,
	CLASSID_GAME_OBJECT_DEF_SOLDIER, CLASSID_GAME_OBJECT_DEF_VEHICLE, OTHER, EXPLOSION };
struct StringClass {
	std::string text; StringClass(bool) {} StringClass(const char *t = "") : text(t) {}
	const char *Peek_Buffer() const { return text.c_str(); }
};
template <typename T> struct DynamicVectorClass : std::vector<T> {
	using std::vector<T>::vector; int Count() const { return int(this->size()); }
};
struct DefinitionClass {
	uint32 type; const char *name = "definition";
	explicit DefinitionClass(uint32 t) : type(t) {}
	uint32 Get_Class_ID() const { return type; }
	const char *Get_Name() const { return name; }
};
static uint32 SuperClassID_From_ClassID(uint32 id) { return id == CLASSID_PHYSICS ? CLASSID_PHYSICS : 0; }
struct PhysDefClass : DefinitionClass {
	StringClass model; PhysDefClass(const char *m) : DefinitionClass(CLASSID_PHYSICS), model(m) {}
	const StringClass &Get_Model_Name() const { return model; }
};
struct TwiddlerClass : DefinitionClass {
	std::vector<int> ids; TwiddlerClass(std::vector<int> i) : DefinitionClass(CLASSID_TWIDDLERS), ids(i) {}
	int Get_Referenced_Definition_Count() const { return int(ids.size()); }
	int Get_Referenced_Definition_ID(int i) const { return ids[i]; }
};
struct PowerUpGameObjDef : DefinitionClass {
	int phys, weapon; PowerUpGameObjDef(int p, int w) : DefinitionClass(CLASSID_GAME_OBJECT_DEF_POWERUP), phys(p), weapon(w) {}
	int Get_Phys_Def_ID() const { return phys; } int Get_Grant_Weapon_ID() const { return weapon; }
};
struct ArmedGameObjDef : DefinitionClass {
	int explosion, first, second, phys;
	ArmedGameObjDef(uint32 t, int e, int a, int b, int p) : DefinitionClass(t), explosion(e), first(a), second(b), phys(p) {}
	int Get_Phys_Def_ID() const { return phys; }
	int Get_Killed_Explosion_ID() const { return explosion; }
	int Get_Weapon_Def_ID() const { return first; } int Get_Secondary_Weapon_Def_ID() const { return second; }
};
struct WeaponDefinitionClass {
	StringClass Model, BackModel, FirstPersonModel;
	int MuzzleFlashPhysDefID, EjectPhysDefID, PrimaryAmmoDefID, SecondaryAmmoDefID;
};
struct AmmoDefinitionClass { StringClass ModelName, ContinuousEmitterName; int ExplosionDefID; };
static std::map<int, DefinitionClass *> definitions;
static std::map<int, WeaponDefinitionClass> weapon_definitions;
static std::map<int, AmmoDefinitionClass> ammo_definitions;
struct DefinitionMgrClass { static DefinitionClass *Find_Definition(int id, bool twiddle) {
	assert(!twiddle);  // a drawn choice would consume the game's random numbers
	return definitions.count(id) ? definitions[id] : nullptr; } };
struct WeaponManager {
	static WeaponDefinitionClass *Find_Weapon_Definition(int id) { return weapon_definitions.count(id) ? &weapon_definitions[id] : nullptr; }
	static AmmoDefinitionClass *Find_Ammo_Definition(int id) { return ammo_definitions.count(id) ? &ammo_definitions[id] : nullptr; }
};
static void Get_Render_Obj_Name_From_Filename(StringClass &name, const char *file) {
	const char *leaf = strrchr(file, '\\'); name.text = leaf ? leaf + 1 : file;
	name.text = name.text.substr(0, name.text.find('.'));
}
struct PhysicalGameObj { DefinitionClass *definition; const DefinitionClass &Get_Definition() const { return *definition; } };
struct BaseGameObj { PhysicalGameObj *physical; PhysicalGameObj *As_PhysicalGameObj() { return physical; } };
template <typename T> struct SLNode { T *data; SLNode *next; T *Data() { return data; } SLNode *Next() { return next; } };
struct ObjectList { SLNode<BaseGameObj> *head; SLNode<BaseGameObj> *Head() { return head; } } object_list;
struct GameObjManager { static ObjectList *Get_Game_Obj_List() { return &object_list; } };
struct SpawnerDefClass { DynamicVectorClass<int> ids; const DynamicVectorClass<int> &Get_Spawn_Definition_ID_List() const { return ids; } };
struct SpawnerClass { SpawnerDefClass definition; const SpawnerDefClass &Get_Definition() const { return definition; } };
static DynamicVectorClass<SpawnerClass *> spawner_list;
struct SpawnManager { static DynamicVectorClass<SpawnerClass *> Get_Spawner_List() { return spawner_list; } };
"""

LOADER = r"""
struct A31VitaLoadingPresenter { void Render_Original_Progress(const char *) {} };
static uint64_t now, cost; static bool floor_hit; static std::string loaded;
static uint64_t sceKernelGetProcessTimeWide() { return now; }
static bool Level_Preload_Memory_Floor_Reached() { return floor_hit; }
static void Warm_First_Person_Weapon(const char *n, unsigned &, unsigned &, unsigned &) { loaded += std::string(n) + ";"; now += cost; }
static bool A35_Vita_Warm_Render_Obj(const char *n) { loaded += std::string(n) + ";"; now += cost; return strcmp(n, "BROKEN"); }
static bool Prepare_Explosion_Choice(DefinitionClass *d, const char *, unsigned) { loaded += std::string(d ? "boom;" : "none;"); now += cost; return d; }
#define A30_Vita_Log(...) ((void)0)
struct HAnimClass { void Release_Ref() {} };
struct WW3DAssetManager {
	HAnimClass animation;
	static WW3DAssetManager *Get_Instance() { static WW3DAssetManager one; return &one; }
	HAnimClass *Get_HAnim(const char *n) { loaded += std::string("anim ") + n + ";"; now += cost; return &animation; }
	void *Get_HTree(const char *n) { loaded += std::string("tree ") + n + ";"; now += cost; return this; }
	bool Render_Obj_Exists(const char *n) { return !strcmp(n, "KNOWN"); }
};
struct RecordedFirstUse { const char *mission; enum Kind { Model, Animation, Hierarchy } kind; const char *name; };
static const RecordedFirstUse RecordedFirstUseNames[] = {
	{ "M01.mix", RecordedFirstUse::Animation, "S_A_HUMAN.H_A_J04C" },
	{ "M02.mix", RecordedFirstUse::Hierarchy, "RIG" },
	{ "M02.mix", RecordedFirstUse::Model, "OTHER" }, { "M02.mix", RecordedFirstUse::Model, "BROKEN" },
	{ "M01.mix", RecordedFirstUse::Model, "KNOWN" }, { "M01.mix", RecordedFirstUse::Model, "EXPLOSION_1" },
	{ "M01.mix", RecordedFirstUse::Model, "P_IONB" } };
"""

MAIN = r"""
int main()
{
	PhysDefClass flash("weapons\\flash.w3d"), shell("shell"), box("p_mine.w3d"), man("people\\c_man.w3d");
	DefinitionClass blast(EXPLOSION), door(OTHER);
	weapon_definitions[1] = {"a\\w_rifle.w3d", "a\\w_rifle_b.w3d", "f_gm_rifle.w3d", 50, 51, 1, 0};
	weapon_definitions[2] = {"w_mine.w3d", "NULL", "f_gm_mine.w3d", 0, 0, 2, 2};
	ammo_definitions[1] = {"tracer", "", 0};
	ammo_definitions[2] = {"mine", "e_smoke.w3d", 60};
	ArmedGameObjDef rifleman(CLASSID_GAME_OBJECT_DEF_SOLDIER, 61, 1, 0, 53);
	ArmedGameObjDef tank(CLASSID_GAME_OBJECT_DEF_VEHICLE, 60, 0, 99, 0);
	PowerUpGameObjDef mines(52, 2);
	TwiddlerClass choice({10, 12, 77}), loop({14});
	definitions = {{10, &rifleman}, {11, &tank}, {12, &mines}, {13, &choice}, {14, &loop},
		{50, &flash}, {51, &shell}, {52, &box}, {53, &man}, {60, &blast}, {61, &blast}, {70, &door}};
	PhysicalGameObj one{&rifleman}, two{&tank}, three{&door};
	BaseGameObj objects[4] = {{&one}, {nullptr}, {&two}, {&three}};
	SLNode<BaseGameObj> nodes[4];
	for (int i = 0; i < 4; ++i) nodes[i] = {&objects[i], i < 3 ? &nodes[i + 1] : nullptr};
	object_list.head = nodes;
	SpawnerClass spawner{{{13, 14, 10}}};
	spawner_list.push_back(&spawner);

	LevelFirstUsePlan plan;
	plan.Collect();
	std::string models;
	for (auto &entry : plan.models) models += entry.value + ":" + std::to_string(entry.uses) + " ";
	// The rifleman is placed, a twiddler choice and a spawn; the mines are a choice.
	assert(models == "c_man:3 w_rifle:3 w_rifle_b:3 flash:3 shell:3 tracer:3 mine:2 e_smoke:2 p_mine:1 w_mine:1 ");
	assert(plan.views.size() == 1 && plan.views[0].value == "f_gm_mine.w3d");
	assert(plan.explosions.size() == 2 && plan.explosions[0].value == 61 &&
		plan.explosions[0].uses == 3 && plan.explosions[1].uses == 3);

	A31VitaLoadingPresenter presenter;
	Warm_Campaign_First_Use(presenter, "test");
	assert(loaded == "f_gm_mine.w3d;c_man;w_rifle;w_rifle_b;flash;shell;tracer;mine;e_smoke;p_mine;w_mine;boom;boom;");
	loaded.clear(); cost = 1500000; now = 0;
	Warm_Campaign_First_Use(presenter, "slow");
	assert(loaded == "f_gm_mine.w3d;c_man;");
	loaded.clear(); cost = 1500000; now = 0;
	Warm_Recorded_First_Use(presenter, "test", "m01.MIX");
	assert(loaded == "anim S_A_HUMAN.H_A_J04C;EXPLOSION_1;");  // P_IONB is past the time limit
	loaded.clear(); cost = 0;
	Warm_Recorded_First_Use(presenter, "test", "M02.mix");
	assert(loaded == "tree RIG;OTHER;BROKEN;BROKEN;");
	loaded.clear(); floor_hit = true;
	Warm_Recorded_First_Use(presenter, "test", "M01.mix");
	Warm_Campaign_First_Use(presenter, "full");
	assert(loaded.empty());
}
"""


class LevelFirstUseTests(unittest.TestCase):
    def test_plan_and_loader(self):
        text = RUNTIME.read_text()
        start = text.index("static void Warm_Campaign_First_Use(")
        loader = text[start:text.index("\n}\n", start) + 3]
        start = text.index("static void Warm_Recorded_First_Use(")
        loader += text[start:text.index("\n}\n", start) + 3]
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "test.cpp"
            source.write_text(STUBS + '#include "a35_level_first_use.h"\n' + LOADER + loader + MAIN)
            subprocess.run(["g++", "-std=c++17", "-g", "-fsanitize=address,undefined", "-Wall", "-Werror",
                            "-Wno-unused-function", "-Wno-unused-variable", "-Wno-unused-but-set-variable",
                            "-I" + str(ROOT / "port/platform"), str(source), "-o", folder + "/test"], check=True)
            subprocess.run([folder + "/test"], check=True)

    def test_every_campaign_load_runs_it_after_the_soldier_animations(self):
        text = RUNTIME.read_text()
        call = "if (campaign || tutorial_mode != 0U) Warm_Campaign_First_Use(presenter, label);"
        self.assertEqual(text.count(call), 1)
        self.assertIn(call + "\n\t\tif (campaign || tutorial_mode != 0U) Warm_Recorded_First_Use(presenter, label, archive);", text)
        guard = text.rindex("if ((preload_mode & LEVEL_PRELOAD_ANIMATIONS) != 0U) {", 0, text.index(call))
        self.assertIn("Warm_Level_Soldier_Animations(presenter, label,", text[guard:text.index(call)])


if __name__ == "__main__":
    unittest.main()
