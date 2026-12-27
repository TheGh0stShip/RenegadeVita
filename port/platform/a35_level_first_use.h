#pragma once

#include <algorithm>
#include <string>
#include <vector>

// What the weapons of a loaded level draw the first time they are used. The
// PC game read all of always.dep before play. That is 1524 files, so the Vita
// loader reads only the mission's own list, and the weapon models, muzzle
// flashes, shells, projectiles and explosions of its soldiers, vehicles,
// spawners and pick-ups would load inside the frame that first shows them.
//
// Collect only walks definitions. It resolves every choice of a twiddler
// instead of drawing one, loads nothing and creates no object, so scripts,
// spawns and the game's random numbers are untouched.
struct LevelFirstUsePlan {
	template <typename Value> struct Entry { Value value; unsigned uses; };
	std::vector<Entry<std::string> > views;		// first-person models of pick-ups
	std::vector<Entry<std::string> > models;
	std::vector<Entry<int> > explosions;		// explosions or explosion twiddlers

	void Collect()
	{
		for (SLNode<BaseGameObj> *node = GameObjManager::Get_Game_Obj_List()->Head();
			node != NULL; node = node->Next()) {
			PhysicalGameObj *object = node->Data()->As_PhysicalGameObj();
			if (object != NULL) Add_Preset(&object->Get_Definition(), 0U);
		}
		const DynamicVectorClass<SpawnerClass *> spawners = SpawnManager::Get_Spawner_List();
		for (int index = 0; index < spawners.Count(); ++index) {
			const DynamicVectorClass<int> &ids =
				spawners[index]->Get_Definition().Get_Spawn_Definition_ID_List();
			for (int choice = 0; choice < ids.Count(); ++choice) {
				Add_Preset(DefinitionMgrClass::Find_Definition(ids[choice], false), 0U);
			}
		}
		// The most shared assets first, in case the caller runs out of time.
		Sort(views);
		Sort(models);
		Sort(explosions);
	}

private:
	template <typename Value> static void Sort(std::vector<Entry<Value> > &entries)
	{
		std::stable_sort(entries.begin(), entries.end(),
			[](const Entry<Value> &a, const Entry<Value> &b) { return a.uses > b.uses; });
	}

	static void Add_Name(std::vector<Entry<std::string> > &entries, const char *name)
	{
		if (name == NULL || name[0] == '\0' || stricmp(name, "NULL") == 0) return;
		for (Entry<std::string> &entry : entries) {
			if (stricmp(entry.value.c_str(), name) == 0) { ++entry.uses; return; }
		}
		entries.push_back(Entry<std::string>{ name, 1U });
	}

	// Definitions store file names; their owners strip path and extension.
	void Add_Model_File(const char *filename)
	{
		if (filename == NULL || strchr(filename, '.') == NULL) {
			Add_Name(models, filename);
			return;
		}
		StringClass name(true);
		Get_Render_Obj_Name_From_Filename(name, filename);
		Add_Name(models, name.Peek_Buffer());
	}

	void Add_Phys_Model(int id)
	{
		DefinitionClass *definition = id != 0 ? DefinitionMgrClass::Find_Definition(id, false) : NULL;
		if (definition != NULL &&
			SuperClassID_From_ClassID(definition->Get_Class_ID()) == CLASSID_PHYSICS) {
			Add_Model_File(static_cast<PhysDefClass *>(definition)->Get_Model_Name().Peek_Buffer());
		}
	}

	void Add_Explosion(int id)
	{
		if (id <= 0) return;
		for (Entry<int> &entry : explosions) if (entry.value == id) { ++entry.uses; return; }
		explosions.push_back(Entry<int>{ id, 1U });
	}

	void Add_Weapon(int id)
	{
		const WeaponDefinitionClass *weapon = WeaponManager::Find_Weapon_Definition(id);
		if (weapon == NULL) return;
		Add_Model_File(weapon->Model.Peek_Buffer());
		Add_Model_File(weapon->BackModel.Peek_Buffer());
		Add_Phys_Model(weapon->MuzzleFlashPhysDefID);
		Add_Phys_Model(weapon->EjectPhysDefID);
		const int ammo_ids[2] = { weapon->PrimaryAmmoDefID, weapon->SecondaryAmmoDefID };
		for (int ammo_id : ammo_ids) {
			const AmmoDefinitionClass *ammo = WeaponManager::Find_Ammo_Definition(ammo_id);
			if (ammo == NULL) continue;
			Add_Name(models, ammo->ModelName.Peek_Buffer());
			Add_Model_File(ammo->ContinuousEmitterName.Peek_Buffer());
			Add_Explosion(ammo->ExplosionDefID);
		}
	}

	void Add_Preset(const DefinitionClass *definition, unsigned depth)
	{
		if (definition == NULL || depth >= 4U) return;
		switch (definition->Get_Class_ID()) {
		case CLASSID_TWIDDLERS: {
			const TwiddlerClass *twiddler = static_cast<const TwiddlerClass *>(definition);
			for (int index = 0; index < twiddler->Get_Referenced_Definition_Count(); ++index) {
				Add_Preset(DefinitionMgrClass::Find_Definition(
					twiddler->Get_Referenced_Definition_ID(index), false), depth + 1U);
			}
			break;
		}
		case CLASSID_GAME_OBJECT_DEF_POWERUP: {
			const PowerUpGameObjDef *powerup = static_cast<const PowerUpGameObjDef *>(definition);
			Add_Phys_Model(powerup->Get_Phys_Def_ID());
			const WeaponDefinitionClass *weapon =
				WeaponManager::Find_Weapon_Definition(powerup->Get_Grant_Weapon_ID());
			if (weapon == NULL) break;
			Add_Name(views, weapon->FirstPersonModel.Peek_Buffer());
			Add_Weapon(powerup->Get_Grant_Weapon_ID());
			break;
		}
		case CLASSID_GAME_OBJECT_DEF_SOLDIER:
		case CLASSID_GAME_OBJECT_DEF_VEHICLE: {
			const ArmedGameObjDef *armed = static_cast<const ArmedGameObjDef *>(definition);
			// Whoever a spawner brings later is not in the mission's own list.
			Add_Phys_Model(armed->Get_Phys_Def_ID());
			Add_Explosion(armed->Get_Killed_Explosion_ID());
			Add_Weapon(armed->Get_Weapon_Def_ID());
			Add_Weapon(armed->Get_Secondary_Weapon_Def_ID());
			break;
		}
		default:
			break;
		}
	}
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
