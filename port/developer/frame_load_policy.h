#pragma once

// Arithmetic of the frame load line (frame_load.h). Times are microseconds of
// one monotonic clock. No system calls, so the host tests run this code.
//
// GPU time of a scene: from the end of its submission to the end of its
// fragment job. Scenes run one after the other, so a scene that was handed over
// while the previous one was still being drawn starts when that one ends. A
// scene also cannot start before the display has given its buffer back; that
// wait belongs to the display and is not counted. The vertex job is inside this
// time, together with the gap between the two jobs, so the value is an upper
// limit of the work and never hides any.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace FrameLoad {

// A gap of more than STALL_US between two presents is loading, a dialog or a
// stop, not a frame: counted by itself, outside of the averages.
enum : uint32_t { VBLANK_US = 16667U, WINDOW_FRAMES = 120U, STALL_US = 200000U };

inline uint64_t Later(uint64_t a, uint64_t b) { return a > b ? a : b; }

struct SceneTimes {
	uint64_t submitted;
	uint64_t released;		// display buffer free again; 0 when not limited
	uint64_t vertex_end;
	uint64_t fragment_end;
};

// previous_end is the fragment end of the scene before; updated to this one's.
inline uint32_t Scene_Gpu_Us(const SceneTimes &scene, uint64_t &previous_end)
{
	const uint64_t start = Later(Later(scene.submitted, scene.released), previous_end);
	const uint64_t busy = scene.fragment_end > start ? scene.fragment_end - start : 0U;
	previous_end = Later(previous_end, scene.fragment_end);
	return busy > 0xFFFFFFFFULL ? 0xFFFFFFFFU : static_cast<uint32_t>(busy);
}

struct Frame {
	uint32_t interval;		// from present to present
	uint32_t wait;			// blocked at the display queue, inside the interval
	uint32_t vblanks;		// since the previous present
	uint32_t gpu;			// all scenes of the frame
	uint32_t scenes;
	bool gpu_known;			// false when a scene could not be timed
	uint32_t shown_early;	// fragment end after the vblank that showed it
	uint32_t gpu_queued;	// longest GPU time of this frame and the two before it
};

enum MissCause { MISS_NONE, MISS_CPU, MISS_GPU, MISS_BOTH, MISS_OTHER };

// Which side alone would have missed the vblank. OTHER: neither took longer
// than a vblank by itself, for example CPU work followed by GPU work that
// together were too long, or a frame that carried on from a late one.
inline MissCause Cause(const Frame &frame)
{
	if (frame.vblanks <= 1U) return MISS_NONE;
	const uint32_t cpu = frame.interval > frame.wait ? frame.interval - frame.wait : 0U;
	const bool cpu_long = cpu > VBLANK_US;
	const bool gpu_long = frame.gpu_queued > VBLANK_US;
	if (cpu_long) return gpu_long ? MISS_BOTH : MISS_CPU;
	return gpu_long ? MISS_GPU : MISS_OTHER;
}

struct Total {
	uint64_t sum;
	uint32_t maximum;
	uint32_t count;
	void Add(uint32_t value)
	{
		sum += value;
		if (value > maximum) maximum = value;
		++count;
	}
	uint32_t Average() const { return count != 0U ? static_cast<uint32_t>(sum / count) : 0U; }
};

struct Window {
	Total cpu, wait, gpu;
	uint32_t frames;
	uint32_t scenes;
	uint32_t missed;		// vblanks beyond one per frame
	uint32_t most_vblanks;
	uint32_t cause[MISS_OTHER + 1U];	// frames, by Cause
	uint32_t early_frames;
	uint32_t early_max;
	Total stall;

	void Reset() { memset(this, 0, sizeof(*this)); }

	void Add(const Frame &frame)
	{
		++frames;
		scenes += frame.scenes;
		if (frame.interval > STALL_US) {
			stall.Add(frame.interval);
			return;
		}
		cpu.Add(frame.interval > frame.wait ? frame.interval - frame.wait : 0U);
		wait.Add(frame.wait);
		if (frame.gpu_known) gpu.Add(frame.gpu);
		if (frame.vblanks > 1U) missed += frame.vblanks - 1U;
		if (frame.vblanks > most_vblanks) most_vblanks = frame.vblanks;
		++cause[Cause(frame)];
		if (frame.shown_early != 0U) {
			++early_frames;
			if (frame.shown_early > early_max) early_max = frame.shown_early;
		}
	}
};

// "RVFL1 0\n" or "RVFL1 1\n"; "RVDQ1 0\n" or "RVDQ1 1\n".
inline bool Parse_Switch(const char *data, size_t bytes, const char *head, bool &value)
{
	if (data == NULL || bytes != 8U || memcmp(data, head, 5U) != 0 || data[5] != ' ' ||
		(data[6] != '0' && data[6] != '1') || data[7] != '\n') return false;
	value = data[6] == '1';
	return true;
}

} // namespace FrameLoad

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
