#pragma once

// Platform-free half of the console measurements (console_bench.h): the
// request file, the statistics of a series, the shared time limit and the log
// line. No clocks, threads or files, so the host tests run exactly this code.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace ConsoleBench {

enum Group : unsigned {
	GROUP_THREADS = 1U << 0,
	GROUP_CLOCK = 1U << 1,
	GROUP_SYNC = 1U << 2,
	GROUP_HEAP = 1U << 3,
	GROUP_MEMORY = 1U << 4,
	GROUP_COPY = 1U << 5,
	GROUP_CACHE = 1U << 6,
	GROUP_CODE = 1U << 7,
	GROUP_KERNEL = 1U << 8,
	GROUP_DRAW = 1U << 9,
	GROUP_GPU = 1U << 10,
	GROUP_IO = 1U << 11,
	GROUP_COUNT = 12U,
	GROUP_ALL = (1U << GROUP_COUNT) - 1U
};

inline const char *Group_Name(unsigned index)
{
	static const char *const names[GROUP_COUNT] = {
		"threads", "clock", "sync", "heap", "memory", "copy",
		"cache", "code", "kernel", "draw", "gpu", "io"
	};
	return index < GROUP_COUNT ? names[index] : "";
}

// "RVBN1 all\n" or "RVBN1 clock,sync,draw\n". Unknown or repeated names, an
// empty list or anything after the line end refuse the request.
inline bool Parse_Request(const char *data, size_t bytes, unsigned &groups)
{
	groups = 0U;
	if (data == NULL || bytes < 8U || memcmp(data, "RVBN1 ", 6U) != 0 ||
		data[bytes - 1U] != '\n') return false;
	size_t end = bytes - 1U;
	if (data[end - 1U] == '\r') --end;
	const char *text = data + 6U;
	const size_t length = end - 6U;
	if (length == 3U && memcmp(text, "all", 3U) == 0) {
		groups = GROUP_ALL;
		return true;
	}
	unsigned found = 0U;
	size_t at = 0U;
	for (;;) {
		size_t stop = at;
		while (stop < length && text[stop] != ',') ++stop;
		unsigned index = 0U;
		for (; index < GROUP_COUNT; ++index) {
			const char *name = Group_Name(index);
			if (strlen(name) == stop - at && memcmp(name, text + at, stop - at) == 0) break;
		}
		if (index == GROUP_COUNT || (found & (1U << index)) != 0U) return false;
		found |= 1U << index;
		if (stop == length) break;
		at = stop + 1U;
	}
	groups = found;
	return true;
}

// One shared limit for the whole run and a smaller one per measurement. The
// caller checks before each repetition, so one repetition may overrun it.
class Deadline {
public:
	Deadline() : begin_(0U), limit_(0U) {}
	Deadline(uint64_t now_us, uint64_t limit_us) : begin_(now_us), limit_(limit_us) {}
	bool Expired(uint64_t now_us) const { return now_us - begin_ >= limit_; }
	uint64_t Elapsed(uint64_t now_us) const { return now_us - begin_; }
	uint64_t Left(uint64_t now_us) const { return Expired(now_us) ? 0U : limit_ - (now_us - begin_); }
	// A part of what is left, never more than wanted_us.
	Deadline Part(uint64_t now_us, uint64_t wanted_us) const
	{
		const uint64_t left = Left(now_us);
		return Deadline(now_us, wanted_us < left ? wanted_us : left);
	}
private:
	uint64_t begin_;
	uint64_t limit_;
};

struct Summary {
	unsigned samples;
	uint32_t minimum;
	uint32_t median;
	uint32_t maximum;
};

// Up to CAPACITY samples in nanoseconds per operation.
class Series {
public:
	enum : unsigned { CAPACITY = 64U };
	Series() : count_(0U) {}
	bool Full() const { return count_ == CAPACITY; }
	unsigned Count() const { return count_; }
	void Clear() { count_ = 0U; }

	// elapsed_us covers operations operations.
	void Add(uint64_t elapsed_us, uint32_t operations)
	{
		if (Full() || operations == 0U) return;
		const uint64_t ns = (elapsed_us * 1000U + operations / 2U) / operations;
		samples_[count_++] = ns > 0xFFFFFFFFULL ? 0xFFFFFFFFU : static_cast<uint32_t>(ns);
	}

	// The median of an even number of samples is the lower of the middle two:
	// always a value that was really measured.
	Summary Result() const
	{
		Summary result = {};
		if (count_ == 0U) return result;
		uint32_t sorted[CAPACITY];
		for (unsigned i = 0U; i < count_; ++i) {
			unsigned j = i;
			for (; j > 0U && sorted[j - 1U] > samples_[i]; --j) sorted[j] = sorted[j - 1U];
			sorted[j] = samples_[i];
		}
		result.samples = count_;
		result.minimum = sorted[0];
		result.median = sorted[(count_ - 1U) / 2U];
		result.maximum = sorted[count_ - 1U];
		return result;
	}
private:
	uint32_t samples_[CAPACITY];
	unsigned count_;
};

// name and per are tokens without spaces. bytes is 0 unless one operation
// moves or touches a fixed amount of memory; tools/console_bench_table.py then
// also shows MB/s.
inline int Format_Result(char *line, size_t capacity, const char *name, const char *per,
	uint32_t operations, uint32_t bytes, const Summary &summary)
{
	if (summary.samples == 0U) {
		return snprintf(line, capacity, "A4 bench v1: name=%s unit=ns per=%s skipped=no_sample",
			name, per);
	}
	return snprintf(line, capacity,
		"A4 bench v1: name=%s unit=ns per=%s min=%u median=%u max=%u reps=%u ops=%u bytes=%u",
		name, per, static_cast<unsigned>(summary.minimum), static_cast<unsigned>(summary.median),
		static_cast<unsigned>(summary.maximum), summary.samples,
		static_cast<unsigned>(operations), static_cast<unsigned>(bytes));
}

inline int Format_Skip(char *line, size_t capacity, const char *name, const char *reason, int result)
{
	return snprintf(line, capacity, "A4 bench v1: name=%s skipped=%s rc=%08X", name, reason,
		static_cast<unsigned>(result));
}

} // namespace ConsoleBench

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
