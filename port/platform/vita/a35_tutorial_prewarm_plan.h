#ifndef RENEGADE_A35_TUTORIAL_PREWARM_PLAN_H
#define RENEGADE_A35_TUTORIAL_PREWARM_PLAN_H

// What the roots of a35_tutorial_prewarm.h need when the tutorial first uses
// them. Walks definitions only: loads nothing, creates nothing, draws no
// random number.

#include "a35_level_sounds.h"
#include "a35_tutorial_prewarm.h"
#include "assets.h"
#include "globalsettings.h"
#include "powerup.h"
#include "soldier.h"
#include "twiddler.h"
#include "vehicle.h"
#include <cstring>
#include <string>
#include <utility>
#include <vector>

struct TutorialPrewarmWeapon {
	const WeaponDefinitionClass *definition;
	bool first_person;
};

struct TutorialPrewarmPlan {
	std::vector<TutorialPrewarmWeapon> weapons;
	std::vector<std::string> weapon_models;	// third-person, back, projectile, flash, shell
	std::vector<std::string> preset_models;	// soldier, vehicle and power-up physics models
	std::vector<int> explosions;			// explosion or explosion twiddler IDs
	std::vector<std::pair<int, unsigned> > sounds;
	std::vector<const char *> unresolved;	// roots without a definition
	unsigned roots;
	unsigned style_mask;
};

static void Add_Tutorial_Prewarm_Name(std::vector<std::string> &names, const char *name)
{
	if (name == NULL || name[0] == '\0' || stricmp(name, "NULL") == 0) return;
	for (const std::string &existing : names) {
		if (strcasecmp(existing.c_str(), name) == 0) return;
	}
	names.push_back(name);
}

// Preset model fields are file names ("vehicles\nod buggy\v_nod_buggy.w3d").
// The original owners strip the path and extension before Create_Render_Obj
// (Create_Render_Obj_From_Filename, assets.cpp:100; PhysClass::Init with
// create_render_obj_from_filename for dotted names, phys.cpp:162-170).
static void Add_Tutorial_Prewarm_Model_File(std::vector<std::string> &names, const char *filename)
{
	if (filename == NULL || filename[0] == '\0') return;
	if (strchr(filename, '.') == NULL) {
		Add_Tutorial_Prewarm_Name(names, filename);
		return;
	}
	StringClass name(true);
	Get_Render_Obj_Name_From_Filename(name, filename);
	Add_Tutorial_Prewarm_Name(names, name.Peek_Buffer());
}

static void Add_Tutorial_Prewarm_Phys_Model(std::vector<std::string> &names, int phys_def_id)
{
	if (phys_def_id == 0) return;
	DefinitionClass *definition = DefinitionMgrClass::Find_Definition(phys_def_id, false);
	if (definition == NULL ||
		SuperClassID_From_ClassID(definition->Get_Class_ID()) != CLASSID_PHYSICS) {
		return;
	}
	const StringClass &model = static_cast<PhysDefClass *>(definition)->Get_Model_Name();
	if (!model.Is_Empty()) Add_Tutorial_Prewarm_Model_File(names, model.Peek_Buffer());
}

// Sound twiddlers pick a choice at play time, so every choice is collected.
static void Add_Tutorial_Prewarm_Sound(TutorialPrewarmPlan &plan, int id, unsigned weight,
	unsigned depth = 0U)
{
	if (id <= 0 || depth >= 4U) return;
	DefinitionClass *definition = DefinitionMgrClass::Find_Definition(id, false);
	if (definition == NULL) return;
	if (definition->Get_Class_ID() == CLASSID_TWIDDLERS) {
		const TwiddlerClass *twiddler = static_cast<const TwiddlerClass *>(definition);
		for (int index = 0; index < twiddler->Get_Referenced_Definition_Count(); ++index) {
			Add_Tutorial_Prewarm_Sound(plan, twiddler->Get_Referenced_Definition_ID(index),
				weight, depth + 1U);
		}
	} else if (definition->Get_Class_ID() == CLASSID_SOUND) {
		Add_Level_Preload_Reference(plan.sounds, id, weight);
	}
}

static void Add_Tutorial_Prewarm_Explosion_Sounds(TutorialPrewarmPlan &plan, int id,
	unsigned weight, unsigned depth)
{
	if (id <= 0 || depth >= 4U) return;
	DefinitionClass *definition = DefinitionMgrClass::Find_Definition(id, false);
	if (definition == NULL) return;
	if (definition->Get_Class_ID() == CLASSID_TWIDDLERS) {
		const TwiddlerClass *twiddler = static_cast<const TwiddlerClass *>(definition);
		for (int index = 0; index < twiddler->Get_Referenced_Definition_Count(); ++index) {
			Add_Tutorial_Prewarm_Explosion_Sounds(plan,
				twiddler->Get_Referenced_Definition_ID(index), weight, depth + 1U);
		}
	} else if (definition->Get_Class_ID() == CLASSID_DEF_EXPLOSION) {
		Add_Tutorial_Prewarm_Sound(plan,
			static_cast<ExplosionDefinitionClass *>(definition)->SoundDefID, weight);
	}
}

// Prepare_Explosion_Choice expands explosion twiddlers itself.
static void Add_Tutorial_Prewarm_Explosion(TutorialPrewarmPlan &plan, int id, unsigned weight)
{
	if (id <= 0) return;
	bool seen = false;
	for (int existing : plan.explosions) {
		if (existing == id) { seen = true; break; }
	}
	if (!seen) plan.explosions.push_back(id);
	Add_Tutorial_Prewarm_Explosion_Sounds(plan, id, weight, 0U);
}

static void Add_Tutorial_Prewarm_Weapon(TutorialPrewarmPlan &plan,
	const WeaponDefinitionClass *weapon, bool first_person)
{
	if (weapon == NULL) return;
	for (TutorialPrewarmWeapon &existing : plan.weapons) {
		if (existing.definition == weapon) {
			existing.first_person = existing.first_person || first_person;
			return;
		}
	}
	const TutorialPrewarmWeapon entry = { weapon, first_person };
	plan.weapons.push_back(entry);
	if (weapon->Style >= 0 && weapon->Style < NUM_WEAPON_HOLD_STYLES) {
		plan.style_mask |= 1U << weapon->Style;
	}
	// SoldierGameObj::Set_Weapon_Model / Set_Back_Weapon_Model (soldier.cpp:3170,
	// 3226); WeaponClass muzzle flash and shell eject (weapons.cpp:1039, 1238).
	if (!weapon->Model.Is_Empty()) {
		Add_Tutorial_Prewarm_Model_File(plan.weapon_models, weapon->Model.Peek_Buffer());
	}
	if (!weapon->BackModel.Is_Empty()) {
		Add_Tutorial_Prewarm_Model_File(plan.weapon_models, weapon->BackModel.Peek_Buffer());
	}
	Add_Tutorial_Prewarm_Phys_Model(plan.weapon_models, weapon->MuzzleFlashPhysDefID);
	Add_Tutorial_Prewarm_Phys_Model(plan.weapon_models, weapon->EjectPhysDefID);
	Add_Tutorial_Prewarm_Sound(plan, weapon->ReloadSoundDefID, 1U);
	Add_Tutorial_Prewarm_Sound(plan, weapon->EmptySoundDefID, 1U);
	const int ammo_ids[2] = { weapon->PrimaryAmmoDefID, weapon->SecondaryAmmoDefID };
	for (int ammo_id : ammo_ids) {
		const AmmoDefinitionClass *ammo = WeaponManager::Find_Ammo_Definition(ammo_id);
		if (ammo == NULL) continue;
		// BulletClass creates ModelName (bullet.cpp:550); the continuous
		// emitter is a file name (weapons.cpp:1309).
		Add_Tutorial_Prewarm_Name(plan.weapon_models, ammo->ModelName.Peek_Buffer());
		if (!ammo->ContinuousEmitterName.Is_Empty()) {
			Add_Tutorial_Prewarm_Model_File(plan.weapon_models,
				ammo->ContinuousEmitterName.Peek_Buffer());
		}
		// Fire sounds play on every shot; weight them first, as RVPL1 does.
		Add_Tutorial_Prewarm_Sound(plan, ammo->FireSoundDefID, 4U);
		Add_Tutorial_Prewarm_Sound(plan, ammo->ContinuousSoundDefID, 4U);
		Add_Tutorial_Prewarm_Explosion(plan, ammo->ExplosionDefID, 2U);
	}
}

static void Add_Tutorial_Prewarm_Preset(TutorialPrewarmPlan &plan, DefinitionClass *definition,
	bool player, unsigned depth)
{
	if (definition == NULL || depth >= 4U) return;
	const uint32 class_id = definition->Get_Class_ID();
	if (class_id == CLASSID_TWIDDLERS) {
		const TwiddlerClass *twiddler = static_cast<const TwiddlerClass *>(definition);
		for (int index = 0; index < twiddler->Get_Referenced_Definition_Count(); ++index) {
			Add_Tutorial_Prewarm_Preset(plan, DefinitionMgrClass::Find_Definition(
				twiddler->Get_Referenced_Definition_ID(index), false), player, depth + 1U);
		}
		return;
	}
	if (class_id != CLASSID_GAME_OBJECT_DEF_SOLDIER && class_id != CLASSID_GAME_OBJECT_DEF_VEHICLE &&
		class_id != CLASSID_GAME_OBJECT_DEF_POWERUP && class_id != CLASSID_GAME_OBJECT_DEF_SIMPLE) {
		return;
	}
	const PhysicalGameObjDef *object = static_cast<const PhysicalGameObjDef *>(definition);
	Add_Tutorial_Prewarm_Phys_Model(plan.preset_models, object->Get_Phys_Def_ID());
	Add_Tutorial_Prewarm_Explosion(plan, object->Get_Killed_Explosion_ID(), 1U);
	if (class_id == CLASSID_GAME_OBJECT_DEF_POWERUP) {
		const PowerUpGameObjDef *powerup = static_cast<const PowerUpGameObjDef *>(definition);
		Add_Tutorial_Prewarm_Weapon(plan,
			WeaponManager::Find_Weapon_Definition(powerup->Get_Grant_Weapon_ID()), player);
	} else if (class_id != CLASSID_GAME_OBJECT_DEF_SIMPLE) {
		const ArmedGameObjDef *armed = static_cast<const ArmedGameObjDef *>(definition);
		Add_Tutorial_Prewarm_Weapon(plan,
			WeaponManager::Find_Weapon_Definition(armed->Get_Weapon_Def_ID()), false);
		Add_Tutorial_Prewarm_Weapon(plan,
			WeaponManager::Find_Weapon_Definition(armed->Get_Secondary_Weapon_Def_ID()), false);
		// The engine starts in the frame somebody enters or a script drives.
		if (class_id == CLASSID_GAME_OBJECT_DEF_VEHICLE) {
			const VehicleGameObjDef *vehicle = static_cast<const VehicleGameObjDef *>(definition);
			for (int state = 0; state < MAX_ENGINE_SOUND_STATES; ++state) {
				Add_Tutorial_Prewarm_Sound(plan, vehicle->Get_Engine_Sound_ID(state), 3U);
			}
		}
	}
}

// Definition walk only: nothing is loaded here.
static void Build_Tutorial_Prewarm_Plan(TutorialPrewarmPlan &plan)
{
	for (const char *name : kTutorialPrewarmPlayerWeapons) {
		++plan.roots;
		const WeaponDefinitionClass *weapon = WeaponManager::Find_Weapon_Definition(name);
		if (weapon == NULL) {
			plan.unresolved.push_back(name);
			continue;
		}
		Add_Tutorial_Prewarm_Weapon(plan, weapon, true);
	}
	const auto add_presets = [&plan](const char *const *names, size_t count, bool player) {
		for (size_t index = 0U; index < count; ++index) {
			++plan.roots;
			DefinitionClass *definition =
				DefinitionMgrClass::Find_Named_Definition(names[index], false);
			if (definition == NULL) {
				plan.unresolved.push_back(names[index]);
				continue;
			}
			Add_Tutorial_Prewarm_Preset(plan, definition, player, 0U);
		}
	};
	add_presets(kTutorialPrewarmPlayerPresets,
		sizeof(kTutorialPrewarmPlayerPresets) / sizeof(kTutorialPrewarmPlayerPresets[0]), true);
	add_presets(kTutorialPrewarmWorldPresets,
		sizeof(kTutorialPrewarmWorldPresets) / sizeof(kTutorialPrewarmWorldPresets[0]), false);
	for (const char *name : kTutorialPrewarmSounds) {
		++plan.roots;
		DefinitionClass *definition = DefinitionMgrClass::Find_Named_Definition(name, false);
		if (definition == NULL) {
			plan.unresolved.push_back(name);
			continue;
		}
		Add_Tutorial_Prewarm_Sound(plan, static_cast<int>(definition->Get_ID()), 2U);
	}
	// Played on every Set_HUD_Help_Text (scriptcommands.cpp:3380) and
	// objectives update (objectivesviewer.cpp:245) during the tutorial.
	const GlobalSettingsDef *settings = GlobalSettingsDef::Get_Global_Settings();
	if (settings != NULL) {
		Add_Tutorial_Prewarm_Sound(plan, settings->Get_HUD_Help_Text_Sound_ID(), 8U);
		Add_Tutorial_Prewarm_Sound(plan, settings->Get_EVA_Objectives_Sound_ID(), 8U);
	}
	std::stable_sort(plan.sounds.begin(), plan.sounds.end(),
		[](const std::pair<int, unsigned> &a, const std::pair<int, unsigned> &b) {
			return a.second > b.second;
		});
}

// The objects the scripts create later, for the sounds read ahead.
template <typename Add>
static void For_Each_Tutorial_Preset(Add add)
{
	const auto visit = [&add](const char *name) {
		const DefinitionClass *definition = DefinitionMgrClass::Find_Named_Definition(name, false);
		if (definition != NULL) add(static_cast<int>(definition->Get_ID()));
	};
	for (const char *name : kTutorialPrewarmPlayerPresets) visit(name);
	for (const char *name : kTutorialPrewarmWorldPresets) visit(name);
}

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
