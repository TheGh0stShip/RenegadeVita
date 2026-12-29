#pragma once

/*
** Dependency-free state latch for the original CombatMiscHandler callbacks.
** The Vita boundary observes terminal mission events; it never creates them
** and never mutates objective, script, campaign, or player state.
*/
struct A31MissionCompletionState
{
	bool completion_observed;
	bool mission_succeeded;
	bool star_killed_observed;
};

class A31MissionCompletionLatch
{
public:
	A31MissionCompletionLatch()
	{
		Reset();
	}

	void Reset()
	{
		StateValue.completion_observed = false;
		StateValue.mission_succeeded = false;
		StateValue.star_killed_observed = false;
	}

	// Only the first callback may dispatch the terminal UI. A delayed
	// failure can arrive after a win, before the game leaves the level.
	bool Mission_Complete(bool success)
	{
		if (StateValue.completion_observed) return false;
		StateValue.completion_observed = true;
		StateValue.mission_succeeded = success;
		return true;
	}

	void Star_Killed()
	{
		StateValue.star_killed_observed = true;
	}

	A31MissionCompletionState State() const
	{
		return StateValue;
	}

private:
	A31MissionCompletionState StateValue;
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
