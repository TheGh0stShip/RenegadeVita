#pragma once
// Pictures of effects that no model of the level names. The first soldier who
// dies, the first beam or shock ring opened its file while the frame was drawn,
// and on a busy card that took up to 0.6 seconds.
#include "assetmgr.h"
#include "assets.h"
#include "combatchunkid.h"
#include "definitionmgr.h"
#include "explosion.h"
#include "part_emt.h"
#include "part_ldr.h"
#include "physresourcemgr.h"
#include "ringobj.h"
#include "sphereobj.h"
#include "surfaceeffects.h"
#include "texture.h"
#include "weaponmanager.h"
#include <string>
#include <vector>

// Calls load(texture) for each, as its owner will ask for it. Needs the level's
// models and the shared ones. Nothing is shown and no game object is created.
template <typename Load>
void For_Each_Effect_Picture(Load load)
{
	WW3DAssetManager *const assets = WW3DAssetManager::Get_Instance();
	if (assets == NULL) return;
	const auto give = [&](TextureClass *texture) {
		if (texture == NULL) return;
		load(*texture);
		texture->Release_Ref();
	};
	// combatmaterialeffectmanager.cpp and texproject.cpp
	for (const char *name : { "REN_death.tga", "REN_spawn.tga", "REN_repair.tga", "REN_shock.tga",
		"MultProjectorGradient.tga" }) give(assets->Get_Texture(name));
	// WeatherMgr.cpp. M13 has no weather script and still shows some late.
	give(assets->Get_Texture("WeatherParticles.tga", TextureClass::MIP_LEVELS_5));
	give(PhysResourceMgrClass::Get_Shadow_Blob_Texture());
	give(PhysResourceMgrClass::Get_Stealth_Texture());
	for (DefinitionClass *definition = DefinitionMgrClass::Get_First(CLASSID_DEF_AMMO); definition != NULL;
		definition = DefinitionMgrClass::Get_Next(definition, CLASSID_DEF_AMMO)) {
		const AmmoDefinitionClass *const ammo = static_cast<AmmoDefinitionClass *>(definition);
		if (ammo->BeamEnabled && !ammo->BeamTexture.Is_Empty()) give(Get_Texture_From_Filename(ammo->BeamTexture));
	}
	// Creating an object may add a picture, but not a prototype.
	std::vector<std::string> bodies;
	RenderObjIterator *const all = assets->Create_Render_Obj_Iterator();
	if (all == NULL) return;
	for (all->First(); !all->Is_Done(); all->Next()) {
		const int kind = all->Current_Item_Class_ID();
		if (kind == RenderObjClass::CLASSID_RING || kind == RenderObjClass::CLASSID_SPHERE)
			bodies.push_back(all->Current_Item_Name());
		if (kind != RenderObjClass::CLASSID_PARTICLEEMITTER) continue;
		const PrototypeClass *const emitter = assets->Find_Prototype(all->Current_Item_Name());
		if (emitter == NULL || emitter->Get_Class_ID() != kind) continue;
		const char *const name = static_cast<const ParticleEmitterPrototypeClass *>(emitter)->Get_Definition()->Get_Texture_Filename();
		if (name != NULL && *name != 0) give(assets->Get_Texture(name, TextureClass::MIP_LEVELS_ALL, WW3D_FORMAT_UNKNOWN));
	}
	assets->Release_Render_Obj_Iterator(all);
	for (const std::string &name : bodies) {
		RenderObjClass *const body = assets->Create_Render_Obj(name.c_str());
		if (body == NULL) continue;
		TextureClass *texture = NULL;
		if (body->Class_ID() == RenderObjClass::CLASSID_RING) texture = static_cast<RingRenderObjClass *>(body)->Peek_Texture();
		if (body->Class_ID() == RenderObjClass::CLASSID_SPHERE) texture = static_cast<SphereRenderObjClass *>(body)->Peek_Texture();
		if (texture != NULL) load(*texture);
		body->Release_Ref();
	}
}

// PhysDecalSysClass asks for the stripped filename and the full mip chain.
// Leave addressing and random selection to the original surface effect.
template <typename Continue, typename Load>
unsigned For_Each_Decal_Picture(Continue may_load, Load load)
{
	WW3DAssetManager *const assets = WW3DAssetManager::Get_Instance();
	if (assets == NULL) return 0;
	DynamicVectorClass<StringClass> decals;
	SurfaceEffectsManager::Collect_Decal_Textures(decals);
	// Some effects create their decal directly, outside the surface table.
	// Match the owner's basename and reuse a texture shared by both paths.
	for (DefinitionClass *def = DefinitionMgrClass::Get_First(CLASSID_DEF_EXPLOSION); def != NULL;
		def = DefinitionMgrClass::Get_Next(def, CLASSID_DEF_EXPLOSION)) {
		const StringClass &path = static_cast<const ExplosionDefinitionClass *>(def)->DecalFilename;
		if (path.Is_Empty()) continue;
		StringClass leaf(true);
		Strip_Path_From_Filename(leaf, path);
		if (leaf.Is_Empty()) continue;
		int i = 0;
		while (i < decals.Count() && decals[i].Compare_No_Case(leaf) != 0) ++i;
		if (i == decals.Count() && !decals.Add(leaf)) break;
	}
	for (int i = 0; i < decals.Count(); ++i) {
		// DDSFileClass replaces the last three bytes in a 256-byte name.
		const int length = decals[i].Get_Length();
		if (length < 5 || length >= 256 || decals[i].Peek_Buffer()[length - 4] != '.') continue;
		if (!may_load()) break;
		TextureClass *texture = assets->Get_Texture(decals[i], TextureClass::MIP_LEVELS_ALL);
		if (texture == NULL) continue;
		load(*texture);
		texture->Release_Ref();
	}
	return static_cast<unsigned>(decals.Count());
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
