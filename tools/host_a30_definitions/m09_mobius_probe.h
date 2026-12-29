#pragma once
#include "m04_rescue_probe.h"
#include "scriptzone.h"
#include "staticanimphys.h"

// Host-only M09 route driver. Havoc crosses authored zones; Mobius remains
// under the original follow/path/action scripts and must enter evac himself.
struct M09MobiusProbe : M04RescueProbe {
	unsigned escort = 0, suit = 0, surface = 0, evac = 0, victory = 0;
	unsigned route_index = 0, route_frame = 0, post_route_index = 0, post_route_frame = 0;
	unsigned key_frame = 0, door_frame = 0;
	unsigned saved_frame = 0, saved_route_index = 0;
	int relocated_lift_zone = 0;
	int led_route_zone = 0;
	int saved_mobius_id = 0, saved_action_id = 0, saved_observer_count = 0;
	float saved_mobius_health = 0;
	Vector3 saved_mobius_position;
	bool route_complete = false, post_route_complete = false;
	bool key1_collected = false, key2_collected = false, door_entered = false, door_ready = false;
	bool midtro_control_lost = false;
	float last_evac_distance = -1;

	struct RouteStep {
		int zone;
		int target;
		unsigned timeout;
	};

	SoldierGameObj *Mobius() {
		auto *obj = GameObjManager::Find_PhysicalGameObj(2000010);
		return obj ? obj->As_SoldierGameObj() : nullptr;
	}

	ScriptZoneGameObj *Zone(const char *name) {
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			auto *zone = obj ? obj->As_ScriptZoneGameObj() : nullptr;
			if (!zone || zone->Is_Delete_Pending()) continue;
			const auto &scripts = zone->Get_Observers();
			for (int i = 0; i < scripts.Count(); ++i)
				if (scripts[i] && scripts[i]->Get_Name() && !strcmp(scripts[i]->Get_Name(), name))
					return zone;
		}
		return nullptr;
	}

	bool Enter_ID(SoldierGameObj *star, int id) {
		auto *obj = GameObjManager::Find_ScriptableGameObj(id);
		auto *zone = obj ? obj->As_ScriptZoneGameObj() : nullptr;
		if (!zone || zone->Is_Delete_Pending()) return false;
		Vector3 center;
		zone->Get_Position(&center);
		printf("a31.m09_route_enter index=%u zone=%d center=%g,%g,%g\n",
			route_index + post_route_index, id, center.X, center.Y, center.Z);
		star->Set_Position(center);
		return true;
	}

	bool Exit_ID(SoldierGameObj *star, int id) {
		auto *obj = GameObjManager::Find_ScriptableGameObj(id);
		auto *zone = obj ? obj->As_ScriptZoneGameObj() : nullptr;
		if (!zone || zone->Is_Delete_Pending()) return false;
		const auto &box = zone->Get_Bounding_Box();
		Vector3 outside = box.Center;
		outside.X += box.Extent.X + box.Extent.Y + 5.0f;
		printf("a31.m09_route_exit_stage index=%u zone=%d position=%g,%g,%g\n",
			route_index + post_route_index, id, outside.X, outside.Y, outside.Z);
		star->Set_Position(outside);
		return true;
	}

	bool Enter_Elevator(SoldierGameObj *star, int id, int waypoint) {
		auto *obj = GameObjManager::Find_ScriptableGameObj(id);
		auto *zone = obj ? obj->As_ScriptZoneGameObj() : nullptr;
		auto *target = GameObjManager::Find_ScriptableGameObj(waypoint);
		if (!zone || zone->Is_Delete_Pending() || !target) return false;
		Vector3 target_pos;
		target->Get_Position(&target_pos);
		const auto &box = zone->Get_Bounding_Box();
		Vector3 position = box.Center;
		float best_distance = -1.0f;
		for (int x = -1; x <= 1; x += 2) {
			for (int y = -1; y <= 1; y += 2) {
				float params[3] = {0.70f * x, 0.70f * y, 0.0f};
				Vector3 candidate;
				box.Compute_Point(params, &candidate);
				const float distance = (candidate - target_pos).Length2();
				if (distance > best_distance) {
					best_distance = distance;
					position = candidate;
				}
			}
		}
		// Lift zones span the shaft vertically. The authored waypoint is on
		// the boarding floor; using the zone's Z center would drop Havoc in
		// mid-air rather than reproducing a player walking onto the car.
		if (id != 2000037) {
			position = target_pos;
			// Keep Havoc beyond the boarding waypoint in Mobius's current approach
			// direction. The first two lifts approach from +X, while the third
			// approaches from -X; a fixed offset blocks one of those entrances.
			auto *mobius = Mobius();
			Vector3 mobius_pos;
			if (mobius) mobius->Get_Position(&mobius_pos);
			if (mobius && fabsf(target_pos.X - mobius_pos.X) > 0.01f)
				position.X += target_pos.X > mobius_pos.X ? 1.5f : -1.5f;
		}
		position.Z = target_pos.Z + (id == 2000037 ? 1.0f : 1.5f);
		printf("a31.m09_route_enter_elevator index=%u zone=%d waypoint=%d position=%g,%g,%g\n",
			route_index + post_route_index, id, waypoint, position.X, position.Y, position.Z);
		star->Set_Position(position);
		return true;
	}

	bool Pickup(SoldierGameObj *star, const char *script_name) {
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			auto *physical = obj ? obj->As_PhysicalGameObj() : nullptr;
			if (!physical || obj->Is_Delete_Pending()) continue;
			const auto &scripts = obj->Get_Observers();
			for (int i = 0; i < scripts.Count(); ++i) {
				auto *script = scripts[i];
				if (!script || !script->Get_Name() || strcmp(script->Get_Name(), script_name)) continue;
				Vector3 pos;
				physical->Get_Position(&pos);
				printf("a31.m09_key_pickup script=%s id=%d pos=%g,%g,%g\n",
					script_name, obj->Get_ID(), pos.X, pos.Y, pos.Z);
				star->Set_Position(pos);
				return true;
			}
		}
		return false;
	}

	void Dump_Near(const Vector3 &position) {
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			auto *zone = obj ? obj->As_ScriptZoneGameObj() : nullptr;
			if (!zone || zone->Is_Delete_Pending()) continue;
			Vector3 center;
			zone->Get_Position(&center);
			if ((center - position).Length() > 35.0f) continue;
			const auto &scripts = zone->Get_Observers();
			for (int i = 0; i < scripts.Count(); ++i) {
				auto *script = scripts[i];
				if (!script || !script->Get_Name()) continue;
				char args[96] = {};
				static_cast<ScriptClass *>(script)->Get_Parameters_String(args, sizeof(args)-1);
				printf("a31.m09_near_zone id=%d name=%s args=%s center=%g,%g,%g distance=%g\n",
					zone->Get_ID(), script->Get_Name(), args, center.X, center.Y, center.Z,
					(center - position).Length());
			}
		}
	}

	bool Door_Ready(unsigned frame, SoldierGameObj *star, SoldierGameObj *mobius) {
		auto *physical = COMBAT_SCENE->Find_Static_Object(1265140);
		auto *door = physical ? physical->As_StaticAnimPhysClass() : nullptr;
		if (!door) return false;
		auto &animation = door->Get_Animation_Manager();
		Vector3 star_pos, mobius_pos;
		star->Get_Position(&star_pos);
		mobius->Get_Position(&mobius_pos);
		const float distance = (star_pos - mobius_pos).Length();
		if ((frame - door_frame) % 120 == 0)
			printf("a31.m09_key_door_wait frame=%u current=%g target=%g at_target=%d actor_distance=%g\n",
				frame, animation.Get_Current_Frame(), animation.Get_Target_Frame(),
				animation.Is_At_Target(), distance);
		return animation.Peek_Animation() && animation.Get_Target_Frame() <= 0.01f &&
			animation.Is_At_Target() && distance <= 15.0f;
	}

	bool Elevator_Ready(int zone, unsigned frame, SoldierGameObj *star, SoldierGameObj *mobius) {
		int object = 0;
		bool last_frame = false;
		switch (zone) {
			case 2000037: object = 1265140; last_frame = true; break;
			case 2000581: object = 1265149; break;
			case 2000586: object = 1265125; break;
			case 2000896: object = 1265125; last_frame = true; break;
			case 2000591: object = 1265126; break;
			default: return false;
		}
		auto *physical = COMBAT_SCENE->Find_Static_Object(object);
		auto *lift = physical ? physical->As_StaticAnimPhysClass() : nullptr;
		if (!lift) return false;
		auto &animation = lift->Get_Animation_Manager();
		auto *star_phys = star ? star->Peek_Human_Phys() : nullptr;
		auto *mobius_phys = mobius ? mobius->Peek_Human_Phys() : nullptr;
		// The host uses Set_Position to cross zones, so Havoc did not board by
		// normal ground contact and can obstruct the car as a loose capsule.
		// Once original physics links Mobius and the controller starts the
		// ride, move only the assisted player to the authored exit. Mobius must
		// still be carried by the original animated lift.
		if (zone != 2000037 && zone != 2000896 && relocated_lift_zone != zone &&
			star_phys && mobius_phys &&
			mobius_phys->Peek_Carrier_Object() == physical &&
			animation.Get_Target_Frame() <= 0.01f) {
			int exit_id = zone == 2000581 ? 2002219 : zone == 2000586 ? 2002237 : 2002512;
			auto *exit = GameObjManager::Find_ScriptableGameObj(exit_id);
			if (!exit) return false;
			Vector3 exit_pos;
			exit->Get_Position(&exit_pos);
			star_phys->Link_To_Carrier(nullptr);
			exit_pos.Z += 1.0f;
			star->Set_Position(exit_pos);
			relocated_lift_zone = zone;
			printf("a31.m09_route_player_exit zone=%d object=%d exit=%d position=%g,%g,%g\n",
				zone, object, exit_id, exit_pos.X, exit_pos.Y, exit_pos.Z);
		}
		const bool target_reached = animation.Peek_Animation() && animation.Is_At_Target() &&
			(last_frame ? animation.Get_Target_Frame() > 0.01f :
				animation.Get_Target_Frame() <= 0.01f);
		if (target_reached || frame % 120 == 0) {
			const auto &bounds = physical->Get_Bounding_Box();
			printf("a31.m09_elevator_ready zone=%d object=%d model=%s frame=%u current=%g target=%g collision=%d star_carrier=%d star_sub=%d mobius_carrier=%d mobius_sub=%d bounds=%g,%g,%g/%g,%g,%g\n",
				zone, object, physical->Peek_Model() ? physical->Peek_Model()->Get_Name() : "none",
				frame, animation.Get_Current_Frame(), animation.Get_Target_Frame(),
				animation.Get_Collision_Mode(),
				star_phys && star_phys->Peek_Carrier_Object() == physical,
				star_phys && star_phys->Peek_Carrier_Sub_Object() != nullptr,
				mobius_phys && mobius_phys->Peek_Carrier_Object() == physical,
				mobius_phys && mobius_phys->Peek_Carrier_Sub_Object() != nullptr,
				bounds.Center.X, bounds.Center.Y, bounds.Center.Z,
				bounds.Extent.X, bounds.Extent.Y, bounds.Extent.Z);
		}
		return target_reached;
	}

	bool Advance_Route(SoldierGameObj *star, SoldierGameObj *mobius, unsigned frame,
		const RouteStep *steps, unsigned count, unsigned &index, unsigned &entered_frame,
		const char *phase) {
		if (index >= count) return true;
		const RouteStep &step = steps[index];
		const bool elevator = step.zone == 2000037 || step.zone == 2000581 ||
			step.zone == 2000586 || step.zone == 2000591;
		if (!entered_frame) {
			// The authored lift zones can overlap preceding Goto zones. Move Havoc
			// outside for one simulation frame so Exited/Entered callbacks fire in
			// the same order as walking across the boundary.
			if (elevator) {
				if (!Exit_ID(star, step.zone)) return false;
				entered_frame = ~0U;
				return true;
			}
			if (!Enter_ID(star, step.zone)) return false;
			entered_frame = frame;
			printf("a31.m09_route_step phase=%s index=%u zone=%d target=%d frame=%u\n",
				phase, index, step.zone, step.target, frame);
			return true;
		}
		if (entered_frame == ~0U) {
			if (!Enter_Elevator(star, step.zone, step.target)) return false;
			entered_frame = frame;
			printf("a31.m09_route_step phase=%s index=%u zone=%d target=%d frame=%u\n",
				phase, index, step.zone, step.target, frame);
			return true;
		}
		auto *target = GameObjManager::Find_ScriptableGameObj(step.target);
		if (!target) return false;
		Vector3 mobius_pos, target_pos;
		mobius->Get_Position(&mobius_pos);
		target->Get_Position(&target_pos);
		// Crossing the trigger is only the start of the retail interaction:
		// Havoc then keeps walking toward the scripted destination. Leaving the
		// assisted player at the zone center makes Mobius stop at capsule
		// separation in narrow corridors and turns a host-driver artifact into a
		// false escort stall. Move Havoc only; Mobius remains script/path owned.
		const bool final_surface_handoff = step.zone == 2003038 || step.zone == 2000971;
		const bool assisted_lead = step.zone == 2000897 || step.zone == 2000898 ||
			step.zone == 2000858 || final_surface_handoff;
		if (!elevator && assisted_lead && led_route_zone != step.zone) {
			auto *zone_obj = GameObjManager::Find_ScriptableGameObj(step.zone);
			auto *route_zone = zone_obj ? zone_obj->As_ScriptZoneGameObj() : nullptr;
			if (!route_zone) return false;
			Vector3 lead = target_pos;
			Vector3 direction = target_pos - mobius_pos;
			direction.Z = 0.0f;
			const float horizontal = direction.Length();
			if (!final_surface_handoff && step.zone != 2000858 && horizontal > 0.01f) {
				direction /= horizontal;
				lead += direction * 12.0f;
			}
			const float route_floor = route_zone->Get_Bounding_Box().Center.Z;
			lead.Z = (target_pos.Z > route_floor ? target_pos.Z : route_floor) + 1.0f;
			star->Set_Position(lead);
			led_route_zone = step.zone;
			printf("a31.m09_route_player_lead zone=%d target=%d position=%g,%g,%g\n",
				step.zone, step.target, lead.X, lead.Y, lead.Z);
		}
		const float distance = (mobius_pos - target_pos).Length();
		if ((frame - entered_frame) % 120 == 0)
			printf("a31.m09_route_wait phase=%s index=%u zone=%d target=%d frame=%u distance=%g mobius=%g,%g,%g target_pos=%g,%g,%g action=%d active=%d\n",
				phase, index, step.zone, step.target, frame, distance,
				mobius_pos.X, mobius_pos.Y, mobius_pos.Z,
				target_pos.X, target_pos.Y, target_pos.Z,
				mobius->Get_Action()->Get_Parameters().ActionID, mobius->Get_Action()->Is_Acting());
		// The mission's M09_Mobius_Goto zones stream FOLLOW destinations as Havoc
		// advances; they do not wait for Mobius to reach every intermediate
		// waypoint. Keep the strict 15 m acceptance when it occurs naturally, but
		// permit the next authored trigger after two seconds within a bounded
		// catch-up range. Thirty metres accepts the source-observed 18--26 m
		// intermediate stops without letting the driver race several rooms ahead.
		// Lift completion and each boarding approach remain strict.
		const bool boarding_approach = step.zone == 2000858 || step.zone == 2002224 ||
			step.zone == 2000896 || step.zone == 2005749;
		const bool reached = elevator ? Elevator_Ready(step.zone, frame, star, mobius) :
			(distance <= 15.0f || (!boarding_approach && frame - entered_frame >= 120 && distance <= 30.0f));
		if (reached) {
			printf("a31.m09_route_reached phase=%s index=%u zone=%d target=%d frame=%u distance=%g\n",
				phase, index, step.zone, step.target, frame, distance);
			++index;
			entered_frame = 0;
			return true;
		}
		if (frame - entered_frame <= step.timeout) return true;
		Dump_Near(mobius_pos);
		printf("a31.m09_route_timeout phase=%s index=%u zone=%d target=%d frame=%u distance=%g\n",
			phase, index, step.zone, step.target, frame, distance);
		return false;
	}

	void Dump_Route() {
		auto *star = CombatManager::Get_The_Star();
		auto *mobius = Mobius();
		Vector3 star_pos, mobius_pos;
		if (star) star->Get_Position(&star_pos);
		if (mobius) mobius->Get_Position(&mobius_pos);
		printf("a31.m09_route_start star=%g,%g,%g mobius=%g,%g,%g\n",
			star_pos.X, star_pos.Y, star_pos.Z, mobius_pos.X, mobius_pos.Y, mobius_pos.Z);
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			auto *zone = obj ? obj->As_ScriptZoneGameObj() : nullptr;
			if (!zone || zone->Is_Delete_Pending()) continue;
			const auto &scripts = zone->Get_Observers();
			for (int i = 0; i < scripts.Count(); ++i) {
				auto *observer = scripts[i];
				if (!observer || !observer->Get_Name()) continue;
				const char *name = observer->Get_Name();
				if (strcmp(name, "M09_Mobius_Goto") &&
					strcmp(name, "M09_Elevator_All_Zone") &&
					strcmp(name, "M09_Elevator_Exit") &&
					strcmp(name, "M09_Mobius_OffFollow") &&
					strcmp(name, "M09_Mobius_OnFollow")) continue;
				char args[64] = {};
				static_cast<ScriptClass *>(observer)->Get_Parameters_String(args, sizeof(args)-1);
				auto *target = GameObjManager::Find_ScriptableGameObj(atoi(args));
				Vector3 center, target_pos;
				zone->Get_Position(&center);
				if (target) target->Get_Position(&target_pos);
				printf("a31.m09_route_zone name=%s id=%d target=%s center=%g,%g,%g destination=%g,%g,%g\n",
					name, zone->Get_ID(), args, center.X, center.Y, center.Z,
					target_pos.X, target_pos.Y, target_pos.Z);
				if (!strcmp(name, "M09_Elevator_All_Zone") && target) {
					const auto &target_scripts = target->Get_Observers();
					for (int j = 0; j < target_scripts.Count(); ++j) {
						auto *controller = target_scripts[j];
						if (!controller || !controller->Get_Name() ||
							strcmp(controller->Get_Name(), "M09_Elevator_All_Controller")) continue;
						char controller_args[96] = {};
						static_cast<ScriptClass *>(controller)->Get_Parameters_String(
							controller_args, sizeof(controller_args)-1);
						printf("a31.m09_elevator_controller id=%d args=%s\n",
							target->Get_ID(), controller_args);
					}
				}
			}
		}
	}

	bool Cover(SoldierGameObj *star, SoldierGameObj *mobius) {
		auto *mobius_target = mobius->Get_Action()->Get_Parameters().AttackObjectRef.Get_Ptr();
		auto *mobius_enemy = mobius_target ? mobius_target->As_DamageableGameObj() : nullptr;
		if (mobius_enemy && !mobius_enemy->Is_Delete_Pending() && star->Is_Enemy(mobius_enemy) &&
			mobius_enemy->Get_Defense_Object()->Get_Health() > 0) {
			printf("a31.m09_cover_mobius id=%d preset=%s\n", mobius_enemy->Get_ID(),
				mobius_enemy->Get_Definition().Get_Name());
			if (!Strike(star, mobius_enemy)) return false;
		}
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			auto *enemy = obj ? obj->As_SmartGameObj() : nullptr;
			if (!enemy || enemy->Is_Delete_Pending() || enemy->Get_Defense_Object()->Get_Health() <= 0 ||
				!star->Is_Enemy(enemy) || !enemy->Get_Action()->Is_Acting()) continue;
			auto *target = enemy->Get_Action()->Get_Parameters().AttackObjectRef.Get_Ptr();
			if (target != star && target != mobius) continue;
			printf("a31.m09_cover id=%d preset=%s target=%d\n", enemy->Get_ID(),
				enemy->Get_Definition().Get_Name(), target ? target->Get_ID() : -1);
			if (!Strike(star, enemy)) return false;
		}
		return true;
	}

	bool Step(unsigned frame, int &attacker) {
		static const RouteStep pre_surface[] = {
			{2000991, 2000990, 3000},
			// This direction-1 lab-door controller orders Mobius to its authored
			// boarding waypoint. Its exit-goto field is unused by the original
			// controller and 2000865 is not a live level object.
			{2000037, 2002262, 5400}, {2000870, 2000992, 2400},
			{2000560, 2000993, 3600},
			{2000319, 2000994, 3000}, {2001502, 2001503, 2400},
			{2000563, 2001510, 2400}, {2000566, 2001511, 2400},
			{2001514, 2001515, 2400}, {2000858, 2001516, 3600},
			{2000581, 2001516, 5400}, {2000571, 2002219, 2400},
			{2002220, 2002221, 2400}, {2000634, 2002234, 2400},
			{2000894, 2002235, 2400}, {2002224, 2002223, 2400},
			{2000586, 2002236, 5400}, {1200718, 2002237, 2400},
			{2002238, 2002237, 2400}, {2000896, 2002268, 5400},
			{2000897, 2002269, 3600},
			{2000898, 2002273, 3600}, {2002272, 2002271, 3000},
			{2005736, 2002274, 3600}, {2000899, 2002275, 3000},
			{2002276, 2002277, 2400}, {2002278, 2002279, 2400},
			{2000900, 2002509, 3600}, {2005749, 2002510, 3600},
			{2000591, 2002511, 5400}, {1200717, 2002512, 2400},
			{2002745, 2002743, 3600},
			{2002742, 2002744, 3000}, {2000903, 2002746, 2400},
			{2002749, 2002747, 2400}, {2002750, 2002748, 2400},
			{2002751, 2002752, 2400}, {2003034, 2003030, 3000},
			{2003035, 2003029, 3000}, {2000958, 2003029, 2400},
			{2000959, 2000955, 2400},
		};
		static const RouteStep post_surface[] = {
			{2003038, 2003039, 3600}, {2000971, 2003040, 5400},
		};
		auto *star = CombatManager::Get_The_Star();
		auto *mobius = Mobius();
		if (!star || star->Is_Dead() || star->Is_Destroyed() || !mobius ||
			mobius->Is_Dead() || mobius->Is_Destroyed()) {
			Vector3 star_pos, star_velocity;
			if (star) {
				star->Get_Position(&star_pos);
				if (star->Peek_Human_Phys()) star->Peek_Human_Phys()->Get_Velocity(&star_velocity);
			}
			printf("a31.m09_actor_lost frame=%u attacker=%d star=%d dead=%d destroyed=%d mobius=%d dead=%d destroyed=%d\n", frame,
				attacker,
				star != nullptr, star ? star->Is_Dead() : -1, star ? star->Is_Destroyed() : -1,
				mobius != nullptr, mobius ? mobius->Is_Dead() : -1, mobius ? mobius->Is_Destroyed() : -1);
			printf("a31.m09_actor_lost_state pos=%g,%g,%g velocity=%g,%g,%g health=%g\n",
				star_pos.X, star_pos.Y, star_pos.Z, star_velocity.X, star_velocity.Y, star_velocity.Z,
				star ? star->Get_Defense_Object()->Get_Health() : -1);
			return false;
		}
		auto mission = A31_Interactive_Get_Mission_Completion_State();
		if (!victory && mission.completion_observed) {
			if (!mission.mission_succeeded || mission.star_killed_observed) return false;
			victory = frame;
			printf("a31.m09_victory frame=%u\n", frame);
		}
		if (attacker && star->Is_Control_Enabled() && !Return_Fire(attacker)) return false;
		if (star->Is_Control_Enabled() && !Cover(star, mobius)) return false;
		if (frame % 300 == 0) {
			Vector3 star_pos, mobius_pos;
			star->Get_Position(&star_pos);
			mobius->Get_Position(&mobius_pos);
			printf("a31.m09 frame=%u control=%d objectives=%d,%d,%d,%d actor_distance=%g health=%g mobius_health=%g\n",
				frame, star->Is_Control_Enabled(), Status(900), Status(901), Status(902), Status(903),
				(star_pos - mobius_pos).Length(), star->Get_Defense_Object()->Get_Health(),
				mobius->Get_Defense_Object()->Get_Health());
			fflush(stdout);
		}
		if (!escort && Status(901) == ObjectiveManager::STATUS_IS_PENDING) {
			escort = frame;
			printf("a31.m09_escort frame=%u\n", frame);
			return Enter(star, "M09_Mobius_Suit_Objective");
		}
		if (escort && !star->Is_Control_Enabled()) midtro_control_lost = true;
		if (!suit && midtro_control_lost && star->Is_Control_Enabled() &&
			Status(901) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(902) == ObjectiveManager::STATUS_IS_PENDING) {
			suit = frame;
			printf("a31.m09_midtro_return frame=%u\n", frame);
			Dump_Route();
		}
		if (suit && frame >= suit + 180 && star->Is_Control_Enabled() && !key1_collected) {
			if (!key_frame) {
				if (!Pickup(star, "M09_Containment_Key_1")) return false;
				key_frame = frame;
			}
			if (star->Has_Key(1)) {
				key1_collected = true;
				key_frame = 0;
				printf("a31.m09_key_collected key=1 frame=%u\n", frame);
			} else if (frame - key_frame > 300) return false;
		}
		if (key1_collected && !key2_collected && star->Is_Control_Enabled()) {
			if (!key_frame) {
				if (!Pickup(star, "M09_Containment_Key_2")) return false;
				key_frame = frame;
			}
			if (star->Has_Key(2)) {
				key2_collected = true;
				key_frame = 0;
				printf("a31.m09_key_collected key=2 frame=%u\n", frame);
			} else if (frame - key_frame > 300) return false;
		}
		if (key2_collected && !door_entered && star->Is_Control_Enabled()) {
			door_entered = Enter_ID(star, 2000458);
			if (!door_entered) return false;
			door_frame = frame;
			printf("a31.m09_key_door frame=%u\n", frame);
		}
		if (door_entered && !door_ready) {
			door_ready = Door_Ready(frame, star, mobius);
			if (door_ready) printf("a31.m09_key_door_ready frame=%u\n", frame);
			else if (frame - door_frame > 3600) return false;
		}
		if (!route_complete && door_ready &&
			star->Is_Control_Enabled() &&
			Status(901) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(902) == ObjectiveManager::STATUS_IS_PENDING) {
			if (!Advance_Route(star, mobius, frame, pre_surface,
				sizeof(pre_surface) / sizeof(pre_surface[0]), route_index, route_frame, "lab")) return false;
			route_complete = route_index == sizeof(pre_surface) / sizeof(pre_surface[0]);
		}
		if (!surface && route_complete && star->Is_Control_Enabled() &&
			Status(901) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(902) == ObjectiveManager::STATUS_IS_PENDING) {
			surface = frame;
			auto *surface_zone = Zone("M09_Surface_Objective");
			if (!surface_zone) return false;
			const auto &box = surface_zone->Get_Bounding_Box();
			printf("a31.m09_surface_zone id=%d center=%g,%g,%g extent=%g,%g,%g\n",
				surface_zone->Get_ID(), box.Center.X, box.Center.Y, box.Center.Z,
				box.Extent.X, box.Extent.Y, box.Extent.Z);
			return Enter(star, "M09_Surface_Objective");
		}
		if (surface && !evac && frame % 30 == 0) {
			Vector3 pos, velocity;
			star->Get_Position(&pos);
			if (star->Peek_Human_Phys()) star->Peek_Human_Phys()->Get_Velocity(&velocity);
			printf("a31.m09_surface_state frame=%u pos=%g,%g,%g velocity=%g,%g,%g health=%g\n",
				frame, pos.X, pos.Y, pos.Z, velocity.X, velocity.Y, velocity.Z,
				star->Get_Defense_Object()->Get_Health());
		}
		if (surface && !post_route_complete && frame >= surface + 120 &&
			Status(902) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(903) == ObjectiveManager::STATUS_IS_PENDING) {
			if (!Advance_Route(star, mobius, frame, post_surface,
				sizeof(post_surface) / sizeof(post_surface[0]), post_route_index,
				post_route_frame, "surface")) return false;
			post_route_complete = post_route_index == sizeof(post_surface) / sizeof(post_surface[0]);
		}
		if (!evac && surface && post_route_complete &&
			Status(902) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(903) == ObjectiveManager::STATUS_IS_PENDING) {
			evac = frame;
			return Enter(star, "M09_Evac_Point_Objective");
		}
		if (evac && !victory && frame % 150 == 0) {
			auto *target = GameObjManager::Find_ScriptableGameObj(2000969);
			if (!target) return false;
			Vector3 mobius_pos, target_pos;
			mobius->Get_Position(&mobius_pos);
			target->Get_Position(&target_pos);
			last_evac_distance = (mobius_pos - target_pos).Length();
			printf("a31.m09_evac frame=%u mobius_distance=%g action=%d active=%d\n",
				frame, last_evac_distance, mobius->Get_Action()->Get_Parameters().ActionID,
				mobius->Get_Action()->Is_Acting());
		}
		return true;
	}

	bool Checkpoint(bool saving) {
		auto *star = CombatManager::Get_The_Star();
		auto *mobius = Mobius();
		if (!star || !mobius || star->Is_Dead() || mobius->Is_Dead() || !escort || !suit ||
			!midtro_control_lost || !key1_collected || !key2_collected || !door_ready ||
			route_complete || route_index < 16 || route_index >= 41 ||
			Status(901) != ObjectiveManager::STATUS_ACCOMPLISHED ||
			Status(902) != ObjectiveManager::STATUS_IS_PENDING ||
			Status(903) == ObjectiveManager::STATUS_ACCOMPLISHED ||
			!star->Has_Key(1) || !star->Has_Key(2)) return false;

		Vector3 position;
		mobius->Get_Position(&position);
		const int action_id = mobius->Get_Action()->Get_Parameters().ActionID;
		const int observer_count = mobius->Get_Observers().Count();
		bool follow_script = false;
		for (int i = 0; i < observer_count; ++i) {
			auto *observer = mobius->Get_Observers()[i];
			follow_script = follow_script || (observer && observer->Get_Name() &&
				!strcmp(observer->Get_Name(), "M09_Mobius_Follow"));
		}
		if (!follow_script || !mobius->Get_Action()->Is_Acting()) return false;
		if (saving) {
			saved_route_index = route_index;
			saved_mobius_id = mobius->Get_ID();
			saved_action_id = action_id;
			saved_observer_count = observer_count;
			saved_mobius_health = mobius->Get_Defense_Object()->Get_Health();
			saved_mobius_position = position;
		}
		const float displacement = (position - saved_mobius_position).Length();
		printf("a31.m09_escort_checkpoint saving=%d frame=%u route=%u id=%d action=%d observers=%d health=%g displacement=%g follow=%d\n",
			saving, saved_frame, route_index, mobius->Get_ID(), action_id, observer_count,
			mobius->Get_Defense_Object()->Get_Health(), displacement, follow_script);
		return saved_route_index == route_index && saved_mobius_id == mobius->Get_ID() &&
			saved_action_id == action_id && saved_observer_count == observer_count &&
			saved_mobius_health == mobius->Get_Defense_Object()->Get_Health() &&
			displacement <= 0.1f;
	}

	bool Passed(unsigned frame) {
		auto state = A31_Interactive_Get_Mission_Completion_State();
		printf("a31.m09_end frame=%u escort=%u suit=%u surface=%u evac=%u distance=%g victory=%u observed=%d success=%d killed=%d\n",
			frame, escort, suit, surface, evac, last_evac_distance, victory,
			state.completion_observed, state.mission_succeeded, state.star_killed_observed);
		return escort && suit && key1_collected && key2_collected && door_entered && door_ready &&
			route_complete && surface && post_route_complete && evac &&
			midtro_control_lost && victory &&
			Status(900) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(901) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(902) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(903) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			state.completion_observed && state.mission_succeeded && !state.star_killed_observed;
	}
};
