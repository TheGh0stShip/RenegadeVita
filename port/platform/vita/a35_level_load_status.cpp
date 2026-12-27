extern int A30_Vita_Log(const char *format, ...) __attribute__((weak));
#include "a35_level_load_status.h"

#include <atomic>

namespace {
std::atomic<uint32_t> first_failure{A35_LOAD_NO_FAILURE};
static_assert(sizeof(uint32_t) == 4, "load status requires explicit uint32");
}

void A35_Level_Load_Reset_Failure()
{
    first_failure.store(A35_LOAD_NO_FAILURE, std::memory_order_release);
}

void A35_Level_Load_Record_Failure(A35LevelLoadFailure failure)
{
    if (failure == A35_LOAD_NO_FAILURE) return;
    // Every gate is logged; only the first is kept as the load result.
    if (A30_Vita_Log != nullptr) A30_Vita_Log("A3.9 level load: failure recorded code=%u first=%u (before latch update)\n",
        static_cast<unsigned>(failure),
        static_cast<unsigned>(first_failure.load(std::memory_order_acquire)));
    uint32_t expected = A35_LOAD_NO_FAILURE;
    first_failure.compare_exchange_strong(expected, static_cast<uint32_t>(failure),
                                         std::memory_order_release,
                                         std::memory_order_relaxed);
}

A35LevelLoadFailure A35_Level_Load_Get_Failure()
{
    return static_cast<A35LevelLoadFailure>(first_failure.load(std::memory_order_acquire));
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
