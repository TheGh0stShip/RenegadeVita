#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "explosion_repeat_probe.h"
#include "gameobjmanager.h"
#include "physicalgameobj.h"
#include "soldier.h"

// Combat's command implementation dispatches to Sydney's registered observers.
extern void Send_Custom_Event(ScriptableGameObj *, ScriptableGameObj *, int, int, float);

namespace M06CollapseProbe {

struct Zone {
	int id;
	int parameter;
	const char *model;
	Vector3 pivot;
	bool animated;
	bool armed;
};

inline RenderObjClass *Find_Model(const char *name, unsigned &count)
{
	count = 0;
	RenderObjClass *result = nullptr;
	for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
		auto *object = node->Data()->As_PhysicalGameObj();
		auto *model = object ? object->Peek_Model() : nullptr;
		if (model && !object->Is_Delete_Pending() && model->Get_Name() && !stricmp(model->Get_Name(), name)) {
			result = model;
			++count;
		}
	}
	return result;
}

inline bool Enter(const Zone &test)
{
	auto *zone = GameObjManager::Find_ScriptableGameObj(test.id);
	auto *player = CombatManager::Get_The_Star();
	if (!zone || !zone->As_ScriptZoneGameObj() || !player) return false;
	const auto &observers = zone->Get_Observers();
	for (int i = 0; i < observers.Count(); ++i) {
		auto *script = observers[i];
		if (!script || !script->Get_Name() || stricmp(script->Get_Name(), "M06_Collapse_Zone")) continue;
		char args[64] = {};
		static_cast<ScriptClass *>(script)->Get_Parameters_String(args, sizeof(args) - 1);
		if (atoi(args) != test.parameter) return false;
		script->Entered(zone, player);
		return true;
	}
	return false;
}

template <class Tick>
bool Check_Effect(const Zone &test, RenderObjClass *model, Tick tick)
{
	if (!model || !model->Peek_Scene() || model->Get_Num_Bones() < 2) return false;
	model->Add_Ref();
	ExplosionRepeatProbe::Firing nodes;
	ExplosionRepeatProbe::Collect(model, nodes);
	bool passed = nodes.emitters.size() == 1;
	for (auto *child : nodes.emitters) {
		const auto origin = model->Get_Bone_Transform(1).Get_Translation();
		Matrix3D view(1);
		view.Look_At(origin + Vector3(4, 0, 2.5f), origin, 0.0f);
		const bool named = child->Get_Name() && !stricmp(child->Get_Name(), "E_FALLFIRE1");
		unsigned first = 0, peak = 0;
		float travel = 0;
		bool track = false;
		for (unsigned frame = 1; frame <= 90; ++frame) {
			if (!tick(&view)) { passed = false; break; }
			track |= model->Peek_Animation() != nullptr;
			const float delta = (child->Get_Position() - test.pivot).Length();
			if (!std::isfinite(delta)) { passed = false; break; }
			travel = std::max(travel, delta);
			auto *buffer = child->Peek_Buffer();
			if (!child->Peek_Scene() || !child->Is_Not_Hidden_At_All() || child->Is_Stopped() || !buffer)
				continue;
			const unsigned count = buffer->Get_Particle_Count();
			if (count && !first) first = frame;
			peak = std::max(peak, count);
		}
		printf("a31.m06_fire model=%s named=%d track=%d first=%u peak=%u travel=%.4f\n",
			test.model, named, track, first, peak, travel);
		passed = passed && named && first && (origin - test.pivot).Length() < 0.01f &&
			track == test.animated && (test.animated ? travel > 0.5f : travel < 0.01f);
		child->Release_Ref();
	}
	model->Release_Ref();
	return passed;
}

// Exercise the original post-cinematic dispatch. Manual zone callbacks test
// arming and one-shot behavior, not whether a player traverses these zones.
template <class Tick>
bool Run(unsigned frame_ms, Tick tick)
{
	if (!frame_ms) return false;
	// Zone IDs and parameters from M06.ldd. World pivots are from bone 1
	// of the corresponding M06.mix HLOD at the script's origin.
	const Zone tests[] = {
		{105635, 2, "L6_FALLFIRE01", Vector3(35.065f, 11.063f, -3.982f), true, true},
		{105639, 3, "L6_FALLFIRE02", Vector3(56.950f, 3.194f, -1.407f), false, true},
		{101583, 6, "L6_FALLFIRE03", Vector3(38.120f, 3.638f, 8.506f), false, false},
		{105641, 8, "L6_FALLFIRE05", Vector3(6.476f, -32.778f, 9.858f), false, true}
	};
	// ScriptableGameObj::Think must deliver Created before the first entry.
	for (unsigned i = 0; i < 120; ++i) if (!tick(nullptr)) return false;
	unsigned count = 0;
	for (const Zone &test : tests) {
		if (Find_Model(test.model, count) || !Enter(test) || Find_Model(test.model, count)) {
			printf("a31.m06_zone zone=%d initial_arming_failed=1\n", test.parameter);
			return false;
		}
	}
	auto *sydney = GameObjManager::Find_ScriptableGameObj(101010);
	if (!sydney || !CombatManager::Get_The_Star()) return false;
	Send_Custom_Event(CombatManager::Get_The_Star(), sydney, 6027, 0, 0.0f);
	// M06_Sydney_Mobius sends the destruction event after two seconds.
	for (unsigned t = 0; t < 2500; t += frame_ms) if (!tick(nullptr)) return false;
	for (const Zone &test : tests) {
		if (Find_Model(test.model, count) || !Enter(test)) return false;
		auto *model = Find_Model(test.model, count);
		const unsigned first = count;
		if (!Enter(test)) return false;
		auto *again = Find_Model(test.model, count);
		printf("a31.m06_zone zone=%d id=%d first=%u repeat=%u\n", test.parameter, test.id, first, count);
		if (first != static_cast<unsigned>(test.armed) || count != first || again != model) return false;
		if (test.armed && !Check_Effect(test, model, tick)) return false;
	}
	return true;
}
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
