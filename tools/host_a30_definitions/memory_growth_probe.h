// Live heap over restarts and sessions in one process.
//   A31_HOST_RESTARTS=N      number of mission restarts (CAMPAIGN_RESTART)
//   A31_HOST_RESTART_GAP=N   frames between them, 60 by default
//   A31_HOST_SESSION_MAPS=A.mix,B.mix  one complete session per entry
//   A31_HOST_HEAP_EVERY=N    a report every N frames of play, in any mode
//   A31_HOST_HEAP_PROFILE=1  the largest live allocations at every report
// Freed memory is not counted, so growth between equal points is retained.
#ifndef RENEGADE_MEMORY_GROWTH_PROBE_H
#define RENEGADE_MEMORY_GROWTH_PROBE_H

#include <cstdio>
#include <cstdlib>
#include <malloc.h>
#include <string>

// Present in a build with the address sanitizer only.
extern "C" size_t __sanitizer_get_current_allocated_bytes() __attribute__((weak));
extern "C" void __sanitizer_print_memory_profile(size_t, size_t) __attribute__((weak));

struct MemoryGrowthProbe
{
	static unsigned Setting(const char *name, unsigned fallback)
	{
		const char *text = getenv(name);
		return text ? unsigned(strtoul(text, nullptr, 10)) : fallback;
	}
	static unsigned Restarts() { return Setting("A31_HOST_RESTARTS", 1U); }
	static unsigned Gap() { return Setting("A31_HOST_RESTART_GAP", 60U); }
	static unsigned Frames() { return 60U + Restarts() * Gap(); }
	// The first restart is at frame 59, as before.
	static bool Due(unsigned frame)
	{
		return frame >= 59U && (frame - 59U) % Gap() == 0U && (frame - 59U) / Gap() < Restarts();
	}
	static unsigned Sessions()
	{
		const char *maps = getenv("A31_HOST_SESSION_MAPS");
		if (!maps) return 2U;
		unsigned count = 1U;
		for (; *maps; ++maps) count += *maps == ',';
		return count;
	}
	static const char *Map(unsigned session, const char *fallback)
	{
		const char *maps = getenv("A31_HOST_SESSION_MAPS");
		if (!maps) return fallback;
		static std::string name;
		const std::string all(maps);
		size_t begin = 0;
		while (--session && begin != std::string::npos) {
			begin = all.find(',', begin);
			if (begin != std::string::npos) ++begin;
		}
		if (begin == std::string::npos) return fallback;
		name = all.substr(begin, all.find(',', begin) - begin);
		return name.c_str();
	}
	static void In_Play(unsigned session, unsigned frame)
	{
		static const unsigned every = Setting("A31_HOST_HEAP_EVERY", 0U);
		if (every && frame && frame % every == 0U) Report("play", session, frame);
	}
	// Without the sanitizer the C library's own count, over all its arenas.
	static size_t Live()
	{
		if (__sanitizer_get_current_allocated_bytes) return __sanitizer_get_current_allocated_bytes();
		const struct mallinfo2 heap = mallinfo2();
		return heap.uordblks + heap.hblkhd;
	}
	// The highest value since the last call, looked at once a second of play.
	static size_t &Highest() { static size_t most = 0; return most; }
	static void Watch(unsigned frame, unsigned every)
	{
		if (every && frame % every == 0U) { const size_t now = Live(); if (now > Highest()) Highest() = now; }
	}
	static void Report_Highest(unsigned session)
	{
		printf("a31.heap point=highest session=%u frame=0 live_bytes=%zu\n", session, Highest());
		Highest() = 0;
	}
	static void Report(const char *point, unsigned session, unsigned frame)
	{
		printf("a31.heap point=%s session=%u frame=%u live_bytes=%zu\n", point, session, frame, Live());
		fflush(stdout);
		if (Setting("A31_HOST_HEAP_PROFILE", 0U) && __sanitizer_print_memory_profile) {
			fprintf(stderr, "a31.heap_profile point=%s session=%u frame=%u\n", point, session, frame);
			__sanitizer_print_memory_profile(98, 600);
		}
	}
};

#endif
