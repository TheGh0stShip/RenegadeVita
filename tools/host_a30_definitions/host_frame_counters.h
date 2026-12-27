#pragma once

// Counts a window of frames of the host engine: for valgrind (callgrind or
// cachegrind started with --instr-atstart=no or --instr-at-start=no), and with
// the processor's own counters where Linux lets a process read them.

#include <stdio.h>
#include <string.h>
#if defined(__has_include)
#if __has_include(<valgrind/callgrind.h>) && __has_include(<valgrind/cachegrind.h>)
#include <valgrind/callgrind.h>
#include <valgrind/cachegrind.h>
#define RENEGADE_HOST_VALGRIND_REQUESTS 1
#endif
#endif
#if defined(__linux__)
#include <linux/perf_event.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif

#if defined(__linux__)
constexpr unsigned long long Host_Cache_Read_Miss(unsigned cache)
{
	return cache | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16);
}
#endif

class HostFrameCounters
{
public:
	void Start()
	{
#if defined(__linux__)
		for (unsigned i = 0; i < Count; ++i) {
			perf_event_attr attributes;
			memset(&attributes, 0, sizeof(attributes));
			attributes.size = sizeof(attributes);
			attributes.type = Events[i].type;
			attributes.config = Events[i].config;
			attributes.exclude_kernel = 1;
			attributes.exclude_hv = 1;
			files[i] = int(syscall(SYS_perf_event_open, &attributes, 0, -1, -1, 0));
		}
#endif
#if RENEGADE_HOST_VALGRIND_REQUESTS
		CALLGRIND_START_INSTRUMENTATION;
		CACHEGRIND_START_INSTRUMENTATION;
#endif
	}

	void Stop(unsigned frames)
	{
#if RENEGADE_HOST_VALGRIND_REQUESTS
		CALLGRIND_STOP_INSTRUMENTATION;
		CACHEGRIND_STOP_INSTRUMENTATION;
#endif
#if defined(__linux__)
		for (unsigned i = 0; i < Count; ++i) {
			unsigned long long value = 0;
			const bool good = files[i] >= 0 && read(files[i], &value, sizeof(value)) == sizeof(value);
			if (files[i] >= 0) close(files[i]);
			if (good) printf("a31.frame_counter %s per_frame=%.1f frames=%u\n", Events[i].name, double(value) / frames, frames);
		}
#endif
	}

private:
#if defined(__linux__)
	struct Event { const char *name; unsigned type; unsigned long long config; };
	static constexpr unsigned Count = 5U;
	static constexpr Event Events[Count] = {
		{"instructions", PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS},
		{"cycles", PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES},
		{"branch_misses", PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES},
		{"instruction_cache_misses", PERF_TYPE_HW_CACHE, Host_Cache_Read_Miss(PERF_COUNT_HW_CACHE_L1I)},
		{"instruction_page_misses", PERF_TYPE_HW_CACHE, Host_Cache_Read_Miss(PERF_COUNT_HW_CACHE_ITLB)}};
	int files[Count];
#endif
};
