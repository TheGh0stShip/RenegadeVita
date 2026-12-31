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

// The 64-pixel objective icon starts at y=8. Its label and range continue
// below it. Leave that corner clear for the whole playable camera span.
inline float Display_Top(bool cinematic, float message_bottom)
{
	const float top = cinematic ? 8.0f : 112.0f;
	return message_bottom + 4.0f > top ? message_bottom + 4.0f : top;
}

struct Counter {
	uint64_t start = 0, last = 0;
	uint32_t intervals = 0, previous_intervals = 0;
	uint32_t previous_us = 0, carry_us = 0;
	uint32_t tenths = 0;
	bool started = false;
	bool ready = false;

	// Refresh at the first completed frame after each quarter-second boundary.
	// Average the two latest spans by elapsed time, not by averaging two rates.
	// A long stall stands on its own and must not contaminate the next span.
	void Presented(uint64_t now)
	{
		const uint32_t period = 250000U;
		if (!started || now < last) {
			*this = Counter();
			start = last = now;
			started = true;
			return;
		}
		last = now;
		++intervals;
		const uint64_t elapsed = now - start;
		if (elapsed < period - carry_us) return;

		const bool stalled = elapsed >= 2U * period;
		const uint64_t duration = elapsed + (stalled ? 0U : previous_us);
		const uint64_t count = intervals + (stalled ? 0U : previous_intervals);
		tenths = static_cast<uint32_t>((10000000ULL * count + duration / 2U) / duration);
		ready = true;
		previous_us = stalled ? 0U : static_cast<uint32_t>(elapsed);
		previous_intervals = stalled ? 0U : intervals;
		// Keep cadence at 25/30 fps without scheduling catch-up draws.
		const uint32_t over = previous_us + carry_us;
		carry_us = !stalled && over < 2U * period ? over - period : 0U;
		start = now;
		intervals = 0;
	}
};
} // namespace RenegadeGameplayFPS

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
