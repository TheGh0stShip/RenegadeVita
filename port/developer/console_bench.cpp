#include "console_bench.h"

#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO

#include "a30_vita_runtime.h"
#include "console_bench_kernels.h"
#include "console_bench_policy.h"
#include "frame_load.h"
#include "systimer.h"
#include "ww3d_vita_renderer.h"

#include <psp2/display.h>
#include <psp2/gxm.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/dmac.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/rtc.h>
#include <vitaGL.h>

#include <atomic>
#include <malloc.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdlib.h>
#include <time.h>

extern "C" {
void vglRenegadeInvalidateVertexAttributes(void);
// Read-only views of the pinned vitaGL for the direct draws.
extern SceGxmContext *gxm_context;
extern SceGxmVertexProgram *ffp_vertex_program_patched;
extern SceGxmFragmentProgram *ffp_fragment_program_patched;
// Code to run through, below. Each page (4 KB) has 126 lines that add and jump
// to the next line. Lines counts pages; Pages touches one line per page.
unsigned Console_Bench_Walk_Lines(unsigned pages, unsigned value);
unsigned Console_Bench_Walk_Pages(unsigned pages, unsigned value);
}

#if defined(__arm__)
__asm__(R"(
	.pushsection .text.console_bench_walk, "ax", %progbits
	.arm
	.balign 4096
	.global Console_Bench_Walk_Lines
	.type Console_Bench_Walk_Lines, %function
	.global Console_Bench_Walk_Pages
	.type Console_Bench_Walk_Pages, %function
	.set console_bench_page, 0
Console_Bench_Walk_Lines:
	.rept 64
	cmp r0, #0
	moveq r0, r1
	bxeq lr
	sub r0, r0, #1
	b . + 48
	nop
	nop
	nop
	.if console_bench_page == 0
Console_Bench_Walk_Pages:
	.endif
	.set console_bench_page, console_bench_page + 1
	cmp r0, #0
	moveq r0, r1
	bxeq lr
	sub r0, r0, #1
	add r1, r1, #1
	b . + 4076
	nop
	nop
	.rept 126
	add r1, r1, #1
	b . + 28
	nop
	nop
	nop
	nop
	nop
	nop
	.endr
	.endr
	mov r0, r1
	bx lr
	.rept 6
	nop
	.endr
	mov r0, r1
	bx lr
	.size Console_Bench_Walk_Lines, . - Console_Bench_Walk_Lines
	.popsection
)");
#endif

namespace {

using namespace ConsoleBench;

const char *const kRequest = "ux0:data/renegade/user/config/dev-bench-v1.txt";
const char *const kScratchFile = "ux0:data/renegade/user/dev-bench-v1.tmp";
enum : uint64_t { TOTAL_US = 20000000U, EACH_US = 60000U, SAMPLE_US = 100U };

Deadline g_deadline;
unsigned g_results = 0U;
unsigned g_skipped = 0U;

inline uint64_t Now() { return sceKernelGetProcessTimeWide(); }
inline void Keep(const void *value) { __asm__ volatile("" : : "r"(value) : "memory"); }
inline void Keep_Value(uint32_t value) { __asm__ volatile("" : : "r"(value)); }

void Result(const char *name, const char *per, uint32_t operations, uint32_t bytes,
	const Series &series)
{
	char line[256];
	Format_Result(line, sizeof(line), name, per, operations, bytes, series.Result());
	A30_Vita_Log("%s\n", line);
	if (series.Count() != 0U) ++g_results;
	else ++g_skipped;
}

void Skip(const char *name, const char *reason, int result = 0)
{
	char line[200];
	Format_Skip(line, sizeof(line), name, reason, result);
	A30_Vita_Log("%s\n", line);
	++g_skipped;
}

// One call of body is `operations` operations. Short bodies are repeated until
// a sample is long enough for the 1 us clock.
template<class Body>
void Measure(const char *name, const char *per, uint32_t operations, uint32_t bytes,
	Body body, unsigned repetitions = 24U, uint64_t limit_us = EACH_US)
{
	if (g_deadline.Expired(Now())) { Skip(name, "time_limit"); return; }
	const Deadline part = g_deadline.Part(Now(), limit_us);
	uint32_t inner = 1U;
	for (;;) {	// also the warm-up
		const uint64_t begin = Now();
		for (uint32_t i = 0U; i < inner; ++i) body();
		if (Now() - begin >= SAMPLE_US || inner >= 65536U || part.Expired(Now())) break;
		inner *= 4U;
	}
	Series series;
	while (series.Count() < repetitions && !series.Full()) {
		const uint64_t begin = Now();
		for (uint32_t i = 0U; i < inner; ++i) body();
		const uint64_t end = Now();
		series.Add(end - begin, operations * inner);
		if (part.Expired(end)) break;
	}
	Result(name, per, operations * inner, bytes, series);
}

// Clocks ------------------------------------------------------------------

void Bench_Clock()
{
	uint32_t sink = 0U;
	Measure("clock.process_wide", "call", 1U, 0U, [&] { sink += static_cast<uint32_t>(sceKernelGetProcessTimeWide()); });
	Measure("clock.process_low", "call", 1U, 0U, [&] { sink += sceKernelGetProcessTimeLow(); });
	Measure("clock.system_wide", "call", 1U, 0U, [&] { sink += static_cast<uint32_t>(sceKernelGetSystemTimeWide()); });
	Measure("clock.rtc_tick", "call", 1U, 0U, [&] { SceRtcTick tick; sceRtcGetCurrentTick(&tick); sink += static_cast<uint32_t>(tick.tick); });
	Measure("clock.gettime_monotonic", "call", 1U, 0U, [&] { timespec time; clock_gettime(CLOCK_MONOTONIC, &time); sink += static_cast<uint32_t>(time.tv_nsec); });
	Measure("clock.timegettime", "call", 1U, 0U, [&] { sink += TIMEGETTIME(); });
	Measure("clock.vcount", "call", 1U, 0U, [&] { sink += static_cast<uint32_t>(sceDisplayGetVcount()); });
	Measure("clock.thread_id", "call", 1U, 0U, [&] { sink += static_cast<uint32_t>(sceKernelGetThreadId()); });
	SceKernelThreadInfo info;
	const SceUID self = sceKernelGetThreadId();
	Measure("clock.thread_info", "call", 1U, 0U, [&] { info.size = sizeof(info); sink += static_cast<uint32_t>(sceKernelGetThreadInfo(self, &info)); });
	SceKernelSystemInfo system;
	Measure("clock.system_info", "call", 1U, 0U, [&] { system.size = sizeof(system); sink += static_cast<uint32_t>(sceKernelGetSystemInfo(&system)); });
	Keep_Value(sink);
	// What one unit of runClocks is: the thread is busy for 20 ms.
	info.size = sizeof(info);
	if (sceKernelGetThreadInfo(self, &info) >= 0) {
		const uint64_t run = info.runClocks;
		const uint64_t begin = Now();
		while (Now() - begin < 20000U) {}
		const uint64_t wall = Now() - begin;
		info.size = sizeof(info);
		if (sceKernelGetThreadInfo(self, &info) >= 0) {
			A30_Vita_Log("A4 bench v1: note=run_clocks busy_us=%llu clocks=%llu\n",
				static_cast<unsigned long long>(wall),
				static_cast<unsigned long long>(info.runClocks - run));
		}
	}
}

// Hand-over between threads -------------------------------------------------

enum : unsigned { ROUNDS = 100U };
enum SyncKind { SYNC_SEMAPHORE, SYNC_EVENT, SYNC_LIGHT_COND, SYNC_PTHREAD_COND, SYNC_SPIN };

struct SyncJob {
	SyncKind kind;
	unsigned samples;
	SceUID semaphore[2];
	SceUID event;
	SceKernelLwMutexWork mutex;
	SceKernelLwCondWork condition;
	pthread_mutex_t posix_mutex;
	pthread_cond_t posix_condition;
	std::atomic<unsigned> turn;
	std::atomic<bool> failed;
	Series series;
};

// Give wakes the other side, Take waits until it is this side's turn.
void Give(SyncJob &job, unsigned other)
{
	switch (job.kind) {
	case SYNC_SEMAPHORE: sceKernelSignalSema(job.semaphore[other], 1); break;
	case SYNC_EVENT: sceKernelSetEventFlag(job.event, 1U << other); break;
	case SYNC_LIGHT_COND:
		sceKernelLockLwMutex(&job.mutex, 1, NULL);
		job.turn.store(other, std::memory_order_relaxed);
		sceKernelSignalLwCond(&job.condition);
		sceKernelUnlockLwMutex(&job.mutex, 1);
		break;
	case SYNC_PTHREAD_COND:
		pthread_mutex_lock(&job.posix_mutex);
		job.turn.store(other, std::memory_order_relaxed);
		pthread_cond_signal(&job.posix_condition);
		pthread_mutex_unlock(&job.posix_mutex);
		break;
	case SYNC_SPIN: job.turn.store(other, std::memory_order_release); break;
	}
}

void Take(SyncJob &job, unsigned side)
{
	SceUInt timeout = 200000U;
	switch (job.kind) {
	case SYNC_SEMAPHORE:
		if (sceKernelWaitSema(job.semaphore[side], 1, &timeout) < 0) job.failed = true;
		break;
	case SYNC_EVENT: {
		unsigned int bits = 0U;
		if (sceKernelWaitEventFlag(job.event, 1U << side,
			SCE_EVENT_WAITOR | SCE_EVENT_WAITCLEAR_PAT, &bits, &timeout) < 0) job.failed = true;
		break;
	}
	case SYNC_LIGHT_COND:
		sceKernelLockLwMutex(&job.mutex, 1, NULL);
		while (job.turn.load(std::memory_order_relaxed) != side && !job.failed)
			if (sceKernelWaitLwCond(&job.condition, &timeout) < 0) job.failed = true;
		sceKernelUnlockLwMutex(&job.mutex, 1);
		break;
	case SYNC_PTHREAD_COND: {
		timespec until;
		clock_gettime(CLOCK_REALTIME, &until);
		until.tv_sec += 1;
		pthread_mutex_lock(&job.posix_mutex);
		while (job.turn.load(std::memory_order_relaxed) != side && !job.failed)
			if (pthread_cond_timedwait(&job.posix_condition, &job.posix_mutex, &until) != 0) job.failed = true;
		pthread_mutex_unlock(&job.posix_mutex);
		break;
	}
	case SYNC_SPIN: {
		const uint64_t begin = Now();
		for (unsigned spins = 1U; job.turn.load(std::memory_order_acquire) != side; ++spins) {
			if ((spins & 1023U) != 0U) continue;
			if (Now() - begin > 200000U) job.failed = true;
			if (job.failed) break;
		}
		break;
	}
	}
}

int Sync_Thread(SceSize, void *argument)
{
	struct Argument { SyncJob *job; unsigned side; };
	const Argument &a = *static_cast<const Argument *>(argument);
	SyncJob &job = *a.job;
	for (unsigned sample = 0U; sample < job.samples + 1U && !job.failed; ++sample) {
		const uint64_t begin = Now();
		for (unsigned round = 0U; round < ROUNDS && !job.failed; ++round) {
			if (a.side != 0U) Take(job, 1U);
			Give(job, 1U - a.side);
			if (a.side == 0U) Take(job, 0U);
		}
		// Two hand-overs per round. The first sample is the warm-up.
		if (a.side == 0U && sample != 0U && !job.failed) job.series.Add(Now() - begin, ROUNDS * 2U);
	}
	return 0;
}

void Bench_Pair(const char *name, SyncKind kind, int first_mask, int second_mask)
{
	if (g_deadline.Expired(Now())) { Skip(name, "time_limit"); return; }
	SyncJob job;
	job.kind = kind;
	job.samples = 12U;
	job.turn = 0U;
	job.failed = false;
	job.semaphore[0] = sceKernelCreateSema("BenchA", 0, 0, 2, NULL);
	job.semaphore[1] = sceKernelCreateSema("BenchB", 0, 0, 2, NULL);
	job.event = sceKernelCreateEventFlag("BenchE", SCE_EVENT_WAITMULTIPLE, 0U, NULL);
	const bool light = sceKernelCreateLwMutex(&job.mutex, "BenchM", 0, 0, NULL) >= 0 &&
		sceKernelCreateLwCond(&job.condition, "BenchC", 0, &job.mutex, NULL) >= 0;
	pthread_mutex_init(&job.posix_mutex, NULL);
	pthread_cond_init(&job.posix_condition, NULL);
	struct Argument { SyncJob *job; unsigned side; } arguments[2] = {{&job, 0U}, {&job, 1U}};
	SceUID threads[2] = {-1, -1};
	const int masks[2] = {first_mask, second_mask};
	int result = job.semaphore[0] < 0 || job.semaphore[1] < 0 || job.event < 0 || !light ? -1 : 0;
	for (unsigned side = 0U; side < 2U && result >= 0; ++side) {
		threads[side] = sceKernelCreateThread("RenegadeBenchPair", Sync_Thread, 0x10000100,
			0x4000, 0, masks[side], NULL);
		if (threads[side] < 0) result = threads[side];
	}
	for (unsigned side = 0U; side < 2U && result >= 0; ++side) {
		result = sceKernelStartThread(threads[side], sizeof(arguments[side]), &arguments[side]);
		if (result < 0) job.failed = true;
	}
	for (unsigned side = 0U; side < 2U; ++side) {
		if (threads[side] < 0) continue;
		// Every wait inside ends by itself; the job must outlive the threads.
		sceKernelWaitThreadEnd(threads[side], NULL, NULL);
		sceKernelDeleteThread(threads[side]);
	}
	if (light) {
		sceKernelDeleteLwCond(&job.condition);
		sceKernelDeleteLwMutex(&job.mutex);
	}
	pthread_cond_destroy(&job.posix_condition);
	pthread_mutex_destroy(&job.posix_mutex);
	if (job.event >= 0) sceKernelDeleteEventFlag(job.event);
	for (SceUID semaphore : job.semaphore) if (semaphore >= 0) sceKernelDeleteSema(semaphore);
	if (result < 0) Skip(name, "thread_setup", result);
	else if (job.failed) Skip(name, "no_answer");
	else Result(name, "hand_over", ROUNDS * 2U, 0U, job.series);
}

// Measure unlock to lock return. The owner must hold the mutex before
// the waiter tries it, and must not take it back until the waiter is done.
struct MutexJob {
	SceUID mutex, held, ready, done;
	std::atomic<uint64_t> unlocked;
	Series series;
	std::atomic<bool> failed;
};

bool Mutex_Wait(MutexJob &job, SceUID semaphore)
{
	SceUInt timeout = 200000U;
	if (sceKernelWaitSema(semaphore, 1, &timeout) >= 0) return true;
	job.failed = true;
	return false;
}

int Mutex_Thread(SceSize, void *argument)
{
	MutexJob &job = **static_cast<MutexJob **>(argument);
	for (unsigned i = 0U; i < 48U; ++i) {
		if (!Mutex_Wait(job, job.held)) return 0;
		SceUInt timeout = 200000U;
		if (sceKernelSignalSema(job.ready, 1) < 0) { job.failed = true; return 0; }
		if (sceKernelLockMutex(job.mutex, 1, &timeout) < 0) { job.failed = true; return 0; }
		const uint64_t now = Now();
		job.series.Add(now - job.unlocked.load(), 1U);
		if (sceKernelUnlockMutex(job.mutex, 1) < 0 || sceKernelSignalSema(job.done, 1) < 0) {
			job.failed = true;
			return 0;
		}
	}
	return 0;
}

int Mutex_Owner(SceSize, void *argument)
{
	MutexJob &job = **static_cast<MutexJob **>(argument);
	for (unsigned i = 0U; i < 48U && !job.failed; ++i) {
		SceUInt timeout = 200000U;
		if (sceKernelLockMutex(job.mutex, 1, &timeout) < 0) { job.failed = true; return 0; }
		if (sceKernelSignalSema(job.held, 1) < 0 || !Mutex_Wait(job, job.ready)) {
			job.failed = true;
			sceKernelUnlockMutex(job.mutex, 1);
			return 0;
		}
		// Give the waiter a chance to block. Ordering does not rely on this delay.
		sceKernelDelayThread(100U);
		job.unlocked = Now();
		if (sceKernelUnlockMutex(job.mutex, 1) < 0) { job.failed = true; return 0; }
		if (!Mutex_Wait(job, job.done)) return 0;
	}
	return 0;
}

void Bench_Mutex(const char *name, int owner_mask, int waiter_mask)
{
	if (g_deadline.Expired(Now())) { Skip(name, "time_limit"); return; }
	MutexJob job;
	job.failed = false;
	job.unlocked = 0U;
	job.mutex = sceKernelCreateMutex("BenchX", 0, 0, NULL);
	job.held = sceKernelCreateSema("BenchHeld", 0, 0, 1, NULL);
	job.ready = sceKernelCreateSema("BenchReady", 0, 0, 1, NULL);
	job.done = sceKernelCreateSema("BenchDone", 0, 0, 1, NULL);
	MutexJob *argument = &job;
	SceUID owner = sceKernelCreateThread("RenegadeBenchOwner", Mutex_Owner, 0x10000100, 0x4000, 0, owner_mask, NULL);
	SceUID waiter = sceKernelCreateThread("RenegadeBenchWaiter", Mutex_Thread, 0x10000100, 0x4000, 0, waiter_mask, NULL);
	bool ready = job.mutex >= 0 && job.held >= 0 && job.ready >= 0 && job.done >= 0 &&
		owner >= 0 && waiter >= 0;
	if (ready) {
		ready = sceKernelStartThread(owner, sizeof(argument), &argument) >= 0;
		if (ready) {
			ready = sceKernelStartThread(waiter, sizeof(argument), &argument) >= 0;
			if (!ready) job.failed = true;
			sceKernelWaitThreadEnd(owner, NULL, NULL);
			if (ready) sceKernelWaitThreadEnd(waiter, NULL, NULL);
		}
	}
	if (owner >= 0) sceKernelDeleteThread(owner);
	if (waiter >= 0) sceKernelDeleteThread(waiter);
	if (job.mutex >= 0) sceKernelDeleteMutex(job.mutex);
	if (job.held >= 0) sceKernelDeleteSema(job.held);
	if (job.ready >= 0) sceKernelDeleteSema(job.ready);
	if (job.done >= 0) sceKernelDeleteSema(job.done);
	if (!ready) Skip(name, "thread_setup");
	else if (job.failed) Skip(name, "no_answer");
	else Result(name, "hand_over", 1U, 0U, job.series);
}

int Empty_Thread(SceSize, void *) { return 0; }
void *Empty_Posix_Thread(void *) { return NULL; }

void Bench_Sync()
{
	const int core0 = SCE_KERNEL_CPU_MASK_USER_0, core1 = SCE_KERNEL_CPU_MASK_USER_1;
	const int core2 = SCE_KERNEL_CPU_MASK_USER_2;
	const SceUID semaphore = sceKernelCreateSema("BenchU", 0, 0, 1, NULL);
	if (semaphore >= 0) {
		Measure("sync.semaphore_free", "pair", 1U, 0U, [&] { sceKernelSignalSema(semaphore, 1); sceKernelWaitSema(semaphore, 1, NULL); });
		sceKernelDeleteSema(semaphore);
	}
	const SceUID mutex = sceKernelCreateMutex("BenchN", 0, 0, NULL);
	if (mutex >= 0) {
		Measure("sync.mutex_free", "pair", 1U, 0U, [&] { sceKernelLockMutex(mutex, 1, NULL); sceKernelUnlockMutex(mutex, 1); });
		sceKernelDeleteMutex(mutex);
	}
	SceKernelLwMutexWork light;
	if (sceKernelCreateLwMutex(&light, "BenchL", 0, 0, NULL) >= 0) {
		Measure("sync.light_mutex_free", "pair", 1U, 0U, [&] { sceKernelLockLwMutex(&light, 1, NULL); sceKernelUnlockLwMutex(&light, 1); });
		sceKernelDeleteLwMutex(&light);
	}
	pthread_mutex_t posix;
	pthread_mutex_init(&posix, NULL);
	Measure("sync.pthread_mutex_free", "pair", 1U, 0U, [&] { pthread_mutex_lock(&posix); pthread_mutex_unlock(&posix); });
	pthread_mutex_destroy(&posix);
	std::atomic<unsigned> counter{0U};
	Measure("sync.atomic_add", "call", 1U, 0U, [&] { counter.fetch_add(1U); });
	Measure("sync.barrier", "call", 1U, 0U, [&] { std::atomic_thread_fence(std::memory_order_seq_cst); });
	Bench_Pair("sync.semaphore.core0-0", SYNC_SEMAPHORE, core0, core0);
	Bench_Pair("sync.semaphore.core0-1", SYNC_SEMAPHORE, core0, core1);
	Bench_Pair("sync.semaphore.core0-2", SYNC_SEMAPHORE, core0, core2);
	Bench_Pair("sync.event_flag.core0-0", SYNC_EVENT, core0, core0);
	Bench_Pair("sync.event_flag.core0-2", SYNC_EVENT, core0, core2);
	Bench_Pair("sync.light_cond.core0-0", SYNC_LIGHT_COND, core0, core0);
	Bench_Pair("sync.light_cond.core0-2", SYNC_LIGHT_COND, core0, core2);
	Bench_Pair("sync.pthread_cond.core0-0", SYNC_PTHREAD_COND, core0, core0);
	Bench_Pair("sync.pthread_cond.core0-2", SYNC_PTHREAD_COND, core0, core2);
	Bench_Pair("sync.spin.core0-1", SYNC_SPIN, core0, core1);
	Bench_Pair("sync.spin.core0-2", SYNC_SPIN, core0, core2);
	Bench_Mutex("sync.mutex.core0-0", core0, core0);
	Bench_Mutex("sync.mutex.core0-2", core0, core2);
	Measure("sync.thread_create_run_join", "thread", 1U, 0U, [&] {
		const SceUID thread = sceKernelCreateThread("RenegadeBenchEmpty", Empty_Thread, 0x10000100, 0x1000, 0, core2, NULL);
		if (thread < 0) return;
		if (sceKernelStartThread(thread, 0, NULL) >= 0) sceKernelWaitThreadEnd(thread, NULL, NULL);
		sceKernelDeleteThread(thread);
	}, 8U);
}

void Bench_Threads()
{
	// New threads of both kinds; the module that wraps their creation logs the
	// FPSCR each thread starts with, theirs and those of the game.
	pthread_t posix;
	if (pthread_create(&posix, NULL, Empty_Posix_Thread, NULL) == 0) pthread_join(posix, NULL);
	const SceUID thread = sceKernelCreateThread("RenegadeBenchDefault", Empty_Thread, 0x10000100, 0x1000, 0, 0, NULL);
	if (thread >= 0) {
		if (sceKernelStartThread(thread, 0, NULL) >= 0) sceKernelWaitThreadEnd(thread, NULL, NULL);
		sceKernelDeleteThread(thread);
	}
	uint32_t fpscr = 0U;
#if defined(__arm__)
	__asm__ volatile("vmrs %0, fpscr" : "=r"(fpscr));
#endif
	A30_Vita_Log("A4 thread v1: index=game name=game priority=%08X mask=%08X fpscr=%08X FZ=%u DN=%u rmode=%u\n",
		static_cast<unsigned>(sceKernelGetThreadCurrentPriority()),
		static_cast<unsigned>(sceKernelGetThreadCpuAffinityMask(sceKernelGetThreadId())),
		static_cast<unsigned>(fpscr), static_cast<unsigned>((fpscr >> 24) & 1U),
		static_cast<unsigned>((fpscr >> 25) & 1U), static_cast<unsigned>((fpscr >> 22) & 3U));
	Frame_Load_Log_New_Threads();
}

// Heap ----------------------------------------------------------------------

void Bench_Heap()
{
	static const uint32_t sizes[] = {16U, 64U, 256U, 1024U, 4096U, 32768U, 262144U};
	void *blocks[32];
	char name[64];
	for (const uint32_t size : sizes) {
		const unsigned count = size >= 262144U ? 4U : (size >= 32768U ? 8U : 32U);
		snprintf(name, sizeof(name), "heap.malloc_free.%u", static_cast<unsigned>(size));
		// One block at a time: the usual temporary.
		Measure(name, "pair", 1U, 0U, [&] { void *block = malloc(size); Keep(block); free(block); });
		snprintf(name, sizeof(name), "heap.malloc_free_run%u.%u", count, static_cast<unsigned>(size));
		Measure(name, "pair", count, 0U, [&] {
			for (unsigned i = 0U; i < count; ++i) blocks[i] = malloc(size);
			Keep(blocks);
			for (unsigned i = 0U; i < count; ++i) free(blocks[(i * 7U) % count]);
		});
	}
	Measure("heap.vgl_ram.4096", "pair", 1U, 0U, [&] { void *block = vglAlloc(4096U, VGL_MEM_RAM); Keep(block); if (block != NULL) vglFree(block); });
	Measure("heap.vgl_vram.4096", "pair", 1U, 0U, [&] { void *block = vglAlloc(4096U, VGL_MEM_VRAM); Keep(block); if (block != NULL) vglFree(block); });
}

// Memory --------------------------------------------------------------------

class Block {
public:
	Block(const char *name, SceKernelMemBlockType type, uint32_t size) : id_(-1), data_(NULL)
	{
		id_ = sceKernelAllocMemBlock(name, type, size, NULL);
		if (id_ >= 0 && sceKernelGetMemBlockBase(id_, &data_) < 0) data_ = NULL;
	}
	~Block() { if (id_ >= 0) sceKernelFreeMemBlock(id_); }
	uint8_t *Data() const { return static_cast<uint8_t *>(data_); }
	int Id() const { return id_; }
private:
	Block(const Block &);
	Block &operator=(const Block &);
	SceUID id_;
	void *data_;
};

// Fills out a random cycle of pointers, `count` entries `stride` bytes apart.
// With a stride of a page the entries use different cache lines.
void *Build_Chain(uint8_t *memory, uint32_t count, uint32_t stride)
{
	const auto entry = [&](uint32_t index) {
		const uint32_t line = stride >= 4096U ? (index % 128U) * 32U : 0U;
		return reinterpret_cast<void **>(memory + index * stride + line);
	};
	// Sattolo's shuffle, kept in the entries themselves.
	for (uint32_t i = 0U; i < count; ++i) *entry(i) = reinterpret_cast<void *>(static_cast<uintptr_t>(i));
	uint32_t random = 0x2545F491U;
	for (uint32_t i = count - 1U; i > 0U; --i) {
		random = random * 1664525U + 1013904223U;
		const uint32_t j = static_cast<uint32_t>((static_cast<uint64_t>(random) * i) >> 32);
		void *swap = *entry(i);
		*entry(i) = *entry(j);
		*entry(j) = swap;
	}
	for (uint32_t i = 0U; i < count; ++i)
		*entry(i) = entry(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(*entry(i))));
	return entry(0U);
}

void Bench_Memory()
{
	const uint32_t bytes = 4U << 20;
	Block block("RenegadeBenchData", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW, bytes);
	uint8_t *memory = block.Data();
	if (memory == NULL) { Skip("memory", "no_memory", block.Id()); return; }
	char name[64];
	static const struct { uint32_t bytes, stride; const char *name; } chains[] = {
		{16U << 10, 32U, "memory.load.16K"}, {128U << 10, 32U, "memory.load.128K"},
		{1U << 20, 32U, "memory.load.1M"}, {4U << 20, 32U, "memory.load.4M"},
		{32U << 12, 4096U, "memory.load.32_pages"}, {128U << 12, 4096U, "memory.load.128_pages"},
		{1024U << 12, 4096U, "memory.load.1024_pages"}
	};
	for (const auto &chain : chains) {
		void *at = Build_Chain(memory, chain.bytes / chain.stride, chain.stride);
		Measure(chain.name, "load", 1024U, 0U, [&] {
			void *p = at;
			for (unsigned i = 0U; i < 256U; ++i) {
				p = *static_cast<void **>(p); p = *static_cast<void **>(p);
				p = *static_cast<void **>(p); p = *static_cast<void **>(p);
			}
			at = p;
		});
		Keep(at);
	}
	for (uint32_t size = 16U << 10; size <= bytes; size <<= 4) {
		snprintf(name, sizeof(name), "memory.read.%uK", static_cast<unsigned>(size >> 10));
		Measure(name, "KB", size >> 10, 1024U, [&] {
			const uint8_t *p = memory;
			uint32_t left = size;
#if defined(__arm__)
			__asm__ volatile("1: pld [%0, #256]\n vldmia %0!, {d16-d23}\n subs %1, %1, #64\n bgt 1b\n"
				: "+r"(p), "+r"(left) : : "d16", "d17", "d18", "d19", "d20", "d21", "d22", "d23", "cc", "memory");
#else
			Keep_Value(p[left - 1U]);
#endif
		});
		snprintf(name, sizeof(name), "memory.clear.%uK", static_cast<unsigned>(size >> 10));
		Measure(name, "KB", size >> 10, 1024U, [&] { memset(memory, 0, size); Keep(memory); });
	}
}

void Neon_Copy(void *to, const void *from, uint32_t bytes)
{
#if defined(__arm__)
	__asm__ volatile(
		"1: pld [%1, #256]\n vldmia %1!, {d16-d23}\n subs %2, %2, #64\n vstmia %0!, {d16-d23}\n bgt 1b\n"
		: "+r"(to), "+r"(from), "+r"(bytes) :
		: "d16", "d17", "d18", "d19", "d20", "d21", "d22", "d23", "cc", "memory");
#else
	memcpy(to, from, bytes);	// host test
#endif
}

void Bench_Copy()
{
	const uint32_t largest = 256U << 10;
	Block cached("RenegadeBenchCached", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW, largest * 2U);
	Block uncached("RenegadeBenchUncached", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE, largest * 2U);
	uint8_t *graphics = static_cast<uint8_t *>(vglAlloc(largest * 2U, VGL_MEM_VRAM));
	struct Kind { const char *name; uint8_t *memory; } kinds[] = {
		{"normal", cached.Data()}, {"uncached", uncached.Data()}, {"vram", graphics}
	};
	static const char *const methods[] = {"memcpy", "clib", "neon", "dma"};
	char name[80];
	for (const Kind &from : kinds) for (const Kind &to : kinds) {
		if (from.memory == NULL || to.memory == NULL) continue;
		memset(from.memory, 0x5A, largest);
		for (uint32_t bytes = 1024U; bytes <= largest; bytes <<= 4) {
			uint8_t *const target = to.memory + largest;
			const uint8_t *const source = from.memory;
			for (unsigned method = 0U; method < 4U; ++method) {
				snprintf(name, sizeof(name), "copy.%s_to_%s.%uK.%s", from.name, to.name,
					static_cast<unsigned>(bytes >> 10), methods[method]);
				if (method == 3U) {
					const int result = sceDmacMemcpy(target, source, bytes);
					if (result < 0) { Skip(name, "refused", result); continue; }
				}
				Measure(name, "copy", 1U, bytes, [&] {
					switch (method) {
					case 0U: memcpy(target, source, bytes); break;
					case 1U: sceClibMemcpy(target, source, bytes); break;
					case 2U: Neon_Copy(target, source, bytes); break;
					default: sceDmacMemcpy(target, source, bytes); break;
					}
					Keep(target);
				}, 8U, 25000U);
			}
		}
	}
	if (graphics != NULL) vglFree(graphics);
}

void Bench_Cache()
{
	// The only cache maintenance a title may ask for by address: clean the data
	// cache and invalidate the instruction cache of a code block.
	const uint32_t bytes = 1U << 20;
	const SceUID id = sceKernelAllocMemBlockForVM("RenegadeBenchCode", bytes);
	void *data = NULL;
	if (id < 0 || sceKernelGetMemBlockBase(id, &data) < 0 || data == NULL) {
		Skip("cache.sync", "no_code_block", id);
	} else {
		static const struct { uint32_t bytes; const char *clean, *dirty; } sizes[] = {
			{1U << 10, "cache.sync_clean.1K", "cache.sync_dirty.1K"},
			{16U << 10, "cache.sync_clean.16K", "cache.sync_dirty.16K"},
			{256U << 10, "cache.sync_clean.256K", "cache.sync_dirty.256K"}
		};
		const int opened = sceKernelOpenVMDomain();
		if (opened < 0) Skip("cache.sync", "domain", opened);
		else for (const auto &size : sizes) {
			memset(data, 0, size.bytes);
			const int result = sceKernelSyncVMDomain(id, data, size.bytes);
			if (result < 0) { Skip(size.clean, "refused", result); continue; }
			Measure(size.clean, "KB", size.bytes >> 10, 0U, [&] { sceKernelSyncVMDomain(id, data, size.bytes); }, 12U);
			// Less memory.clear for the same size is the write-back.
			Measure(size.dirty, "KB", size.bytes >> 10, 0U, [&] {
				memset(data, 0, size.bytes);
				sceKernelSyncVMDomain(id, data, size.bytes);
			}, 12U);
		}
		if (opened >= 0) sceKernelCloseVMDomain();
	}
	if (id >= 0) sceKernelFreeMemBlock(id);
	// What a program sees of it: the first read after a DMA copy into cached
	// memory finds none of the target in the cache.
	Block block("RenegadeBenchDma", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW, 256U << 10);
	uint8_t *memory = block.Data();
	if (memory == NULL) { Skip("cache.read_after_dma", "no_memory", block.Id()); return; }
	const uint32_t half = 64U << 10;
	memset(memory, 1, half * 2U);
	if (sceDmacMemcpy(memory + half, memory, half) < 0) { Skip("cache.read_after_dma", "refused"); return; }
	Series after, again;
	uint32_t sum = 0U;
	for (unsigned i = 0U; i < 16U; ++i) {
		sceDmacMemcpy(memory + half, memory, half);
		Series *const both[2] = {&after, &again};
		for (Series *series : both) {
			const uint64_t begin = Now();
			for (uint32_t at = 0U; at < half; at += 32U)
				sum += *reinterpret_cast<volatile uint32_t *>(memory + half + at);
			series->Add(Now() - begin, half >> 10);
		}
	}
	Keep_Value(sum);
	Result("cache.read_after_dma.64K", "KB", half >> 10, 0U, after);
	Result("cache.read_again.64K", "KB", half >> 10, 0U, again);
}

// Code ----------------------------------------------------------------------

void Bench_Code()
{
	static const struct { unsigned pages; const char *name; } lines[] = {
		{4U, "code.lines.16K"}, {7U, "code.lines.28K"}, {8U, "code.lines.32K"},
		{16U, "code.lines.64K"}, {32U, "code.lines.128K"}, {64U, "code.lines.256K"}
	};
	unsigned value = 0U;
	for (const auto &size : lines)
		Measure(size.name, "line", size.pages * 127U, 0U, [&] { value += Console_Bench_Walk_Lines(size.pages, value); });
	static const struct { unsigned pages; const char *name; } pages[] = {
		{8U, "code.pages.8"}, {32U, "code.pages.32"}, {48U, "code.pages.48"}, {64U, "code.pages.64"}
	};
	for (const auto &size : pages)
		Measure(size.name, "page", size.pages, 0U, [&] { value += Console_Bench_Walk_Pages(size.pages, value); });
	// Code that nobody ran for a while: 4 MB of other data went through the
	// second level cache in between.
	Block block("RenegadeBenchFlush", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW, 4U << 20);
	if (block.Data() == NULL) { Skip("code.cold.256K", "no_memory", block.Id()); return; }
	Series cold;
	for (unsigned i = 0U; i < 8U && !g_deadline.Expired(Now()); ++i) {
		memset(block.Data(), static_cast<int>(i), 4U << 20);
		const uint64_t begin = Now();
		value += Console_Bench_Walk_Lines(64U, value);
		cold.Add(Now() - begin, 64U * 127U);
	}
	Keep_Value(value);
	Result("code.cold.256K", "line", 64U * 127U, 0U, cold);
}

// Arithmetic ------------------------------------------------------------------

void Bench_Kernels()
{
	using namespace ConsoleBenchKernels;
	enum : unsigned { COUNT = 512U, BONES = 24U };
	struct Data {
		Vertex position[COUNT], normal[COUNT], out_position[COUNT], out_normal[COUNT];
		uint16_t bone[COUNT];
		Matrix34 matrices[BONES];
		uint32_t colour[COUNT];
	};
	Data *data = static_cast<Data *>(memalign(32U, sizeof(Data)));
	if (data == NULL) { Skip("kernel", "no_memory"); return; }
	for (unsigned i = 0U; i < COUNT; ++i) {
		data->position[i] = {float(i % 17U) * 0.1f, float(i % 13U) * 0.1f, float(i % 7U) * 0.1f};
		data->normal[i] = {(i & 1U) != 0U ? 0.6f : -0.6f, (i & 2U) != 0U ? 0.64f : -0.64f, 0.48f};
		data->bone[i] = static_cast<uint16_t>(i * BONES / COUNT);
	}
	for (unsigned b = 0U; b < BONES; ++b) for (unsigned r = 0U; r < 3U; ++r) for (unsigned c = 0U; c < 4U; ++c)
		data->matrices[b].m[r][c] = r == c ? 1.0f : 0.01f * float(b + c);
	const float ambient[3] = {0.2f, 0.2f, 0.25f};
	const Light lights[4] = {{{0.6f, 0.64f, 0.48f}, {0.5f, 0.4f, 0.3f}}, {{-0.6f, 0.64f, 0.48f}, {0.1f, 0.2f, 0.3f}},
		{{0.0f, 0.0f, 1.0f}, {0.2f, 0.1f, 0.1f}}, {{0.0f, 1.0f, 0.0f}, {0.1f, 0.1f, 0.1f}}};
	float a[16], b[16], out[16];
	for (unsigned i = 0U; i < 16U; ++i) { a[i] = 0.1f * float(i + 1U); b[i] = 0.05f * float(16U - i); }
	Measure("kernel.matrix4.scalar", "matrix", 1U, 0U, [&] { Keep(a); Multiply_Scalar(out, a, b); Keep(out); });
	Measure("kernel.skin.scalar", "vertex", COUNT, 0U, [&] { Skin_Scalar(data->out_position, data->out_normal, data->position, data->normal, data->bone, data->matrices, COUNT); Keep(data); });
	Measure("kernel.light1.scalar", "vertex", COUNT, 0U, [&] { Light_Scalar(data->colour, data->normal, COUNT, ambient, lights, 1U); Keep(data); });
	Measure("kernel.light4.scalar", "vertex", COUNT, 0U, [&] { Light_Scalar(data->colour, data->normal, COUNT, ambient, lights, 4U); Keep(data); });
#if CONSOLE_BENCH_NEON
	Measure("kernel.matrix4.neon", "matrix", 1U, 0U, [&] { Keep(a); Multiply_Neon(out, a, b); Keep(out); });
	Measure("kernel.skin.neon", "vertex", COUNT, 0U, [&] { Skin_Neon(data->out_position, data->out_normal, data->position, data->normal, data->bone, data->matrices, COUNT); Keep(data); });
	Measure("kernel.light1.neon", "vertex", COUNT, 0U, [&] { Light_Neon(data->colour, data->normal, COUNT, ambient, lights, 1U); Keep(data); });
	Measure("kernel.light4.neon", "vertex", COUNT, 0U, [&] { Light_Neon(data->colour, data->normal, COUNT, ambient, lights, 4U); Keep(data); });
#endif
	free(data);
}

// Drawing ---------------------------------------------------------------------

// The layout of the static mesh cache: position, colour, two texture pairs.
struct MeshVertex { float x, y, z; uint8_t colour[4]; float u0, v0, u1, v1; };
enum : unsigned { MESHES = 4U, MESH_VERTICES = 64U, MESH_INDICES = 7U * 7U * 6U };

struct BenchMesh {
	GLuint vertices, indices;
	const uint8_t *gpu_vertices;
	const uint16_t *gpu_indices;
};

struct DrawSet {
	BenchMesh mesh[MESHES];
	GLuint texture[2];
	float matrix[16];
	bool ready;
};

void Set_Matrix(float *matrix, unsigned index)
{
	memset(matrix, 0, sizeof(float) * 16U);
	matrix[0] = matrix[5] = matrix[10] = 0.01f;
	matrix[12] = float(index % 32U) * 0.05f - 0.8f;
	matrix[13] = float(index / 32U % 16U) * 0.1f - 0.8f;
	matrix[14] = 0.0f;
	matrix[15] = 1.0f;
}

bool Create_Draw_Set(DrawSet &set)
{
	memset(&set, 0, sizeof(set));
	MeshVertex vertices[MESH_VERTICES];
	uint16_t indices[MESH_INDICES];
	for (unsigned i = 0U; i < MESH_VERTICES; ++i) {
		MeshVertex &v = vertices[i];
		v.x = float(i % 8U) * 0.25f - 1.0f;
		v.y = float(i / 8U) * 0.25f - 1.0f;
		v.z = 0.0f;
		v.colour[0] = v.colour[1] = v.colour[2] = v.colour[3] = 255U;
		v.u0 = v.u1 = float(i % 8U) / 7.0f;
		v.v0 = v.v1 = float(i / 8U) / 7.0f;
	}
	for (unsigned i = 0U; i < MESH_INDICES; ++i) {
		static const uint8_t corner[6] = {0U, 1U, 8U, 8U, 1U, 9U};
		const unsigned cell = i / 6U;
		indices[i] = static_cast<uint16_t>(cell / 7U * 8U + cell % 7U + corner[i % 6U]);
	}
	for (BenchMesh &mesh : set.mesh) {
		glGenBuffers(1, &mesh.vertices);
		glGenBuffers(1, &mesh.indices);
		glBindBuffer(GL_ARRAY_BUFFER, mesh.vertices);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
		mesh.gpu_vertices = static_cast<const uint8_t *>(glMapBuffer(GL_ARRAY_BUFFER, GL_READ_ONLY));
		glUnmapBuffer(GL_ARRAY_BUFFER);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.indices);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
		mesh.gpu_indices = static_cast<const uint16_t *>(glMapBuffer(GL_ELEMENT_ARRAY_BUFFER, GL_READ_ONLY));
		glUnmapBuffer(GL_ELEMENT_ARRAY_BUFFER);
	}
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	static uint32_t pixels[64U * 64U];
	for (unsigned t = 0U; t < 2U; ++t) {
		for (unsigned i = 0U; i < 64U * 64U; ++i) pixels[i] = ((i ^ (i >> 6)) & 8U) != 0U ? 0xFFFFFFFFU : 0xFF808080U + t;
		glGenTextures(1, &set.texture[t]);
		glBindTexture(GL_TEXTURE_2D, set.texture[t]);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 64, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}
	set.ready = glGetError() == GL_NO_ERROR && set.mesh[MESHES - 1U].gpu_vertices != NULL &&
		set.mesh[MESHES - 1U].gpu_indices != NULL;
	return set.ready;
}

void Destroy_Draw_Set(DrawSet &set)
{
	glDeleteTextures(2, set.texture);
	for (BenchMesh &mesh : set.mesh) {
		glDeleteBuffers(1, &mesh.vertices);
		glDeleteBuffers(1, &mesh.indices);
	}
}

// The state the renderer sets after vglInit. Its own cache of the state is
// cleared last, so it sends every value again before the first menu frame.
void Restore_Render_State()
{
	glClientActiveTexture(GL_TEXTURE1);
	glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	glClientActiveTexture(GL_TEXTURE0);
	glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	glDisableClientState(GL_COLOR_ARRAY);
	glDisableClientState(GL_VERTEX_ARRAY);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	vglRenegadeInvalidateVertexAttributes();
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, 0);
	glDisable(GL_TEXTURE_2D);
	glDisable(GL_BLEND);
	glDisable(GL_ALPHA_TEST);
	glDisable(GL_CULL_FACE);
	glDisable(GL_FOG);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glDepthMask(GL_TRUE);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	(void)glGetError();
	RenegadeVitaRenderer::Restore_Default_Render_Target();
}

inline void Send_State(const DrawSet &set, unsigned variant)
{
	glBindTexture(GL_TEXTURE_2D, set.texture[variant & 1U]);
	glDepthFunc((variant & 1U) != 0U ? GL_LEQUAL : GL_ALWAYS);
	if ((variant & 2U) != 0U) {
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	} else {
		glDisable(GL_BLEND);
	}
}

// The call sequence of Replay_Static_Mesh_Entry.
inline void Send_Attributes(const BenchMesh &mesh)
{
	vglRenegadeInvalidateVertexAttributes();
	glBindBuffer(GL_ARRAY_BUFFER, mesh.vertices);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.indices);
	glEnableClientState(GL_VERTEX_ARRAY);
	glEnableClientState(GL_COLOR_ARRAY);
	glVertexPointer(3, GL_FLOAT, sizeof(MeshVertex), reinterpret_cast<const GLvoid *>(0));
	glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(MeshVertex), reinterpret_cast<const GLvoid *>(12));
	glClientActiveTexture(GL_TEXTURE0);
	glTexCoordPointer(2, GL_FLOAT, sizeof(MeshVertex), reinterpret_cast<const GLvoid *>(16));
	glClientActiveTexture(GL_TEXTURE1);
	glTexCoordPointer(2, GL_FLOAT, sizeof(MeshVertex), reinterpret_cast<const GLvoid *>(24));
	glClientActiveTexture(GL_TEXTURE0);
	glEnableClientState(GL_TEXTURE_COORD_ARRAY);
	glClientActiveTexture(GL_TEXTURE1);
	glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	glClientActiveTexture(GL_TEXTURE0);
}

inline void End_Attributes()
{
	glClientActiveTexture(GL_TEXTURE1);
	glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	glClientActiveTexture(GL_TEXTURE0);
	glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	glDisableClientState(GL_COLOR_ARRAY);
	glDisableClientState(GL_VERTEX_ARRAY);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	vglRenegadeInvalidateVertexAttributes();
}

inline void Send_Matrix(DrawSet &set, unsigned index)
{
	set.matrix[12] = float(index % 32U) * 0.05f - 0.8f;
	glLoadMatrixf(set.matrix);
}

inline void Draw_Mesh()
{
	glDrawElements(GL_TRIANGLES, MESH_INDICES, GL_UNSIGNED_SHORT, NULL);
}

enum : unsigned { SEND_STATE = 1U, SEND_ATTRIBUTES = 2U, SEND_MATRIX = 4U, SEND_KINDS = 8U };
const unsigned kDraws[3] = {1U, 10U, 100U};
enum GxmCase { GXM_DRAW, GXM_STREAMS, GXM_UNIFORMS, GXM_BOTH, GXM_ALL, GXM_CASES };
const char *const kGxmNames[GXM_CASES] = {"draw", "streams", "uniforms", "streams+uniforms", "all"};

struct DrawTimes {
	Series gl[SEND_KINDS][3];
	Series split[6];	// state, attributes, uniform, draw, end, clock
	Series gxm[GXM_CASES][3];
	Series swap;
};

void Draw_Gl_Cases(DrawSet &set, DrawTimes &times, bool keep, unsigned first, unsigned last)
{
	for (unsigned kind = first; kind < last; ++kind) for (unsigned size = 0U; size < 3U; ++size) {
		const unsigned draws = kDraws[size];
		Send_State(set, 0U);
		Send_Attributes(set.mesh[0]);
		Send_Matrix(set, 0U);
		Draw_Mesh();
		const uint64_t begin = Now();
		for (unsigned i = 0U; i < draws; ++i) {
			if ((kind & SEND_STATE) != 0U) Send_State(set, i + 1U);
			if ((kind & SEND_ATTRIBUTES) != 0U) {
				End_Attributes();
				Send_Attributes(set.mesh[(i + 1U) % MESHES]);
			}
			if ((kind & SEND_MATRIX) != 0U) Send_Matrix(set, i + 1U);
			Draw_Mesh();
		}
		const uint64_t end = Now();
		End_Attributes();
		if (keep) times.gl[kind][size].Add(end - begin, draws);
	}
}

void Draw_Split(DrawSet &set, DrawTimes &times, bool keep)
{
	// Everything changes, with a clock read between the steps. The last value
	// is the cost of the clock itself, which is inside each of the others.
	uint64_t sum[5] = {};
	for (unsigned i = 0U; i < 100U; ++i) {
		const uint64_t t0 = Now();
		Send_State(set, i);
		const uint64_t t1 = Now();
		Send_Attributes(set.mesh[i % MESHES]);
		const uint64_t t2 = Now();
		Send_Matrix(set, i);
		const uint64_t t3 = Now();
		Draw_Mesh();
		const uint64_t t4 = Now();
		End_Attributes();
		const uint64_t t5 = Now();
		sum[0] += t1 - t0; sum[1] += t2 - t1; sum[2] += t3 - t2; sum[3] += t4 - t3; sum[4] += t5 - t4;
	}
	const uint64_t begin = Now();
	uint32_t sink = 0U;
	for (unsigned i = 0U; i < 100U; ++i) sink += static_cast<uint32_t>(Now());
	const uint64_t clock = Now() - begin;
	Keep_Value(sink);
	if (!keep) return;
	for (unsigned i = 0U; i < 5U; ++i) times.split[i].Add(sum[i], 100U);
	times.split[5].Add(clock, 100U);
}

// Last thing before the swap: vitaGL sends its programs, textures and streams
// with every draw and marks all uniforms for sending at the end of a frame.
bool Draw_Gxm_Cases(DrawSet &set, DrawTimes &times, bool keep)
{
	// Two pairs of programs from two ordinary draws, one of them blended.
	SceGxmVertexProgram *vertex[2];
	SceGxmFragmentProgram *fragment[2];
	SceGxmTexture *texture[2];
	for (unsigned i = 0U; i < 2U; ++i) {
		Send_State(set, i == 0U ? 2U : 1U);
		Send_Attributes(set.mesh[i]);
		Send_Matrix(set, i);
		Draw_Mesh();
		vertex[i] = ffp_vertex_program_patched;
		fragment[i] = ffp_fragment_program_patched;
		texture[i] = vglGetGxmTexture(GL_TEXTURE_2D);
	}
	if (vertex[1] == NULL || fragment[1] == NULL || texture[0] == NULL || texture[1] == NULL) return false;
	const SceGxmProgram *program = sceGxmVertexProgramGetProgram(vertex[1]);
	const uint32_t uniform_bytes = program != NULL ? sceGxmProgramGetDefaultUniformBufferSize(program) : 0U;
	bool ok = uniform_bytes != 0U && uniform_bytes <= 4096U;
	for (unsigned test = 0U; test < GXM_CASES && ok; ++test) for (unsigned size = 0U; size < 3U; ++size) {
		const unsigned draws = kDraws[size];
		const bool uniforms = test == GXM_UNIFORMS || test == GXM_BOTH || test == GXM_ALL;
		const bool streams = test == GXM_STREAMS || test == GXM_BOTH || test == GXM_ALL;
		const uint64_t begin = Now();
		for (unsigned i = 0U; i < draws; ++i) {
			const BenchMesh &mesh = set.mesh[i % MESHES];
			if (test == GXM_ALL) {
				sceGxmSetVertexProgram(gxm_context, vertex[i & 1U]);
				sceGxmSetFragmentProgram(gxm_context, fragment[i & 1U]);
				sceGxmSetFragmentTexture(gxm_context, 0U, texture[i & 1U]);
			}
			if (uniforms) {
				void *buffer = NULL;
				if (sceGxmReserveVertexDefaultUniformBuffer(gxm_context, &buffer) < 0) { ok = false; break; }
				// All points fall together: nothing is drawn, the calls are the same.
				memset(buffer, 0, uniform_bytes);
			}
			if (streams) for (unsigned stream = 0U; stream < 3U; ++stream)
				sceGxmSetVertexStream(gxm_context, stream, mesh.gpu_vertices);
			if (sceGxmDraw(gxm_context, SCE_GXM_PRIMITIVE_TRIANGLES, SCE_GXM_INDEX_FORMAT_U16,
				mesh.gpu_indices, MESH_INDICES) < 0) { ok = false; break; }
		}
		const uint64_t end = Now();
		if (!ok) break;
		if (keep) times.gxm[test][size].Add(end - begin, draws);
	}
	End_Attributes();
	return ok;
}

void Begin_Bench_Frame(DrawSet &set)
{
	glDisable(GL_CULL_FACE);
	glDisable(GL_ALPHA_TEST);
	glDisable(GL_FOG);
	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_TRUE);
	glClearColor(0.035f, 0.055f, 0.085f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glActiveTexture(GL_TEXTURE0);
	glEnable(GL_TEXTURE_2D);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glMatrixMode(GL_MODELVIEW);
	Set_Matrix(set.matrix, 0U);
}

void Bench_Draw()
{
	DrawSet *set = static_cast<DrawSet *>(malloc(sizeof(DrawSet)));
	DrawTimes *times = new DrawTimes;
	if (set == NULL || !Create_Draw_Set(*set)) {
		Skip("draw", "setup");
		if (set != NULL) Destroy_Draw_Set(*set);
		Restore_Render_State();
		free(set);
		delete times;
		return;
	}
	const Deadline part = g_deadline.Part(Now(), 4000000U);
	bool gxm = true;
	// The first frames compile or load programs and fill caches.
	// Three frames per repetition: one scene must fit the command buffer.
	for (unsigned frame = 0U; frame < 57U && !part.Expired(Now()); ++frame) {
		const bool keep = frame >= 9U;
		Begin_Bench_Frame(*set);
		switch (frame % 3U) {
		case 0U: Draw_Gl_Cases(*set, *times, keep, 0U, SEND_KINDS / 2U); break;
		case 1U:
			Draw_Gl_Cases(*set, *times, keep, SEND_KINDS / 2U, SEND_KINDS);
			Draw_Split(*set, *times, keep);
			break;
		default: if (gxm) gxm = Draw_Gxm_Cases(*set, *times, keep); break;
		}
		const uint64_t begin = Now();
		vglSwapBuffers(GL_FALSE);
		if (keep) times->swap.Add(Now() - begin, 1U);
	}
	char name[80];
	for (unsigned kind = 0U; kind < SEND_KINDS; ++kind) for (unsigned size = 0U; size < 3U; ++size) {
		snprintf(name, sizeof(name), "draw.gl.%s%s%sdraw.%u", (kind & SEND_STATE) != 0U ? "state+" : "",
			(kind & SEND_ATTRIBUTES) != 0U ? "attributes+" : "", (kind & SEND_MATRIX) != 0U ? "uniform+" : "",
			kDraws[size]);
		Result(name, "draw", kDraws[size], 0U, times->gl[kind][size]);
	}
	static const char *const steps[6] = {"draw.split.state", "draw.split.attributes", "draw.split.uniform",
		"draw.split.draw", "draw.split.end", "draw.split.clock"};
	for (unsigned i = 0U; i < 6U; ++i) Result(steps[i], "draw", 100U, 0U, times->split[i]);
	if (!gxm) Skip("draw.gxm", "refused");
	else for (unsigned test = 0U; test < GXM_CASES; ++test) for (unsigned size = 0U; size < 3U; ++size) {
		snprintf(name, sizeof(name), "draw.gxm.%s.%u", kGxmNames[test], kDraws[size]);
		Result(name, "draw", kDraws[size], 0U, times->gxm[test][size]);
	}
	Result("draw.swap", "frame", 1U, 0U, times->swap);
	Destroy_Draw_Set(*set);
	Restore_Render_State();
	free(set);
	delete times;
}

// Whole layers of the screen: from the end of submission to a finished GPU.
void Bench_Gpu()
{
	DrawSet *set = static_cast<DrawSet *>(malloc(sizeof(DrawSet)));
	if (set == NULL || !Create_Draw_Set(*set)) {
		Skip("gpu", "setup");
		if (set != NULL) Destroy_Draw_Set(*set);
		Restore_Render_State();
		free(set);
		return;
	}
	static const struct { const char *name; unsigned layers, state; } cases[] = {
		{"gpu.empty_frame", 0U, 0U}, {"gpu.layers.opaque1", 1U, 0U}, {"gpu.layers.opaque4", 4U, 0U},
		{"gpu.layers.blend1", 1U, 2U}, {"gpu.layers.blend4", 4U, 2U}, {"gpu.layers.blend8", 8U, 2U},
		{"gpu.layers.alpha_test4", 4U, 4U}, {"gpu.small_meshes.100", 100U, 8U}, {"gpu.small_meshes.400", 400U, 8U}
	};
	const Deadline part = g_deadline.Part(Now(), 3000000U);
	for (const auto &test : cases) {
		Series series;
		for (unsigned frame = 0U; frame < 9U && !part.Expired(Now()); ++frame) {
			Begin_Bench_Frame(*set);
			if ((test.state & 4U) != 0U) {
				glEnable(GL_ALPHA_TEST);
				glAlphaFunc(GL_GREATER, 0.5f);
			}
			Send_State(*set, test.state & 2U);
			Send_Attributes(set->mesh[0]);
			if ((test.state & 8U) == 0U) {
				// The mesh is a grid from -1 to 0.75; make it cover the screen.
				set->matrix[0] = set->matrix[5] = 2.0f / 1.75f;
				set->matrix[12] = set->matrix[13] = 0.25f / 1.75f;
				glLoadMatrixf(set->matrix);
			}
			for (unsigned i = 0U; i < test.layers; ++i) {
				if ((test.state & 8U) != 0U) Send_Matrix(*set, i);
				Draw_Mesh();
			}
			End_Attributes();
			const uint64_t begin = Now();
			glFinish();
			const uint64_t end = Now();
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			vglSwapBuffers(GL_FALSE);
			if (frame != 0U) series.Add(end - begin, 1U);
		}
		Result(test.name, "frame", 1U, 0U, series);
	}
	Destroy_Draw_Set(*set);
	Restore_Render_State();
	free(set);
}

// Storage ---------------------------------------------------------------------

void Bench_Io()
{
	enum : unsigned { PIECE = 32U << 10, PIECES = 64U };
	uint8_t *data = static_cast<uint8_t *>(memalign(64U, PIECE));
	if (data == NULL) { Skip("io", "no_memory"); return; }
	memset(data, 0x3C, PIECE);
	const Deadline part = g_deadline.Part(Now(), 3500000U);
	Series write, open, seek, read, close, whole, positional, missing;
	SceUID file = sceIoOpen(kScratchFile, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
	if (file < 0) {
		Skip("io", "create", file);
		free(data);
		return;
	}
	unsigned pieces = 0U;
	for (; pieces < PIECES && !part.Expired(Now()); ++pieces) {
		const uint64_t begin = Now();
		if (sceIoWrite(file, data, PIECE) != static_cast<int>(PIECE)) break;
		write.Add(Now() - begin, 1U);
	}
	sceIoSyncByFd(file, 0);
	sceIoClose(file);
	// Each piece is read once, in an order without neighbours.
	const unsigned half = pieces / 2U;
	for (unsigned i = 0U; i < half && !part.Expired(Now()); ++i) {
		const uint64_t t0 = Now();
		file = sceIoOpen(kScratchFile, SCE_O_RDONLY, 0);
		const uint64_t t1 = Now();
		if (file < 0) break;
		sceIoLseek32(file, static_cast<int>((i * 7U % half) * 2U * PIECE), SCE_SEEK_SET);
		const uint64_t t2 = Now();
		const int got = sceIoRead(file, data, PIECE);
		const uint64_t t3 = Now();
		sceIoClose(file);
		const uint64_t t4 = Now();
		if (got != static_cast<int>(PIECE)) break;
		open.Add(t1 - t0, 1U);
		seek.Add(t2 - t1, 1U);
		read.Add(t3 - t2, 1U);
		close.Add(t4 - t3, 1U);
		whole.Add(t4 - t0, 1U);
	}
	file = sceIoOpen(kScratchFile, SCE_O_RDONLY, 0);
	for (unsigned i = 0U; file >= 0 && i < half && !part.Expired(Now()); ++i) {
		const uint64_t begin = Now();
		if (sceIoPread(file, data, PIECE, static_cast<SceOff>((i * 7U % half) * 2U + 1U) * PIECE) != static_cast<int>(PIECE)) break;
		positional.Add(Now() - begin, 1U);
	}
	if (file >= 0) sceIoClose(file);
	sceIoRemove(kScratchFile);
	for (unsigned i = 0U; i < 16U && !part.Expired(Now()); ++i) {
		const uint64_t begin = Now();
		const SceUID absent = sceIoOpen(kScratchFile, SCE_O_RDONLY, 0);
		missing.Add(Now() - begin, 1U);
		if (absent >= 0) sceIoClose(absent);
	}
	free(data);
	Result("io.write_32K", "call", 1U, PIECE, write);
	Result("io.open", "call", 1U, 0U, open);
	Result("io.seek", "call", 1U, 0U, seek);
	Result("io.read_32K", "call", 1U, PIECE, read);
	Result("io.close", "call", 1U, 0U, close);
	Result("io.open_read_close_32K", "file", 1U, PIECE, whole);
	Result("io.pread_32K", "call", 1U, PIECE, positional);
	Result("io.open_missing", "call", 1U, 0U, missing);
}

} // namespace

void Console_Bench_Run_If_Requested()
{
	static bool looked = false;
	if (looked) return;
	looked = true;
	FILE *file = fopen(kRequest, "rb");
	if (file == NULL) return;
	char request[128];
	const size_t bytes = fread(request, 1U, sizeof(request), file);
	const bool read_ok = !ferror(file);
	fclose(file);
	unsigned groups = 0U;
	if (!read_ok || bytes >= sizeof(request) || !Parse_Request(request, bytes, groups)) {
		A30_Vita_Log("A4 bench v1: request=rejected bytes=%u\n", static_cast<unsigned>(bytes));
		return;
	}
	if (remove(kRequest) != 0) {
		A30_Vita_Log("A4 bench v1: request=not_removed; nothing measured\n");
		return;
	}
	g_deadline = Deadline(Now(), TOTAL_US);
	A30_Vita_Log("A4 bench v1: begin=1 groups=%03X limit_us=%llu\n", groups,
		static_cast<unsigned long long>(TOTAL_US));
	static void (*const run[GROUP_COUNT])() = {
		Bench_Threads, Bench_Clock, Bench_Sync, Bench_Heap, Bench_Memory, Bench_Copy,
		Bench_Cache, Bench_Code, Bench_Kernels, Bench_Draw, Bench_Gpu, Bench_Io
	};
	for (unsigned index = 0U; index < GROUP_COUNT; ++index) {
		if ((groups & (1U << index)) == 0U) continue;
		A30_Vita_Log("A4 bench v1: group=%s at_us=%llu\n", Group_Name(index),
			static_cast<unsigned long long>(g_deadline.Elapsed(Now())));
		// On the card before the group starts, and the writer thread at rest.
		A30_Vita_Log_Flush();
		sceKernelDelayThread(20000U);
		if (g_deadline.Expired(Now())) Skip(Group_Name(index), "time_limit");
		else run[index]();
	}
	A30_Vita_Log("A4 bench v1: end=1 results=%u skipped=%u elapsed_us=%llu\n", g_results,
		g_skipped, static_cast<unsigned long long>(g_deadline.Elapsed(Now())));
	A30_Vita_Log_Flush();
}

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
