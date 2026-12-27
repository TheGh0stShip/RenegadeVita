#ifndef RENEGADE_VITA_MENU_PACE_H
#define RENEGADE_VITA_MENU_PACE_H

#include <stdint.h>

// The wait at the end of a loop that draws menus. Showing a picture already
// waits for the display, so a second, fixed wait after it halves the rate. A
// turn that showed nothing, or a display that is told not to wait, still needs
// one: these loops count their turns and must not run faster than a frame.
class RenegadeVitaMenuPace {
public:
	static const uint32_t FRAME_US = 16667U;
	// Pictures that the display can take before it makes a turn wait. A display
	// that takes more is not waiting, whatever the reason, so the turn does.
	static const uint32_t QUEUED_US = 4U * FRAME_US;

	RenegadeVitaMenuPace(uint64_t now_us, uint32_t shown_frames) :
		Turn_Start(now_us), Schedule(now_us), Shown_Frames(shown_frames) {}

	// Microseconds this turn still has to wait. The next turn starts after them.
	uint32_t Remaining(uint64_t now_us, uint32_t shown_frames, bool display_waits)
	{
		const bool paced = shown_frames != Shown_Frames && display_waits;
		const uint64_t spent = now_us > Turn_Start ? now_us - Turn_Start : 0U;
		uint32_t wait = paced || spent >= FRAME_US ? 0U : FRAME_US - uint32_t(spent);
		Schedule += FRAME_US;
		if (!paced || Schedule < now_us) Schedule = now_us + wait;
		else if (Schedule - now_us > QUEUED_US) wait = uint32_t(Schedule - now_us - QUEUED_US);
		Shown_Frames = shown_frames;
		Turn_Start = now_us + wait;
		return wait;
	}

private:
	uint64_t Turn_Start;
	uint64_t Schedule;	// one frame for each shown turn, never in the past
	uint32_t Shown_Frames;
};

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
