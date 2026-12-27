#pragma once

// Development diagnostic: how long the game thread waits for the storage.
// CMakeLists.txt routes sceIoRead and sceIoPread through storage_time.cpp in
// development builds only (linker option --wrap), so every physical read is
// counted once, also those inside the C library. Reads of other threads are
// not counted. Release packages call the system directly and report zeros.
#include "renegade_vita_loading_pace.h"

#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO
// Once, on the game thread.
void Storage_Time_Start();
// On the game thread.
RenegadeStorageTime Storage_Time_Total();
#else
inline void Storage_Time_Start() {}
inline RenegadeStorageTime Storage_Time_Total() { return RenegadeStorageTime(); }
#endif
