// One memory budget for everything that is loaded before it is needed.
//
// Each kind of loading may go on until the memory left reaches its floor. The
// floors rise from top to bottom of the table, so when memory is short the
// last entry stops first and textures of the level stop last. Loading that
// stops here is not lost: the original code loads the rest on first use.
//
// SHADER_SET is a place in the order without a caller yet. SHADOW_TARGETS is
// asked once per level, for rendered shadows only: the light of a vehicle depends
// on the projectors of scenery, so those are made in any case.
// The recorder asks once at start, when only the heap can be measured.
#ifndef RENEGADE_A39_MEMORY_BUDGET_H
#define RENEGADE_A39_MEMORY_BUDGET_H

#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace RenegadeMemoryBudget {

enum User {
	LEVEL_TEXTURES,
	LEVEL_MODELS,        // cinematic presets, their animations, explosions
	SOLDIER_ANIMATIONS,
	STATIC_GEOMETRY,
	FIRST_USE,           // weapons, effects and recorded first uses
	SHADER_SET,
	SOUND_READ_AHEAD,
	SHADOW_TARGETS,
	DEVELOPMENT,         // recorder and other checkpoint-only owners
	USER_COUNT
};

struct Floors {
	const char *name;
	uint32_t graphics_mib;
	uint32_t heap_mib;
};

// Play itself needs both reserves: new textures, meshes and effects on the
// graphics side, objects and sounds in the heap. The heap grew by up to 13 MiB
// within a mission in the console logs.
inline const Floors &Floors_Of(User user)
{
	static const Floors floors[USER_COUNT] = {
		{ "textures", 24U, 32U },
		{ "models", 24U, 32U },
		{ "soldier_animations", 24U, 32U },
		{ "geometry", 28U, 32U },
		{ "first_use", 28U, 40U },
		{ "shaders", 32U, 40U },
		{ "sounds", 0U, 64U },
		{ "shadows", 40U, 40U },
		{ "development", 48U, 64U },
	};
	return floors[user];
}

struct Free {
	bool graphics_known;
	uint64_t graphics;
	uint64_t heap;
};

// The extended memory request of the package is worth 109 MiB of main memory.
// Before vitaGL starts, a title that has it sees about 142 MiB free, one
// without it 33 MiB.
inline bool Extended_Memory_Granted(uint64_t user_free_at_start)
{
	return user_free_at_start >= 100U * 1024U * 1024U;
}

// What the heap can still hand out in any size: the part it has not claimed
// yet and the free end of the claimed part. Free pieces in between may be too
// small, so they do not count.
inline uint64_t Heap_Left(uint64_t limit, uint64_t claimed, uint64_t top)
{
	return (limit > claimed ? limit - claimed : 0U) + top;
}

// A small top chunk can just mean that usable space is split across the
// arena. Reclaim optional data only if total space is also below the reserve.
inline uint64_t Play_Heap_Deficit(uint64_t limit, uint64_t used, uint64_t left)
{
	const uint64_t reserve = static_cast<uint64_t>(Floors_Of(LEVEL_TEXTURES).heap_mib) << 20U;
	const uint64_t unused = limit > used ? limit - used : 0U;
	const uint64_t available = unused > left ? unused : left;
	return available < reserve ? reserve - available : 0U;
}

// Bytes the user may still take. Without a graphics figure only the heap counts.
inline uint64_t Allowance(User user, const Free &free)
{
	const Floors &floors = Floors_Of(user);
	const uint64_t graphics_floor = static_cast<uint64_t>(floors.graphics_mib) << 20U;
	const uint64_t heap_floor = static_cast<uint64_t>(floors.heap_mib) << 20U;
	uint64_t bytes = free.heap > heap_floor ? free.heap - heap_floor : 0U;
	if (free.graphics_known && graphics_floor != 0U) {
		const uint64_t graphics = free.graphics > graphics_floor ?
			free.graphics - graphics_floor : 0U;
		if (graphics < bytes) bytes = graphics;
	}
	return bytes;
}

// Measuring walks every block of the graphics pools. A recent figure answers
// as long as it leaves a clear distance to the floor.
class Meter {
public:
	static const uint64_t MaxAgeUs = 200000U;
	static const uint64_t Margin = 16U * 1024U * 1024U;

	void Begin_Level()
	{
		known_ = false;
		stopped_ = 0U;
		lowest_graphics_ = lowest_heap_ = ~static_cast<uint64_t>(0U);
	}

	template <typename Measure>
	const Free &Update(uint64_t now_us, Measure measure)
	{
		last_ = measure();
		measured_us_ = now_us;
		known_ = true;
		if (last_.graphics_known && last_.graphics < lowest_graphics_) lowest_graphics_ = last_.graphics;
		if (last_.heap < lowest_heap_) lowest_heap_ = last_.heap;
		return last_;
	}

	// How much of limit the user may take now.
	template <typename Measure>
	uint64_t Allow(User user, uint64_t limit, uint64_t now_us, Measure measure)
	{
		if (!known_ || now_us - measured_us_ >= MaxAgeUs || Allowance(user, last_) < Margin)
			Update(now_us, measure);
		const uint64_t bytes = Allowance(user, last_);
		if (bytes == 0U) stopped_ |= 1U << user;
		return bytes < limit ? bytes : limit;
	}

	template <typename Measure>
	bool Stops(User user, uint64_t now_us, Measure measure)
	{
		return Allow(user, 1U, now_us, measure) == 0U;
	}

	uint64_t Lowest_Graphics() const { return known_ ? lowest_graphics_ : 0U; }
	uint64_t Lowest_Heap() const { return known_ ? lowest_heap_ : 0U; }

	// The names of the users that had to stop in this level, or "none".
	const char *Stopped(char *text, size_t size) const
	{
		if (size == 0U) return "";
		size_t used = 0U;
		text[0] = '\0';
		for (unsigned user = 0U; user < USER_COUNT; ++user) {
			if ((stopped_ & (1U << user)) == 0U) continue;
			const int count = snprintf(text + used, size - used, "%s%s", used != 0U ? "+" : "",
				Floors_Of(static_cast<User>(user)).name);
			if (count < 0 || static_cast<size_t>(count) >= size - used) break;
			used += static_cast<size_t>(count);
		}
		return stopped_ != 0U ? text : "none";
	}

private:
	Free last_ = {};
	uint64_t measured_us_ = 0U;
	uint64_t lowest_graphics_ = ~static_cast<uint64_t>(0U);
	uint64_t lowest_heap_ = ~static_cast<uint64_t>(0U);
	uint32_t stopped_ = 0U;
	bool known_ = false;
};

} // namespace RenegadeMemoryBudget

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
