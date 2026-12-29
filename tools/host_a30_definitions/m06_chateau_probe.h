#pragma once
#include "m04_rescue_probe.h"
void M06_Observe_Arrivals(bool enable);
unsigned M06_Arrivals();
struct M06ArrivalObserver {
	explicit M06ArrivalObserver(bool enabled) { if (enabled) M06_Observe_Arrivals(true); }
	~M06ArrivalObserver() { M06_Observe_Arrivals(false); }
};

// Drive interactions and damage, never script events or boss states.
struct M06ChateauProbe : M04RescueProbe {
	bool lab_movie = false, courtyard_movie = false, key = false;
	unsigned courtyard = 0, hits = 0;
	int saved_boss_id = 0;
	float saved_health = 0;
	unsigned appearance = 0;
	bool clearance_checked = false;
	bool courtyard_marker = false;

	bool Check_Courtyard_Marker(unsigned frame) {
		auto *actor = Preset("Mendoza Boss");
		if (!actor) return false;
		for (int i = 0; i < ObjectiveManager::Get_Objective_Count(); ++i) {
			auto *objective = ObjectiveManager::Get_Objective(i);
			if (!objective || objective->ID != 604) continue;
			Vector3 location;
			actor->Get_Position(&location);
			courtyard_marker = objective->Object.Get_Ptr() == actor &&
				objective->HUDPriority == 90.f && objective->Get_Position() == location;
			printf("a31.m06_marker frame=%u actor=%d follows=%d\n", frame, actor->Get_ID(), courtyard_marker);
			return courtyard_marker;
		}
		return false;
	}

	// The uninterrupted 16 ms route removes exactly these two listeners.
	// Check identities as well as victory so a global replay cannot silently
	// remove newly awake actors after the checkpoint.
	bool Check_Clearance(unsigned frame, int attacker) {
		if (attacker == 101154 || attacker == 101397) return false;
		if (frame != 40) return true;
		for (int id : {101154, 101397})
			if (GameObjManager::Find_ScriptableGameObj(id)) return false;
		for (int id : {101391, 101393, 101396, 101398, 101399, 101400, 101403, 101502, 101503}) {
			auto *unit = GameObjManager::Find_ScriptableGameObj(id);
			if (!unit || unit->Is_Delete_Pending()) return false;
		}
		printf("a31.m06_clearance appearance=%u removed=2 retained=9\n", appearance);
		clearance_checked = true;
		return true;
	}
	unsigned escort_target = 0, target_start = 0;
	unsigned missed = 0, previous_arrivals = 0;
	CampaignDamageProbe sydney_damage;

	// Move Havoc through the placed triggers. Only Sydney's original
	// script and pathfinder may move her to the authored destinations.
	bool Escort(SoldierGameObj *star, unsigned frame) {
		static const int locations[] = {101567, 101569, 101571, 101573, 101575, 101577,
			101579, 101581, 101582, 101584, 101586, 101587, 101588};
		auto *sydney = GameObjManager::Find_PhysicalGameObj(101010);
		auto *goal = GameObjManager::Find_ScriptableGameObj(locations[escort_target]);
		if (!sydney || !sydney->As_SoldierGameObj() || !goal) return false;
		if (!target_start) {
			target_start = frame;
			sydney->Add_Observer(&sydney_damage);
		}
		sydney_damage.frame = frame + 1;
		if (sydney_damage.attacker_id) {
			printf("a31.m06_sydney_hit frame=%u attacker=%d health=%g\n", frame,
				sydney_damage.attacker_id, sydney->Get_Defense_Object()->Get_Health());
			if (!Defend(star, sydney_damage.attacker_id)) return false;
		}
		Vector3 pos, end;
		sydney->Get_Position(&pos);
		goal->Get_Position(&end);
		float distance = (pos - end).Length();
		unsigned elapsed = frame - target_start;
		auto *action = sydney->As_SoldierGameObj()->Get_Action();
		auto *destination = action->Get_Parameters().MoveObjectRef.Get_Ptr();
		const bool completed = M06_Arrivals() > previous_arrivals && destination == goal;
		if (elapsed % 150 == 0 || completed) {
			Vector3 player_pos;
			star->Get_Position(&player_pos);
			printf("a31.m06_route target=%u elapsed=%u distance=%g pos=%g,%g,%g end=%g,%g,%g player=%g acting=%d action=%d destination=%d arrivals=%u\n",
				escort_target, elapsed, distance, pos.X, pos.Y, pos.Z, end.X, end.Y, end.Z,
				(player_pos-pos).Length(), action->Is_Acting(), action->Get_Parameters().ActionID,
				destination ? destination->Get_ID() : -1, M06_Arrivals());
		}
		// Clear the stairs via the hallway Sydney traversed in the first
		// trace. The far end of this hall can trigger order 9 prematurely.
		if (escort_target && elapsed == 20)
			star->Set_Position(escort_target == 8 ? Vector3(47.76f, 7.88f, -1.98f) : end);
		previous_arrivals = M06_Arrivals();
		if (!completed && elapsed < 900) return true;
		if (!completed) ++missed;
		printf("a31.m06_arrived target=%u normal=%d distance=%g\n", escort_target, completed, distance);
		if (escort_target == 12) {
			sydney->Remove_Observer(&sydney_damage);
			courtyard = frame;
			return Enter(star, "M06_Activate_MidtroC");
		}
		++escort_target;
		target_start = frame;
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			if (!obj || !obj->As_ScriptZoneGameObj() || obj->Is_Delete_Pending()) continue;
			const auto &observers = obj->Get_Observers();
			for (int i = 0; i < observers.Count(); ++i) {
				auto *observer = observers[i];
				if (!observer || !observer->Get_Name() || stricmp(observer->Get_Name(), "M06_Move_Sydney")) continue;
				char args[64] = {};
				static_cast<ScriptClass *>(observer)->Get_Parameters_String(args, sizeof(args)-1);
				if (atoi(args) != int(escort_target)) continue;
				obj->Get_Position(&pos);
				printf("a31.m06_trigger id=%d target=%u\n", obj->Get_ID(), escort_target);
				star->Set_Position(pos);
				return true;
			}
		}
		return false;
	}

	bool Checkpoint(bool saving, bool lab) {
		auto *star = CombatManager::Get_The_Star();
		auto *sydney = GameObjManager::Find_PhysicalGameObj(101010);
		auto *boss = Preset("Mendoza Boss");
		if (!star || !star->Has_Key(3) || !sydney || !lab_movie ||
			Status(601) != ObjectiveManager::STATUS_ACCOMPLISHED) return false;
		if (lab) return !star->Is_Control_Enabled() && !boss && !courtyard &&
			Status(603) == ObjectiveManager::STATUS_IS_PENDING;
		if (!boss || (!appearance && (!hits || Status(611) != ObjectiveManager::STATUS_ACCOMPLISHED)) ||
			Status(604) != ObjectiveManager::STATUS_IS_PENDING) return false;
		auto *defense = boss->Get_Defense_Object();
		if (saving) {
			saved_boss_id = boss->Get_ID();
			saved_health = defense->Get_Health();
		}
		printf("a31.m06_checkpoint saving=%d id=%d health=%g max=%g\n", saving,
			boss->Get_ID(), defense->Get_Health(), defense->Get_Health_Max());
		const bool expected = appearance ? !hits && saved_health == defense->Get_Health_Max() :
			saved_health > 0 && saved_health <= 0.25f * defense->Get_Health_Max();
		return expected &&
			saved_health == defense->Get_Health() && saved_boss_id == boss->Get_ID();
	}

	PhysicalGameObj *Preset(const char *name) {
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			if (obj && !obj->Is_Delete_Pending() && !stricmp(obj->Get_Definition().Get_Name(), name))
				return obj->As_PhysicalGameObj();
		}
		return nullptr;
	}

	bool Defend(SoldierGameObj *star, int &attacker) {
		auto *source = GameObjManager::Find_ScriptableGameObj(attacker);
		if (!source || stricmp(source->Get_Definition().Get_Name(), "Nod_Ceiling_Gun")) return Return_Fire(attacker);
		attacker = 0;
		auto *gun = source->As_DamageableGameObj();
		return !gun || gun->Is_Delete_Pending() || gun->Get_Defense_Object()->Get_Health() <= 0 ||
			!star->Is_Enemy(gun) || Strike(star, gun);
	}

	bool Step(unsigned frame, int &attacker, bool escort) {
		if (!courtyard_marker && Status(604) == ObjectiveManager::STATUS_IS_PENDING &&
			!Check_Courtyard_Marker(frame)) return false;
		auto *star = CombatManager::Get_The_Star();
		if (!star || star->Is_Dead() || star->Is_Destroyed()) return false;
		const bool control = star->Is_Control_Enabled();
		if (frame % 300 == 0)
			printf("a31.m06 frame=%u control=%d key=%d computer=%d lab=%d escort=%d boss=%d health=%g\n",
				frame, control, star->Has_Key(3), Status(601), Status(603), Status(611), Status(604),
				star->Get_Defense_Object()->Get_Health());
		if (!courtyard && attacker && control && !Defend(star, attacker)) return false;
		if (frame == 1500) {
			auto *computer = Find("M06_WarRoom_Computer");
			auto *marker = GameObjManager::Find_ScriptableGameObj(106952);
			printf("a31.m06_terminal id=%d preset=%s pokable=%d marker=%s\n", computer ? computer->Get_ID() : -1,
				computer ? computer->Get_Definition().Get_Name() : "none",
				computer && computer->Is_HUD_Pokable_Indicator_Enabled(), marker ? marker->Get_Definition().Get_Name() : "none");
			if (!computer || computer->Get_ID() != 101546 || !computer->Is_HUD_Pokable_Indicator_Enabled() ||
				Status(601) != ObjectiveManager::STATUS_IS_PENDING || star->Has_Key(3)) return false;
			Vector3 pos;
			computer->Get_Position(&pos);
			star->Set_Position(pos + Vector3(1,0,0));
			HUDInfo::Set_Info_Object(computer);
			star->Set_Boolean_Control(ControlClass::BOOLEAN_ACTION);
			star->Apply_Control();
			star->Set_Boolean_Control(ControlClass::BOOLEAN_ACTION, false);
			HUDInfo::Set_Info_Object(nullptr);
			printf("a31.m06_terminal_used=%d\n", !computer->Is_HUD_Pokable_Indicator_Enabled());
			return !computer->Is_HUD_Pokable_Indicator_Enabled();
		}
		if (frame > 1500 && !key) {
			key = star->Has_Key(3);
			if (!key) {
				auto *card = Preset("Level_03_Keycard");
				if (!card || frame > 1600) return false;
				Vector3 pos;
				card->Get_Position(&pos);
				star->Set_Position(pos);
			}
		}
		if (frame == 2400) return key && Status(601) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(603) == ObjectiveManager::STATUS_IS_PENDING && Enter(star, "M06_Activate_Midtro");
		if (frame <= 2400) return true;
		if (!courtyard) {
			if (!control) lab_movie = true;
			if (lab_movie && control && Status(603) == ObjectiveManager::STATUS_ACCOMPLISHED &&
				Status(611) == ObjectiveManager::STATUS_IS_PENDING) {
				if (escort) return Escort(star, frame);
				courtyard = frame;
				return Enter(star, "M06_Activate_MidtroC");
			}
			return true;
		}
		if (!control) courtyard_movie = true;
		if (!courtyard_movie || !control || Status(604) != ObjectiveManager::STATUS_IS_PENDING ||
			Status(611) != ObjectiveManager::STATUS_ACCOMPLISHED || frame % 20) return true;
		auto *boss = Preset("Mendoza Boss");
		if (!boss) return true;
		Vector3 pos, from;
		boss->Get_Position(&pos);
		star->Get_Position(&from);
		OffenseObjectClass damage(100.0f, ArmorWarheadManager::Get_Warhead_Type("STEEL"), star);
		boss->Apply_Damage_Extended(damage, 1.0f, pos - from);
		if (hits++ % 10 == 0)
			printf("a31.m06_hit frame=%u health=%g\n", frame, boss->Get_Defense_Object()->Get_Health());
		return true;
	}

	bool Passed() {
		auto result = A31_Interactive_Get_Mission_Completion_State();
		printf("a31.m06_end lab=%d courtyard=%u movie=%d hits=%u win=%d killed=%d\n",
			lab_movie, courtyard, courtyard_movie, hits, result.mission_succeeded, result.star_killed_observed);
		printf("a31.m06_escort last=%u missed=%u\n", escort_target, missed);
		printf("a31.m06_objective604 marker=%d status=%d\n", courtyard_marker, Status(604));
		return courtyard_marker && Status(604) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			!missed && key && lab_movie && courtyard_movie && hits && result.completion_observed &&
			result.mission_succeeded && !result.star_killed_observed;
	}
};
