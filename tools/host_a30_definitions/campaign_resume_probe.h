#pragma once

#include "objectives.h"
#include "gameobjmanager.h"
#include "gameobjobserver.h"
#include "soldier.h"
#include "weaponbag.h"
#include "weapons.h"
#include <array>
#include <algorithm>
#include <string>
#include <tuple>
#include <vector>

// Value copies only. The first level is destroyed before the reload check.
struct CampaignResumeProbe {
	float health = 0, shield = 0;
	int selected = 0;
	std::vector<std::array<int, 3>> weapons;
	std::vector<std::array<int, 6>> objectives;
	std::vector<std::tuple<int, int, int, std::string>> observers;

	bool Capture(SoldierGameObj &player)
	{
		auto *bag = player.Get_Weapon_Bag();
		auto *defense = player.Get_Defense_Object();
		if (!bag || !defense) return false;
		health = defense->Get_Health();
		shield = defense->Get_Shield_Strength();
		selected = bag->Get_Index();
		weapons.clear();
		// Slot zero is the unarmed sentinel, excluded by WeaponBagClass::Save.
		for (int i = 1; i < bag->Get_Count(); ++i) {
			auto *weapon = bag->Peek_Weapon(i);
			if (!weapon || !weapon->Get_Definition()) return false;
			weapons.push_back({weapon->Get_ID(), weapon->Get_Clip_Rounds(),
				weapon->Get_Inventory_Rounds()});
		}
		objectives.clear();
		for (int i = 0; i < ObjectiveManager::Get_Objective_Count(); ++i) {
			const auto *obj = ObjectiveManager::Get_Objective(i);
			if (!obj) return false;
			objectives.push_back({obj->ID, obj->Type, obj->Status, obj->ShortDescriptionID,
				obj->LongDescriptionID, obj->HUDMessageStringID});
		}
		observers.clear();
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			if (!obj) continue;
			const auto &list = obj->Get_Observers();
			for (int i = 0; i < list.Count(); ++i) {
				if (!list[i] || !list[i]->Get_Name()) return false;
				observers.emplace_back(obj->Get_ID(), i, list[i]->Get_ID(), list[i]->Get_Name());
			}
		}
		// List traversal may change across a load. Dispatch order per owner matters.
		std::sort(observers.begin(), observers.end());
		return true;
	}

	bool Matches(SoldierGameObj &player) const
	{
		CampaignResumeProbe actual;
		if (!actual.Capture(player)) return false;
		const bool vitals = health == actual.health && shield == actual.shield;
		const bool inventory = selected == actual.selected && weapons == actual.weapons;
		const bool mission = objectives == actual.objectives;
		printf("a31.resume_state health=%g/%g shield=%g/%g selected=%d/%d weapons=%zu/%zu "
			"objectives=%zu/%zu vitals_match=%d inventory_match=%d mission_match=%d\n",
			health, actual.health, shield, actual.shield, selected, actual.selected,
			weapons.size(), actual.weapons.size(), objectives.size(), actual.objectives.size(),
			vitals, inventory, mission);
		const bool scripts = observers == actual.observers;
		printf("a31.resume_observers saved=%zu loaded=%zu match=%d\n",
			observers.size(), actual.observers.size(), scripts);
		if (!scripts) {
			const auto diff = std::mismatch(observers.begin(), observers.end(),
				actual.observers.begin(), actual.observers.end());
			if (diff.first != observers.end())
				printf("a31.first_saved_observer owner=%d slot=%d id=%d name=%s\n",
					std::get<0>(*diff.first), std::get<1>(*diff.first),
					std::get<2>(*diff.first), std::get<3>(*diff.first).c_str());
			if (diff.second != actual.observers.end())
				printf("a31.first_loaded_observer owner=%d slot=%d id=%d name=%s\n",
					std::get<0>(*diff.second), std::get<1>(*diff.second),
					std::get<2>(*diff.second), std::get<3>(*diff.second).c_str());
		}
		return vitals && inventory && mission && scripts;
	}
};
