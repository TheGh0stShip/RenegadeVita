#pragma once
// The clock by which the path finder ends its share of a frame. The original
// stops after 5 ms of real time, so how far a path gets depends on how busy the
// machine is. A host program that steps the simulation in equal frames may define
// Renegade_Host_Path_Clock and count readings instead: then equal runs find equal
// paths in equal frames. The console always reads its real clock.
#include "win32_compat.h"

#if !defined(__vita__)
// Nanoseconds. Returns 0 to leave the real clock in use.
extern "C" int Renegade_Host_Path_Clock(LARGE_INTEGER *counter) __attribute__((weak));
#endif

static inline void Renegade_Path_Clock(LARGE_INTEGER *counter)
{
#if !defined(__vita__)
	if (Renegade_Host_Path_Clock != nullptr && Renegade_Host_Path_Clock(counter)) return;
#endif
	QueryPerformanceCounter(counter);
}
