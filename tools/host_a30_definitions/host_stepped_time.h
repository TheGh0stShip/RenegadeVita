#pragma once
#include "systimer.h"
#include <atomic>
#include <cstdint>
#include <cstdlib>

// SysTimeClass counts from the first reading in the process, and that reading is real
// time: static constructors make it before the stepped clock takes over. TwiddlerClass
// seeds the choice between sound variants with this time, so runs with equal frames
// parted at the first footstep. Counting starts again here, at the same value each time.
// Another start is another run, and that one repeats as well.
static bool Host_Start_Stepped_Time(std::atomic<uint32_t> &clock, const char *start)
{
	unsigned long milliseconds = 10000UL;
	if (start != NULL) {
		char *end = NULL;
		milliseconds = strtoul(start, &end, 10);
		if (*start < '0' || *start > '9' || *end != '\0' || milliseconds < 1UL || milliseconds > 1000000000UL)
			return false;
	}
	(void)SystemTime.Get(); // the first reading of all would start it once more
	SystemTime.Reset();
	clock += static_cast<uint32_t>(milliseconds);
	return true;
}
