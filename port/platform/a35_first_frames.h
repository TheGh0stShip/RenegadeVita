#pragma once

#include <cstdint>

// The first frames of a mission carry what no later one has: its scripts start,
// the automatic save is written, the first view builds its buffers and textures
// and the first sounds are read. They run while the loading picture stands. The
// second one takes the step it always took after so long a first one: what the
// scripts start in it, a film for instance, is read here too. Any further one
// takes the step of a very fast computer, so the film, the speech and the enemies
// are where they always were when the picture goes.
class A35FirstFrames {
public:
	enum : int { STEP_MS = 5, MOST_STEP_MS = 200 };
	enum : unsigned { MOST_FRAMES = 6, CALM_US = 50000, MOST_US = 1500000 };

	struct Report {
		unsigned frames;
		uint32_t frame_us[MOST_FRAMES];
		uint32_t elapsed_us;
		bool calm;
	};

	// frame() runs one frame unseen and returns false if play has to go on
	// without a further one. picture() shows the loading picture: only a shown
	// picture gives the renderer its next buffers.
	template <typename Now, typename Frame, typename Picture>
	Report Run(Now now_us, Frame frame, Picture picture)
	{
		Report report = {};
		const uint64_t begin_us = now_us();
		holds_clock_ = true;
		while (report.frames < MOST_FRAMES && report.elapsed_us < MOST_US && !report.calm) {
			step_ms_ = STEP_MS;
			if (report.frames == 1U && report.frame_us[0] > MOST_STEP_MS * 1000U) step_ms_ = MOST_STEP_MS;
			else if (report.frames == 1U) step_ms_ = static_cast<int>(report.frame_us[0] / 1000U);
			const uint64_t frame_begin_us = now_us();
			const bool more = frame();
			const uint32_t frame_us = static_cast<uint32_t>(now_us() - frame_begin_us);
			report.frame_us[report.frames++] = frame_us;
			const bool shown = more && picture();
			report.elapsed_us = static_cast<uint32_t>(now_us() - begin_us);
			if (!shown) break;
			report.calm = frame_us <= CALM_US;
		}
		holds_clock_ = false;
		return report;
	}

	bool Holds_Clock() const { return holds_clock_; }

	// Where the step of the game's clock begins that ends at ticks. The loading
	// picture moves the same clock and gets a step of nothing.
	int Last_Ticks(int ticks)
	{
		const int step_ms = step_ms_;
		step_ms_ = 0;
		return ticks - step_ms;
	}

private:
	bool holds_clock_ = false;
	int step_ms_ = 0;
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
