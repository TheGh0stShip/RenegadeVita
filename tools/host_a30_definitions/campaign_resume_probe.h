#pragma once

#include "objectives.h"
#include "gameobjmanager.h"
#include "gameobjobserver.h"
#include "soldier.h"
#include "weaponbag.h"
#include "inventory.h"
#include "weapons.h"
#include "vehicle.h"
#include "activeconversation.h"
#include "conversationmgr.h"
#include "objlibrary.h"
#include "simplegameobj.h"
#include "powerup.h"
#include "animcontrol.h"
#include "smartgameobj.h"
#include "pscene.h"
#include "staticanimphys.h"
#include <array>
#include <algorithm>
#include <string>
#include <tuple>
#include <vector>

// Attach after reload or in a continuous handoff run without a mid-save.
// The probe is never included in the checkpoint.
struct CampaignDamageProbe final : GameObjObserverClass {
	unsigned frame = 0, samples = 0;
	int attacker_id = 0;
	const char *Get_Name() override { return "HostCampaignDamageProbe"; }
	void Damaged(GameObject *, GameObject *source, float amount) override {
		if (source && amount > 0) attacker_id = source->Get_ID();
		if (samples++ < 32)
			printf("a31.resume_hit frame=%u source=%d preset=%s amount=%g\n", frame,
				source ? source->Get_ID() : 0, source ? source->Get_Definition().Get_Name() : "none", amount);
	}
	void Killed(GameObject *, GameObject *source) override {
		printf("a31.resume_kill frame=%u source=%d preset=%s\n", frame,
			source ? source->Get_ID() : 0, source ? source->Get_Definition().Get_Name() : "none");
	}
	void Attach(GameObject *) override {}
	void Detach(GameObject *) override {}
	void Created(GameObject *) override {}
	void Destroyed(GameObject *) override {}
	void Custom(GameObject *, int, int, GameObject *) override {}
	void Sound_Heard(GameObject *, const CombatSound &) override {}
	void Enemy_Seen(GameObject *, GameObject *) override {}
	void Action_Complete(GameObject *, int, ActionCompleteReason) override {}
	void Timer_Expired(GameObject *, int) override {}
	void Animation_Complete(GameObject *, const char *) override {}
	void Poked(GameObject *, GameObject *) override {}
	void Entered(GameObject *, GameObject *) override {}
	void Exited(GameObject *, GameObject *) override {}
};

inline bool Probe_Campaign_Inventory(SoldierGameObj *player)
{
	auto *bag = player ? player->Get_Weapon_Bag() : nullptr;
	if (!bag || bag->Get_Count() < 2) return false;
	auto *weapon = bag->Peek_Weapon(1);
	if (!weapon || !weapon->Does_Weapon_Exist()) return false;
	const int count = bag->Get_Count();
	const int rounds = weapon->Get_Total_Rounds();
	InventoryClass carried;
	// A level-local definition ID can refer to a different type on the
	// next map. Test both ammo paths around a real carried weapon.
	const int wrong_type = player->Get_Definition().Get_ID();
	carried.Add_Weapon(wrong_type, 10, true);
	carried.Add_Weapon(weapon->Get_ID(), rounds, true);
	carried.Add_Weapon(wrong_type, -1, true);
	weapon->Set_Weapon_Exists(false);
	carried.Restore_Inventory(player);
	return bag->Get_Count() == count && weapon->Does_Weapon_Exist() &&
		weapon->Get_Total_Rounds() == rounds;
}

// Value copies only. The first level is destroyed before the reload check.
struct CampaignResumeProbe {
	float health = 0, shield = 0;
	int selected = 0;
	std::vector<std::array<int, 3>> weapons;
	std::vector<std::array<int, 6>> objectives;
	std::vector<std::tuple<int, int, int, std::string>> observers;
	// What scripts and actions set on objects, one named value per column.
	static constexpr const char *FIELDS[] = {"id", "hidden", "collision", "blip_shape", "blip_color",
		"pokable", "attached", "health", "shield", "shield_type", "skin", "team", "health_bar",
		"control", "enemy_seen", "stealth", "seen_by_others", "acting", "human_state", "engine",
		"occupants", "animation", "x", "y", "z"};
	static constexpr size_t FIELD_COUNT = sizeof(FIELDS) / sizeof(FIELDS[0]);
	typedef std::array<int, FIELD_COUNT> ObjectRow;
	std::vector<ObjectRow> objects;
	// Static animated objects: ID, animation mode and frame.
	std::vector<std::array<int, 3>> statics;
	// Conversations under way: ID, state, action ID and current remark.
	std::vector<std::array<int, 4>> conversations;
	int vehicle = 0;

	// Let the host compare the live player with the original save chunk.
	// Keep this outside the save and the existing comparison sidecar.
	static void Report_Keys(const char *phase, SoldierGameObj &player)
	{
		printf("a31.resume_keys phase=%s player=%d ring=%u\n", phase, player.Get_ID(),
			static_cast<unsigned>(player.Get_Key_Ring()));
	}

	// Keep seat evidence in the host logs, outside both the original save
	// and the host comparison file. An occupant count cannot detect a swap.
	static void Report_Seat(const char *phase, SoldierGameObj &player)
	{
		auto *ride = player.Get_Vehicle();
		if (!ride) return;
		printf("a31.resume_seat phase=%s vehicle=%d seat=%d driver=%d seated=%d human=%d control=%d\n",
			phase, ride->Get_ID(), ride->Find_Seat(&player), ride->Get_Driver() == &player,
			player.Is_In_Vehicle(), player.Is_Human_Controlled(), player.Is_Control_Enabled());
	}

	static int Hash(const char *name)
	{
		unsigned value = 0;
		for (; name && *name; ++name) value = value * 31U + (unsigned char)(*name | 32);
		return int(value & 0x7fffffffU);
	}

	void Capture_Objects(SoldierGameObj &player)
	{
		objects.clear();
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_PhysicalGameObj();
			if (!obj || obj->Is_Delete_Pending() || !obj->Peek_Physical_Object()) continue;
			auto *smart = obj->As_SmartGameObj();
			auto *soldier = obj->As_SoldierGameObj();
			auto *vehicle = obj->As_VehicleGameObj();
			auto *simple = obj->As_SimpleGameObj();
			auto *defense = obj->Get_Defense_Object();
			auto *anim = obj->Get_Anim_Control();
			Vector3 position;
			obj->Get_Position(&position);
			ObjectRow row = {obj->Get_ID(),
				// The combat mode hides the star again after a load, and the
				// original load hides definition-hidden objects.
				(obj != &player && obj->Peek_Model() && obj->Peek_Model()->Is_Hidden()) ||
					(simple && simple->Is_Hidden_Object()),
				// The original load also stops power-ups from colliding with terrain.
				obj->As_PowerUpGameObj() ? 0 : obj->Peek_Physical_Object()->Get_Collision_Group(),
				obj->Get_Radar_Blip_Shape_Type(), obj->Get_Radar_Blip_Color_Type(),
				obj->Is_HUD_Pokable_Indicator_Enabled(), obj->Is_Attached_To_An_Object(),
				int(defense->Get_Health() * 100), int(defense->Get_Shield_Strength() * 100),
				int(defense->Get_Shield_Type()), int(defense->Get_Skin()),
				obj->Get_Player_Type(), obj->Is_Health_Bar_Displayed(),
				smart && smart->Is_Control_Enabled(), smart && smart->Is_Enemy_Seen_Enabled(),
				smart && smart->Is_Stealth_Enabled(), smart && smart->Is_Visible(),
				smart && smart->Get_Action() && smart->Get_Action()->Is_Acting(),
				soldier ? soldier->Is_Dead() | soldier->Is_Destroyed() << 1 | soldier->Is_Upright() << 2 |
					soldier->Is_Wounded() << 3 | soldier->In_Transition() << 4 | soldier->Is_Airborne() << 5 |
					soldier->Is_On_Ladder() << 6 | soldier->Is_In_Vehicle() << 7 : 0,
				vehicle && vehicle->Is_Engine_Enabled(),
				vehicle ? vehicle->Get_Occupant_Count() : 0, anim ? Hash(anim->Get_Animation_Name()) : 0,
				int(position.X * 100), int(position.Y * 100), int(position.Z * 100)};
			objects.push_back(row);
		}
		std::sort(objects.begin(), objects.end());
		statics.clear();
		RefPhysListIterator it = CombatManager::Get_Scene()->Get_Static_Object_Iterator();
		for (it.First(); !it.Is_Done(); it.Next()) {
			auto *phys = it.Peek_Obj()->As_StaticAnimPhysClass();
			if (!phys) continue;
			auto &manager = phys->Get_Animation_Manager();
			statics.push_back({int(phys->Get_ID()), int(manager.Get_Animation_Mode()),
				int(manager.Get_Current_Frame() * 100)});
		}
		std::sort(statics.begin(), statics.end());
	}

	template <class Rows>
	static bool Compare_Rows(const char *kind, const Rows &saved, const Rows &loaded, const char *const *names)
	{
		unsigned different = 0, missing = 0, extra = 0, hidden = 0;
		size_t i = 0, j = 0;
		while (i < saved.size() || j < loaded.size()) {
			if (j == loaded.size() || (i < saved.size() && saved[i][0] < loaded[j][0])) {
				if (missing++ < 8) printf("a31.resume_%s_missing id=%d\n", kind, saved[i][0]);
				++i;
			} else if (i == saved.size() || loaded[j][0] < saved[i][0]) {
				if (extra++ < 8) printf("a31.resume_%s_extra id=%d\n", kind, loaded[j][0]);
				++j;
			} else {
				hidden += saved[i][1] != 0;
				for (size_t f = 1; f < saved[i].size(); ++f)
					if (saved[i][f] != loaded[j][f] && different++ < 40)
						printf("a31.resume_%s_changed id=%d %s=%d/%d\n", kind, saved[i][0],
							names[f], saved[i][f], loaded[j][f]);
				++i; ++j;
			}
		}
		printf("a31.resume_%ss saved=%zu loaded=%zu %s=%u missing=%u extra=%u changed=%u\n", kind,
			saved.size(), loaded.size(), names[1], hidden, missing, extra, different);
		return !missing && !extra && !different;
	}

	template <class Rows>
	static bool Write_Rows(FILE *file, const Rows &rows)
	{
		fprintf(file, " %zu", rows.size());
		for (const auto &row : rows) for (int value : row) fprintf(file, " %d", value);
		return !ferror(file);
	}

	template <class Rows>
	static bool Read_Rows(FILE *file, Rows &rows)
	{
		size_t count = 0;
		if (fscanf(file, "%zu", &count) != 1) return false;
		rows.resize(count);
		for (auto &row : rows) for (int &value : row) if (fscanf(file, "%d", &value) != 1) return false;
		return true;
	}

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
		Capture_Objects(player);
		conversations.clear();
		for (int i = 0; auto *talk = ConversationMgrClass::Peek_Active_Conversation_For_Diagnostics(i); ++i)
			conversations.push_back({talk->Get_ID(), talk->Get_State_For_Diagnostics(),
				talk->Get_Action_ID_For_Diagnostics(), talk->Get_Current_Remark_For_Diagnostics()});
		std::sort(conversations.begin(), conversations.end());
		vehicle = player.Get_Vehicle() && player.Get_Vehicle()->Contains_Occupant(&player) ? player.Get_Vehicle()->Get_ID() : 0;
		return true;
	}

	// A saved game must also load in a process that did not write it.
	bool Write(FILE *file) const
	{
		fprintf(file, "%a %a %d", health, shield, selected);
		Write_Rows(file, weapons);
		Write_Rows(file, objectives);
		Write_Rows(file, objects);
		Write_Rows(file, statics);
		Write_Rows(file, conversations);
		fprintf(file, " %d", vehicle);
		fprintf(file, " %zu\n", observers.size());
		for (const auto &row : observers)
			fprintf(file, "%d %d %d %s\n", std::get<0>(row), std::get<1>(row), std::get<2>(row), std::get<3>(row).c_str());
		return !ferror(file);
	}

	bool Read(FILE *file)
	{
		size_t count = 0;
		*this = CampaignResumeProbe();
		if (fscanf(file, "%a %a %d", &health, &shield, &selected) != 3 || !Read_Rows(file, weapons) ||
			!Read_Rows(file, objectives) || !Read_Rows(file, objects) || !Read_Rows(file, statics) ||
			!Read_Rows(file, conversations) || fscanf(file, "%d", &vehicle) != 1) return false;
		if (fscanf(file, "%zu", &count) != 1) return false;
		while (count--) {
			int owner, slot, id;
			char name[256];
			if (fscanf(file, "%d %d %d %255[^\n]", &owner, &slot, &id, name) != 4) return false;
			observers.emplace_back(owner, slot, id, name);
		}
		return true;
	}

	bool Matches(SoldierGameObj &player) const
	{
		CampaignResumeProbe actual;
		if (!actual.Capture(player)) return false;
		Report_Seat("load", player);
		Report_Keys("load", player);
		const bool vitals = health == actual.health && shield == actual.shield;
		const bool inventory = selected == actual.selected && weapons == actual.weapons;
		if (!inventory) {
			for (size_t i = 0; i < std::min(weapons.size(), actual.weapons.size()); ++i) {
				const auto &before = weapons[i];
				const auto &after = actual.weapons[i];
				if (before == after) continue;
				printf("a31.resume_first_inventory_difference slot=%zu id=%d/%d clip=%d/%d reserve=%d/%d\n",
					i + 1, before[0], after[0], before[1], after[1], before[2], after[2]);
				break;
			}
		}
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
		static const char *const STATIC_FIELDS[] = {"id", "mode", "frame"};
		const bool world = Compare_Rows("object", objects, actual.objects, FIELDS);
		const bool animated = Compare_Rows("static", statics, actual.statics, STATIC_FIELDS);
		static const char *const TALK_FIELDS[] = {"id", "state", "action", "remark"};
		const bool talking = Compare_Rows("conversation", conversations, actual.conversations, TALK_FIELDS);
		printf("a31.resume_moment conversations=%zu vehicle=%d/%d cinematic=%d\n", conversations.size(),
			vehicle, actual.vehicle, GameObjManager::Is_Cinematic_Freeze_Active());
		return vitals && inventory && mission && scripts && world && animated && talking && vehicle == actual.vehicle;
	}

	// Save from the driver's seat, then drive on and get out after the load.
	static bool Vehicle_Step(const char *type, unsigned cycle, unsigned frame, unsigned frames)
	{
		auto *star = CombatManager::Get_The_Star();
		if (!star) return false;
		if (cycle == 1U && frame + 250U == frames) {
			auto *object = ObjectLibraryManager::Create_Object(type);
			auto *vehicle = object && object->As_PhysicalGameObj() ? object->As_PhysicalGameObj()->As_VehicleGameObj() : nullptr;
			if (!vehicle) return false;
			Vector3 position;
			star->Get_Position(&position);
			position.Z += 2.0f;
			vehicle->Set_Position(position);
			vehicle->Start_Observers();
			vehicle->Add_Occupant(star);
			return star->Get_Vehicle() == vehicle;
		}
		if (cycle == 2U && frame == 300U) {
			auto *vehicle = star->Get_Vehicle();
			if (!vehicle || vehicle->Get_Driver() != star || !vehicle->Is_Engine_Enabled()) return false;
			vehicle->Remove_Occupant(star);
			star->Exit_Vehicle();
		}
		if (cycle == 2U && frame == 500U) {
			const bool out = !star->Get_Vehicle() && !star->Is_In_Vehicle();
			printf("a31.resume_vehicle_exit out=%d hidden=%d\n", out, star->Peek_Model() && star->Peek_Model()->Is_Hidden());
			return out;
		}
		return true;
	}
};
