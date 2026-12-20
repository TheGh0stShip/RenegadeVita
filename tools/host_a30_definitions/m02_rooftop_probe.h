#pragma once

// Supply positions and damage at the dam. Zone entry, the midtro, keycards, objective changes
// and the win must all come from the loaded M02 scripts.
struct M02RooftopProbe : M04RescueProbe {
	bool dam_zone = false, struck = false, camera_seen = false;

	bool Resume_Dam() {
		auto *player = CombatManager::Get_The_Star();
		if (!player) return false;
		struck = player->Has_Key(6);
		dam_zone = struck || Status(203) == ObjectiveManager::STATUS_IS_PENDING;
		printf("a31.m02_archive key6=%d dam=%d primary=%d\n", struck, Status(203), Status(201));
		return Status(201) == ObjectiveManager::STATUS_IS_PENDING && !player->Has_Key(1);
	}
	bool entered = false, locked = false, rooftop = false, exit_entered = false;

	bool Enter(SoldierGameObj *player, unsigned frame, int id) {
		auto *obj = GameObjManager::Find_ScriptableGameObj(id);
		auto *zone = obj ? obj->As_ScriptZoneGameObj() : nullptr;
		if (!zone || zone->Is_Delete_Pending()) return false;
		player->Set_Position(zone->Get_Bounding_Box().Center);
		printf("a31.m02_zone frame=%u id=%d\n", frame, id);
		return true;
	}

	bool Step(unsigned frame) {
		auto *player = CombatManager::Get_The_Star();
		if (!player || !player->Get_Defense_Object()) return false;
		const bool control = player->Is_Control_Enabled();
		const bool key = player->Has_Key(1);
		const bool cinematic = COMBAT_CAMERA && COMBAT_CAMERA->Is_In_Cinematic();
		if (entered && cinematic) camera_seen = true;
		if (frame % 300 == 0)
			printf("a31.m02_route frame=%u control=%d key=%d health=%.1f objectives=%d,%d camera=%d\n",
				frame, control, key, player->Get_Defense_Object()->Get_Health(),
				Status(201), Status(205), COMBAT_CAMERA && COMBAT_CAMERA->Is_In_Cinematic());
		if (!dam_zone && frame >= 120 && control && Status(201) == ObjectiveManager::STATUS_IS_PENDING) {
			if (player->Has_Key(6) || !Enter(player, frame, 400269)) return false;
			dam_zone = true;
		} else if (frame >= 120 && dam_zone && !struck && Status(203) == ObjectiveManager::STATUS_IS_PENDING) {
			auto *object = GameObjManager::Find_ScriptableGameObj(1111116);
			auto *terminal = object ? object->As_DamageableGameObj() : nullptr;
			if (!terminal || !Strike(player, terminal)) return false;
			struck = true;
			printf("a31.m02_dam frame=%u health=%.2f key6=%d\n", frame,
				terminal->Get_Defense_Object()->Get_Health(), player->Has_Key(6));
		} else if (frame >= 120 && struck && !entered && player->Has_Key(6) &&
			Status(203) == ObjectiveManager::STATUS_ACCOMPLISHED) {
			if (key || !Enter(player, frame, 400193)) return false;
			entered = true;
		} else if (entered && !control) locked = true;
		if (locked && control && !rooftop && Status(201) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(205) == ObjectiveManager::STATUS_IS_PENDING) {
			Vector3 pos;
			player->Get_Position(&pos);
			if ((pos - Vector3(1190.268f,558.538f,32.5f)).Length() > 5.0f) return false;
			rooftop = true;
			printf("a31.m02_rooftop frame=%u\n", frame);
		}
		if (rooftop && key && control && !exit_entered && COMBAT_CAMERA && !cinematic) {
			if (!Enter(player, frame, 400194)) return false;
			exit_entered = true;
		}
		return true;
	}

	bool At_Checkpoint() {
		auto *player = CombatManager::Get_The_Star();
		return rooftop && camera_seen && !exit_entered && player && player->Is_Control_Enabled() &&
			player->Has_Key(6) && !player->Has_Key(1) &&
			Status(203) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			Status(205) == ObjectiveManager::STATUS_IS_PENDING;
	}

	bool Passed() {
		const auto result = A31_Interactive_Get_Mission_Completion_State();
		printf("a31.m02_end locked=%d roof=%d exit=%d final=%d success=%d killed=%d\n",
			locked, rooftop, exit_entered, Status(205), result.mission_succeeded, result.star_killed_observed);
		return camera_seen && exit_entered && Status(205) == ObjectiveManager::STATUS_ACCOMPLISHED &&
			result.completion_observed && result.mission_succeeded && !result.star_killed_observed;
	}
};
