#pragma once
#include "hudinfo.h"

// The diagnostic supplies proximity and HUD selection. SoldierGameObj
// still checks the interaction distance and dispatches Poked on the server.
struct M04SabotageProbe {
	Vector3 origin{0, 0, 0};
	PhysicalGameObj *Find(const char *name, bool living_soldier = false, const char *prefix = nullptr) {
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			auto *obj = node->Data()->As_ScriptableGameObj();
			if (!obj || !obj->As_PhysicalGameObj() || obj->Is_Delete_Pending()) continue;
			if (prefix && strncmp(obj->Get_Definition().Get_Name(), prefix, strlen(prefix))) continue;
			if (living_soldier && (!obj->As_PhysicalGameObj()->As_SoldierGameObj() ||
				obj->As_PhysicalGameObj()->Get_Defense_Object()->Get_Health() <= 0)) continue;
			const auto &scripts = obj->Get_Observers();
			for (int i = 0; i < scripts.Count(); ++i) {
				auto *script = scripts[i];
				if (script && script->Get_Name() && !strcmp(script->Get_Name(), name))
					return obj->As_PhysicalGameObj();
			}
		}
		return nullptr;
	}

	int Status(int id) {
		for (int i = 0; i < ObjectiveManager::Get_Objective_Count(); ++i) {
			const auto *obj = ObjectiveManager::Get_Objective(i);
			if (obj && obj->ID == id) return obj->Status;
		}
		return -1;
	}

	bool Step(unsigned cycle, unsigned frame, unsigned frames, const char *mode) {
		const bool early = !strcmp(mode, "early");
		const bool missile = !strcmp(mode, "missile");
		const bool engine = !strcmp(mode, "engine");
		const int id = engine ? 200 : missile ? 300 : 400;
		const bool four = engine || missile;
		auto *player = CombatManager::Get_The_Star();
		if (!player || player->Is_Dead() || player->Is_Destroyed()) return false;
		if (engine && frame >= (cycle == 1 ? 90U : 0U)) {
			extern void A31_Host_Set_Left_Stick(unsigned char, unsigned char);
			Vector3 pos;
			player->Get_Position(&pos);
			if (frame == (cycle == 1 ? 90U : 0U)) origin = pos;
			if (frame % 150 == 0 || frame + 1 == frames)
				printf("a31.m04_motion cycle=%u frame=%u distance=%g health=%g\n",
					cycle, frame, (pos - origin).Length(), player->Get_Defense_Object()->Get_Health());
			// Cross the doorway, then move away from the entry during sabotage.
			if (frame + 1 == frames) A31_Host_Set_Left_Stick(128,128);
			else if (cycle == 1) A31_Host_Set_Left_Stick((frame / 90) % 2 ? 0 : 255, 128);
			else A31_Host_Set_Left_Stick(128, getenv("A31_HOST_M04_REVERSE") ? 255 : 0);
		}
		if (cycle == 1 && frame == (early ? 540U : 60U)) {
			auto *zone = GameObjManager::Find_ScriptableGameObj(engine ? 100425 : missile ? 100429 : 105238);
			if (!zone || !zone->As_ScriptZoneGameObj()) return false;
			Vector3 center;
			zone->Get_Position(&center);
			player->Set_Position(center);
			printf("a31.m04_zone frame=%u zone=%d status=%d\n", frame, zone->Get_ID(), Status(id));
		}
		const bool repeat = cycle == 2 && frame == 30;
		const int target = cycle == 1 ? (frame == frames - 150 ? 1 : four && frame == frames - 90 ? 2 : 0) :
			repeat ? 1 : frame == 60 ? (four ? 3 : 2) : four && frame == 120 ? 4 : 0;
		if (target) {
			char script[64];
			snprintf(script, sizeof(script), "M04_%sRoom_Target%02d_JDG",
				engine ? "Engine" : missile ? "Missile" : "Torpedo", target);
			auto *rack = Find(script);
			if (engine) {
				if (repeat) return (!rack || rack->Get_Defense_Object()->Get_Health() <= 0) &&
					Status(id) != ObjectiveManager::STATUS_ACCOMPLISHED;
				if (!rack || rack->Get_Defense_Object()->Get_Health() <= 0) return false;
				printf("a31.m04_engine cycle=%u frame=%u target=%d status=%d\n", cycle, frame, rack->Get_ID(), Status(id));
				OffenseObjectClass damage(50000.0f, ArmorWarheadManager::Get_Warhead_Type("STEEL"), player);
				rack->Apply_Damage(damage);
				return true;
			}
			if (!rack) return false;
			const bool before = rack->Is_HUD_Pokable_Indicator_Enabled();
			Vector3 pos;
			rack->Get_Position(&pos);
			player->Set_Position(pos + Vector3(1,0,0));
			HUDInfo::Set_Info_Object(rack);
			player->Set_Boolean_Control(ControlClass::BOOLEAN_ACTION);
			player->Apply_Control();
			player->Set_Boolean_Control(ControlClass::BOOLEAN_ACTION, false);
			HUDInfo::Set_Info_Object(nullptr);
			const bool after = rack->Is_HUD_Pokable_Indicator_Enabled();
			printf("a31.m04_action cycle=%u frame=%u rack=%d before=%d after=%d status=%d\n",
				cycle, frame, rack->Get_ID(), before, after, Status(id));
			if (before == repeat || after || (repeat && Status(id) == ObjectiveManager::STATUS_ACCOMPLISHED)) return false;
		}
		if (frame + 1 == frames) {
			printf("a31.m04_objective cycle=%u id=%d status=%d\n", cycle, id, Status(id));
			return Status(id) == (cycle == 2 ? ObjectiveManager::STATUS_ACCOMPLISHED :
				early ? -1 : ObjectiveManager::STATUS_IS_PENDING);
		}
		return true;
	}
};
