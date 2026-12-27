#include "storage_time.h"

#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO

#include <psp2/io/fcntl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>

#include <atomic>

namespace {
std::atomic<SceUID> g_owner(-1);
// Only the owner thread touches it.
RenegadeStorageTime g_total = {};

bool Counted() { return sceKernelGetThreadId() == g_owner.load(std::memory_order_relaxed); }

void Count(uint64_t began_us, int result)
{
	++g_total.reads;
	g_total.us += uint32_t(sceKernelGetProcessTimeWide() - began_us);
	if (result > 0) g_total.bytes += uint32_t(result);
}
}

extern "C" {
decltype(sceIoRead) __real_sceIoRead, __wrap_sceIoRead;
decltype(sceIoPread) __real_sceIoPread, __wrap_sceIoPread;

decltype(sceIoRead(0, nullptr, 0U)) __wrap_sceIoRead(SceUID file, void *data, SceSize size)
{
	if (!Counted()) return __real_sceIoRead(file, data, size);
	const uint64_t began = sceKernelGetProcessTimeWide();
	const auto result = __real_sceIoRead(file, data, size);
	Count(began, int(result));
	return result;
}

decltype(sceIoPread(0, nullptr, 0U, 0)) __wrap_sceIoPread(SceUID file, void *data, SceSize size, SceOff offset)
{
	if (!Counted()) return __real_sceIoPread(file, data, size, offset);
	const uint64_t began = sceKernelGetProcessTimeWide();
	const auto result = __real_sceIoPread(file, data, size, offset);
	Count(began, int(result));
	return result;
}
}

void Storage_Time_Start() { g_owner.store(sceKernelGetThreadId(), std::memory_order_relaxed); }

RenegadeStorageTime Storage_Time_Total() { return g_total; }

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
