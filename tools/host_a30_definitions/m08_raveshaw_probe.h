#pragma once
#include "m04_rescue_probe.h"

// Host-only route driver. It crosses original trigger zones and damages the
// original boss; mission scripts retain objective, cinematic and win ownership.
struct M08RaveshawProbe : M04RescueProbe {
	unsigned prison_exit = 0, facility = 0, midtro = 0, boss_spawn = 0;
	unsigned boss_hits = 0;
	unsigned victory = 0;
	unsigned saved_frame = 0;
	int saved_boss_id = 0;
	float saved_boss_health = 0;
	bool midtro_control_lost = false;
	bool initial_loadout = false;

	PhysicalGameObj *Boss() {
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			if (obj && !obj->Is_Delete_Pending() &&
				!stricmp(obj->Get_Definition().Get_Name(), "Raveshaw"))
				return obj->As_PhysicalGameObj();
		}
		return nullptr;
	}

	bool Starting_State(SoldierGameObj *star) {
		auto *bag = star ? star->Get_Weapon_Bag() : nullptr;
		unsigned owned = 0;
		bool pistol = false;
		for (int i = 1; bag && i < bag->Get_Count(); ++i) {
			auto *weapon = bag->Peek_Weapon(i);
			if (!weapon || !weapon->Does_Weapon_Exist()) continue;
			++owned;
			pistol = pistol || !stricmp(weapon->Get_Definition()->Get_Name(), "Weapon_Pistol_Player");
		}
		initial_loadout = star && star->Has_Key(10) &&
			star->Get_Defense_Object()->Get_Shield_Strength() == 0.0f &&
			owned == 1 && pistol;
		printf("a31.m08_start key10=%d shield=%g owned=%u pistol=%d\n",
			star && star->Has_Key(10), star ? star->Get_Defense_Object()->Get_Shield_Strength() : -1,
			owned, pistol);
		return initial_loadout;
	}

	bool Cover(SoldierGameObj *star) {
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			auto *enemy = obj ? obj->As_SmartGameObj() : nullptr;
			if (!enemy || enemy->Is_Delete_Pending() || enemy->Get_Defense_Object()->Get_Health() <= 0 ||
				!star->Is_Enemy(enemy) || !enemy->Get_Action()->Is_Acting()) continue;
			if (enemy->Get_Action()->Get_Parameters().AttackObjectRef.Get_Ptr() != star) continue;
			printf("a31.m08_cover id=%d preset=%s\n", enemy->Get_ID(), enemy->Get_Definition().Get_Name());
			if (!Strike(star, enemy)) return false;
		}
		return true;
	}

	bool Step(unsigned frame, int &attacker) {
		auto *star = CombatManager::Get_The_Star();
		if (!star || star->Is_Dead() || star->Is_Destroyed()) {
			printf("a31.m08_player_lost frame=%u star=%d dead=%d destroyed=%d\n", frame,
				star != nullptr, star ? star->Is_Dead() : -1, star ? star->Is_Destroyed() : -1);
			return false;
		}
		if (!frame && !Starting_State(star)) return false;
		auto mission = A31_Interactive_Get_Mission_Completion_State();
		if (!victory && mission.completion_observed) {
			if (!mission.mission_succeeded || mission.star_killed_observed) return false;
			victory = frame;
			printf("a31.m08_victory frame=%u hits=%u\n", frame, boss_hits);
		}
		if (frame % 300 == 0) {
			auto *boss = Boss();
			printf("a31.m08 frame=%u control=%d objectives=%d,%d,%d,%d boss=%d health=%g\n",
				frame, star->Is_Control_Enabled(), Status(801), Status(802), Status(803), Status(805),
				boss ? boss->Get_ID() : -1,
				boss ? boss->Get_Defense_Object()->Get_Health() : -1);
			fflush(stdout);
		}
		if (attacker && star->Is_Control_Enabled() && !Return_Fire(attacker)) return false;
		if (star->Is_Control_Enabled() && !Cover(star)) return false;
		if (frame == 300) {
			prison_exit = frame;
			return Enter(star, "M08_Activate_Objective_802");
		}
		if (!facility && Status(801) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(802) == ObjectiveManager::STATUS_IS_PENDING) {
			facility = frame;
			return Enter(star, "M08_Activate_Objective_803");
		}
		if (!midtro && facility && Status(802) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(803) == ObjectiveManager::STATUS_IS_PENDING) {
			midtro = frame;
			return Enter(star, "M08_Activate_Midtro");
		}
		if (midtro && !star->Is_Control_Enabled()) midtro_control_lost = true;
		auto *boss = Boss();
		if (boss && !boss_spawn) {
			boss_spawn = frame;
			printf("a31.m08_boss_spawn frame=%u id=%d control=%d\n",
				frame, boss->Get_ID(), star->Is_Control_Enabled());
		}
		if (!victory && boss && star->Is_Control_Enabled() && frame % 10 == 0) {
			auto *smart = boss->As_SmartGameObj();
			if (!smart) return false;
			Vector3 boss_pos, star_pos;
			boss->Get_Position(&boss_pos);
			star->Get_Position(&star_pos);
			OffenseObjectClass damage(50000.0f,
				ArmorWarheadManager::Get_Warhead_Type("STEEL"), star);
			smart->Apply_Damage_Extended(damage, 1.0f, boss_pos - star_pos);
			++boss_hits;
			if (boss_hits == 1 || boss_hits % 30 == 0)
				printf("a31.m08_boss_hit frame=%u hits=%u health=%g\n", frame,
					boss_hits, boss->Get_Defense_Object()->Get_Health());
		}
		return true;
	}

	bool Checkpoint(bool boss_checkpoint, bool saving) {
		auto *star = CombatManager::Get_The_Star();
		auto *boss = Boss();
		if (!star || !initial_loadout || !prison_exit || !facility || !midtro ||
			!midtro_control_lost || Status(801) != ObjectiveManager::STATUS_ACCOMPLISHED ||
			Status(802) != ObjectiveManager::STATUS_ACCOMPLISHED) return false;
		if (!boss_checkpoint) {
			printf("a31.m08_midtro_checkpoint saving=%d frame=%u control=%d boss=%d\n",
				saving, saved_frame, star->Is_Control_Enabled(), boss ? boss->Get_ID() : -1);
			return Status(803) == ObjectiveManager::STATUS_IS_PENDING &&
				!star->Is_Control_Enabled() && !boss && !victory;
		}
		if (!boss || !boss_hits || !star->Is_Control_Enabled() || victory ||
			Status(803) != ObjectiveManager::STATUS_ACCOMPLISHED ||
			Status(805) != ObjectiveManager::STATUS_IS_PENDING) return false;
		if (saving) {
			saved_boss_id = boss->Get_ID();
			saved_boss_health = boss->Get_Defense_Object()->Get_Health();
		}
		printf("a31.m08_boss_checkpoint saving=%d frame=%u id=%d health=%g/%g\n",
			saving, saved_frame, boss->Get_ID(), boss->Get_Defense_Object()->Get_Health(),
			boss->Get_Defense_Object()->Get_Health_Max());
		return saved_boss_id == boss->Get_ID() && saved_boss_health > 0 &&
			saved_boss_health == boss->Get_Defense_Object()->Get_Health();
	}

	bool Passed(unsigned frame) {
		auto state = A31_Interactive_Get_Mission_Completion_State();
		printf("a31.m08_end frame=%u exit=%u facility=%u midtro=%u lost=%d boss=%u hits=%u victory=%u observed=%d success=%d killed=%d\n",
			frame, prison_exit, facility, midtro, midtro_control_lost, boss_spawn, boss_hits,
			victory, state.completion_observed, state.mission_succeeded, state.star_killed_observed);
		return initial_loadout && prison_exit && facility && midtro && midtro_control_lost &&
			boss_spawn && boss_hits && victory && Status(801) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(802) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(803) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(805) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			state.completion_observed && state.mission_succeeded && !state.star_killed_observed;
	}
};
