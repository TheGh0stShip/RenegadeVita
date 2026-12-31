#pragma once

#include <stdint.h>
#include <stdio.h>
#include <string.h>

// One option read at launch. The counter is independent of USB delivery,
// the simulation timestep, clock speed and the diagnostic frame recorder.
namespace RenegadeGameplayFPS {
enum Mode { Off, Show, ShowReduced, Quiet };

inline bool Reduced(Mode mode) { return mode == ShowReduced || mode == Quiet; }
inline bool Visible(Mode mode) { return mode == Show || mode == ShowReduced; }

inline Mode Read(const char *path)
{
	FILE *file = fopen(path, "rb");
	if (file == NULL) return Off;
	char data[10];
	const size_t size = fread(data, 1, sizeof(data), file);
	const bool valid = !ferror(file) && size == 9U;
	fclose(file);
	if (valid && !memcmp(data, "RVFPS1 1\n", 9U)) return Show;
	if (valid && !memcmp(data, "RVFPS1 2\n", 9U)) return ShowReduced;
	// A system overlay can supply the count. Do not allocate a second HUD.
	if (valid && !memcmp(data, "RVFPS1 3\n", 9U)) return Quiet;
	return Off;
}

inline Mode Setting()
{
#if defined(__vita__) && !RENEGADE_VITA_M00_DEMO
	static const Mode mode = Read("ux0:data/renegade/user/config/fps-display-v1.flag");
	return mode;
#else
	return Off;
#endif
}

struct Counter {
	uint64_t start = 0;
	uint32_t intervals = 0;
	uint32_t tenths = 0;
	bool started = false;
	bool ready = false;

	// After each successfully presented gameplay frame. Count elapsed
	// intervals between endpoints, including stalls and work between frames.
	void Presented(uint64_t now)
	{
		if (!started || now < start) {
			*this = Counter();
			start = now;
			started = true;
			return;
		}
		++intervals;
		const uint64_t elapsed = now - start;
		if (elapsed < 1000000U) return;
		tenths = static_cast<uint32_t>((10000000ULL * intervals + elapsed / 2U) / elapsed);
		ready = true;
		start = now;
		intervals = 0;
	}
};
} // namespace RenegadeGameplayFPS

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
