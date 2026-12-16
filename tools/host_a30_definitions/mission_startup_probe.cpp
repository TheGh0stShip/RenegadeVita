// Exercise CombatManager's two first-load formats and the player-save format.
// RAM records use the original chunk IDs, with no level or save assets.
#include <cstdio>
#include <cstring>
#include "chunkio.h"
#include "ramfile.h"
#include "combat.h"
#include "cheatmgr.h"
#include "scriptzone.h"
#include "weaponview.h"

namespace {
struct StartupObserver final : GameObjObserverClass {
	unsigned calls = 0;
	const char *Get_Name() override { return "startup observer"; }
	void Attach(GameObject *) override {}
	void Detach(GameObject *) override {}
	void Created(GameObject *) override { ++calls; }
	void Destroyed(GameObject *) override {}
	void Killed(GameObject *, GameObject *) override {}
	void Damaged(GameObject *, GameObject *, float) override {}
	void Custom(GameObject *, int, int, GameObject *) override {}
	void Sound_Heard(GameObject *, const CombatSound &) override {}
	void Enemy_Seen(GameObject *, GameObject *) override {}
	void Timer_Expired(GameObject *, int) override {}
	void Animation_Complete(GameObject *, const char *) override {}
	void Poked(GameObject *, GameObject *) override {}
	void Entered(GameObject *, GameObject *) override {}
	void Exited(GameObject *, GameObject *) override {}
	void Action_Complete(GameObject *, int, ActionCompleteReason) override {}
};

static bool Check_Startup(unsigned expected) {
	StartupObserver observer;
	ScriptZoneGameObj zone;
	zone.Insert_Observer(&observer);
	zone.ScriptableGameObj::On_Post_Load();
	const bool deferred = observer.calls == 0;
	zone.ScriptableGameObj::Think();
	const bool started = observer.calls == expected;
	zone.ScriptableGameObj::Think();
	zone.Remove_Observer(&observer);
	return deferred && started && observer.calls == expected;
}

enum class History { Absent, Present, Short, Duplicate };

bool Run_Record(bool first, History history, unsigned omit, bool expected, int difficulty)
{
	unsigned char bytes[1024]{};
	RAMFileClass data(bytes, sizeof(bytes));
	if (!data.Open(FileClass::WRITE)) return false;
	ChunkSaveClass save(&data);
	save.Begin_Chunk(0x36a82ea7u);
	save.Begin_Chunk(916991712u); // TheStar, null referencer
	save.Begin_Chunk(CHUNKID_REF_VARIABLES);
	unsigned int target = 0;
	WRITE_MICRO_CHUNK(save, MICROCHUNKID_TARGET, target);
	save.End_Chunk();
	save.End_Chunk();
	save.Begin_Chunk(916991715u); // Combat variables
	const int sync = 903, reloads = 5, saved_history = 9;
	const bool first_person = true;
	const char start[] = "First.txt", respawn[] = "Respawn.txt";
	if (omit != 1) WRITE_MICRO_CHUNK(save, 1, first);
	if (!first && omit != 2) WRITE_MICRO_CHUNK(save, 2, difficulty);
	if (!first && omit != 8) WRITE_MICRO_CHUNK(save, 8, first_person);
	if (omit != 3) WRITE_MICRO_CHUNK(save, 3, sync);
	if (omit != 4) WRITE_MICRO_CHUNK(save, 4, start);
	if (omit != 5) WRITE_MICRO_CHUNK(save, 5, respawn);
	if (omit != 6) WRITE_MICRO_CHUNK(save, 6, reloads);
	if (history == History::Short) {
		const unsigned char value = 9;
		WRITE_MICRO_CHUNK(save, 7, value);
	} else if (history != History::Absent) {
		WRITE_MICRO_CHUNK(save, 7, saved_history);
		if (history == History::Duplicate) WRITE_MICRO_CHUNK(save, 7, saved_history);
	}
	save.End_Chunk();
	save.End_Chunk();
	const int length = data.Tell();
	if (save.Has_Error() || length <= 0 || length > int(sizeof(bytes))) return false;
	data.Close();

	using Combat = CombatManager;
	const int requested = first ? difficulty : (difficulty + 1) % 3;
	Combat::Set_First_Load(!first);
	Combat::Set_Difficulty_Level(requested);
	Combat::Set_First_Person_Default(false);
	Combat::Set_First_Person(false);
	Combat::Set_Start_Script("sentinel");
	Combat::Set_Respawn_Script("sentinel");
	CheatMgrClass::Get_Instance()->Set_History(3);
	RAMFileClass input(bytes, length);
	if (!input.Open(FileClass::READ)) return false;
	ChunkLoadClass load(&input);
	if (!load.Open_Chunk()) return false;
	const bool admitted = Combat::Load(load);
	load.Close_Chunk();
	bool ok = admitted == expected && !load.Has_Error();
	if (expected) {
		ok &= Combat::Is_First_Load() == first && Combat::Get_Difficulty_Level() == difficulty;
		ok &= Combat::Is_First_Person() == !first && Combat::Get_Sync_Time() == sync;
		ok &= Combat::Get_Reload_Count() == (first ? 0 : reloads + 1);
		ok &= CheatMgrClass::Get_Instance()->Get_History() == (first ? 0 : saved_history);
		ok &= !std::strcmp(Combat::Get_Start_Script(), start);
		ok &= !std::strcmp(Combat::Get_Respawn_Script(), respawn);
		ok &= Check_Startup(first ? 1 : 0);
	} else {
		ok &= Combat::Is_First_Load() == !first && Combat::Get_Difficulty_Level() == requested;
		ok &= CheatMgrClass::Get_Instance()->Get_History() == 3;
		ok &= !std::strcmp(Combat::Get_Start_Script(), "sentinel");
		ok &= !std::strcmp(Combat::Get_Respawn_Script(), "sentinel");
	}
	if (!ok) std::fprintf(stderr, "first=%d history=%d omit=%u difficulty=%d admitted=%d expected=%d\n",
		first, static_cast<int>(history), omit, difficulty, admitted, expected);
	return ok;
}
}

// The first-person view is a required part of a player save. Use its own
// writer and compare the restored state through a second save.
static bool Check_View_Record(bool enabled, unsigned width)
{
	unsigned char bytes[256]{};
	RAMFileClass file(bytes, sizeof(bytes));
	if (!file.Open(FileClass::WRITE)) return false;
	ChunkSaveClass save(&file);
	WeaponViewClass::Enable(enabled);
	save.Begin_Chunk(1);
	if (width == 4) {
		if (!WeaponViewClass::Save(save)) return false;
	} else {
		save.Begin_Chunk(730011054u);
		save.Begin_Micro_Chunk(2);
		const unsigned value = enabled;
		save.Write(&value, width);
		save.End_Micro_Chunk();
		save.End_Chunk();
	}
	save.End_Chunk();
	const int length = file.Tell();
	if (save.Has_Error() || length <= 0 || length > int(sizeof(bytes))) return false;
	file.Close();
	WeaponViewClass::Enable(!enabled);
	RAMFileClass source(bytes, length);
	if (!source.Open(FileClass::READ)) return false;
	ChunkLoadClass input(&source);
	if (!input.Open_Chunk()) return false;
	const bool loaded = WeaponViewClass::Load(input);
	input.Close_Chunk();
	if (input.Has_Error() || loaded != (width == 4)) return false;
	if (!loaded) return true;
	unsigned char restored[256]{};
	RAMFileClass target(restored, sizeof(restored));
	if (!target.Open(FileClass::WRITE)) return false;
	ChunkSaveClass output(&target);
	output.Begin_Chunk(1);
	if (!WeaponViewClass::Save(output)) return false;
	output.End_Chunk();
	return !output.Has_Error() && target.Tell() == length && !std::memcmp(bytes, restored, length);
}

int Run_Mission_Startup_Probe()
{
	CheatMgrClass history;
	bool ok = true;
	const bool view = Check_View_Record(false, 4) & Check_View_Record(true, 4);
	const bool short_view = Check_View_Record(false, 1) & Check_View_Record(true, 2);
	std::printf("player_view roundtrip=%d short_rejected=%d\n", view, short_view);
	ok &= view && short_view;
	for (int difficulty = 0; difficulty < 3; ++difficulty) {
		ok &= Run_Record(true, History::Absent, 0, true, difficulty);
		ok &= Run_Record(true, History::Present, 0, true, difficulty);
		ok &= Run_Record(false, History::Present, 0, true, difficulty);
	}
	for (int first = 0; first <= 1; ++first) {
		ok &= Run_Record(first, History::Short, 0, false, 1);
		ok &= Run_Record(first, History::Duplicate, 0, false, 1);
		for (unsigned id = 1; id <= 8; ++id) {
			if (first && (id == 2 || id == 7 || id == 8)) continue;
			const History form = first || id == 7 ? History::Absent : History::Present;
			ok &= Run_Record(first, form, id, false, 1);
		}
	}
	std::printf("mission_startup editor=3 game_first=3 resume=3 incomplete=13 invalid_history=4 ok=%d\n", ok);
	return ok ? 0 : 1;
}
