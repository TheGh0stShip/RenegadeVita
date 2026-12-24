#pragma once
#include <stdint.h>

// Development-only intervals. Overlap is correlation, never a cause code.
enum class RenegadeIO { Read, Positional, Worker, Stream, Write, Sync, Flight };
constexpr char RenegadeIOLaneLayout[] = "I2zsWIRf_sgTpTe";
constexpr unsigned RenegadeIOLanes = unsigned(RenegadeIO::Flight) - unsigned(RenegadeIO::Worker) + 1U;
class RenegadeSeekActivity {
	uint32_t start;
	bool active;
public:
	RenegadeSeekActivity();
	~RenegadeSeekActivity();
};
class RenegadeIOActivity {
	RenegadeIO kind;
	uint32_t start, requested, snapshot[RenegadeIOLanes];
public:
	explicit RenegadeIOActivity(RenegadeIO op, uint32_t bytes = 0);
	~RenegadeIOActivity();
	RenegadeIOActivity(const RenegadeIOActivity &) = delete;
	RenegadeIOActivity &operator=(const RenegadeIOActivity &) = delete;
};
