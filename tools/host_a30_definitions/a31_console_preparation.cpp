// The loading screen's model and animation steps of the console, compiled from
// the console's own source (tools/extract_level_preparation.py), so that a
// mission driven on the host starts with the same files prepared.
#include "a31_console_preparation.h"
#include "assetdep.h"
#include "assetmgr.h"
#include "combat.h"
#include "definition.h"
#include "definitionmgr.h"
#include "explosion.h"
#include "ffactory.h"
#include "gameobjmanager.h"
#include "hanim.h"
#include "htree.h"
#include "mixfile.h"
#include "phys.h"
#include "physicalgameobj.h"
#include "armedgameobj.h"
#include "powerup.h"
#include "smartgameobj.h"
#include "soldier.h"
#include "spawn.h"
#include "timeddecophys.h"
#include "twiddler.h"
#include "vehicle.h"
#include "weaponbag.h"
#include "weaponmanager.h"
#include "weapons.h"
#include "wwphys.h"
#include "combatchunkid.h"
#include "assets.h"
#include "animcontrol.h"
#include "globalsettings.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <strings.h>
#include <vector>
#include "a35_weapon_view_prepare.h"

namespace {

struct A31VitaLoadingPresenter { void Render_Original_Progress(const char *) {} };
struct A35LevelSoundPlan { void Add_Script(const std::string &) {} };
namespace RenegadeMemoryBudget { enum User { LEVEL_MODELS, SOLDIER_ANIMATIONS, FIRST_USE }; }

#define A30_Vita_Log(...) ((void)0)

// The host is slower with its checks and has more memory: no step stops early.
uint64_t sceKernelGetProcessTimeWide() { return 0U; }
bool Loading_Must_Stop(RenegadeMemoryBudget::User) { return false; }
bool Level_Preload_Memory_Floor_Reached(
	RenegadeMemoryBudget::User = RenegadeMemoryBudget::FIRST_USE) { return false; }

const char *Find_Substring_Ignore_Case(const char *text, const char *part)
{
	return strcasestr(text, part);
}

bool A35_Vita_Warm_Render_Obj(const char *name)
{
	RenderObjClass *object = WW3DAssetManager::Get_Instance()->Create_Render_Obj(name);
	if (object != nullptr) object->Release_Ref();
	return object != nullptr;
}

#include "a35_level_first_use.h"
#include "a35_recorded_first_use.h"
#include "a35_script_presets.h"
#include "console_level_preparation.inc"

template <size_t Count> void Models(const char *const (&names)[Count])
{
	for (const char *name : names) A35_Vita_Warm_Render_Obj(name);
}

}	// namespace

// The mission's own dependency list, which the console reads before the level,
// then the order of Prepare_Original_Level_Loading_Resources.
void Host_Prepare_Level_As_Console(const char *archive, FileFactoryClass &root_factory)
{
	A31VitaLoadingPresenter presenter;
	const bool m13 = !strcasecmp(archive, "M13.mix");
	AssetDependencyManager::Load_Level_Assets(archive);
	Warm_Level_Cinematic_Preset_Models(presenter, archive, root_factory, nullptr);
	if (!strncasecmp(archive, "C&C_", 4) || !strcasecmp(archive, "Skirmish00.mix")) {
		Warm_Level_Soldier_Animations(presenter, archive, 0U, false);
		return;
	}
	if (m13) {
		Models(M13Models);
		for (const char *name : M13Animations) {
			HAnimClass *animation = WW3DAssetManager::Get_Instance()->Get_HAnim(name);
			if (animation != nullptr) animation->Release_Ref();
		}
		for (const char *name : M13Explosions) Prepare_Explosion_Definition(name);
	}
	if (!strcasecmp(archive, "M01.mix")) Models(M01Models);
	Warm_Level_World_Killed_Explosions(presenter, archive);
	Warm_Campaign_Weapon_Views(presenter, archive, nullptr);
	unsigned models = 0U, animations = 0U, misses = 0U;
	if (m13) Prepare_M13_Equip_View(models, animations, misses, A35_Vita_Warm_Render_Obj);
	Warm_Level_Soldier_Animations(presenter, archive, 0U, true);
	Warm_Campaign_First_Use(presenter, archive);
	Warm_Recorded_First_Use(presenter, archive, archive);
}
