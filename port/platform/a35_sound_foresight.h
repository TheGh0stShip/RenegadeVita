#pragma once

// Decides which of a level's sounds are read next, and when.

#include "a35_level_sound_plan.h"
#include "a35_sound_readahead.h"
#include "activeconversation.h"
#include "combat.h"
#include <unistd.h>

class A35SoundForesight {
public:
	A35LevelSoundPlan plan;
	A35SoundReadahead ahead;

	// Once the level's objects, spawners and conversations are loaded.
	void Begin_Level(FileFactoryClass &factory)
	{
		remarks = A35RemarkIndex();
		plan.Collect(&factory, remarks);
		for (const A35PlannedSound &sound : plan.Sounds())
			ahead.Plan(sound.name.c_str(), sound.positional, A35SoundReadahead::Planned,
				Is_Effect(sound));
	}

	// Behind the loading screen, a thread reads the planned sounds from Start to
	// Finish. The game thread goes on with the level and then waits, while go_on
	// allows it, for all effects. Lines may follow during play. Returns the
	// sounds read.
	void Start(FileFactoryClass &factory) { batch = ahead.Begin_Batch(factory); }
	template<class Continue>
	unsigned Finish(Continue go_on)
	{
		while (ahead.Batch_Read() < batch && !ahead.Batch_Ended() && go_on())
			usleep(2000);
		ahead.End_Batch();
		return ahead.Stats().read;
	}

	// The same without other work in between, also for files outside the archives.
	template<class Continue>
	unsigned Prepare(FileFactoryClass &factory, Continue go_on)
	{
		Start(factory);
		Finish(go_on);
		unsigned shared = 0U;
		for (const A35PlannedSound &sound : plan.Sounds()) if (Is_Effect(sound)) ++shared;
		const auto finished = [this] { return ahead.Stats().read + ahead.Stats().failed; };
		while (finished() < shared && go_on()) {
			const unsigned before = finished();
			if (!ahead.Pump(factory) || (!ahead.Wait() && finished() == before)) break;
		}
		return ahead.Stats().read;
	}

	// Once per simulated frame.
	void Frame(FileFactoryClass &factory)
	{
		++frame;
		Follow_Conversations();
		if (frame % kSoldierFrames == 0U) Follow_Soldiers();
		ahead.Trim_Planned();
		// Every read occupies the storage the game thread may need itself.
		if (ahead.Urgent() || frame % kIdleFrames == 0U) ahead.Pump(factory);
	}

	void Clear()
	{
		ahead.Clear();
		plan = A35LevelSoundPlan();
		remarks = A35RemarkIndex();
		conversations.clear();
		soldiers.clear();
		frame = 0U;
		batch = 0U;
	}

private:
	static constexpr unsigned kIdleFrames = 3U;
	static constexpr unsigned kSoldierFrames = 16U;
	static constexpr float kSoldierRange = 50.0F; // twice the reach of a remark

	// The Vita frees the discovery plan before play. These compact spans
	// belong to the loaded level and must expire even on a same-map reload.
	A35RemarkIndex remarks;
	std::unordered_set<int> conversations;
	std::unordered_set<int> soldiers;
	unsigned frame = 0U;
	size_t batch = 0U; // effects among what the loading screen reads

	// Everything but speech: any object can need it at any moment.
	static bool Is_Effect(const A35PlannedSound &sound) { return sound.group < A35LevelSoundPlan::Mission; }

	void Plan_Next(int id, A35SoundReadahead::Rank rank, std::string &key)
	{
		bool positional = false;
		const char *leaf = A35LevelSoundPlan::Resolve_Filename(
			DefinitionMgrClass::Find_Definition(id, false), positional);
		if (leaf != NULL) ahead.Plan_With_Key(leaf, positional, rank, false, key);
	}

	// While one remark is spoken the next ones are read.
	void Follow_Conversations()
	{
		for (int i = 0; i < ConversationMgrClass::Get_Active_Conversation_Count(); ++i) {
			ActiveConversationClass *active = ConversationMgrClass::Peek_Active_Conversation_For_Diagnostics(i);
			ConversationClass *conversation = active != NULL ? active->Peek_Conversation() : NULL;
			if (conversation == NULL || !conversations.insert(active->Get_ID()).second) continue;
			std::string key;
			A35LevelSoundPlan::Visit_Conversation(conversation,
				[this, &key](int id) { Plan_Next(id, A35SoundReadahead::Line, key); });
		}
	}

	void Follow_Soldiers()
	{
		SoldierGameObj *star = CombatManager::Get_The_Star();
		if (star == NULL) return;
		std::string key;
		Vector3 origin;
		star->Get_Position(&origin);
		for (SLNode<BaseGameObj> *node = GameObjManager::Get_Game_Obj_List()->Head();
			node != NULL; node = node->Next()) {
			PhysicalGameObj *physical = node->Data()->As_PhysicalGameObj();
			if (physical == NULL || physical->As_SoldierGameObj() == NULL || physical == star) continue;
			Vector3 position;
			physical->Get_Position(&position);
			if ((position - origin).Length2() > kSoldierRange * kSoldierRange) continue;
			const int id = physical->Get_Definition().Get_ID();
			if (!soldiers.insert(id).second) continue;
			const auto next = [this, &key](int text) {
				A35LevelSoundPlan::Visit_Remark(text,
					[this, &key](int sound) { Plan_Next(sound, A35SoundReadahead::Remark, key); });
			};
			if (!remarks.Replay(id, next))
				A35LevelSoundPlan::Visit_Soldier_Texts(DefinitionMgrClass::Find_Definition(id, false), next);
		}
	}
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
