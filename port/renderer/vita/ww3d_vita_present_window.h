#pragma once

#include <stdint.h>

namespace RenegadeVitaRenderer {

// Vblanks that passed without a new picture, over a fixed number of shown
// frames. With buffers queued ahead, a swap can return early and the next one
// late although the display missed nothing. So the count is the difference of
// the vblank counter over the whole window minus the frames, not a sum over
// single swaps.
struct PresentWindow {
	static constexpr unsigned Length = 120U;

	bool running;
	unsigned first_vcount, last_vcount, frames, max_delta;
	uint64_t swap_us, peak_us;

	// Call after each swap. True when the window is complete; Restart() then
	// begins the next one at the same vblank.
	bool Record(unsigned vcount, uint64_t swap_elapsed_us)
	{
		if (!running) {
			running = true;
			first_vcount = last_vcount = vcount;
			return false;
		}
		const unsigned delta = vcount - last_vcount;
		if (delta > max_delta) max_delta = delta;
		last_vcount = vcount;
		swap_us += swap_elapsed_us;
		if (swap_elapsed_us > peak_us) peak_us = swap_elapsed_us;
		return ++frames >= Length;
	}

	unsigned Vblanks() const { return last_vcount - first_vcount; }
	unsigned Missed() const { return Vblanks() > frames ? Vblanks() - frames : 0U; }

	void Restart()
	{
		first_vcount = last_vcount;
		frames = max_delta = 0U;
		swap_us = peak_us = 0U;
	}
};

} // namespace RenegadeVitaRenderer

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
