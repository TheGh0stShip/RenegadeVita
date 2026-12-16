// Exercise the native callback path without installing a map or a campaign.
#include <cstdio>
#include "combat.h"
#include "gametype.h"
#include "a31_interactive_runtime_policy.h"

int Run_Mission_Mode_Probe()
{
	const GameTypeEnum previous = cGameType::Get_Game_Type();
	A31_Interactive_Begin_Mission_Completion_Observation();
	bool ok = true;
	const GameTypeEnum modes[] = {GAMETYPE_NONE, GAMETYPE_SKIRMISH, GAMETYPE_MULTIPLAY, GAMETYPE_MISSION};
	for (GameTypeEnum mode : modes) {
		cGameType::Set_Game_Type(mode);
		for (int first = 0; first < 2; ++first) {
			ok &= A31_Interactive_Restart_Mission_Completion_Observation();
			CombatManager::Mission_Complete(first != 0);
			CombatManager::Mission_Complete(first == 0);
			const auto state = A31_Interactive_Get_Mission_Completion_State();
			const bool campaign = mode == GAMETYPE_MISSION;
			const bool passed = state.completion_observed == campaign &&
				state.mission_succeeded == (campaign && first != 0) && !state.star_killed_observed;
			std::printf("mission_mode=%d first=%d observed=%d success=%d %s\n",
				int(mode), first, state.completion_observed, state.mission_succeeded,
				passed ? "PASS" : "FAIL");
			ok &= passed;
		}
		ok &= A31_Interactive_Restart_Mission_Completion_Observation();
		CombatManager::Star_Killed();
		const auto state = A31_Interactive_Get_Mission_Completion_State();
		ok &= state.star_killed_observed && !state.completion_observed;
	}
	A31_Interactive_End_Mission_Completion_Observation();
	cGameType::Set_Game_Type(previous);
	return ok ? 0 : 1;
}
