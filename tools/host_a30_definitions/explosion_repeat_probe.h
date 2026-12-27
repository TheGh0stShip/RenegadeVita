#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <vector>

#include "a31_interactive_runtime_policy.h"
#include "ccamera.h"
#include "combat.h"
#include "definitionmgr.h"
#include "explosion.h"
#include "part_buf.h"
#include "part_emt.h"
#include "pscene.h"
#include "rendobj.h"
#include "timeddecophys.h"
#include "ww3d.h"

// Fires original explosions several times in a loaded mission and compares
// what each firing puts into the scene. The original creates a new physics
// object and model every time, so all firings must match the first.
//
// A model updates its animated children when it is drawn, and an emitter that
// starts hidden wakes up only then. The camera therefore stays fixed and the
// explosions go off in front of it. A run without particles proves nothing
// and fails.
//
// A31_HOST_EXPLOSION_REPEAT  number of firings
namespace ExplosionRepeatProbe {

struct Firing {
	ExplosionDefinitionClass *definition = NULL;
	TimedDecorationPhysClass *object = NULL;
	RenderObjClass *model = NULL;
	std::vector<ParticleEmitterClass *> emitters;
	unsigned nodes = 0U;
	unsigned emitting = 0U;
	bool pre_lit = false;
	bool baked = false;
};

inline void Collect(RenderObjClass *model, Firing &firing)
{
	++firing.nodes;
	if (model->Class_ID() == RenderObjClass::CLASSID_PARTICLEEMITTER) {
		model->Add_Ref();
		firing.emitters.push_back(static_cast<ParticleEmitterClass *>(model));
	}
	for (int index = 0; index < model->Get_Num_Sub_Objects(); ++index) {
		RenderObjClass *child = model->Get_Sub_Object(index);
		if (child == NULL) continue;
		Collect(child, firing);
		child->Release_Ref();
	}
}

inline unsigned Count_Nodes(RenderObjClass *model)
{
	Firing nodes;
	Collect(model, nodes);
	for (ParticleEmitterClass *emitter : nodes.emitters) emitter->Release_Ref();
	return nodes.nodes;
}

inline std::set<PhysClass *> Dynamic_Objects()
{
	std::set<PhysClass *> objects;
	RefPhysListIterator it = COMBAT_SCENE->Get_Dynamic_Object_Iterator();
	for (it.First(); !it.Is_Done(); it.Next()) objects.insert(it.Peek_Obj());
	return objects;
}

inline Firing Fire(ExplosionDefinitionClass *definition, const Matrix3D &place)
{
	Firing firing;
	firing.definition = definition;
	const std::set<PhysClass *> before = Dynamic_Objects();
	ExplosionManager::Create_Explosion_At(definition->Get_ID(), place, NULL);
	for (PhysClass *object : Dynamic_Objects()) {
		if (before.count(object) || object->As_TimedDecorationPhysClass() == NULL) continue;
		firing.object = object->As_TimedDecorationPhysClass();
		firing.pre_lit = firing.object->Is_Pre_Lit();
		if (RenderObjClass *model = firing.object->Peek_Model()) {
			firing.baked = model->Has_User_Lighting() != 0;
			// Held for the whole probe so that no address is used twice.
			model->Add_Ref();
			firing.model = model;
			Collect(model, firing);
		}
		break;
	}
	return firing;
}

inline bool Run(unsigned rounds, unsigned frame_ms)
{
	std::vector<ExplosionDefinitionClass *> definitions;
	for (DefinitionClass *definition = DefinitionMgrClass::Get_First(CLASSID_DEF_EXPLOSION);
			definition != NULL;
			definition = DefinitionMgrClass::Get_Next(definition, CLASSID_DEF_EXPLOSION))
		definitions.push_back(static_cast<ExplosionDefinitionClass *>(definition));
	CCameraClass *camera = CombatManager::Get_Camera();
	const Matrix3D view = camera->Get_Transform();
	Matrix3D place(1);
	place.Set_Translation(view.Get_Translation() - view.Get_Z_Vector() * 30.0f);

	std::vector<Firing> first;
	std::set<RenderObjClass *> models;
	unsigned differences = 0U, lighting_differences = 0U, first_emitting = 0U;
	for (unsigned round = 1U; round <= rounds; ++round) {
		std::vector<Firing> firings;
		for (ExplosionDefinitionClass *definition : definitions)
			firings.push_back(Fire(definition, place));
		std::vector<std::vector<bool>> emitted;
		for (Firing &firing : firings) emitted.emplace_back(firing.emitters.size(), false);
		for (unsigned frame = 0U; frame < 400U; ++frame) {
			WW3D::Sync(WW3D::Get_Sync_Time() + frame_ms);
			A31_Interactive_Run_Simulation_Frame();
			camera->Set_Transform(view);
			(void)A31_Interactive_Run_Render_Frame();
			for (size_t row = 0; row < firings.size(); ++row) {
				for (size_t index = 0; index < firings[row].emitters.size(); ++index) {
					ParticleBufferClass *buffer = firings[row].emitters[index]->Peek_Buffer();
					if (buffer != NULL && buffer->Get_Particle_Count() != 0)
						emitted[row][index] = true;
				}
			}
		}
		unsigned shown = 0U, emitters = 0U, emitting = 0U, nodes = 0U;
		unsigned reused = 0U, left = 0U;
		for (size_t row = 0; row < firings.size(); ++row) {
			Firing &firing = firings[row];
			for (bool active : emitted[row]) firing.emitting += active ? 1U : 0U;
			const unsigned count = static_cast<unsigned>(firing.emitters.size());
			shown += firing.object != NULL ? 1U : 0U;
			emitters += count;
			emitting += firing.emitting;
			nodes += firing.nodes;
			if (firing.model != NULL) {
				left += Count_Nodes(firing.model);
				if (!models.insert(firing.model).second) ++reused;
			}
			PhysDefClass *phys = static_cast<PhysDefClass *>(
				DefinitionMgrClass::Find_Definition(firing.definition->PhysDefID, false));
			const bool lighting = firing.object == NULL || phys == NULL ||
				firing.pre_lit == (firing.baked || phys->Get_Is_Pre_Lit());
			if (round == 1U) first.push_back(firing);
			const Firing &reference = first[row];
			if (!lighting) ++lighting_differences;
			if (count != reference.emitters.size() || firing.nodes != reference.nodes ||
					firing.emitting != reference.emitting) {
				++differences;
				printf("a31.explosion_difference round=%u name=%s nodes=%u/%u emitters=%u/%u emitting=%u/%u\n",
					round, firing.definition->Get_Name(), firing.nodes, reference.nodes,
					count, static_cast<unsigned>(reference.emitters.size()),
					firing.emitting, reference.emitting);
			}
			for (ParticleEmitterClass *emitter : firing.emitters) emitter->Release_Ref();
		}
		if (round == 1U) first_emitting = emitting;
		printf("a31.explosion_round=%u definitions=%u shown=%u nodes=%u nodes_left=%u emitters=%u emitting=%u reused=%u\n",
			round, static_cast<unsigned>(definitions.size()), shown, nodes, left, emitters, emitting, reused);
	}
	printf("a31.explosion_repeat rounds=%u differences=%u lighting_differences=%u\n",
		rounds, differences, lighting_differences);
	return rounds > 1U && first_emitting != 0U && differences == 0U && lighting_differences == 0U;
}

} // namespace ExplosionRepeatProbe
