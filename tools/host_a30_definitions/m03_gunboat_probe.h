#pragma once
#include "action.h"
#include "scriptevents.h"

// Only attached during synchronous damage dispatch. Never saved.
struct M03InletObserver final : GameObjObserverClass {
	GameObject *expected = nullptr;
	unsigned received = 0;
	const char *Get_Name() override { return "HostM03InletObserver"; }
	void Custom(GameObject *, int type, int param, GameObject *from) override {
		if (from == expected && type == 7000 && param == 7000) ++received;
	}
	void Damaged(GameObject *, GameObject *, float) override {}
	void Killed(GameObject *, GameObject *) override {}
	void Attach(GameObject *) override {}
	void Detach(GameObject *) override {}
	void Created(GameObject *) override {}
	void Destroyed(GameObject *) override {}
	void Sound_Heard(GameObject *, const CombatSound &) override {}
	void Enemy_Seen(GameObject *, GameObject *) override {}
	void Action_Complete(GameObject *, int, ActionCompleteReason) override {}
	void Timer_Expired(GameObject *, int) override {}
	void Animation_Complete(GameObject *, const char *) override {}
	void Poked(GameObject *, GameObject *) override {}
	void Entered(GameObject *, GameObject *) override {}
	void Exited(GameObject *, GameObject *) override {}
};

// Exercise one real target's kill dispatch on each side of a manual save.
static bool Probe_M03_Gunboat(unsigned cycle)
{
	auto *obj = GameObjManager::Find_ScriptableGameObj(1100003);
	auto *boat = obj ? obj->As_SmartGameObj() : nullptr;
	auto *star = CombatManager::Get_The_Star();
	if (!boat || !star || !boat->Get_Action()->Is_Acting()) return false;
	const auto &params = boat->Get_Action()->Get_Parameters();
	const Vector3 target = params.MoveLocation;
	const float speed = params.MoveSpeed;
	for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
		auto *scriptable = node->Data()->As_ScriptableGameObj();
		auto *unit = scriptable ? scriptable->As_DamageableGameObj() : nullptr;
		if (!unit || unit->Is_Delete_Pending() || unit->Get_Defense_Object()->Get_Health() <= 0) continue;
		const auto &scripts = unit->Get_Observers();
		for (int i = 0; i < scripts.Count(); ++i) {
			auto *observer = scripts[i];
			if (!observer || !observer->Get_Name() || strcmp(observer->Get_Name(), "RMV_Trigger_Killed")) continue;
			char args[256] = {};
			static_cast<ScriptClass *>(observer)->Get_Parameters_String(args, sizeof(args) - 1);
			if (strcmp(args, "1100003,7000,7000")) continue;
			const int id = unit->Get_ID();
			OffenseObjectClass damage(50000.0f, ArmorWarheadManager::Get_Warhead_Type("STEEL"), star);
			M03InletObserver probe;
			probe.expected = unit;
			boat->Add_Observer(&probe);
			unit->Apply_Damage(damage);
			boat->Remove_Observer(&probe);
			auto *remaining = GameObjManager::Find_ScriptableGameObj(id);
			const bool dead = !remaining || (remaining == unit && unit->Get_Defense_Object()->Get_Health() <= 0);
			const bool preserved = boat->Get_Action()->Is_Acting() &&
				params.MoveLocation == target && params.MoveSpeed == speed && target.Length() > 1;
			printf("a31.m03_gunboat cycle=%u unit=%d dead=%d events=%u before=%g,%g after=%g,%g preserved=%d\n",
				cycle, id, dead, probe.received, target.X, target.Y, params.MoveLocation.X, params.MoveLocation.Y, preserved);
			return dead && probe.received == 1 && preserved;
		}
	}
	return false;
}
