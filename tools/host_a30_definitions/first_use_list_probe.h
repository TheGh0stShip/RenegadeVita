// The list of late loads across games, as the console keeps it: read and
// prepared before play, written afterwards. A31_HOST_FIRST_USE=1.
#pragma once
#include "a35_first_use_recorder.h"
#include "crandom.h"
#include "gameobjmanager.h"
#include <cstdio>
#include <string>

inline bool Prepare_First_Use_List(const char *level, const char *user)
{
	auto &recorder = A35FirstUseRecorder::Get();
	const auto random = [] { return std::string(reinterpret_cast<const char *>(&FreeRandom), sizeof(FreeRandom)); };
	const std::string before = random();
	const int objects = GameObjManager::Get_Game_Obj_List()->Get_Count();
	const bool read = recorder.Begin(level, (std::string(user) + "/cache").c_str());
	const auto result = recorder.Prepare_Models([] { return true; });
	const bool same = random() == before && objects == GameObjManager::Get_Game_Obj_List()->Get_Count();
	printf("a31.first_use_list read=%d names=%u models=%u present=%u loaded=%u missing=%u random_and_objects_unchanged=%d\n",
		int(read), recorder.List().Count(), result.named, result.present, result.loaded, result.missing, int(same));
	return same;
}

inline bool Save_First_Use_List(unsigned cycle)
{
	auto &recorder = A35FirstUseRecorder::Get();
	unsigned sounds = 0U;
	for (unsigned i = 0U; i < recorder.List().Count(); ++i) sounds += recorder.List().Kind(i) == 's';
	const unsigned noted = recorder.Noted(), written = recorder.Save();
	printf("a31.first_use_list cycle=%u noted=%u written=%u sounds=%u omitted=%u again=%u\n",
		cycle, noted, written, sounds, recorder.List().Omitted(), recorder.Save());
	return noted == 0U || written != 0U;
}
