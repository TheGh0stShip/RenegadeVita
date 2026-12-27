// Names of the models and animations that play added to those of the loading
// screen, printed in the form that tools/merge_play_loads.py reads.
#pragma once
#include "assetmgr.h"
#include "combat.h"
#include "gameobjmanager.h"
#include "smartgameobj.h"
#include "soldier.h"
#include "weaponmanager.h"
#include "hanim.h"
#include <cstdio>
#include <set>
#include <string>

class HostPlayLoads {
	std::set<std::string> before;
	std::string styles;
	static std::set<std::string> Names()
	{
		std::set<std::string> names;
		auto *assets = WW3DAssetManager::Get_Instance();
		if (AssetIterator *it = assets->Create_HAnim_Iterator()) {
			for (it->First(); !it->Is_Done(); it->Next())
				names.insert(std::string("a:0:") + it->Current_Item_Name());
			delete it;
		}
		if (RenderObjIterator *it = assets->Create_Render_Obj_Iterator()) {
			for (it->First(); !it->Is_Done(); it->Next()) {
				const std::string name = it->Current_Item_Name();
				if (name.find_first_of(".# ") == std::string::npos) names.insert("m:0:" + name + ".w3d");
			}
			assets->Release_Render_Obj_Iterator(it);
		}
		return names;
	}
public:
	void Begin()
	{
		before = Names();
		styles.assign(NUM_WEAPON_HOLD_STYLES, '0');
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *physical = node->Data()->As_PhysicalGameObj();
			auto *soldier = physical ? physical->As_SoldierGameObj() : nullptr;
			if (!soldier) continue;
			const auto &definition = soldier->Get_Definition();
			for (int id : { definition.Get_Weapon_Def_ID(), definition.Get_Secondary_Weapon_Def_ID() }) {
				auto *weapon = WeaponManager::Find_Weapon_Definition(id);
				if (weapon && weapon->Style >= 0 && weapon->Style < NUM_WEAPON_HOLD_STYLES) styles[weapon->Style] = '1';
			}
		}
	}
	void Report(const char *level) const
	{
		if (before.empty()) return;
		printf("A4 level preparation: begin owner=host archive=%s campaign=1\n", level);
		printf("A4 host soldier animation preparation: styles=%s\n", styles.c_str());
		for (const auto &name : Names())
			if (!before.count(name)) printf("A4 play-load v1: window=0 first=0 omitted=0 0:%s\n", name.c_str());
	}
};
