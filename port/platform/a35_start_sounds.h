#pragma once

// Work of the first audio update of a level that can already be done on the
// loading screen: nothing updates the audio while a level loads.

#include "WWAudio.h"
#include "SoundScene.h"
#include "SoundBuffer.h"
#include "Threads.h"
#include "renegade_miles_runtime_stats.h"

struct A35StartSounds {
	unsigned audible = 0U, decoded = 0U, present = 0U, left = 0U;
	size_t retained_bytes = 0U;
};

// The sounds of the previous level wait for their release since it ended.
inline void A35_Release_Previous_Level_Sounds()
{
	WWAudioThreadsClass::Release_Expired_Objects();
}

// The level's files are in memory, but a sound decodes when its voice starts.
// Decodes those that surround the start position. Never evicts other sounds.
inline A35StartSounds A35_Prepare_Start_Sounds(const Vector3 &position)
{
	A35StartSounds result;
	WWAudioClass *audio = WWAudioClass::Get_Instance();
	SoundSceneClass *scene = audio != NULL ? audio->Get_Sound_Scene() : NULL;
	if (scene == NULL) return result;
	SoundBufferClass *buffers[32];
	result.audible = static_cast<unsigned>(scene->Collect_Audible_Buffers(position, buffers, 32));
	for (unsigned index = 0U; index < result.audible; ++index) {
		size_t retained = 0U;
		switch (Renegade_Miles_Prewarm_Pcm(buffers[index]->Get_Raw_Buffer(),
				buffers[index]->Get_Raw_Length(), &retained, buffers[index]->Get_Filename())) {
			case RENEGADE_MILES_PREWARM_CACHED: ++result.decoded; result.retained_bytes += retained; break;
			case RENEGADE_MILES_PREWARM_PRESENT: ++result.present; break;
			default: ++result.left; break;
		}
	}
	return result;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
