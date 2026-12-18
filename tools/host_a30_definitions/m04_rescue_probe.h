#pragma once
#include "m04_sabotage_probe.h"

// Host-only scenario. Leave key grants, zone entry, the mid-mission movie
// and objective changes to the original owners.
struct M04RescueProbe : M04SabotageProbe {
	unsigned next_key = 1;
	unsigned pickup_frame = 0;
	bool door_entered = false;
	bool sub_entered = false;
	bool rally_entered = false;
	bool success = false;

	bool Call_Prisoner(SoldierGameObj *player) {
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			if (!obj || stricmp(obj->Get_Definition().Get_Name(), "GDI_Prisoner_v2b")) continue;
			auto *pow = obj->As_PhysicalGameObj();
			if (!pow || !pow->Is_HUD_Pokable_Indicator_Enabled()) continue;
			Vector3 pos;
			pow->Get_Position(&pos);
			player->Set_Position(pos + Vector3(1,0,0));
			HUDInfo::Set_Info_Object(pow);
			player->Set_Boolean_Control(ControlClass::BOOLEAN_ACTION);
			player->Apply_Control();
			player->Set_Boolean_Control(ControlClass::BOOLEAN_ACTION, false);
			HUDInfo::Set_Info_Object(nullptr);
			printf("a31.m04_call_prisoner id=%d accepted=%d\n", pow->Get_ID(), !pow->Is_HUD_Pokable_Indicator_Enabled());
			return !pow->Is_HUD_Pokable_Indicator_Enabled();
		}
		return false;
	}

	bool Observe(unsigned frame) {
		auto state = A31_Interactive_Get_Mission_Completion_State();
		if (state.star_killed_observed) return false;
		if (!state.completion_observed || success) return true;
		auto *zone = GameObjManager::Find_ScriptableGameObj(101194);
		auto *player = CombatManager::Get_The_Star();
		if (!zone || !player || !rally_entered || !state.mission_succeeded) return false;
		Vector3 center, pos;
		zone->Get_Position(&center);
		player->Get_Position(&pos);
		const float distance = (pos - center).Length();
		float third = -1;
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			if (obj && !stricmp(obj->Get_Definition().Get_Name(), "GDI_Prisoner_v2b")) {
				obj->Get_Position(&pos);
				third = (pos - center).Length();
				break;
			}
		}
		printf("a31.m04_success frame=%u player_distance=%g pow3_distance=%g\n", frame, distance, third);
		success = third >= 0;
		return success;
	}

	bool Enter(SoldierGameObj *player, const char *name) {
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			if (!obj || !obj->As_ScriptZoneGameObj() || obj->Is_Delete_Pending()) continue;
			const auto &scripts = obj->Get_Observers();
			for (int i = 0; i < scripts.Count(); ++i) {
				auto *script = scripts[i];
				if (!script || !script->Get_Name() || strcmp(script->Get_Name(), name)) continue;
				Vector3 center;
				obj->Get_Position(&center);
				printf("a31.m04_enter zone=%d script=%s\n", obj->Get_ID(), name);
				player->Set_Position(center);
				return true;
			}
		}
		return false;
	}

	// Match ScriptCommands::Apply_Damage. The base call alone can notify
	// Killed without transitioning a zero-health soldier out of combat.
	bool Strike(SoldierGameObj *player, DamageableGameObj *unit) {
		OffenseObjectClass damage(50000.0f, ArmorWarheadManager::Get_Warhead_Type("STEEL"), player);
		auto *smart = unit->As_SmartGameObj();
		if (!smart) {
			unit->Apply_Damage(damage);
			return true;
		}
		smart->Apply_Damage_Extended(damage);
		auto *soldier = smart->As_SoldierGameObj();
		return !soldier || soldier->Get_Defense_Object()->Get_Health() > 0 ||
			soldier->Is_Dead() || soldier->Is_Destroyed() || soldier->Is_Delete_Pending();
	}

	// Resolve the last damaging source on the next frame, outside the
	// observer callback. Never keep a game object pointer across frames.
	bool Return_Fire(int &attacker_id) {
		if (!attacker_id) return true;
		auto *obj = GameObjManager::Find_ScriptableGameObj(attacker_id);
		attacker_id = 0;
		auto *player = CombatManager::Get_The_Star();
		auto *enemy = obj ? obj->As_SoldierGameObj() : nullptr;
		if (!player || player->Is_Dead() || !player->Is_Control_Enabled() ||
			!enemy || enemy->Is_Delete_Pending() || !player->Is_Enemy(enemy) ||
			enemy->Get_Defense_Object()->Get_Health() <= 0) return true;
		printf("a31.m04_return_fire id=%d preset=%s\n", enemy->Get_ID(), enemy->Get_Definition().Get_Name());
		return Strike(player, enemy);
	}

	bool Kill(SoldierGameObj *player, unsigned key) {
		auto *obj = GameObjManager::Find_ScriptableGameObj(100398 + key);
		auto *unit = obj ? obj->As_DamageableGameObj() : nullptr;
		if (!unit || unit->Get_Defense_Object()->Get_Health() <= 0) return false;
		printf("a31.m04_officer id=%d preset=%s\n", obj->Get_ID(), obj->Get_Definition().Get_Name());
		return Strike(player, unit);
	}

	bool Step(unsigned cycle, unsigned frame, unsigned frames, bool chain) {
		auto *player = CombatManager::Get_The_Star();
		if (!player || player->Is_Dead()) return false;
		if (frame % 150 == 0 || frame + 1 == frames)
			printf("a31.m04_rescue cycle=%u frame=%u control=%d keys=%d%d%d objectives=%d,%d,%d,%d\n",
				cycle, frame, player->Is_Control_Enabled(), player->Has_Key(1), player->Has_Key(2),
				player->Has_Key(3), Status(100), Status(110), Status(600), Status(700));
		if (cycle == 2 && !frame) {
			if (!player->Has_Key(1) || player->Is_Control_Enabled()) return false;
			next_key = 2;
		}
		if (chain && cycle == 1 && frame == 540 &&
			!Enter(player, "M04_EngineRoom_TalkToPrisoners_Zone_JDG")) return false;
		if (next_key <= 3 && !pickup_frame && ((cycle == 1 && frame == frames - 300) ||
			(cycle == 2 && player->Is_Control_Enabled() &&
			 Status(next_key == 2 ? 600 : 700) == ObjectiveManager::STATUS_IS_PENDING))) {
			if (!Kill(player, next_key)) return false;
			pickup_frame = frame + 2;
		}
		if (pickup_frame && frame >= pickup_frame) {
			if (player->Has_Key(next_key)) {
				printf("a31.m04_grant key=%u frame=%u\n", next_key, frame);
				++next_key;
				pickup_frame = 0;
			} else {
				char name[48];
				snprintf(name, sizeof(name), "M04_Keycard_0%u_Script_JDG", next_key);
				auto *card = Find(name);
				if (!card || frame > pickup_frame + 60) return false;
				Vector3 pos;
				card->Get_Position(&pos);
				player->Set_Position(pos);
			}
		}
		if (cycle == 1 && frame == frames - 180) {
			door_entered = player->Has_Key(1) && Enter(player, "M04_Prison_CellDoor_Zone_JDG");
			if (!door_entered) return false;
		}
		if (chain && cycle == 2) {
			// Retain a single running mission through all four racks and both torpedoes.
			if (frame >= 3000 && frame < 3835 &&
				!M04SabotageProbe::Step(1, frame - 3000, 835, "missile")) return false;
			if (frame >= 3835 && frame < 4435 &&
				!M04SabotageProbe::Step(2, frame - 3835, 600, "missile")) return false;
			if (frame >= 4500 && frame < 5100 &&
				!M04SabotageProbe::Step(1, frame - 4500, 600, "torpedo")) return false;
			if (frame >= 5100 && frame < 5700 &&
				!M04SabotageProbe::Step(2, frame - 5100, 600, "torpedo")) return false;
			if (frame == 5800) {
				if (next_key != 4) return false;
				for (int id : {100, 110, 300, 400, 600, 700})
					if (Status(id) != ObjectiveManager::STATUS_ACCOMPLISHED) return false;
				sub_entered = Enter(player, "M04_Firefight_Start_Battle_Music_JDG");
				if (!sub_entered) return false;
			}
			if (frame == 5850) {
				printf("a31.m04_sub difficulty=%d prisoner=%d\n", CombatManager::Get_Difficulty_Level(),
					Find("M04_Firefight_Prisoner") != nullptr);
				if (!Find("M04_Firefight_Prisoner")) return false;
				if (CombatManager::Get_Difficulty_Level() != 0 && !Call_Prisoner(player)) return false;
			}
			if (frame == 5900) {
				rally_entered = Enter(player, "M04_Firefight_RallyZone");
				if (!rally_entered) return false;
			}
		}
		if (frame + 1 != frames) return true;
		if (cycle == 1) return door_entered && !player->Is_Control_Enabled();
		return (!chain || (rally_entered && sub_entered && Status(110) == ObjectiveManager::STATUS_ACCOMPLISHED)) &&
			player->Is_Control_Enabled() && next_key == 4 &&
			Status(100) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(600) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(700) == ObjectiveManager::STATUS_ACCOMPLISHED;
	}
};
