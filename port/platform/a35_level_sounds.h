#pragma once

#include "armedgameobj.h"
#include "definitionmgr.h"
#include "explosion.h"
#include "gameobjmanager.h"
#include "physicalgameobj.h"
#include "weaponmanager.h"
#include "weapons.h"
#include <algorithm>
#include <utility>
#include <vector>

constexpr unsigned LevelWaveBudget = 256U * 1024U;

static void Add_Level_Preload_Reference(std::vector<std::pair<int, unsigned> > &ids, int id,
	unsigned weight)
{
	if (id <= 0) return;
	for (std::pair<int, unsigned> &entry : ids) {
		if (entry.first == id) { entry.second += weight; return; }
	}
	ids.push_back(std::make_pair(id, weight));
}

static std::vector<std::pair<int, unsigned> > Collect_Level_Sound_References()
{
	std::vector<std::pair<int, unsigned> > sound_ids;
	const auto add_explosion = [&sound_ids](int explosion_id, unsigned weight) {
		DefinitionClass *definition = DefinitionMgrClass::Find_Definition(explosion_id, false);
		if (definition != NULL && definition->Get_Class_ID() == CLASSID_DEF_EXPLOSION) {
			Add_Level_Preload_Reference(sound_ids,
				static_cast<ExplosionDefinitionClass *>(definition)->SoundDefID, weight);
		}
	};
	for (SLNode<BaseGameObj> *node = GameObjManager::Get_Game_Obj_List()->Head();
		node != NULL; node = node->Next()) {
		PhysicalGameObj *physical = node->Data()->As_PhysicalGameObj();
		if (physical == NULL) continue;
		add_explosion(physical->Get_Definition().Get_Killed_Explosion_ID(), 1U);
		ArmedGameObj *armed = physical->As_ArmedGameObj();
		if (armed == NULL) continue;
		const int weapon_ids[2] = {
			armed->Get_Definition().Get_Weapon_Def_ID(),
			armed->Get_Definition().Get_Secondary_Weapon_Def_ID()
		};
		for (int weapon_id : weapon_ids) {
			const WeaponDefinitionClass *weapon = WeaponManager::Find_Weapon_Definition(weapon_id);
			if (weapon == NULL) continue;
			const int ammo_ids[2] = { weapon->PrimaryAmmoDefID, weapon->SecondaryAmmoDefID };
			for (int ammo_id : ammo_ids) {
				const AmmoDefinitionClass *ammo = WeaponManager::Find_Ammo_Definition(ammo_id);
				if (ammo == NULL) continue;
				// Fire sounds play on every shot; weight them first.
				Add_Level_Preload_Reference(sound_ids, ammo->FireSoundDefID, 4U);
				Add_Level_Preload_Reference(sound_ids, ammo->ContinuousSoundDefID, 4U);
				add_explosion(ammo->ExplosionDefID, 2U);
			}
			Add_Level_Preload_Reference(sound_ids, weapon->ReloadSoundDefID, 1U);
			Add_Level_Preload_Reference(sound_ids, weapon->EmptySoundDefID, 1U);
		}
	}
	std::stable_sort(sound_ids.begin(), sound_ids.end(),
		[](const std::pair<int, unsigned> &a, const std::pair<int, unsigned> &b) {
			return a.second > b.second;
		});
	return sound_ids;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
