"""The loading screen knows the pictures and sounds that play shows without warning."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "port/platform/a35_hud_pictures.h"
RUNTIME = ROOT / "port/platform/vita/a31_vita_runtime.cpp"
PLAN = ROOT / "port/platform/a35_level_sound_plan.h"
COMBAT = ROOT / "staging/combat"

STUBS = r"""
#include <cassert>
#include <cstring>
#include <string>
#include <vector>
struct StringClass {
	std::string text; StringClass(bool) {} StringClass(const char *t = "") : text(t) {}
	const char *Peek_Buffer() const { return text.c_str(); }
	bool Is_Empty() const { return text.empty(); }
};
enum { CLASSID_DEF_WEAPON = 7 };
struct DefinitionClass { int type; };
struct WeaponDefinitionClass : DefinitionClass { StringClass IconTextureName; WeaponDefinitionClass(const char *i) : DefinitionClass{ 7 }, IconTextureName(i) {} };
static std::vector<DefinitionClass *> definitions;
struct DefinitionMgrClass {
	static DefinitionClass *From(size_t i, int type)
	{ for (; i < definitions.size(); ++i) if (definitions[i]->type == type) return definitions[i]; return NULL; }
	static DefinitionClass *Get_First(int type) { return From(0, type); }
	static DefinitionClass *Get_Next(DefinitionClass *d, int type)
	{ size_t i = 0; while (definitions[i] != d) ++i; return From(i + 1, type); }
};
static void Strip_Path_From_Filename(StringClass &name, const char *) { name.text.clear(); }
static void Strip_Path_From_Filename(StringClass &name, const StringClass &path)
{ name.text = path.text.substr(path.text.find_last_of('\\') + 1); }
static float wind, fall[3], storm;
struct TextureClass { enum MipCountType { MIP_LEVELS_ALL, MIP_LEVELS_1, MIP_LEVELS_3 = 3, MIP_LEVELS_5 = 5 }; };
struct BackgroundMgrClass {
	static void Get_Lightning(float &intensity, float &, float &, float &, float &) { intensity = storm; }
};
struct WeatherMgrClass {
	enum PrecipitationEnum { PRECIPITATION_FIRST, PRECIPITATION_COUNT = 3 };
	static void Get_Wind(float &, float &speed, float &) { speed = wind; }
	static void Get_Precipitation(PrecipitationEnum kind, float &density) { density = fall[kind]; }
};
"""

MAIN = r"""
#include "a35_hud_pictures.h"
int main() {
	WeaponDefinitionClass rifle("always\\hud\\weapon\\hud_autoguns.tga"), same("HUD_Autoguns.TGA"), none("");
	DefinitionClass other{ 3 };
	definitions = { &other, &rifle, &none, &same };
	unsigned rifles = 0, calls = 0;
	const unsigned count = For_Each_Hud_Picture([&](const char *name) {
		++calls; rifles += strcasecmp(name, "hud_autoguns.tga") == 0; assert(*name && !strchr(name, '\\')); });
	assert(calls == count && rifles == 1);
	assert(count == sizeof(HudEventPictures) / sizeof(HudEventPictures[0]) + 1);
	for (const char *level : { "M01.mix", "m03.MIX", "M07.mix", "M09.mix" }) assert(Level_Has_Weather(level));
	assert(!Level_Has_Weather("M10.mix") && !Level_Has_Weather("C&C_Field.mix") && !Level_Has_Weather(NULL));
	wind = 1; assert(Level_Has_Weather("M02.mix")); wind = 0;
	fall[2] = 0.5f; assert(Level_Has_Weather("M02.mix"));
	std::string pictures;
	const auto add = [&](const char *name, TextureClass::MipCountType levels) { pictures += name + std::to_string(levels) + ' '; };
	assert(For_Each_Weather_Picture("M02.mix", add) == 1 && pictures == "WeatherParticles.tga5 "); fall[2] = 0;
	assert(For_Each_Weather_Picture("M02.mix", add) == 0 && !Level_Has_Lightning("M07.mix"));
	assert(Level_Has_Lightning("M01.mix") && Level_Has_Lightning("M09.mix") && !Level_Has_Lightning(NULL));
	pictures.clear(); storm = 1;
	assert(For_Each_Weather_Picture("M02.mix", add) == 2 && pictures == "LightningBolt.tga3 LightningSource.tga0 ");
}
"""


def source(path):
    text = path.read_text(encoding="latin-1")
    return re.sub(r"//[^\n]*|/\*.*?\*/", "", text, flags=re.S)


class HudPictureTests(unittest.TestCase):
    def test_resolved_decal_choices(self):
        def function(path, signature):
            text = (ROOT / path).read_text(encoding="latin1")
            start = text.index(signature)
            return text[start:text.index("\n}", start) + 2]

        collect = function("staging/combat/surfaceeffects.cpp",
                           "void SurfaceEffectsManager::Collect_Decal_Textures(")
        strip = function("staging/combat/assets.cpp", "void Strip_Path_From_Filename(")
        load = function("port/platform/a35_effect_pictures.h", "template <typename Continue, typename Load>")
        fixture = r'''
#include <cassert>
#include <cstring>
#include <string>
#include <strings.h>
#include <vector>

struct StringClass : std::string {
    using std::string::string;
    using std::string::operator=;
    explicit StringClass(bool) {}
    const char *Peek_Buffer() const { return c_str(); }
    operator const char *() const { return c_str(); }
    int Get_Length() const { return int(size()); }
    bool Is_Empty() const { return empty(); }
    int Compare_No_Case(const char *s) const { return strcasecmp(c_str(), s); }
};
template<class T> struct DynamicVectorClass : std::vector<T> {
    using std::vector<T>::operator=;
    int Count() const { return int(this->size()); }
    bool Add(const T &v) { this->push_back(v); return true; }
};
struct SurfaceEffectClass {
    struct Choices {
        DynamicVectorClass<StringClass> entries;
        const auto &Get_Choices() const { return entries; }
        const char *Get_String() = delete;
    } Decal;
};
struct DefinitionClass {};
struct ExplosionDefinitionClass : DefinitionClass {
    StringClass DecalFilename{true};
};
enum { CLASSID_DEF_EXPLOSION = 3 };
static ExplosionDefinitionClass direct[5];
static unsigned defined = 0;
struct DefinitionMgrClass {
    static DefinitionClass *Get_First(int kind) {
        assert(kind == CLASSID_DEF_EXPLOSION);
        return defined ? direct : nullptr;
    }
    static DefinitionClass *Get_Next(DefinitionClass *def, int kind) {
        assert(kind == CLASSID_DEF_EXPLOSION);
        auto *next = static_cast<ExplosionDefinitionClass *>(def) + 1;
        return next < direct + defined ? next : nullptr;
    }
};
constexpr int SURFACE_TYPE_MAX = 2;
struct SurfaceEffectsManager {
    enum { NUM_HITTER_TYPES = 3 };
    static void Collect_Decal_Textures(DynamicVectorClass<StringClass> &);
};
bool _IsSurfaceEffectsInitted;
SurfaceEffectClass *SurfaceEffectsDatabase[2][3];
struct TextureClass {
    enum { MIP_LEVELS_ALL = 7 };
    int refs = 0;
    void Release_Ref() { assert(refs == 1); --refs; }
} texture;
struct WW3DAssetManager {
    static WW3DAssetManager *Get_Instance() { static WW3DAssetManager a; return &a; }
    std::vector<std::string> names;
    TextureClass *Get_Texture(const char *name, int levels) {
        assert(levels == TextureClass::MIP_LEVELS_ALL && !texture.refs);
        names.emplace_back(name);
        if (!strcmp(name, "absent.tga")) return nullptr;
        ++texture.refs;
        return &texture;
    }
};
'''
        checks = r'''
int main() {
    SurfaceEffectClass a, b;
    a.Decal.entries = {"old\\One.tga", "two.dds", "a", "noext", "folder\\", "absent.tga"};
    b.Decal.entries = {"else\\ONE.TGA", "third.tga"};
    b.Decal.entries.emplace_back(256, 'd');
    SurfaceEffectsDatabase[0][1] = &a;
    SurfaceEffectsDatabase[1][2] = &b;
    int loads = 0;
    auto enabled = [] { return true; };
    auto load = [&](TextureClass &t) { assert(t.refs == 1); ++loads; };
    auto &names = WW3DAssetManager::Get_Instance()->names;
    assert(!For_Each_Decal_Picture(enabled, load) && names.empty());
    _IsSurfaceEffectsInitted = true;
    For_Each_Decal_Picture([&] { return !loads; }, load);
    assert(loads == 1 && names.size() == 1 && names[0] == "One.tga");
    names.clear();
    For_Each_Decal_Picture(enabled, load);
    assert((names == std::vector<std::string>{"One.tga", "two.dds", "absent.tga", "third.tga"}));
    assert(loads == 4 && !texture.refs);
    _IsSurfaceEffectsInitted = false;
    assert(!For_Each_Decal_Picture(enabled, load));
    SurfaceEffectsDatabase[0][1] = nullptr;
    b.Decal.entries = {"new\\override.dds"};
    _IsSurfaceEffectsInitted = true;
    assert(For_Each_Decal_Picture(enabled, load) == 1);
    assert(loads == 5 && names.back() == "override.dds" && !texture.refs);
    // Direct effects have an independent owner and may also name an image
    // that the surface table has already supplied with a different path.
    direct[0].DecalFilename = "extra\\OVERRIDE.dds";
    direct[1].DecalFilename = "";
    direct[2].DecalFilename = "fx\\soil.tga";
    direct[3].DecalFilename = "effects\\Soil.TGA";
    direct[4].DecalFilename = "x";
    defined = 5;
    names.clear();
    For_Each_Decal_Picture(enabled, load);
    assert((names == std::vector<std::string>{"override.dds", "soil.tga"}));
    assert(loads == 7 && !texture.refs);
    defined = 0;
    assert(For_Each_Decal_Picture(enabled, load) == 1 && loads == 8);
}
'''
        with tempfile.TemporaryDirectory(prefix="decal-pictures-") as directory:
            test = Path(directory) / "test"
            subprocess.run(["g++", "-std=c++17", "-Wall", "-Werror", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", test],
                           input="\n".join((fixture, strip, collect, load, checks)), text=True, check=True)
            subprocess.run([test], check=True)

    def names(self, table):
        block = HEADER.read_text().split(table)[1].split("};")[0].split(";")[0]
        return re.findall(r'"([^"]+)"', block)

    def test_table_is_what_the_hud_names_during_play(self):
        text = source(COMBAT / "hud.cpp")
        play = text[text.index("::Add_Powerup_Weapon"):] + text.split("_Seat_Textures[3]")[1].split("}")[0]
        used = {n.lower() for n in re.findall(r'"([^"]+\.tga)"', play, re.I)}
        used.add(re.search(r'define\s+HUD_WEAPONS_TEXTURE\s+"([^"]+)"', text)[1].lower())
        self.assertGreater(len(used), 15)
        self.assertEqual({n.lower() for n in self.names("HudEventPictures[]")}, used)

    def missions(self, command):
        found = set()
        for path in (ROOT / "staging/scripts").glob("*.cpp"):
            if re.search(r"Commands->Set_(?:%s)\s*\(" % command, source(path)):
                found.add("M" + re.search(r"(\d\d)\.cpp$", path.name)[1])
        return sorted(found)

    def test_weather_is_what_the_engine_and_the_scripts_name(self):
        weather, sky = source(COMBAT / "WeatherMgr.cpp"), source(COMBAT / "backgroundmgr.cpp")
        header = HEADER.read_text()
        loads = dict(re.findall(r'load\("([^"]+)", TextureClass::(\w+)\)', header))
        self.assertEqual(loads, {
            re.search(r'texturename\s*=\s*"(Weather[^"]+)"', weather)[1]: re.search(r"mipcount\s*=.*?(MIP_LEVELS_\w+)", weather)[1],
            re.search(r'texturename\s*=\s*"(Lightning[^"]+)"', sky)[1]: re.search(r"Get_Texture \(texturename, TextureClass::(MIP_LEVELS_3)\)", sky)[1],
            re.search(r'lightningsourcetexturename\s*=\s*"([^"]+)"', sky)[1]: "MIP_LEVELS_ALL"})
        self.assertEqual(sorted(re.findall(r'samplename\s*=\s*"([^"]+)"', weather)),
            sorted(self.names("WeatherSoundPresets[]")))
        self.assertEqual(re.findall(r'"(Thunder\d+)"', sky), self.names("ThunderSoundPresets[]"))
        self.assertEqual(self.missions("Rain|Snow|Ash|Wind"), self.names("const char *mission :"))
        self.assertEqual(self.missions("Lightning"), self.names("const char *stormy :"))

    def test_collects_each_icon_once(self):
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder)
            for name in ("assets.h", "combatchunkid.h", "definitionmgr.h", "weaponmanager.h", "weathermgr.h",
                "backgroundmgr.h", "texture.h"):
                (folder / name).write_text("")
            (folder / "main.cpp").write_text(STUBS + MAIN)
            subprocess.run(["g++", "-std=gnu++14", "-Wall", "-Werror", "-Wno-unused-function",
                "-Wno-unused-variable", "-fsanitize=address,undefined", "-I", str(folder),
                "-I", str(ROOT / "port/platform"), str(folder / "main.cpp"), "-o", str(folder / "main")], check=True)
            subprocess.run([str(folder / "main")], check=True)

    def test_loading_screen_and_sound_plan_use_it(self):
        text = RUNTIME.read_text()
        prepare = text[text.index("void Prepare_Original_Level_Loading_Resources"):]
        self.assertEqual(prepare.count("\tWarm_Hud_Pictures(label, archive);"), 1)
        warm = text.split("static void Warm_Hud_Pictures")[1].split("\n}\n")[0]
        self.assertIn("Level_Preload_Memory_Floor_Reached()", warm)
        self.assertIn("For_Each_Weather_Picture(archive, load)", warm)
        # Effects are looked up among the models, so these come first.
        self.assertEqual(prepare.count("\tWarm_Effect_Pictures(presenter, label);"), 1)
        self.assertLess(prepare.index("\tWarm_Shared_List(presenter, label);"),
            prepare.index("\tWarm_Effect_Pictures(presenter, label);"))
        effects = text.split("static void Warm_Effect_Pictures")[1].split("\n}\n")[0]
        self.assertIn("Loading_Must_Stop(RenegadeMemoryBudget::LEVEL_TEXTURES)", effects)
        self.assertIn("texture.Init();", effects)
        # The mission's scene texts are read first and given back with the level.
        self.assertLess(prepare.index("A35LevelTexts::Get().Prepare("), prepare.index("\tRead_Level_Sounds_Ahead("))
        self.assertEqual(text.count("A35LevelTexts::Get().Clear();"), 2)
        self.assertEqual(text.count("FileFactoryListClass factory_list;"), 0)
        plan = PLAN.read_text()
        self.assertIn("if (Level_Has_Weather(archive)) Add_Weather();", plan)
        self.assertIn("if (Level_Has_Lightning(archive)) for (const char *preset : ThunderSoundPresets)", plan)
        self.assertIn("Add_Model_Sounds(archive);", plan)
        self.assertLess(plan.index("Add_Weather();"), plan.index("Add_Weapons(definition);"))


if __name__ == "__main__":
    unittest.main()
