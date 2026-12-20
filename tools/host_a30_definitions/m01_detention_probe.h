#pragma once

#include "m04_sabotage_probe.h"

// The host supplies proximity, HUD selection and damage. The original
// soldier dispatches Poked, and M01 owns gate timing and mission results.
struct M01DetentionProbe : M04SabotageProbe {
	const char *route;
	unsigned step;
	unsigned Frame(unsigned ms) const { return (ms + step - 1) / step; }
	bool Is(const char *name) const { return !strcmp(route, name); }
	bool Failure() const { return Is("civilian") || Is("soldier"); }
	unsigned SaveFrame() const {
		if (Is("terminal")) return Frame(12800);
		if (Is("gate")) return Frame(24000) + 1;
		if (Is("finale")) return Frame(30000);
		return Frame(19600);
	}

	static bool Use(SoldierGameObj *player, int id) {
		auto *obj = GameObjManager::Find_ScriptableGameObj(id);
		auto *target = obj ? obj->As_PhysicalGameObj() : nullptr;
		if (!target || !target->Is_HUD_Pokable_Indicator_Enabled() || !player->Is_Control_Enabled())
			return false;
		Vector3 position;
		target->Get_Position(&position);
		player->Set_Position(position + Vector3(1, 0, 0));
		HUDInfo::Set_Info_Object(target);
		player->Set_Boolean_Control(ControlClass::BOOLEAN_ACTION);
		player->Apply_Control();
		player->Set_Boolean_Control(ControlClass::BOOLEAN_ACTION, false);
		HUDInfo::Set_Info_Object(nullptr);
		printf("a31.m01_use id=%d indicator=%d\n", id, target->Is_HUD_Pokable_Indicator_Enabled());
		return id != 107809 || !target->Is_HUD_Pokable_Indicator_Enabled();
	}

	bool Step(unsigned cycle, unsigned frame) {
		auto *player = CombatManager::Get_The_Star();
		if (!player) return false;
		const unsigned tick = frame + (cycle == 2 ? SaveFrame() : 0);
		if (tick == Frame(11200)) return Use(player, 107809);
		if (tick == Frame(17600) || (Failure() && tick == Frame(23200))) {
			const int id = tick == Frame(17600) ? 100034 : Is("soldier") ? 101926 : 101929;
			auto *obj = GameObjManager::Find_ScriptableGameObj(id);
			auto *target = obj ? obj->As_DamageableGameObj() : nullptr;
			if (!target) return false;
			printf("a31.m01_damage id=%d tick=%u\n", id, tick);
			target->Apply_Damage(OffenseObjectClass(50000.0f,
				ArmorWarheadManager::Get_Warhead_Type("STEEL"), player));
		}
		// Arrive before using the gate. Same-tick teleport and activation
		// bypasses the sleeping prisoners' normal listener registration.
		if (tick == Frame(22000))
			player->Set_Position(Vector3(-310.0f, 571.824f, 28.484f));
		if (!Failure() && tick == Frame(Is("terminal") ? 45000 : 24000))
			return !GameObjManager::Find_ScriptableGameObj(100034) && Use(player, 101117);
		return true;
	}

	bool Check(bool saving) {
		const auto result = A31_Interactive_Get_Mission_Completion_State();
		const bool sam = GameObjManager::Find_ScriptableGameObj(100034) != nullptr;
		const bool civilian = GameObjManager::Find_ScriptableGameObj(101930) != nullptr;
		printf("a31.m01_pen route=%s saving=%d sam=%d civ=%d gate=%d observed=%d win=%d killed=%d\n",
			route, saving, sam, civilian, Status(113), result.completion_observed,
			result.mission_succeeded, result.star_killed_observed);
		if (result.star_killed_observed || result.completion_observed == saving) return false;
		if (saving) return sam == Is("terminal") && civilian != Is("finale");
		if (Failure()) return !sam && !result.mission_succeeded;
		return !sam && !civilian && result.mission_succeeded &&
			Status(113) == ObjectiveManager::STATUS_ACCOMPLISHED;
	}
};
