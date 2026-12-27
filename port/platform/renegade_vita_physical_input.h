#pragma once

// Development builds only: tells from the runtime log whether somebody is
// using the real controller, separately from any input the title generates
// for itself. The sample must be the one the system returned, before a
// recorded route, the development channel or a pad source is merged into it.
#include <stdint.h>

namespace RenegadeVitaPhysicalInput {

// Well beyond the resting noise of a worn stick (126..139 seen on hardware).
static const int kStickTravel = 48;
static const uint64_t kReportUs = 10000000U;

struct Sample {
	uint32_t buttons;
	uint8_t lx, ly, rx, ry;
	bool front_touch;
};

struct State {
	bool started = false;
	uint32_t uses = 0U;		// separate presses, touches or stick movements
	bool held = false;
	uint64_t next_report = 0U;
};

enum Report { REPORT_NONE, REPORT_WATCH, REPORT_USED };

inline bool In_Use(const Sample &sample)
{
	const uint8_t sticks[] = {sample.lx, sample.ly, sample.rx, sample.ry};
	for (const uint8_t stick : sticks) {
		if (stick > 128 + kStickTravel || stick < 128 - kStickTravel) return true;
	}
	return sample.buttons != 0U || sample.front_touch;
}

// Reports the first use at once, then the state every ten seconds, so the
// end of a long log always shows it.
inline Report Observe(State &state, const Sample &sample, uint64_t now_us)
{
	const bool in_use = In_Use(sample);
	const bool first = in_use && state.uses == 0U;
	if (in_use && !state.held) ++state.uses;
	state.held = in_use;
	if (!first && state.started && state.next_report > now_us) return REPORT_NONE;
	state.started = true;
	state.next_report = now_us + kReportUs;
	return in_use ? REPORT_USED : REPORT_WATCH;
}

} // namespace RenegadeVitaPhysicalInput

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
