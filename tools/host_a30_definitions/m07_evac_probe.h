#pragma once
#include "m04_rescue_probe.h"

struct M07EvacProbe : M04RescueProbe {
	unsigned orders = 0, escaped = 0, capture = 0, park = 0;
	int climbers[5] = {};
	unsigned climbs = 0, briefing = 0;
	bool converted = false;
	unsigned route = 0;
	unsigned rope_start = 0, saved_frame = 0, departed = 0;

	bool Lead(SoldierGameObj *star, unsigned index) {
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			if (!obj || !obj->As_ScriptZoneGameObj() || obj->Is_Delete_Pending()) continue;
			const auto &scripts = obj->Get_Observers();
			for (int i = 0; i < scripts.Count(); ++i) {
				auto *script = scripts[i];
				if (!script || !script->Get_Name() || stricmp(script->Get_Name(), "M07_Move_Hotwire")) continue;
				char args[64] = {};
				static_cast<ScriptClass *>(script)->Get_Parameters_String(args, sizeof(args)-1);
				if (atoi(args) != int(index)) continue;
				Vector3 pos;
				obj->Get_Position(&pos);
				printf("a31.m07_lead index=%u trigger=%d pos=%g,%g,%g\n", index, obj->Get_ID(), pos.X, pos.Y, pos.Z);
				star->Set_Position(pos);
				return true;
			}
		}
		return false;
	}
	bool Done(int id) { return Status(id) == ObjectiveManager::STATUS_ACCOMPLISHED; }
	bool Pending(int id) { return Status(id) == ObjectiveManager::STATUS_IS_PENDING; }

	// Assist only against hostile units actively engaging the party or the
	// converted SAM position that objective 702 requires Havoc to defend.
	// Do not mutate the team or the SAMs and artillery they interact with.
	bool Cover(SoldierGameObj *star) {
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			auto *enemy = obj ? obj->As_SmartGameObj() : nullptr;
			if (!enemy || enemy->Is_Delete_Pending() || enemy->Get_Defense_Object()->Get_Health() <= 0 ||
				!star->Is_Enemy(enemy) || !enemy->Get_Action()->Is_Acting()) continue;
			auto *target = enemy->Get_Action()->Get_Parameters().AttackObjectRef.Get_Ptr();
			if (!target) continue;
			const int id = target->Get_ID();
			const bool party = id >= 100658 && id <= 100662;
			const bool sam_position = (id >= 100673 && id <= 100674) ||
				(id >= 100679 && id <= 100680);
			if (target != star && !party && !sam_position) continue;
			return Hit(star, enemy->Get_ID());
		}
		return true;
	}

	bool Hit(SoldierGameObj *star, int id) {
		auto *obj = GameObjManager::Find_ScriptableGameObj(id);
		auto *unit = obj ? obj->As_DamageableGameObj() : nullptr;
		if (!unit || unit->Get_Defense_Object()->Get_Health() <= 0) return false;
		printf("a31.m07_hit id=%d preset=%s\n", id, unit->Get_Definition().Get_Name());
		return Strike(star, unit);
	}

	bool Step(unsigned frame, int &attacker) {
		auto *star = CombatManager::Get_The_Star();
		if (!star || star->Is_Dead() || star->Is_Destroyed()) return false;
		if (frame % 300 == 0) {
			printf("a31.m07 frame=%u orders=%u objectives=%d,%d,%d,%d,%d health=%g\n",
				frame, orders, Status(701), Status(702), Status(703), Status(709), Status(710),
				star->Get_Defense_Object()->Get_Health());
			fflush(stdout);
		}
		if (!briefing && Pending(701)) briefing = frame;
		if (orders != 31) for (int i = 0; i < 5; ++i) {
			auto *actor = GameObjManager::Find_PhysicalGameObj(100658 + i);
			if (!actor || !actor->As_SoldierGameObj()) continue;
			auto *action = actor->As_SoldierGameObj()->Get_Action();
			if (!(orders & (1U << i)) && action->Is_Acting() && action->Get_Parameters().ActionID == 7032) {
				printf("a31.m07_assembly id=%d frame=%u path=%d\n", actor->Get_ID(), frame, action->Get_Parameters().WaypathID);
				const int paths[] = {102510, 102495, 102495, 102479, 102479};
				if (action->Get_Parameters().WaypathID != paths[i]) return false;
				orders |= 1U << i;
			}
		}
		if (frame == 1600 || frame == 2100 || frame == 3000 || frame == 4600 ||
			frame == 8400 || frame == 8550 || frame == 12000 || frame == 15500) {
			for (int id = 100658; id <= 100666; ++id) {
				auto *obj = GameObjManager::Find_ScriptableGameObj(id);
				if (!obj) continue;
				auto *unit = obj->As_SoldierGameObj();
				Vector3 pos;
				obj->Get_Position(&pos);
				printf("a31.m07_team frame=%u id=%d pos=%g,%g,%g hp=%g action=%d active=%d\n",
					frame, id, pos.X, pos.Y, pos.Z, unit ? unit->Get_Defense_Object()->Get_Health() : -1,
					unit ? unit->Get_Action()->Get_Parameters().ActionID : -1,
					unit && unit->Get_Action()->Is_Acting());
			}
		}
		if (attacker && star->Is_Control_Enabled()) {
			auto *obj = GameObjManager::Find_PhysicalGameObj(attacker);
			if (obj && obj->As_VehicleGameObj() && star->Is_Enemy(obj) &&
				!obj->Is_Delete_Pending() && obj->Get_Defense_Object()->Get_Health() > 0) {
				const int id = attacker;
				attacker = 0;
				if (!Hit(star, id)) return false;
			} else if (!Return_Fire(attacker)) return false;
		}
		if (frame >= 1650 && !park && frame % 3 == 0 && !Cover(star)) return false;
		if (frame == 1800) return Enter(star, "M07_Move_To_Evac");
		if (frame == 2100) return Enter(star, "M07_Out_Nuke_Blast");
		if (frame >= 1650 && frame <= 1740 && frame % 30 == 0)
			return Hit(star, 100667 + (frame - 1650) / 30);
		if (!escaped && Done(710)) {
			escaped = frame;
			printf("a31.m07_escaped frame=%u briefing=%u elapsed=%u\n", frame, briefing, frame - briefing);
		}
		if (!capture && escaped && Pending(702)) {
			capture = frame;
			if (GameObjManager::Find_ScriptableGameObj(100905) && !Hit(star, 100905)) return false;
		}
		// Havoc crosses the route triggers. Only Hotwire can activate
		// the final SAM capture zone at the inn.
		if (capture && !converted && route < 9 && (frame - capture) % 360 == 0)
			return Lead(star, ++route);
		if (capture && !converted && frame % 300 == 0) {
			auto *hotwire = GameObjManager::Find_PhysicalGameObj(100658);
			if (!hotwire || !hotwire->As_SoldierGameObj()) return false;
			auto *action = hotwire->As_SoldierGameObj()->Get_Action();
			auto &params = action->Get_Parameters();
			auto *dest = params.MoveObjectRef.Get_Ptr();
			auto *enemy = params.AttackObjectRef.Get_Ptr();
			Vector3 pos;
			hotwire->Get_Position(&pos);
			printf("a31.m07_hotwire frame=%u pos=%g,%g,%g action=%d active=%d goal=%d enemy=%d\n",
				frame, pos.X, pos.Y, pos.Z, params.ActionID, action->Is_Acting(),
				dest ? dest->Get_ID() : -1, enemy ? enemy->Get_ID() : -1);
		}
		if (capture && !converted && Done(702)) {
			for (int id : {100673, 100674}) {
				auto *sam = GameObjManager::Find_PhysicalGameObj(id);
				if (sam && sam->Get_Player_Type() == star->Get_Player_Type()) {
					converted = true;
					printf("a31.m07_sam frame=%u id=%d\n", frame, id);
				}
			}
		}
		if (capture && !park && frame % 5 == 0) {
			for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
				auto *obj = node->Data()->As_ScriptableGameObj();
				if (!obj || !obj->As_SoldierGameObj() || obj->Is_Delete_Pending()) continue;
				const auto &scripts = obj->Get_Observers();
				for (int i = 0; i < scripts.Count(); ++i) {
					auto *s = scripts[i];
					if (!s || !s->Get_Name() || stricmp(s->Get_Name(), "M07_Climb_Rope")) continue;
					const int id = obj->Get_ID();
					if (std::find(climbers, climbers + climbs, id) != climbers + climbs) continue;
					if (climbs >= 5) return false;
					climbers[climbs++] = id;
					if (id == 100658) rope_start = frame;
					printf("a31.m07_climb frame=%u id=%d preset=%s\n", frame, id, obj->Get_Definition().Get_Name());
				}
			}
		}
		if (rope_start && !departed && !GameObjManager::Find_ScriptableGameObj(100658)) {
			departed = frame;
			printf("a31.m07_departure frame=%u climb_frames=%u\n", frame, frame - rope_start);
		}
		if (!park && Done(701) && Done(709) && Done(702) && Pending(703)) {
			park = frame;
			printf("a31.m07_park frame=%u converted=%d climbs=%u\n", frame, converted, climbs);
			return Hit(star, 100796);
		}
		if (park && frame == park + 120) return Hit(star, 100798);
		return true;
	}

	bool Checkpoint(bool rope) {
		if (rope) {
			auto *unit = Find("M07_Climb_Rope");
			printf("a31.m07_rope_checkpoint frame=%u climber=%d\n", saved_frame, unit ? unit->Get_ID() : -1);
			return Done(710) && Done(702) && Pending(701) && Pending(709) &&
				climbs == 5 && unit && unit->Get_ID() == 100658 && !departed;
		}
		return orders == 31 && Pending(701) && Pending(709) && Pending(710) && !escaped;
	}

	bool Passed(unsigned frame) {
		auto state = A31_Interactive_Get_Mission_Completion_State();
		auto *star = CombatManager::Get_The_Star();
		printf("a31.m07_end frame=%u orders=%u escaped=%u capture=%u park=%u observed=%d success=%d killed=%d health=%g dead=%d destroyed=%d\n",
			frame, orders, escaped, capture, park, state.completion_observed, state.mission_succeeded, state.star_killed_observed,
			star ? star->Get_Defense_Object()->Get_Health() : -1.0f,
			star ? star->Is_Dead() : -1, star ? star->Is_Destroyed() : -1);
		return orders == 31 && briefing && escaped && capture && converted && climbs == 5 &&
			departed && park && frame > park + 120 &&
			Done(703) && state.completion_observed && state.mission_succeeded && !state.star_killed_observed;
	}
};
