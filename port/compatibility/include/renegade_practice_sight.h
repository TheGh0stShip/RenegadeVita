#pragma once
#include "gametype.h"

// Keep scripted campaign visibility and human targeting under their existing owners.
inline bool Practice_Target_Cloaked(SmartGameObj *observer, PhysicalGameObj *target)
{
	if (!IS_SKIRMISH || !observer || !target || !observer->As_SoldierGameObj() ||
		observer->Is_Human_Controlled() || !target->As_SoldierGameObj()) return false;
	return target->As_SmartGameObj()->Is_Stealthed() && observer->Is_Enemy(target);
}
