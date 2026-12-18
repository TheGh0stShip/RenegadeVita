#pragma once
#include "m04_rescue_probe.h"
#include "building.h"
#include "powerup.h"
#include "staticanimphys.h"

// Host-only M10 route driver. It damages authored targets, uses the original
// player poke path and grants real powerups; mission scripts retain objective,
// conversation, cinematic, beacon and completion ownership.
struct M10BaseProbe : M04RescueProbe {
	unsigned key_carrier = 0, key_grant = 0;
	unsigned gate_se = 0, gate_nw = 0, gate_ne = 0;
	unsigned power_plant = 0, comm_center = 0, con_yard = 0;
	unsigned beacon = 0, victory = 0;
	unsigned phase_frame = 0;
	unsigned saved_frame = 0;
	float saved_building_health[3] = {};
	float saved_gate_frame[5] = {};
	float saved_gate_target[5] = {};
	bool intro_ready = false;

	ScriptableGameObj *Find_By_Script(const char *name) {
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			if (!obj || obj->Is_Delete_Pending()) continue;
			const auto &scripts = obj->Get_Observers();
			for (int i = 0; i < scripts.Count(); ++i)
				if (scripts[i] && scripts[i]->Get_Name() && !strcmp(scripts[i]->Get_Name(), name))
					return obj;
		}
		return nullptr;
	}

	bool Cover(SoldierGameObj *star) {
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			auto *enemy = obj ? obj->As_SmartGameObj() : nullptr;
			if (!enemy || enemy->Is_Delete_Pending() ||
				enemy->Get_Defense_Object()->Get_Health() <= 0 || !star->Is_Enemy(enemy) ||
				!enemy->Get_Action()->Is_Acting() ||
				enemy->Get_Action()->Get_Parameters().AttackObjectRef.Get_Ptr() != star) continue;
			printf("a31.m10_cover id=%d preset=%s\n", enemy->Get_ID(),
				enemy->Get_Definition().Get_Name());
			if (!Strike(star, enemy)) return false;
		}
		return true;
	}

	bool Kill_ID(SoldierGameObj *star, int id, const char *label) {
		auto *obj = GameObjManager::Find_ScriptableGameObj(id);
		auto *target = obj ? obj->As_DamageableGameObj() : nullptr;
		if (!target || target->Is_Delete_Pending() ||
			target->Get_Defense_Object()->Get_Health() <= 0) return false;
		printf("a31.m10_destroy label=%s id=%d preset=%s health=%g\n", label, id,
			obj->Get_Definition().Get_Name(), target->Get_Defense_Object()->Get_Health());
		auto *building = obj->As_BuildingGameObj();
		if (building) {
			// Model a player attacking the master-control terminal so the original
			// building-specific skin multiplier, destruction and observer path run.
			OffenseObjectClass damage(50000.0f,
				ArmorWarheadManager::Get_Warhead_Type("STEEL"), star);
			building->Apply_Damage_Building(damage, true);
		} else if (!Strike(star, target)) return false;
		printf("a31.m10_destroy_result label=%s id=%d health=%g pending=%d\n", label, id,
			target->Get_Defense_Object()->Get_Health(), target->Is_Delete_Pending());
		return target->Get_Defense_Object()->Get_Health() <= 0 || target->Is_Delete_Pending();
	}

	bool Poke_Gate(SoldierGameObj *star, int id, const char *label) {
		auto *obj = GameObjManager::Find_ScriptableGameObj(id);
		auto *physical = obj ? obj->As_PhysicalGameObj() : nullptr;
		if (!physical || physical->Is_Delete_Pending() || !star->Has_Key(1)) return false;
		bool gate_script = false;
		const auto &scripts = physical->Get_Observers();
		for (int i = 0; i < scripts.Count(); ++i)
			gate_script = gate_script || (scripts[i] && scripts[i]->Get_Name() &&
				!strcmp(scripts[i]->Get_Name(), "M10_Gate_Check"));
		if (!gate_script) return false;
		Vector3 position;
		physical->Get_Position(&position);
		star->Set_Position(position + Vector3(1.0f, 0.0f, 0.0f));
		HUDInfo::Set_Info_Object(physical);
		star->Set_Boolean_Control(ControlClass::BOOLEAN_ACTION);
		star->Apply_Control();
		star->Set_Boolean_Control(ControlClass::BOOLEAN_ACTION, false);
		HUDInfo::Set_Info_Object(nullptr);
		printf("a31.m10_gate_poke label=%s id=%d key1=%d\n", label, id, star->Has_Key(1));
		return true;
	}

	bool Grant(SoldierGameObj *star, const char *script_name, const char *label) {
		auto *obj = Find_By_Script(script_name);
		auto *physical = obj ? obj->As_PhysicalGameObj() : nullptr;
		auto *powerup = physical ? physical->As_PowerUpGameObj() : nullptr;
		if (!powerup) return false;
		printf("a31.m10_powerup label=%s id=%d preset=%s\n", label, obj->Get_ID(),
			obj->Get_Definition().Get_Name());
		powerup->Grant(star);
		return true;
	}

	bool Step(unsigned frame, int &attacker) {
		auto *star = CombatManager::Get_The_Star();
		if (!star || star->Is_Dead() || star->Is_Destroyed()) return false;
		auto mission = A31_Interactive_Get_Mission_Completion_State();
		if (!victory && mission.completion_observed) {
			if (!mission.mission_succeeded || mission.star_killed_observed) return false;
			victory = frame;
			printf("a31.m10_victory frame=%u\n", frame);
		}
		if (attacker && star->Is_Control_Enabled() && !Return_Fire(attacker)) return false;
		if (star->Is_Control_Enabled() && !Cover(star)) return false;
		if (frame % 300 == 0) {
			printf("a31.m10 frame=%u control=%d key=%d objectives=%d,%d,%d,%d,%d,%d,%d,%d\n",
				frame, star->Is_Control_Enabled(), star->Has_Key(1), Status(1001), Status(1002),
				Status(1004), Status(1005), Status(1006), Status(1007), Status(1012), Status(1003));
			fflush(stdout);
		}
		// The campaign loader enables gameplay during the first resumed
		// simulation frame. A real player cannot damage the next building before
		// that handback, so leave the restored checkpoint untouched for one tick.
		if (saved_frame && frame == saved_frame) return true;
		if (!intro_ready && Status(1003) == ObjectiveManager::STATUS_IS_PENDING) {
			intro_ready = true;
			phase_frame = frame;
		}
		if (intro_ready && !key_carrier && frame >= phase_frame + 30) {
			if (!Kill_ID(star, 2000890, "refinery_key_carrier")) return false;
			key_carrier = frame;
		}
		if (key_carrier && !key_grant) {
			if (!Grant(star, "M10_Refinery_Keycard", "level_01_keycard")) {
				if (frame - key_carrier > 300) return false;
				return true;
			}
			key_grant = frame;
			return true;
		}
		if (key_grant && !gate_se && star->Has_Key(1) &&
			Status(1012) == ObjectiveManager::STATUS_ACCOMPLISHED) {
			if (!Poke_Gate(star, 1100166, "se_1005")) return false;
			gate_se = frame;
			return true;
		}
		if (gate_se && !gate_nw && Status(1005) == ObjectiveManager::STATUS_ACCOMPLISHED) {
			if (!Poke_Gate(star, 1100169, "nw_1007")) return false;
			gate_nw = frame;
			return true;
		}
		if (gate_nw && !gate_ne && Status(1007) == ObjectiveManager::STATUS_ACCOMPLISHED) {
			if (!Poke_Gate(star, 2017706, "ne_1006")) return false;
			gate_ne = frame;
			return true;
		}
		if (gate_ne && !power_plant && Status(1006) == ObjectiveManager::STATUS_ACCOMPLISHED) {
			if (!Kill_ID(star, 1153931, "power_plant_1001")) return false;
			power_plant = frame;
			return true;
		}
		if (power_plant && !comm_center && Status(1001) == ObjectiveManager::STATUS_ACCOMPLISHED) {
			if (!Kill_ID(star, 1153932, "comm_center_1004")) return false;
			comm_center = frame;
			return true;
		}
		if (comm_center && !con_yard && Status(1004) == ObjectiveManager::STATUS_ACCOMPLISHED) {
			if (!Kill_ID(star, 1153933, "con_yard_1002")) return false;
			con_yard = frame;
			return true;
		}
		if (con_yard && !beacon && Status(1002) == ObjectiveManager::STATUS_ACCOMPLISHED) {
			if (Grant(star, "M10_Ion_Cannon", "ion_cannon_beacon")) {
				beacon = frame;
				return true;
			}
			if (frame - con_yard > 1800) return false;
		}
		return true;
	}

	bool Checkpoint(bool saving) {
		auto *star = CombatManager::Get_The_Star();
		const int building_ids[] = {1153931, 1153932, 1153933};
		const int gate_ids[] = {1286010, 1286011, 1286007, 1286006, 1286008};
		if (!star || !star->Has_Key(1) || !key_grant || !gate_se || !gate_nw || !gate_ne ||
			!power_plant || comm_center || con_yard || beacon || victory ||
			Status(1012) != ObjectiveManager::STATUS_ACCOMPLISHED ||
			Status(1005) != ObjectiveManager::STATUS_ACCOMPLISHED ||
			Status(1007) != ObjectiveManager::STATUS_ACCOMPLISHED ||
			Status(1006) != ObjectiveManager::STATUS_ACCOMPLISHED ||
			Status(1001) != ObjectiveManager::STATUS_ACCOMPLISHED ||
			Status(1004) == ObjectiveManager::STATUS_ACCOMPLISHED ||
			Status(1002) == ObjectiveManager::STATUS_ACCOMPLISHED) return false;
		float building_health[3] = {};
		for (unsigned i = 0; i < 3; ++i) {
			auto *obj = GameObjManager::Find_ScriptableGameObj(building_ids[i]);
			auto *building = obj ? obj->As_BuildingGameObj() : nullptr;
			if (!building) return false;
			building_health[i] = building->Get_Defense_Object()->Get_Health();
		}
		if (building_health[0] > 0 || building_health[1] <= 0 || building_health[2] <= 0)
			return false;
		float max_gate_delta = 0;
		for (unsigned i = 0; i < 5; ++i) {
			auto *physical = COMBAT_SCENE->Find_Static_Object(gate_ids[i]);
			auto *gate = physical ? physical->As_StaticAnimPhysClass() : nullptr;
			if (!gate || !gate->Get_Animation_Manager().Peek_Animation()) return false;
			auto &animation = gate->Get_Animation_Manager();
			if (saving) {
				saved_gate_frame[i] = animation.Get_Current_Frame();
				saved_gate_target[i] = animation.Get_Target_Frame();
			}
			const float frame_delta = fabsf(animation.Get_Current_Frame() - saved_gate_frame[i]);
			const float target_delta = fabsf(animation.Get_Target_Frame() - saved_gate_target[i]);
			if (frame_delta > max_gate_delta) max_gate_delta = frame_delta;
			if (target_delta > max_gate_delta) max_gate_delta = target_delta;
		}
		if (saving)
			for (unsigned i = 0; i < 3; ++i) saved_building_health[i] = building_health[i];
		float max_health_delta = 0;
		for (unsigned i = 0; i < 3; ++i) {
			const float delta = fabsf(building_health[i] - saved_building_health[i]);
			if (delta > max_health_delta) max_health_delta = delta;
		}
		printf("a31.m10_base_checkpoint saving=%d frame=%u health=%g,%g,%g health_delta=%g gate_delta=%g\n",
			saving, saved_frame, building_health[0], building_health[1], building_health[2],
			max_health_delta, max_gate_delta);
		return max_health_delta <= 0.01f && max_gate_delta <= 0.01f;
	}

	bool Passed(unsigned frame) {
		auto state = A31_Interactive_Get_Mission_Completion_State();
		printf("a31.m10_end frame=%u key=%u gates=%u,%u,%u buildings=%u,%u,%u beacon=%u victory=%u observed=%d success=%d killed=%d\n",
			frame, key_grant, gate_se, gate_nw, gate_ne, power_plant, comm_center, con_yard,
			beacon, victory, state.completion_observed, state.mission_succeeded,
			state.star_killed_observed);
		return intro_ready && key_carrier && key_grant && gate_se && gate_nw && gate_ne &&
			power_plant && comm_center && con_yard && beacon && victory &&
			Status(1001) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(1002) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(1004) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(1005) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(1006) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(1007) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(1012) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(1003) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			state.completion_observed && state.mission_succeeded && !state.star_killed_observed;
	}
};
