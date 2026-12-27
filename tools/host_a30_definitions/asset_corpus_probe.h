#pragma once

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "AudibleSound.h"
#include "assetmgr.h"
#include "combat.h"
#include "hanim.h"
#include "htree.h"
#include "pscene.h"
#include "rendobj.h"
#include "soundrobj.h"

// Runs the original asset manager over names chosen by the caller.
//
// A31_HOST_ASSET_CORPUS  text file, one request per line:
//   F name.w3d      load that file
//   R prototype     render object that must exist without another load
//   H tree          hierarchy that must exist
//   A tree.anim     animation that must exist
//   C prototype     create it twice and compare the two instances after the
//                   first has been altered the way a live object alters it
//   S prototype     sound object that must play once it is in the scene
namespace AssetCorpusProbe {

inline unsigned Count_Tree(RenderObjClass *model)
{
	unsigned count = 1U;
	for (int index = 0; index < model->Get_Num_Sub_Objects(); ++index) {
		RenderObjClass *child = model->Get_Sub_Object(index);
		if (child == NULL) continue;
		count += Count_Tree(child);
		child->Release_Ref();
	}
	return count;
}

inline bool Check_Instances(const char *name)
{
	WW3DAssetManager *assets = WW3DAssetManager::Get_Instance();
	RenderObjClass *first = assets->Create_Render_Obj(name);
	if (first == NULL) {
		printf("a31.asset_missing kind=C name=%s\n", name);
		return false;
	}
	const unsigned expected = Count_Tree(first);
	// Carry something, as an actor carries a weapon, then hide the actor.
	RenderObjClass *carried = assets->Create_Render_Obj("e_RocketTrail");
	const bool attached = carried != NULL && first->Get_Num_Bones() > 0 &&
		first->Add_Sub_Object_To_Bone(carried, 0) != 0;
	first->Set_Hidden(true);
	RenderObjClass *second = assets->Create_Render_Obj(name);
	const unsigned actual = second != NULL ? Count_Tree(second) : 0U;
	const bool hidden = second != NULL && second->Is_Hidden();
	const bool passed = second != NULL && second != first && actual == expected && !hidden;
	printf("a31.asset_instance name=%s nodes=%u second=%u attached=%d hidden=%d pass=%d\n",
		name, expected, actual, attached ? 1 : 0, hidden ? 1 : 0, passed ? 1 : 0);
	first->Set_Hidden(false);
	if (attached) first->Remove_Sub_Object(carried);
	if (carried != NULL) carried->Release_Ref();

	const unsigned rounds = 200U;
	double micros[2] = {};
	for (unsigned mode = 0U; mode < 2U; ++mode) {
		const auto begin = std::chrono::steady_clock::now();
		for (unsigned round = 0U; round < rounds; ++round) {
			RenderObjClass *copy = mode == 0U ? assets->Create_Render_Obj(name) : first->Clone();
			if (copy != NULL) copy->Release_Ref();
		}
		micros[mode] = std::chrono::duration<double, std::micro>(
			std::chrono::steady_clock::now() - begin).count() / rounds;
	}
	printf("a31.asset_instance_cost name=%s create_us=%.1f clone_us=%.1f\n", name, micros[0], micros[1]);
	if (second != NULL) second->Release_Ref();
	first->Release_Ref();
	return passed;
}

inline bool Check_Sound(const char *name)
{
	RenderObjClass *model = WW3DAssetManager::Get_Instance()->Create_Render_Obj(name);
	bool playing = false;
	const char *file = "";
	if (model != NULL && model->Class_ID() == RenderObjClass::CLASSID_SOUND) {
		SoundRenderObjClass *object = static_cast<SoundRenderObjClass *>(model);
		COMBAT_SCENE->Add_Render_Object(object);
		object->Set_Transform(CombatManager::Get_Camera()->Get_Transform());
		if (AudibleSoundClass *sound = object->Get_Sound()) {
			file = sound->Get_Filename() != NULL ? sound->Get_Filename() : "";
			playing = sound->Is_In_Scene() && sound->Is_Playing();
			printf("a31.asset_sound name=%s created=1 playing=%d file=%s\n", name, playing ? 1 : 0, file);
			sound->Release_Ref();
		}
		COMBAT_SCENE->Remove_Render_Object(object);
	} else {
		printf("a31.asset_sound name=%s created=%d playing=0\n", name, model != NULL ? 1 : 0);
	}
	if (model != NULL) model->Release_Ref();
	return playing;
}

inline bool Run(const char *path)
{
	FILE *list = fopen(path, "r");
	if (list == NULL) return false;
	WW3DAssetManager *assets = WW3DAssetManager::Get_Instance();
	unsigned files = 0U, checked = 0U, missing = 0U;
	bool instances = true;
	char line[512];
	while (fgets(line, sizeof(line), list) != NULL) {
		line[strcspn(line, "\r\n")] = '\0';
		if (line[0] == '\0' || line[1] != ' ') continue;
		const char *name = line + 2;
		bool found = true;
		const bool on_demand = assets->Get_WW3D_Load_On_Demand();
		switch (line[0]) {
			case 'F': ++files; (void)assets->Load_3D_Assets(name); continue;
			case 'C': instances = Check_Instances(name) && instances; continue;
			case 'S': found = Check_Sound(name); break;
			case 'R': found = assets->Render_Obj_Exists(name); break;
			case 'H':
				assets->Set_WW3D_Load_On_Demand(false);
				found = assets->Get_HTree(name) != NULL;
				assets->Set_WW3D_Load_On_Demand(on_demand);
				break;
			case 'A': {
				assets->Set_WW3D_Load_On_Demand(false);
				HAnimClass *animation = assets->Get_HAnim(name);
				assets->Set_WW3D_Load_On_Demand(on_demand);
				found = animation != NULL;
				if (animation != NULL) animation->Release_Ref();
				break;
			}
			default: continue;
		}
		++checked;
		if (!found) {
			++missing;
			printf("a31.asset_missing kind=%c name=%s\n", line[0], name);
		}
	}
	fclose(list);
	printf("a31.asset_corpus files=%u checked=%u missing=%u instances=%d\n",
		files, checked, missing, instances ? 1 : 0);
	return missing == 0U && instances;
}

} // namespace AssetCorpusProbe
