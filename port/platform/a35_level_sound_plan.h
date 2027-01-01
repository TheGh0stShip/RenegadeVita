#pragma once

// Names every sound the loaded level can already be known to need: weapons,
// ammunition and explosions, the voices and deaths of its soldiers, vehicle
// engines, pickups, and the sounds bound to animations and surfaces. Reads
// definitions only. No Twiddler is evaluated, no voice is created and no random
// number is drawn, so what plays, and when, stays the engine's decision.

#include "a35_hud_pictures.h"
#include "a35_level_sounds.h"
#include "a35_opening_sounds.h"
#include "a35_remark_index.h"
#include "a35_script_sounds.h"
#include "audiblesound.h"
#include "building.h"
#include "combatchunkid.h"
#include "conversation.h"
#include "conversationmgr.h"
#include "dialogue.h"
#include "globalsettings.h"
#include "powerup.h"
#include "savegame.h"
#include "scripts.h"
#include "soldier.h"
#include "spawn.h"
#include "translatedb.h"
#include "translateobj.h"
#include "twiddler.h"
#include "vehicle.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct A35PlannedSound {
	std::string name;
	bool positional; // WWAudio keeps larger files resident for 3D sounds
	unsigned char group;
	unsigned history_order = 0U;
};

class A35LevelSoundPlan {
public:
	enum Group : unsigned char { Start, Noted, Scripts, Weapons, Vehicles, Pickups, Animations, Reports, Interface,
		Steps, Surfaces, Opening, Mission, Soldiers, Groups };

	static const char *Group_Name(unsigned group)
	{
		static const char *const names[Groups] = {
			"start", "noted", "scripts", "weapons", "vehicles", "pickups", "animations", "reports", "interface",
			"steps", "surfaces", "opening", "mission", "soldiers" };
		return group < Groups ? names[group] : "other";
	}

	const std::vector<A35PlannedSound> &Sounds() const { return sounds; }

	// One of the level's cinematic control files: "<time> <command>, ...".
	// Play_Audio names a sound, Create_Real_Object an object with its own.
	void Add_Script(const std::string &text)
	{
		for (size_t at = 0U; at < text.size();) {
			size_t end = text.find('\n', at);
			if (end == std::string::npos) end = text.size();
			const std::string line = Trim(text.substr(at, end - at));
			at = end + 1U;
			const size_t gap = line.find_first_of(" \t");
			if (gap == std::string::npos || line[0] == ';') continue;
			const std::string command = Trim(line.substr(gap));
			const bool audio = !strnicmp(command.c_str(), "Play_Audio", 10U);
			if (!audio && strnicmp(command.c_str(), "Create_Real_Object", 18U)) continue;
			const size_t open = command.find('"');
			const size_t close = open == std::string::npos ? open : command.find('"', open + 1U);
			if (close == std::string::npos || close == open + 1U) continue;
			DefinitionClass *definition = Named(command.substr(open + 1U, close - open - 1U).c_str());
			if (audio) Add_Sound(definition, Scripts);
			else if (definition != NULL) Add_Object(definition->Get_ID());
		}
	}

	// Sounds that only the code of the mission's scripts names.
	void Set_Mission(const char *archive) { mission = archive != NULL ? archive : ""; }

	// The recorder visits these in first-use order. Keep that order just
	// behind sounds that the placed scripts start immediately.
	void Add_Noted(const char *name) { if (name != NULL && *name != 0) noted.push_back(Key(name)); }

	// Objects the level creates later. Before Collect.
	void Add_Object(int id)
	{
		if (id <= 0 || !seen_definitions.insert(id).second) return;
		DefinitionClass *definition = DefinitionMgrClass::Find_Definition(id, false);
		if (definition == NULL) return;
		if (Is_Twiddler(definition)) {
			auto *choices = static_cast<TwiddlerClass *>(definition);
			for (int i = 0; i < choices->Get_Referenced_Definition_Count(); ++i)
				Add_Object(choices->Get_Referenced_Definition_ID(i));
			return;
		}
		if (Kind_Of(definition) != Other) objects.push_back(definition);
	}

	void Collect(FileFactoryClass *files, A35RemarkIndex &remarks)
	{
		for (SLNode<BaseGameObj> *node = GameObjManager::Get_Game_Obj_List()->Head();
			node != NULL; node = node->Next()) {
			PhysicalGameObj *physical = node->Data()->As_PhysicalGameObj();
			if (physical != NULL) Add_Object(physical->Get_Definition().Get_ID());
		}
		DynamicVectorClass<SpawnerClass *> spawners = SpawnManager::Get_Spawner_List();
		for (int i = 0; i < spawners.Count(); ++i) {
			const auto &ids = spawners[i]->Get_Definition().Get_Spawn_Definition_ID_List();
			for (int id = 0; id < ids.Count(); ++id) Add_Object(ids[id]);
		}
		const char *const archive = SaveGameManager::Get_Map_Filename();
		if (Level_Has_Weather(archive)) Add_Weather();
		Add_Model_Sounds(archive);
		Add_Script_Parameters();
		// The order of use of storage and memory: what many objects share
		// first, single lines later.
		for (DefinitionClass *definition : objects) Add_Weapons(definition);
		for (DefinitionClass *definition : objects) Add_Vehicle(definition);
		for (DefinitionClass *definition : objects) Add_Pickup(definition);
		Add_Presets(files, "w3danimsound.ini", true, Animations);
		Add_Sound(Named("Take_Damage_Sound"), Reports);
		for (SLNode<BuildingGameObj> *node = GameObjManager::Get_Building_Game_Obj_List()->Head();
			node != NULL; node = node->Next()) {
			const BuildingGameObjDef &building = node->Data()->Get_Definition();
			for (int team : { PLAYERTYPE_NOD, PLAYERTYPE_GDI }) {
				Add_Text(building.Get_Damage_Report(team), Reports);
				Add_Text(building.Get_Destroy_Report(team), Reports);
			}
		}
		if (GlobalSettingsDef *settings = GlobalSettingsDef::Get_Global_Settings()) {
			Add_Sound(settings->Get_Death_Sound_ID(), Interface);
			Add_Sound(settings->Get_EVA_Objectives_Sound_ID(), Interface);
			Add_Sound(settings->Get_HUD_Help_Text_Sound_ID(), Interface);
		}
		if (Level_Has_Lightning(archive)) for (const char *preset : ThunderSoundPresets)
			Add_Sound(Named(preset), Interface);
		// Footsteps and impacts, the most frequent before the rare.
		for (const char *section : { "Footstep Run", "Footstep Walk", "Bullet", "Casing", "Footstep" })
			Add_Presets(files, "surfaceeffects.ini", false, Steps, section);
		for (const A35ScriptSound &sound : A35ScriptSounds) {
			if (stricmp(sound.mission, mission.c_str())) continue;
			if (sound.file) Add_File(A35PlannedSound{ sound.name, false, Mission });
			else Add_Sound(Named(sound.name), Mission);
		}
		const int count = ConversationMgrClass::Get_Conversation_Count(ConversationMgrClass::CATEGORY_LEVEL);
		for (int i = 0; i < count; ++i)
			Visit_Conversation(ConversationMgrClass::Peek_Conversation(ConversationMgrClass::CATEGORY_LEVEL, i),
				[this](int id) { Add_Sound(id, Mission); });
		for (DefinitionClass *definition : objects) Add_Soldier(definition, remarks);
		Add_Presets(files, "surfaceeffects.ini", false, Surfaces);
		// The loading batch can fit only a prefix of the plan. Grouping past
		// misses alone would put late encounters ahead of the opening sounds
		// whenever the definition scan happened to find them first.
		if (!noted.empty()) {
			std::unordered_map<std::string, unsigned> first;
			for (unsigned i = 0U; i < noted.size(); ++i) {
				first.emplace(noted[i], i);
				Add_File(A35PlannedSound{ noted[i], false, Noted });
			}
			for (A35PlannedSound &sound : sounds) {
				if (sound.group == Start) continue;
				const auto found = first.find(Key(sound.name));
				if (found == first.end()) continue;
				sound.group = Noted;
				sound.history_order = found->second;
			}
		}
		// On a first visit put repeatable early requests ahead of the
		// remaining speech. Start, local history and normal effects win.
		// Keep the definition's positional flag and the game's spelling.
		std::unordered_map<std::string, unsigned> opening;
		for (const auto &hint : A35OpeningSounds) {
			if (stricmp(hint.mission, mission.c_str())) continue;
			opening.emplace(hint.name, static_cast<unsigned>(opening.size()));
			if (hint.direct) Add_File({ hint.name, false, Opening });
		}
		if (!opening.empty()) for (auto &sound : sounds) {
			if (sound.group < Opening) continue;
			const auto found = opening.find(Key(sound.name));
			if (found == opening.end()) continue;
			sound.group = Opening;
			sound.history_order = found->second;
		}
		std::stable_sort(sounds.begin(), sounds.end(),
			[](const A35PlannedSound &a, const A35PlannedSound &b) {
				return a.group != b.group ? a.group < b.group : a.history_order < b.history_order;
			});
		texts.clear();
		named = std::unordered_map<std::string, DefinitionClass *>();
	}

	// Everything a soldier of this type can remark on by himself.
	template<class Visitor>
	static void Visit_Soldier_Texts(DefinitionClass *definition, Visitor visit)
	{
		if (definition == NULL || Kind_Of(definition) != Soldier) return;
		DialogueClass *dialogue = static_cast<SoldierGameObjDef *>(definition)->Get_Dialog_List();
		for (int event = 0; event < DIALOG_MAX; ++event) {
			DIALOGUE_OPTION_LIST &options = dialogue[event].Get_Option_List();
			for (int i = 0; i < options.Count(); ++i) {
				ConversationClass *conversation =
					ConversationMgrClass::Find_Conversation(options[i]->Get_Conversation_ID());
				Visit_Conversation_Texts(conversation, visit);
				if (conversation != NULL) conversation->Release_Ref();
			}
		}
	}

	// The remarks of one conversation, in the order they are spoken.
	template<class Visitor>
	static void Visit_Conversation_Texts(ConversationClass *conversation, Visitor visit)
	{
		if (conversation == NULL) return;
		for (int i = 0; i < conversation->Get_Remark_Count(); ++i) {
			ConversationRemarkClass remark;
			if (!conversation->Get_Remark_Info(i, remark) || remark.Get_Text_ID() <= 0) continue;
			visit(remark.Get_Text_ID());
		}
	}

	template<class Visitor>
	static void Visit_Remark(int id, Visitor visit)
	{
		// Get_Sound_ID is virtual and can make a new selection. Preserve
		// both original calls, including the positive-ID check.
		TDBObjClass *text = TranslateDBClass::Find_Object(id);
		if (text != NULL && static_cast<int>(text->Get_Sound_ID()) > 0)
			visit(static_cast<int>(text->Get_Sound_ID()));
	}

	template<class Visitor>
	static void Visit_Conversation(ConversationClass *conversation, Visitor visit)
	{
		Visit_Conversation_Texts(conversation, [&](int text) { Visit_Remark(text, visit); });
	}

	// The archive member a sound preset opens, or false.
	static bool Resolve(DefinitionClass *definition, std::string &name, bool &positional, bool *spoken = NULL)
	{
		const char *leaf = Resolve_Filename(definition, positional, spoken);
		if (leaf == NULL) return false;
		name = leaf;
		return true;
	}

	// Borrow the definition's buffer only for the immediate game-thread
	// lookup. Retained level plans still own their original-case names.
	static const char *Resolve_Filename(DefinitionClass *definition, bool &positional, bool *spoken = NULL)
	{
		struct Access : AudibleSoundDefinitionClass {
			static bool Is_3D(const AudibleSoundDefinitionClass &sound) { return sound.*&Access::m_Is3D; }
			// A spoken loop, such as a radio, is ambience.
			static bool Is_Speech(const AudibleSoundDefinitionClass &sound)
			{
				return sound.*&Access::m_Type == AudibleSoundClass::TYPE_DIALOG && sound.*&Access::m_LoopCount != 0;
			}
		};
		if (definition == NULL || definition->Get_Class_ID() != CLASSID_SOUND) return NULL;
		auto *sound = static_cast<AudibleSoundDefinitionClass *>(definition);
		// AudibleSoundDefinitionClass::Create_Sound strips relative paths.
		const char *leaf = sound->Get_Filename().Peek_Buffer();
		if (leaf == NULL) return NULL;
		if (const char *slash = std::strrchr(leaf, '\\')) leaf = slash + 1;
		if (*leaf == 0 || std::strpbrk(leaf, "/:") != NULL) return NULL;
		positional = Access::Is_3D(*sound);
		if (spoken != NULL) *spoken = Access::Is_Speech(*sound);
		return leaf;
	}

private:
	std::vector<A35PlannedSound> sounds;
	std::unordered_set<std::string> seen_sounds;
	std::unordered_set<int> seen_definitions;
	std::vector<DefinitionClass *> objects;
	std::unordered_map<std::string, std::string> texts;
	std::string mission;
	std::vector<std::string> noted;
	std::unordered_map<std::string, DefinitionClass *> named;

	// Find_Named_Definition compares with every definition of the game, for
	// each of the hundreds of names here. This finds the same, the first one of
	// a name.
	DefinitionClass *Named(const char *name)
	{
		if (named.empty())
			for (DefinitionClass *definition = DefinitionMgrClass::Get_First(); definition != NULL;
				definition = DefinitionMgrClass::Get_Next(definition))
				if (definition->Get_Name() != NULL) named.emplace(Key(definition->Get_Name()), definition);
		const auto found = named.find(Key(name));
		return found != named.end() ? found->second : NULL;
	}

	// The game is built without RTTI; class IDs name the exact definition type.
	enum Kind { Other, Physical, Armed, Soldier, Vehicle, Pickup };
	static Kind Kind_Of(DefinitionClass *definition)
	{
		switch (definition->Get_Class_ID()) {
		case CLASSID_GAME_OBJECT_DEF_SOLDIER:
		case CLASSID_GAME_OBJECT_DEF_MENDOZA_BOSS:
		case CLASSID_GAME_OBJECT_DEF_RAVESHAW_BOSS:
			return Soldier;
		case CLASSID_GAME_OBJECT_DEF_VEHICLE:
		case CLASSID_GAME_OBJECT_DEF_SAKURA_BOSS:
			return Vehicle;
		case CLASSID_GAME_OBJECT_DEF_POWERUP:
			return Pickup;
		case CLASSID_GAME_OBJECT_DEF_SAMSITE:
		case CLASSID_GAME_OBJECT_DEF_CINEMATIC:
			return Armed;
		case CLASSID_GAME_OBJECT_DEF_SIMPLE:
		case CLASSID_GAME_OBJECT_DEF_C4:
		case CLASSID_GAME_OBJECT_DEF_BEACON:
		case CLASSID_GAME_OBJECT_DEF_SPECIAL_EFFECTS:
			return Physical;
		default:
			return Other;
		}
	}

	static bool Is_Twiddler(DefinitionClass *definition)
	{
		return definition->Get_Class_ID() == CLASSID_TWIDDLERS;
	}

	// Spoken sounds can go to a group of their own.
	void Add_Sound(DefinitionClass *definition, Group group, unsigned depth = 0U, Group speech = Groups)
	{
		if (definition == NULL) return;
		if (Is_Twiddler(definition)) {
			auto *choices = static_cast<TwiddlerClass *>(definition);
			if (depth < 4U) for (int i = 0; i < choices->Get_Referenced_Definition_Count(); ++i)
				Add_Sound(choices->Get_Referenced_Definition_ID(i), group, depth + 1U, speech);
			return;
		}
		A35PlannedSound planned{ std::string(), false, group };
		bool spoken = false;
		if (!Resolve(definition, planned.name, planned.positional, &spoken)) return;
		if (spoken && speech != Groups) planned.group = speech;
		Add_File(std::move(planned));
	}

	void Add_File(A35PlannedSound planned)
	{
		if (seen_sounds.insert(Key(planned.name)).second) sounds.push_back(planned);
	}

	static std::string Key(std::string name)
	{
		for (char &c : name) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
		return name;
	}

	void Add_Sound(int id, Group group, unsigned depth = 0U, Group speech = Groups)
	{
		if (id > 0) Add_Sound(DefinitionMgrClass::Find_Definition(id, false), group, depth, speech);
	}

	// Sounds that scripts of placed objects play. All these scripts have "Sound"
	// in their name and take the names of the presets as parameters. What starts
	// with the level is read before everything else. The spoken ones, such as
	// the announcement of a destroyed building, are large and rare: they come
	// with the other lines of the mission.
	void Add_Script_Parameters()
	{
		std::unordered_set<std::string> names;
		for (const bool at_start : { true, false }) {
			for (int i = 0; i < ScriptManager::Get_Active_Script_Count(); ++i) {
				ScriptClass *script = ScriptManager::Peek_Active_Script(i);
				const char *type = script != NULL ? script->Get_Name() : NULL;
				if (type == NULL || std::strstr(type, "Sound") == NULL) continue;
				char text[512] = {};
				script->Get_Parameters_String(text, sizeof(text) - 1U);
				const std::vector<std::string> parameters = Split(text);
				if (!at_start) {
					for (const std::string &name : parameters) Add_Parameter(name, Scripts, names);
				} else if (Plays_At_Once(type, parameters)) {
					Add_Parameter(parameters[0], Start, names);
				}
			}
		}
	}

	void Add_Parameter(const std::string &name, Group group, std::unordered_set<std::string> &names)
	{
		if (name.size() < 3U || std::strpbrk(name.c_str(), "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ") == NULL ||
			!names.insert(name).second) return;
		Add_Sound(Named(name.c_str()), group, 0U, Mission);
	}

	static std::vector<std::string> Split(const std::string &text)
	{
		std::vector<std::string> parts;
		for (size_t at = 0U; at <= text.size();) {
			size_t end = text.find_first_of(",\t", at);
			if (end == std::string::npos) end = text.size();
			parts.push_back(Trim(text.substr(at, end - at)));
			at = end + 1U;
		}
		return parts;
	}

	// These play their first parameter when they are created if Frequency_Min is
	// -1. Otherwise they wait between that and the next one, Frequency_Max, which
	// many building speakers leave at 0. All others wait for a timer or an event.
	static bool Plays_At_Once(const char *type, const std::vector<std::string> &parameters)
	{
		static const struct { const char *script; size_t interval; } scripts[] = {
			{ "M00_Play_Sound", 4U },
			{ "M00_Play_Sound_Object_Bone_DAY", 1U },
			{ "M00_BuildingStateSoundSpeaker", 6U },
		};
		for (const auto &known : scripts) {
			if (stricmp(type, known.script) != 0) continue;
			return parameters.size() > known.interval + 1U &&
				(std::atoi(parameters[known.interval].c_str()) == -1 ||
				std::atof(parameters[known.interval + 1U].c_str()) <= 0.0);
		}
		return false;
	}

	void Add_Text(int id, Group group)
	{
		TDBObjClass *text = id > 0 ? TranslateDBClass::Find_Object(id) : NULL;
		if (text != NULL) Add_Sound(static_cast<int>(text->Get_Sound_ID()), group);
	}

	// Rain and wind play without a position, whatever their presets say.
	void Add_Weather()
	{
		for (const char *preset : WeatherSoundPresets) {
			A35PlannedSound planned{ std::string(), false, Scripts };
			if (!Resolve(Named(preset), planned.name, planned.positional)) continue;
			planned.positional = false;
			Add_File(std::move(planned));
		}
	}

	// Sounds inside the model files of flying vehicles in scripted scenes. No
	// definition of the level names them.
	void Add_Model_Sounds(const char *archive)
	{
		static const struct { const char *mission, *wave; } models[] = {
			{ "M01", "orca_loop.wav" }, { "M01", "apache_loop.wav" }, { "M01", "commloop.wav" },
			{ "M03", "commloop.wav" }, { "M03", "comrockt.wav" }, { "M03", "heli_chinook_loop_1.wav" },
		};
		for (const auto &model : models)
			if (archive != NULL && strnicmp(archive, model.mission, 3U) == 0) Add_File({ model.wave, true, Scripts });
	}

	void Add_Explosion(int id)
	{
		DefinitionClass *definition = id > 0 ? DefinitionMgrClass::Find_Definition(id, false) : NULL;
		if (definition != NULL && definition->Get_Class_ID() == CLASSID_DEF_EXPLOSION)
			Add_Sound(static_cast<ExplosionDefinitionClass *>(definition)->SoundDefID, Weapons);
	}

	void Add_Weapon(int id)
	{
		const WeaponDefinitionClass *weapon = id > 0 ? WeaponManager::Find_Weapon_Definition(id) : NULL;
		if (weapon == NULL) return;
		for (int ammo_id : { weapon->PrimaryAmmoDefID, weapon->SecondaryAmmoDefID }) {
			const AmmoDefinitionClass *ammo = WeaponManager::Find_Ammo_Definition(ammo_id);
			if (ammo == NULL) continue;
			Add_Sound(ammo->FireSoundDefID, Weapons);
			Add_Sound(ammo->ContinuousSoundDefID, Weapons);
			Add_Explosion(ammo->ExplosionDefID);
		}
		Add_Sound(weapon->ReloadSoundDefID, Weapons);
		Add_Sound(weapon->EmptySoundDefID, Weapons);
	}

	void Add_Weapons(DefinitionClass *definition)
	{
		Add_Explosion(static_cast<PhysicalGameObjDef *>(definition)->Get_Killed_Explosion_ID());
		const Kind kind = Kind_Of(definition);
		if (kind == Armed || kind == Soldier || kind == Vehicle) {
			auto *armed = static_cast<ArmedGameObjDef *>(definition);
			Add_Weapon(armed->Get_Weapon_Def_ID());
			Add_Weapon(armed->Get_Secondary_Weapon_Def_ID());
		}
		if (kind == Pickup)
			Add_Weapon(static_cast<PowerUpGameObjDef *>(definition)->Get_Grant_Weapon_ID());
	}

	void Add_Soldier(DefinitionClass *definition, A35RemarkIndex &remarks)
	{
		struct Access : SoldierGameObjDef {
			static int Death(const SoldierGameObjDef &soldier) { return soldier.*&Access::DeathSoundPresetID; }
		};
		if (Kind_Of(definition) != Soldier) return;
		auto *soldier = static_cast<SoldierGameObjDef *>(definition);
		Add_Sound(Access::Death(*soldier), Soldiers);
		remarks.Collect(definition->Get_ID(),
			[definition](auto visit) { Visit_Soldier_Texts(definition, visit); },
			[this](int text) { Visit_Remark(text, [this](int id) { Add_Sound(id, Soldiers); }); });
	}

	void Add_Vehicle(DefinitionClass *definition)
	{
		if (Kind_Of(definition) != Vehicle) return;
		auto *vehicle = static_cast<VehicleGameObjDef *>(definition);
		for (int state = 0; state < MAX_ENGINE_SOUND_STATES; ++state)
			Add_Sound(vehicle->Get_Engine_Sound_ID(state), Vehicles);
	}

	void Add_Pickup(DefinitionClass *definition)
	{
		struct Access : PowerUpGameObjDef {
			static int Grant(const PowerUpGameObjDef &pickup) { return pickup.*&Access::GrantSoundID; }
			static int Idle(const PowerUpGameObjDef &pickup) { return pickup.*&Access::IdleSoundID; }
		};
		if (Kind_Of(definition) != Pickup) return;
		auto *pickup = static_cast<PowerUpGameObjDef *>(definition);
		Add_Sound(Access::Grant(*pickup), Pickups);
		Add_Sound(Access::Idle(*pickup), Pickups);
	}

	// "SoundN=preset" lines, or "SoundN=frame, preset" for animations. With a
	// section, only those below headings that contain it.
	void Add_Presets(FileFactoryClass *files, const char *filename, bool framed, Group group,
		const char *section = NULL)
	{
		const std::string &text = Text_Of(files, filename);
		bool wanted = section == NULL;
		for (size_t at = 0U; at < text.size();) {
			size_t end = text.find('\n', at);
			if (end == std::string::npos) end = text.size();
			std::string line = text.substr(at, end - at);
			at = end + 1U;
			line = Trim(line.substr(0U, line.find(';')));
			if (section != NULL && !line.empty() && line[0] == '[') wanted = line.find(section) != std::string::npos;
			if (!wanted || line.size() < 6U || strnicmp(line.c_str(), "Sound", 5U) != 0) continue;
			size_t value = line.find('=');
			if (value != std::string::npos && framed) value = line.find(',', value);
			if (value == std::string::npos) continue;
			const std::string preset = Trim(line.substr(value + 1U));
			if (!preset.empty())
				Add_Sound(Named(preset.c_str()), group);
		}
	}

	const std::string &Text_Of(FileFactoryClass *files, const char *filename)
	{
		std::string &text = texts[filename];
		if (!text.empty()) return text;
		FileClass *file = files != NULL ? files->Get_File(filename) : NULL;
		if (file == NULL) return text;
		if (file->Is_Available() && file->Open(FileClass::READ)) {
			const int size = file->Size();
			if (size > 0 && size <= 256 * 1024) {
				text.resize(static_cast<size_t>(size));
				if (file->Read(&text[0], size) != size) text.clear();
			}
			file->Close();
		}
		files->Return_File(file);
		return text;
	}

	static std::string Trim(const std::string &text)
	{
		const char *const blank = " \t\r";
		const size_t first = text.find_first_not_of(blank);
		return first == std::string::npos ? std::string() :
			text.substr(first, text.find_last_not_of(blank) - first + 1U);
	}
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
