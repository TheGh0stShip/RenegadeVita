#pragma once
#include "m04_rescue_probe.h"

// Supply positioning, HUD selection and combat damage only. The placed
// zone, Patch and the cathedral controller own all mission transitions.
struct M05CathedralProbe : M04RescueProbe {
	bool Contact(SoldierGameObj *player, int id, int objective) {
		auto *obj = GameObjManager::Find_ScriptableGameObj(id);
		auto *npc = obj ? obj->As_PhysicalGameObj() : nullptr;
		printf("a31.m05_contact id=%d objective=%d status=%d\n", id, objective, Status(objective));
		if (!npc || !npc->Is_HUD_Pokable_Indicator_Enabled() ||
			Status(objective) != ObjectiveManager::STATUS_IS_PENDING) return false;
		Vector3 pos;
		npc->Get_Position(&pos);
		player->Set_Position(pos + Vector3(1,0,0));
		HUDInfo::Set_Info_Object(npc);
		player->Set_Boolean_Control(ControlClass::BOOLEAN_ACTION);
		player->Apply_Control();
		player->Set_Boolean_Control(ControlClass::BOOLEAN_ACTION, false);
		HUDInfo::Set_Info_Object(nullptr);
		return true;
	}

	bool Rescued() {
		return Status(503) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(502) == ObjectiveManager::STATUS_ACCOMPLISHED;
	}

	bool gunner_movie = false;
	bool TownComplete() {
		return gunner_movie && Status(507) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(501) == ObjectiveManager::STATUS_ACCOMPLISHED;
	}

	bool Town(SoldierGameObj *player, unsigned frame) {
		if (frame % 150 == 0 || (frame >= 5800 && frame % 30 == 0)) {
			Vector3 pos;
			player->Get_Position(&pos);
			printf("a31.town frame=%u gunner=%d square=%d control=%d pos=%g,%g,%g health=%g shield=%g\n",
				frame, Status(501), Status(507), player->Is_Control_Enabled(), pos.X, pos.Y, pos.Z,
				player->Get_Defense_Object()->Get_Health(), player->Get_Defense_Object()->Get_Shield_Strength());
		}
		if (frame == 1800) {
			player->Get_Position(&origin);
			return Enter(player, "M05_Activate_Objective_501");
		}
		// Cross each trigger, then wait for the radio message away from
		// the zone centre. It need not be a traversable surface.
		if (frame == 1830 || frame == 2630 || frame == 4130) player->Set_Position(origin);
		if (frame > 5400 && !player->Is_Control_Enabled()) gunner_movie = true;
		if (frame == 2600) return Enter(player, "M05_Activate_Objective_507");
		if (frame == 3500) return Status(507) == ObjectiveManager::STATUS_IS_PENDING &&
			Contact(player, 100003, 501);
		if (frame == 4100) return Enter(player, "M05_Activate_Roadblock_Tank");
		if (frame == 5400) return Status(507) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Contact(player, 100003, 501);
		if (frame < 4110 || frame >= 5400 || frame % 10 || Status(507) == ObjectiveManager::STATUS_ACCOMPLISHED) return true;
		for (const char *script : {"M05_TownSquare_FlameTank", "M05_TownSquare_Tank", "M05_TownSquare_Unit"}) {
			// Resistance fighters also have TownSquare_Unit with Unit_ID 0.
			auto *unit = Find(script, !strcmp(script, "M05_TownSquare_Unit"), "Nod_");
			if (!unit || unit->Get_Defense_Object()->Get_Health() <= 0) continue;
			printf("a31.town_target frame=%u id=%d preset=%s\n",
				frame, unit->Get_ID(), unit->Get_Definition().Get_Name());
			return Strike(player, unit);
		}
		return true;
	}

	bool Step(unsigned cycle, unsigned frame, bool town) {
		auto *player = CombatManager::Get_The_Star();
		if (!player || player->Is_Dead() || player->Is_Destroyed()) {
			printf("a31.m05_player_missing_or_dead frame=%u present=%d\n", frame, player != nullptr);
			return false;
		}
		// Insert Gunner between Hotwire and Deadeye. Continue the cathedral
		// battle in this level instance so the campaign consumes its win.
		if (town && frame >= 1800) {
			if (frame < 7000) return Town(player, frame);
			if (frame == 7000 && (!TownComplete() || !player->Is_Control_Enabled())) return false;
			frame -= 5200;
			if (frame >= 4050) {
				cycle = 2;
				frame -= 4050;
			}
		}
		if (frame % 150 == 0)
			printf("a31.cathedral cycle=%u frame=%u contact=%d battle=%d\n",
				cycle, frame, Status(504), Status(506));
		if (cycle == 1) {
			if (frame == 1200) return Contact(player, 100002, 503);
			if (frame == 1800) return Status(503) == ObjectiveManager::STATUS_ACCOMPLISHED &&
				Enter(player, "M05_Activate_Objective_502");
			if (frame == 2600) return Contact(player, 100004, 502);
			if (frame == 3200) return Rescued() && Enter(player, "M05_Activate_Objective_504");
			if (frame == 4000) return Contact(player, 100006, 504);
			return true;
		}
		if (frame < 900 || frame % 10) return true;
		for (const char *script : {"M05_Cathedral_Apache", "M05_Cathedral_Artillery", "M05_Cathedral_Para_Unit"}) {
			// The drop ships carry the same observer as the infantry.
			auto *unit = Find(script, !strcmp(script, "M05_Cathedral_Para_Unit"));
			if (!unit || unit->Get_Defense_Object()->Get_Health() <= 0) continue;
			printf("a31.cathedral_target frame=%u id=%d script=%s preset=%s\n",
				frame, unit->Get_ID(), script, unit->Get_Definition().Get_Name());
			return Strike(player, unit);
		}
		return true;
	}
};
