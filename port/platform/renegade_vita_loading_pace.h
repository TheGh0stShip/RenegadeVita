#ifndef RENEGADE_VITA_LOADING_PACE_H
#define RENEGADE_VITA_LOADING_PACE_H

#include <stdint.h>

// Time the game thread spent in physical reads since the start of the process.
struct RenegadeStorageTime {
	uint32_t reads;
	uint32_t us;
	uint64_t bytes;
};

// Decides when the loading screen is drawn again and says what the time between
// two of its milestones was spent on. Drawing it costs about a frame each time.
class RenegadeVitaLoadingPace {
public:
	struct Phase {
		uint32_t elapsed_ms;
		uint32_t drawn;
		uint32_t draw_ms;
		uint32_t reads;
		uint32_t read_ms;
		uint32_t read_kb;
	};

	RenegadeVitaLoadingPace() :
		Drawn_Once(false), Last_Draw(0U), Drawn(0U), Draw_Us(0U), Began(0U), Storage() {}

	// A step of the bar is always shown. Between two steps one picture for each
	// interval is enough.
	bool Due(uint64_t now_us, uint32_t interval_us, bool step) const
	{
		return step || !Drawn_Once || now_us < Last_Draw || now_us - Last_Draw >= interval_us;
	}

	void Drew(uint64_t begin_us, uint64_t end_us)
	{
		Drawn_Once = true;
		Last_Draw = begin_us;
		++Drawn;
		if (end_us > begin_us) Draw_Us += end_us - begin_us;
	}

	// The part that ends now; the next one begins. The first one has no begin.
	Phase End_Phase(uint64_t now_us, const RenegadeStorageTime &storage)
	{
		Phase phase = {};
		if (Began != 0U) {
			phase.elapsed_ms = now_us > Began ? uint32_t((now_us - Began) / 1000U) : 0U;
			phase.reads = storage.reads - Storage.reads;
			phase.read_ms = (storage.us - Storage.us) / 1000U;
			phase.read_kb = uint32_t((storage.bytes - Storage.bytes) / 1024U);
		}
		phase.drawn = Drawn;
		phase.draw_ms = uint32_t(Draw_Us / 1000U);
		Began = now_us;
		Storage = storage;
		Drawn = 0U;
		Draw_Us = 0U;
		return phase;
	}

private:
	bool Drawn_Once;
	uint64_t Last_Draw;
	uint32_t Drawn;
	uint64_t Draw_Us;
	uint64_t Began;
	RenegadeStorageTime Storage;
};

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
