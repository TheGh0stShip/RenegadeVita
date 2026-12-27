#pragma once
#include "m04_rescue_probe.h"
#include "colmath.h"
#include "colmathinlines.h"
#include "movephys.h"
#include "powerup.h"
#include "scriptzone.h"
#include "staticanimphys.h"

// Host-only M11 route driver. It moves only Havoc through authored trigger
// zones and damages original actors. Mission11 retains objective, cinematic,
// escort, elevator, conversation, animation and completion ownership.
struct M11FinaleProbe : M04RescueProbe {
	// Mission11.h also includes the standalone script DLL command ABI, which is
	// deliberately absent from the integrated host. Keep only the original
	// serialized IDs needed to observe the mission without importing that ABI.
	static constexpr int kSydneyID = 100644;
	static constexpr int kPetrovaID = 300303;
	static constexpr int kFirstObjective = 4;
	static constexpr int kSecondObjective = 8;
	static constexpr int kThirdObjective = 11;
	static constexpr int kFourthObjective = 14;
	static constexpr int kFifthObjective = 17;
	unsigned museum = 0, third_objective = 0, power_core = 0, power_core_complete = 0;
	unsigned midtro_clearance = 0;
	unsigned petrova_trigger = 0, petrova_hits = 0, key_grant = 0;
	unsigned sydney_started = 0, victory = 0;
	unsigned route_index = 0, route_entered = 0, route_reached = 0;
	unsigned saved_frame = 0, saved_route_index = 0;
	int saved_sydney_id = 0, saved_action_id = 0, saved_observer_count = 0;
	float saved_sydney_health = 0;
	Vector3 saved_sydney_position;
	const char *selected_rally_three = nullptr;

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

	ScriptZoneGameObj *Zone(const char *name) {
		auto *obj = Find_By_Script(name);
		return obj ? obj->As_ScriptZoneGameObj() : nullptr;
	}

	SoldierGameObj *Sydney() {
		auto *obj = GameObjManager::Find_PhysicalGameObj(kSydneyID);
		return obj ? obj->As_SoldierGameObj() : nullptr;
	}

	SoldierGameObj *Petrova() {
		auto *obj = GameObjManager::Find_PhysicalGameObj(kPetrovaID);
		return obj ? obj->As_SoldierGameObj() : nullptr;
	}

	bool Cover(SoldierGameObj *star, SoldierGameObj *sydney) {
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			auto *enemy = obj ? obj->As_SmartGameObj() : nullptr;
			if (!enemy || enemy == Petrova() || enemy->Is_Delete_Pending() ||
				enemy->Get_Defense_Object()->Get_Health() <= 0 || !star->Is_Enemy(enemy) ||
				!enemy->Get_Action()->Is_Acting()) continue;
			auto *target = enemy->Get_Action()->Get_Parameters().AttackObjectRef.Get_Ptr();
			if (target != star && target != sydney) continue;
			printf("a31.m11_cover id=%d preset=%s target=%s\n", enemy->Get_ID(),
				enemy->Get_Definition().Get_Name(), target == sydney ? "sydney" : "star");
			if (!Strike(star, enemy)) return false;
		}
		return true;
	}

	bool Grant_Key(SoldierGameObj *star) {
		auto *obj = Find_By_Script("M11_Level03Key_Script_JDG");
		auto *physical = obj ? obj->As_PhysicalGameObj() : nullptr;
		auto *powerup = physical ? physical->As_PowerUpGameObj() : nullptr;
		if (!powerup) return false;
		printf("a31.m11_keycard id=%d preset=%s\n", obj->Get_ID(),
			obj->Get_Definition().Get_Name());
		powerup->Grant(star);
		return true;
	}

	bool Enter_Zone(SoldierGameObj *star, const char *name, unsigned frame) {
		auto *zone = Zone(name);
		if (!zone) return false;
		Vector3 center;
		zone->Get_Position(&center);
		// The diagnostic jumps Havoc between elevator wait zones instead of
		// physically riding each car. Clear the previous car link before that
		// teleport so the original lift does not keep treating Havoc as a rider.
		auto *physical = star->Peek_Physical_Object();
		auto *moveable = physical ? physical->As_MoveablePhysClass() : nullptr;
		if (moveable) moveable->Link_To_Carrier(nullptr, nullptr);
		// Optional stance on the second lift, relative to the zone centre.
		if (route_index == 5) {
			if (const char *stance = getenv("A31_HOST_M11_STANCE")) {
				float x = 0.0f, y = 0.0f;
				if (sscanf(stance, "%f,%f", &x, &y) == 2) center += Vector3(x, y, 0.0f);
			}
		}
		star->Set_Position(center);
		printf("a31.m11_route_enter index=%u frame=%u zone=%d script=%s center=%g,%g,%g\n",
			route_index, frame, zone->Get_ID(), name, center.X, center.Y, center.Z);
		return true;
	}

	const char *Choose_Rally_Three(SoldierGameObj *sydney) {
		if (selected_rally_three) return selected_rally_three;
		if (!sydney || !sydney->Get_Action()->Is_Acting()) return nullptr;
		const int endpoint = sydney->Get_Action()->Get_Parameters().WaypointEndID;
		// Mission11 chooses one of these authored paths randomly. Waypoints are
		// path nodes rather than ScriptableGameObjs, so select the matching rally
		// from the exact serialized endpoint IDs used by the original script.
		if (endpoint == 100149)
			selected_rally_three = "M11_Sydney_Rally_Zone_03_JDG";
		else if (endpoint == 100162)
			selected_rally_three = "M11_Sydney_Rally_Zone_03b_JDG";
		else
			return nullptr;
		printf("a31.m11_rally_three endpoint=%d selected=%s\n", endpoint,
			selected_rally_three);
		return selected_rally_three;
	}

	bool Advance_Route(SoldierGameObj *star, SoldierGameObj *sydney, unsigned frame) {
		static const char *steps[] = {
			"M11_Sydney_Rally_Zone_01_JDG",
			"M11_Sydney_Rally_Zone_02_JDG",
			nullptr,
			"M11_Silo_ElevatorZone01_JDG",
			"M11_Silo_ElevatorZone01_Top_JDG",
			"M11_Silo_ElevatorZone02_JDG",
			"M11_Silo_ElevatorZone02_Top_JDG",
			"M11_Silo_ElevatorZone03_JDG",
			"M11_Silo_ElevatorZone03_Top_JDG",
			"M11_Silo_ElevatorZone04_JDG",
			"M11_Silo_ElevatorZone04_Top_JDG",
		};
		if (route_index >= sizeof(steps) / sizeof(steps[0])) return true;
		const char *name = route_index == 2 ? Choose_Rally_Three(sydney) : steps[route_index];
		if (!name) return true;
		auto *zone = Zone(name);
		const bool top = strstr(name, "_Top_JDG") != nullptr;
		if (!route_entered) {
			if (!zone) return false;
			if (top) {
				Vector3 center;
				zone->Get_Position(&center);
				printf("a31.m11_route_wait index=%u frame=%u zone=%d script=%s center=%g,%g,%g\n",
					route_index, frame, zone->Get_ID(), name, center.X, center.Y, center.Z);
			} else if (!Enter_Zone(star, name, frame)) {
				return false;
			}
			route_entered = frame ? frame : 1;
			return true;
		}
		if (!zone && !top) {
			printf("a31.m11_route_complete index=%u frame=%u script=%s\n",
				route_index, frame, name);
			++route_index;
			route_entered = 0;
			route_reached = 0;
			return true;
		}
		if (!zone) return false;
		if (top) {
			Vector3 sydney_pos;
			sydney->Get_Position(&sydney_pos);
			const auto &box = zone->Get_Bounding_Box();
			const float distance = (sydney_pos - box.Center).Length();
			const bool inside = CollisionMath::Overlap_Test(box, sydney_pos) == CollisionMath::INSIDE;
			if (!route_reached && inside) {
				route_reached = frame;
				printf("a31.m11_route_reached index=%u frame=%u script=%s distance=%g extent=%g,%g,%g\n",
					route_index, frame, name, distance, box.Extent.X, box.Extent.Y, box.Extent.Z);
			}
			if (route_reached && frame > route_reached + 15 && !inside) {
				printf("a31.m11_route_departed index=%u frame=%u script=%s distance=%g\n",
					route_index, frame, name, distance);
				++route_index;
				route_entered = 0;
				route_reached = 0;
				return true;
			}
		}
		if (frame - route_entered > 7200) {
			Vector3 sydney_pos;
			sydney->Get_Position(&sydney_pos);
			const int lift_ids[] = { 167620, 167621, 167622, 167623 };
			const unsigned lift_index = top && route_index >= 4 ? (route_index - 4) / 2 : 4;
			StaticAnimPhysClass *lift = nullptr;
			if (lift_index < 4) {
				auto *physical = COMBAT_SCENE->Find_Static_Object(lift_ids[lift_index]);
				lift = physical ? physical->As_StaticAnimPhysClass() : nullptr;
			}
			printf("a31.m11_route_timeout index=%u frame=%u script=%s sydney=%g,%g,%g center=%g,%g,%g extent=%g,%g,%g action=%d active=%d\n",
				route_index, frame, name, sydney_pos.X, sydney_pos.Y, sydney_pos.Z,
				zone->Get_Bounding_Box().Center.X, zone->Get_Bounding_Box().Center.Y,
				zone->Get_Bounding_Box().Center.Z, zone->Get_Bounding_Box().Extent.X,
				zone->Get_Bounding_Box().Extent.Y, zone->Get_Bounding_Box().Extent.Z,
				sydney->Get_Action()->Get_Parameters().ActionID,
				sydney->Get_Action()->Is_Acting());
			if (lift)
				printf("a31.m11_lift_timeout id=%d current=%g target=%g at_target=%d collision=%d\n",
					lift_ids[lift_index], lift->Get_Animation_Manager().Get_Current_Frame(),
					lift->Get_Animation_Manager().Get_Target_Frame(),
					lift->Get_Animation_Manager().Is_At_Target(),
					lift->Get_Animation_Manager().Get_Collision_Mode());
			auto *sydney_phys = sydney->Peek_Physical_Object();
			auto *sydney_move = sydney_phys ? sydney_phys->As_MoveablePhysClass() : nullptr;
			auto *star_phys = star->Peek_Physical_Object();
			auto *star_move = star_phys ? star_phys->As_MoveablePhysClass() : nullptr;
			auto *sydney_carrier = sydney_move ? sydney_move->Peek_Carrier_Object() : nullptr;
			auto *star_carrier = star_move ? star_move->Peek_Carrier_Object() : nullptr;
			printf("a31.m11_riders sydney_carrier=%u star_carrier=%u\n",
				sydney_carrier ? sydney_carrier->Get_ID() : 0,
				star_carrier ? star_carrier->Get_ID() : 0);
			return false;
		}
		return true;
	}

	bool Ready_To_Save() const {
		return route_index == 1 && sydney_started && !victory;
	}

	void Spawners(const char *phase) {
		const auto list = SpawnManager::Get_Spawner_List();
		for (int i = 0; i < list.Count(); ++i) {
			auto *spawner = list[i];
			if (!spawner) continue;
			const int id = spawner->Get_ID();
			if (id == 100581 || id == 100582 || id == 100586 || id == 100323 || id == 105889)
				printf("a31.m11_spawner phase=%s id=%d enabled=%d count=%d\n",
					phase, id, spawner->Diagnostic_Enabled(), spawner->Diagnostic_Spawn_Count());
		}
	}

	// Exercise the real floor-zone observers without moving Havoc off the finale route.
	bool Floor(SoldierGameObj *star, bool active) {
		const char *name = active ? "M11_Turn_On_FirstFloor_Stuff_JDG" : "M11_Turn_Off_FirstFloor_Stuff_JDG";
		auto *zone = Zone(name);
		if (!zone) return false;
		const auto &scripts = zone->Get_Observers();
		for (int i = 0; i < scripts.Count(); ++i) {
			auto *script = scripts[i];
			if (script && script->Get_Name() && !strcmp(script->Get_Name(), name)) {
				script->Entered(zone, star);
				return true;
			}
		}
		return false;
	}

	bool Ambience(const char *phase) {
		int sounds = 0;
		for (int id = 100569; id <= 100576; ++id) {
			auto *obj = GameObjManager::Find_ScriptableGameObj(id);
			if (obj && obj->Diagnostic_Observer_Timers() == 1) ++sounds;
		}
		auto *battle = GameObjManager::Find_ScriptableGameObj(101805);
		const int events = battle ? battle->Diagnostic_Custom_Timers() : -1;
		printf("a31.m11_ambience phase=%s single_sound_timers=%d battle_events=%d\n", phase, sounds, events);
		return sounds == 8 && events == 1;
	}

	// Optional player input only. Keep the stationary route available for comparison.
	bool Strafe_On_Second_Lift(unsigned frame, unsigned frame_ms) {
		if (route_index != 6 || !route_reached || !getenv("A31_HOST_M11_MOVE")) return false;
		const unsigned elapsed = (frame - route_reached) * frame_ms;
		if (elapsed < 5000 || elapsed >= 5400) return false;
		auto *star = CombatManager::Get_The_Star();
		auto *sydney = Sydney();
		if (!star || !star->Is_Control_Enabled() || !sydney) return false;
		Vector3 player, escort;
		star->Get_Position(&player);
		sydney->Get_Position(&escort);
		printf("a31.m11_strafe frame=%u elapsed_ms=%u path=%d player=%g,%g escort=%g,%g\n",
			frame, elapsed, sydney->Get_Action()->Get_Parameters().WaypathID,
			player.X, player.Y, escort.X, escort.Y);
		return true;
	}

	// Optional rider positions while the second lift is boarded, ridden and left.
	void Trace_Second_Lift(unsigned frame, unsigned frame_ms) {
		if (route_index < 5 || route_index > 6 || !getenv("A31_HOST_M11_TRACE")) return;
		const unsigned interval = 200 / frame_ms ? 200 / frame_ms : 1;
		if (frame % interval) return;
		auto *star = CombatManager::Get_The_Star();
		auto *sydney = Sydney();
		if (!star || !sydney) return;
		Vector3 player, escort;
		star->Get_Position(&player);
		sydney->Get_Position(&escort);
		printf("a31.m11_ride index=%u ms=%u path=%d busy=%d player=%.3f,%.3f,%.3f escort=%.3f,%.3f,%.3f\n",
			route_index, frame * frame_ms, sydney->Get_Action()->Get_Parameters().WaypathID,
			sydney->Get_Action()->Is_Busy(), player.X, player.Y, player.Z,
			escort.X, escort.Y, escort.Z);
	}

	bool Step(unsigned frame, int &attacker, unsigned frame_ms) {
		Trace_Second_Lift(frame, frame_ms);
		auto *star = CombatManager::Get_The_Star();
		auto *sydney = Sydney();
		if (!star || star->Is_Dead() || star->Is_Destroyed()) return false;
		if (!frame) Spawners("start");
		if (getenv("A31_HOST_M11_FLOOR")) {
			auto due = [frame, frame_ms](unsigned ms) { return frame == (ms + frame_ms - 1) / frame_ms; };
			if (due(960) && !Floor(star, false)) return false;
			if (due(12800)) {
				if (!Floor(star, true) || !Ambience("return")) return false;
				for (int n = 0; n < 8; ++n)
					if (!Floor(star, false) || !Floor(star, true)) return false;
				if (!Ambience("rapid")) return false;
			}
			if (due(24000) && !Ambience("renewed")) return false;
		}
		auto mission = A31_Interactive_Get_Mission_Completion_State();
		if (!victory && mission.completion_observed) {
			if (!mission.mission_succeeded || mission.star_killed_observed) return false;
			victory = frame;
			printf("a31.m11_victory frame=%u\n", frame);
		}
		if (attacker && star->Is_Control_Enabled() && !Return_Fire(attacker)) return false;
		if (star->Is_Control_Enabled() && !Cover(star, sydney)) return false;
		if (frame % 300 == 0) {
			printf("a31.m11 frame=%u control=%d objectives=%d,%d,%d,%d,%d petrova=%d sydney=%d route=%u action=%d\n",
				frame, star->Is_Control_Enabled(), Status(kFirstObjective),
				Status(kSecondObjective), Status(kThirdObjective),
				Status(kFourthObjective), Status(kFifthObjective),
				Petrova() != nullptr, sydney != nullptr, route_index,
				sydney ? sydney->Get_Action()->Get_Parameters().ActionID : -1);
			fflush(stdout);
		}
		if (!museum && Status(kFirstObjective) == ObjectiveManager::STATUS_IS_PENDING &&
			Status(kSecondObjective) == ObjectiveManager::STATUS_IS_PENDING) {
			if (!Enter(star, "M11_End_First_Objective_Zone_JDG")) return false;
			museum = frame ? frame : 1;
			return true;
		}
		if (museum && !third_objective &&
			Status(kFirstObjective) == ObjectiveManager::STATUS_ACCOMPLISHED) {
			if (!Enter(star, "M11_Start_Third_Objective_Zone_JDG")) return false;
			third_objective = frame;
			return true;
		}
		if (third_objective && !power_core &&
			Status(kThirdObjective) == ObjectiveManager::STATUS_IS_PENDING) {
			if (!Enter(star, "M11_PowerCore_EntryZone_JDG")) return false;
			power_core = frame;
			return true;
		}
		if (power_core && !power_core_complete &&
			Status(kThirdObjective) == ObjectiveManager::STATUS_IS_PENDING) {
			if (!Enter(star, "M11_End_Third_Objective_Zone_JDG")) return false;
			power_core_complete = frame;
			return true;
		}
		if (power_core_complete && !midtro_clearance &&
			Status(kThirdObjective) == ObjectiveManager::STATUS_ACCOMPLISHED) {
			if (!Enter(star, "M11_Okay_ToPlay_MidtroZone_JDG")) return false;
			midtro_clearance = frame;
			printf("a31.m11_midtro_clearance frame=%u\n", frame);
			return true;
		}
		if (midtro_clearance && !petrova_trigger && frame > midtro_clearance &&
			Status(kThirdObjective) == ObjectiveManager::STATUS_ACCOMPLISHED) {
			auto *boss = Petrova();
			if (!boss || !Strike(star, boss)) return false;
			petrova_trigger = frame;
			petrova_hits = 1;
			printf("a31.m11_petrova_midtro_trigger frame=%u health=%g\n", frame,
				boss->Get_Defense_Object()->Get_Health());
			return true;
		}
		auto *petrova = Petrova();
		if (petrova_trigger && petrova && !key_grant &&
			petrova->Get_Defense_Object()->Get_Health() > 0 && frame > petrova_trigger + 30 &&
			star->Is_Control_Enabled() && frame % 10 == 0) {
			if (!Strike(star, petrova)) return false;
			++petrova_hits;
			printf("a31.m11_petrova_hit frame=%u hits=%u health=%g\n", frame,
				petrova_hits, petrova->Get_Defense_Object()->Get_Health());
			return true;
		}
		if (petrova_trigger && !petrova && !key_grant) {
			if (!Grant_Key(star)) return true;
			key_grant = frame;
			return true;
		}
		if (!sydney_started && sydney &&
			Status(kSecondObjective) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(kFourthObjective) == ObjectiveManager::STATUS_IS_PENDING) {
			sydney_started = frame;
			printf("a31.m11_sydney_started frame=%u id=%d observers=%d\n", frame,
				sydney->Get_ID(), sydney->Get_Observers().Count());
		}
		if (sydney_started && !victory && !Advance_Route(star, sydney, frame)) return false;
		return true;
	}

	bool Checkpoint(bool saving) {
		Spawners(saving ? "save" : "reload");
		if (getenv("A31_HOST_M11_FLOOR")) {
			auto *star = CombatManager::Get_The_Star();
			if (!star || !Ambience(saving ? "save" : "reload")) return false;
			if (!saving && (!Floor(star, false) || !Floor(star, true) || !Ambience("restored_return")))
				return false;
		}
		auto *sydney = Sydney();
		if (!sydney || !Ready_To_Save() ||
			Status(kFirstObjective) != ObjectiveManager::STATUS_ACCOMPLISHED ||
			Status(kSecondObjective) != ObjectiveManager::STATUS_ACCOMPLISHED ||
			Status(kThirdObjective) != ObjectiveManager::STATUS_ACCOMPLISHED ||
			Status(kFourthObjective) != ObjectiveManager::STATUS_IS_PENDING) return false;
		Vector3 position;
		sydney->Get_Position(&position);
		const int action = sydney->Get_Action()->Get_Parameters().ActionID;
		const int observers = sydney->Get_Observers().Count();
		const float health = sydney->Get_Defense_Object()->Get_Health();
		if (saving) {
			saved_route_index = route_index;
			saved_sydney_id = sydney->Get_ID();
			saved_action_id = action;
			saved_observer_count = observers;
			saved_sydney_health = health;
			saved_sydney_position = position;
		}
		const float delta = (position - saved_sydney_position).Length();
		printf("a31.m11_checkpoint saving=%d frame=%u route=%u/%u id=%d/%d action=%d/%d observers=%d/%d health=%g/%g position_delta=%g\n",
			saving, saved_frame, route_index, saved_route_index, sydney->Get_ID(), saved_sydney_id,
			action, saved_action_id, observers, saved_observer_count, health,
			saved_sydney_health, delta);
		return route_index == saved_route_index && sydney->Get_ID() == saved_sydney_id &&
			action == saved_action_id && observers == saved_observer_count &&
			fabsf(health - saved_sydney_health) <= 0.01f && delta <= 0.01f;
	}

	bool Passed(unsigned frame) {
		Spawners("end");
		auto state = A31_Interactive_Get_Mission_Completion_State();
		printf("a31.m11_end frame=%u museum=%u third=%u core=%u/%u clearance=%u petrova=%u hits=%u key=%u sydney=%u route=%u victory=%u observed=%d success=%d killed=%d\n",
			frame, museum, third_objective, power_core, power_core_complete, midtro_clearance, petrova_trigger, petrova_hits,
			key_grant, sydney_started, route_index, victory, state.completion_observed,
			state.mission_succeeded, state.star_killed_observed);
		return museum && third_objective && power_core && power_core_complete && midtro_clearance && petrova_trigger && petrova_hits &&
			key_grant && sydney_started && route_index == 11 && victory &&
			Status(kFirstObjective) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(kSecondObjective) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(kThirdObjective) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(kFourthObjective) == ObjectiveManager::STATUS_IS_PENDING &&
			Status(kFifthObjective) == ObjectiveManager::STATUS_IS_PENDING &&
			state.completion_observed && state.mission_succeeded && !state.star_killed_observed;
	}
};
