#include "frame_load.h"

#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO

#include "frame_load_policy.h"

#include <psp2/display.h>
#include <psp2/gxm.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>

#include <atomic>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// Declared in a30_vita_runtime.h; repeated to avoid its engine headers.
int A30_Vita_Log(const char *format, ...) __attribute__((format(printf, 1, 2)));

extern "C" {
int __real_sceGxmEndScene(SceGxmContext *, const SceGxmNotification *, const SceGxmNotification *);
int __real_sceGxmDisplayQueueAddEntry(SceGxmSyncObject *, SceGxmSyncObject *, const void *);
int __real_sceDisplaySetFrameBuf(const SceDisplayFrameBuf *, SceDisplaySetBufSync);
int __real_sceDisplayWaitVblankStartMulti(unsigned int);
SceUID __real_sceKernelCreateThread(const char *, SceKernelThreadEntry, int, SceSize, SceUInt,
	int, const SceKernelThreadOptParam *);
}

namespace {

using namespace FrameLoad;

// vitaGL uses word 0 of the 512 notification words for its query fence.
enum : uint32_t { SCENES = 32U, FRAMES = 16U, FIRST_WORD = 256U, THREADS = 48U };

// Scene and frame numbers only grow; the tables are used modulo their size.
// Game thread: writes a scene before it raises g_submitted, reads its results
// after g_completed passed it. Timing thread: the other way round.
struct Scene {
	uint64_t submitted, vertex_end, fragment_end;
	SceGxmNotification query;	// the fragment notification vitaGL asked for
	uint32_t frame;
	uint32_t entry;		// queue entry that shows it, when display is set
	bool display;		// drawn into a display buffer
};
Scene g_scenes[SCENES];
std::atomic<uint32_t> g_completed{0U};
std::atomic<uint32_t> g_wait_errors{0U};
uint32_t g_submitted = 0U;
uint32_t g_evaluated = 0U;
uint64_t g_previous_end = 0U;
volatile unsigned int *g_words = NULL;

struct FrameState {
	uint32_t interval, wait, vblanks, gpu, scenes, evaluated;
	uint32_t entry;		// its place in the display queue, when queued is set
	uint64_t last_fragment_end;
	bool untimed, queued;
};
FrameState g_frames[FRAMES];
uint32_t g_frame = 0U;		// the frame being submitted
uint32_t g_reported = 0U;	// all frames before it are in the window

// Display callback, on the thread sceGxm runs it. g_queued counts entries the
// game thread added, g_shown entries whose callback is over. 64-bit times are
// written before the counter that publishes them.
std::atomic<uint32_t> g_queued{0U};
std::atomic<uint32_t> g_shown{0U};
const void *g_queue_address[FRAMES];
uint64_t g_shown_us[FRAMES];
std::atomic<bool> g_in_callback{false};

bool g_active = false;		// GPU timing
bool g_started = false;
bool g_reverse_order = false;
uint32_t g_buffers = 3U;
uint32_t g_queue_wait = 0U;
uint64_t g_last_present = 0U;
uint32_t g_last_vcount = 0U;
uint32_t g_untimed_scenes = 0U;
Window g_window;
Total g_profile_gpu;
uint64_t g_window_begin = 0U;
uint32_t g_window_index = 0U;
SceUID g_game_thread = -1;

struct ThreadRow {
	SceKernelThreadEntry entry;
	char name[28];
	uint32_t fpscr;
	int priority, mask;
	int sample_rc, cpu, actual_priority, actual_mask;
	std::atomic<const char *> role;
	uint64_t run;
	std::atomic<SceUID> id;
	std::atomic<unsigned> state;
};
enum ThreadState : unsigned { THREAD_FREE, THREAD_RESERVED, THREAD_CREATED, THREAD_RUNNING, THREAD_LOGGED };
ThreadRow g_threads[THREADS];	// zero: all free

inline uint64_t Now() { return sceKernelGetProcessTimeWide(); }

inline uint32_t Read_Fpscr()
{
	uint32_t value = 0U;
#if defined(__arm__)
	__asm__ volatile("vmrs %0, fpscr" : "=r"(value));
#endif
	return value;
}

inline uint32_t Difference(uint64_t begin, uint64_t end)
{
	return end > begin ? static_cast<uint32_t>(end - begin) : 0U;
}

SceGxmNotification Word(uint32_t scene, uint32_t which)
{
	SceGxmNotification word;
	word.address = g_words + FIRST_WORD + (scene % SCENES) * 2U + which;
	word.value = scene + 1U;	// a value this word never had before
	return word;
}

// The next scene's words are known before it is submitted, so this thread
// waits for the GPU alone and the game thread never has to wake it.
int Timing_Thread(SceSize, void *)
{
	for (uint32_t scene = 0U;; ++scene) {
		uint64_t end[2];
		for (uint32_t which = 0U; which < 2U; ++which) {
			const SceGxmNotification word = Word(scene, which);
			while (*word.address != word.value) {
				sceGxmNotificationWait(&word);
				if (*word.address == word.value) break;
				// Came back without the value: never spin above other threads.
				g_wait_errors.fetch_add(1U, std::memory_order_relaxed);
				sceKernelDelayThread(2000U);
			}
			end[which] = Now();
		}
		Scene &row = g_scenes[scene % SCENES];
		row.vertex_end = end[0];
		row.fragment_end = end[1];
		if (row.query.address != NULL) *row.query.address = row.query.value;
		g_completed.store(scene + 1U, std::memory_order_release);
	}
	return 0;
}

bool Read_Switch(const char *path, const char *head, bool fallback)
{
	bool value = fallback;
	FILE *file = fopen(path, "rb");
	if (file == NULL) return fallback;
	char data[9] = {};
	const size_t bytes = fread(data, 1U, sizeof(data), file);
	const bool ok = !ferror(file) && Parse_Switch(data, bytes, head, value);
	fclose(file);
	return ok ? value : fallback;
}

// VitaStream can switch to the system screen after 15 refreshes without an
// application flip. During a long synchronous load, keep the original picture
// on that feed. No pixel reads, GPU work, queue entries or game frame counts.
struct LoadingDisplay {
	pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
	pthread_t thread;
	std::atomic<bool> active{false};
	SceDisplayFrameBuf last = {};
	uint64_t next_us = 0;
	unsigned flips = 0, repeats = 0, skipped = 0;

	bool Matches(SceDisplaySetBufSync sync) const
	{
		SceDisplayFrameBuf current = {};
		current.size = sizeof(current);
		return sceDisplayGetFrameBuf(&current, sync) == 0 &&
			current.base == last.base && current.pitch == last.pitch &&
			current.width == last.width && current.height == last.height &&
			current.pixelformat == last.pixelformat;
	}

	void Refresh()
	{
		// The real display callback takes this same lock across its flip.
		// Never overwrite a pending change, even during a fade or teardown.
		const uint64_t now = Now();
		if (!last.base || now < next_us) return;
		if (Matches(SCE_DISPLAY_SETBUF_IMMEDIATE) && Matches(SCE_DISPLAY_SETBUF_NEXTFRAME) &&
			__real_sceDisplaySetFrameBuf(&last, SCE_DISPLAY_SETBUF_NEXTFRAME) == 0) {
			++repeats;
			next_us = now + 125000U;
		} else {
			last.base = NULL;
			++skipped;
		}
	}

	static void *Run(void *arg)
	{
		LoadingDisplay &display = *static_cast<LoadingDisplay *>(arg);
		while (display.active.load(std::memory_order_acquire)) {
			sceKernelDelayThread(25000U);
			pthread_mutex_lock(&display.lock);
			if (display.active.load(std::memory_order_relaxed)) display.Refresh();
			pthread_mutex_unlock(&display.lock);
		}
		return NULL;
	}
};
LoadingDisplay g_loading;

// A display buffer is free when the display callback that replaced it is over.
// With vitaGL's order an entry frees its own buffer instead, one callback
// earlier.
uint64_t Buffer_Release(uint32_t entry)
{
	const uint32_t distance = g_reverse_order ? g_buffers - 1U : g_buffers;
	if (entry < distance) return 0U;
	const uint32_t callback = entry - distance;
	const uint32_t shown = g_shown.load(std::memory_order_acquire);
	if (callback >= shown || shown - callback > FRAMES) return 0U;
	return g_shown_us[callback % FRAMES];
}

void Evaluate_Scenes()
{
	const uint32_t completed = g_completed.load(std::memory_order_acquire);
	while (g_evaluated != completed) {
		const Scene &row = g_scenes[g_evaluated % SCENES];
		const SceneTimes times = {row.submitted, row.display ? Buffer_Release(row.entry) : 0U,
			row.vertex_end, row.fragment_end};
		const uint32_t gpu = Scene_Gpu_Us(times, g_previous_end);
		// A frame that was reported without this scene is gone.
		if (static_cast<int32_t>(row.frame - g_reported) >= 0) {
			FrameState &frame = g_frames[row.frame % FRAMES];
			frame.gpu += gpu;
			frame.last_fragment_end = row.fragment_end;
			++frame.evaluated;
		}
		++g_evaluated;
	}
}

void Report_Window(uint32_t frame_number);

void Report_Frames(uint32_t frame_number)
{
	while (g_reported != g_frame) {
		FrameState &state = g_frames[g_reported % FRAMES];
		const bool gpu_done = state.evaluated == state.scenes;
		const uint32_t callbacks = g_shown.load(std::memory_order_acquire);
		const bool shown = !state.queued || static_cast<int32_t>(callbacks - state.entry) > 0;
		// Leave room for the frames still in flight; a frame that is not
		// complete by then counts as not timed.
		if ((!gpu_done || !shown) && g_frame - g_reported < FRAMES - 4U) break;
		Frame frame = {};
		frame.interval = state.interval;
		frame.wait = state.wait;
		frame.vblanks = state.vblanks;
		frame.gpu = state.gpu;
		frame.scenes = state.scenes;
		frame.gpu_known = g_active && gpu_done && !state.untimed && state.scenes != 0U;
		if (frame.gpu_known && state.queued && shown && callbacks - state.entry <= FRAMES) {
			frame.shown_early = Difference(g_shown_us[state.entry % FRAMES], state.last_fragment_end);
		}
		static uint32_t before[2];	// GPU time of the two frames before
		frame.gpu_queued = static_cast<uint32_t>(Later(frame.gpu_known ? frame.gpu : 0U, Later(before[0], before[1])));
		before[1] = before[0];
		before[0] = frame.gpu_known ? frame.gpu : 0U;
		if (state.interval != 0U) {
			g_window.Add(frame);
			if (frame.gpu_known && frame.interval <= STALL_US) g_profile_gpu.Add(frame.gpu);
		}
		state = FrameState();
		++g_reported;
	}
	if (g_window.frames >= WINDOW_FRAMES) Report_Window(frame_number);
}

void Append(char *line, size_t capacity, size_t &used, const char *format, ...)
	__attribute__((format(printf, 4, 5)));

void Append(char *line, size_t capacity, size_t &used, const char *format, ...)
{
	if (used + 1U >= capacity) return;
	va_list arguments;
	va_start(arguments, format);
	const int written = vsnprintf(line + used, capacity - used, format, arguments);
	va_end(arguments);
	if (written > 0) used += static_cast<size_t>(written);
	if (used >= capacity) used = capacity - 1U;
}

// Time each thread ran and each core was idle since the last window.
void Report_Threads(uint64_t wall)
{
	static uint64_t last_idle[4];
	static uint64_t last_game = 0U;
	char line[900];
	size_t used = 0U;
	line[0] = 0;
	SceKernelSystemInfo system;
	memset(&system, 0, sizeof(system));
	system.size = sizeof(system);
	const bool known = sceKernelGetSystemInfo(&system) >= 0;
	Append(line, sizeof(line), used, "A4 thread-load v1: window=%u wall_us=%llu idle_us=",
		g_window_index, static_cast<unsigned long long>(wall));
	for (unsigned core = 0U; core < 4U; ++core) {
		const uint64_t idle = known ? system.cpuInfo[core].idleClock : 0U;
		Append(line, sizeof(line), used, "%s%llu", core != 0U ? "/" : "",
			static_cast<unsigned long long>(idle - last_idle[core]));
		last_idle[core] = idle;
	}
	Append(line, sizeof(line), used, " run_us:");
	SceKernelThreadInfo info;
	memset(&info, 0, sizeof(info));
	info.size = sizeof(info);
	if (sceKernelGetThreadInfo(g_game_thread, &info) >= 0) {
		Append(line, sizeof(line), used, " game=%llu",
			static_cast<unsigned long long>(info.runClocks - last_game));
		last_game = info.runClocks;
	}
	for (uint32_t i = 0U; i < THREADS; ++i) {
		ThreadRow &row = g_threads[i];
		unsigned state = row.state.load(std::memory_order_acquire);
		if (state < THREAD_CREATED) continue;
		memset(&info, 0, sizeof(info));
		info.size = sizeof(info);
		if (sceKernelGetThreadInfo(row.id.load(std::memory_order_relaxed), &info) < 0) {
			// Deleted. Only this thread frees rows, and only logged ones, so
			// that a short thread still leaves its line.
			if (state == THREAD_LOGGED) row.state.store(THREAD_FREE, std::memory_order_release);
			continue;
		}
		const uint64_t run = info.runClocks - row.run;
		row.run = info.runClocks;
		if (run != 0U) Append(line, sizeof(line), used, " %s#%u=%llu", row.name,
			static_cast<unsigned>(i), static_cast<unsigned long long>(run));
	}
	A30_Vita_Log("%s\n", line);
}

void Report_Window(uint32_t frame_number)
{
	const uint64_t begin = Now();
	const uint64_t wall = begin - g_window_begin;
	const Window &w = g_window;
	A30_Vita_Log("A4 frame-load v1: window=%u frame=%u frames=%u wall_us=%llu cpu_busy_us=%u cpu_max_us=%u wait_us=%u wait_max_us=%u gpu_busy_us=%u gpu_max_us=%u gpu_frames=%u scenes=%u missed_vblanks=%u max_vblanks=%u late_cpu=%u late_gpu=%u late_both=%u late_other=%u shown_early=%u early_max_us=%u untimed=%u wait_errors=%u stalls=%u stall_max_us=%u order=%u\n",
		g_window_index, frame_number, w.frames, static_cast<unsigned long long>(wall),
		w.cpu.Average(), w.cpu.maximum, w.wait.Average(), w.wait.maximum,
		w.gpu.Average(), w.gpu.maximum, w.gpu.count, w.scenes, w.missed, w.most_vblanks,
		w.cause[MISS_CPU], w.cause[MISS_GPU], w.cause[MISS_BOTH], w.cause[MISS_OTHER],
		w.early_frames, w.early_max, g_untimed_scenes,
		g_wait_errors.load(std::memory_order_relaxed), w.stall.count, w.stall.maximum,
		g_reverse_order ? 1U : 0U);
	Frame_Load_Log_New_Threads();
	Report_Threads(wall);
	g_window.Reset();
	g_untimed_scenes = 0U;
	g_window_begin = begin;
	++g_window_index;
}

// Every thread of the title starts here and goes on to its own entry.
int Thread_Start(SceSize bytes, void *argument)
{
	const SceUID self = sceKernelGetThreadId();
	for (ThreadRow &row : g_threads) {
		const unsigned state = row.state.load(std::memory_order_acquire);
		if (state < THREAD_CREATED || row.id.load(std::memory_order_relaxed) != self) continue;
		const SceKernelThreadEntry entry = row.entry;
		if (state == THREAD_CREATED) {	// else started again after its end
			row.fpscr = Read_Fpscr();
			row.state.store(THREAD_RUNNING, std::memory_order_release);
		}
		return entry(bytes, argument);
	}
	return -1;	// not reached: a thread starts after its creation returned
}

} // namespace

extern "C" int __wrap_sceGxmEndScene(SceGxmContext *context, const SceGxmNotification *vertex,
	const SceGxmNotification *fragment)
{
	FrameState &frame = g_frames[g_frame % FRAMES];
	if (!g_active) return __real_sceGxmEndScene(context, vertex, fragment);
	if (g_submitted - g_evaluated >= SCENES) Evaluate_Scenes();
	if (vertex != NULL || g_submitted - g_evaluated >= SCENES) {
		// Someone else needs the notification, or the table is full.
		frame.untimed = true;
		++g_untimed_scenes;
		return __real_sceGxmEndScene(context, vertex, fragment);
	}
	Scene &row = g_scenes[g_submitted % SCENES];
	row.frame = g_frame;
	row.display = false;
	row.query.address = NULL;
	if (fragment != NULL) row.query = *fragment;
	const SceGxmNotification vertex_word = Word(g_submitted, 0U);
	const SceGxmNotification fragment_word = Word(g_submitted, 1U);
	// The timing thread reads the row only after the GPU wrote both words.
	row.submitted = Now();
	std::atomic_thread_fence(std::memory_order_release);
	const int result = __real_sceGxmEndScene(context, &vertex_word, &fragment_word);
	if (result < 0) {
		// Nothing will write the words. Stop timing instead of waiting forever.
		g_active = false;
		frame.untimed = true;
		return __real_sceGxmEndScene(context, vertex, fragment);
	}
	++g_submitted;
	++frame.scenes;
	return result;
}

extern "C" int __wrap_sceGxmDisplayQueueAddEntry(SceGxmSyncObject *old_buffer,
	SceGxmSyncObject *new_buffer, const void *data)
{
	if (!g_started) return __real_sceGxmDisplayQueueAddEntry(old_buffer, new_buffer, data);
	const uint32_t entry = g_queued.load(std::memory_order_relaxed);
	// vitaGL's display_queue_callback_data starts with the buffer address.
	if (data != NULL) memcpy(&g_queue_address[entry % FRAMES], data, sizeof(void *));
	g_queued.store(entry + 1U, std::memory_order_release);
	FrameState &frame = g_frames[g_frame % FRAMES];
	frame.entry = entry;
	frame.queued = true;
	if (g_submitted != g_evaluated) {
		// vitaGL ends the scene of the display buffer right before this call.
		Scene &last = g_scenes[(g_submitted - 1U) % SCENES];
		last.entry = entry;
		last.display = true;
	}
	const uint64_t begin = Now();
	const int result = g_reverse_order ?
		__real_sceGxmDisplayQueueAddEntry(new_buffer, old_buffer, data) :
		__real_sceGxmDisplayQueueAddEntry(old_buffer, new_buffer, data);
	g_queue_wait += Difference(begin, Now());
	return result;
}

namespace {
void Finish_Callback()
{
	const uint32_t entry = g_shown.load(std::memory_order_relaxed);
	g_shown_us[entry % FRAMES] = Now();
	g_in_callback.store(false, std::memory_order_relaxed);
	g_shown.store(entry + 1U, std::memory_order_release);
}
}

extern "C" int __wrap_sceDisplaySetFrameBuf(const SceDisplayFrameBuf *buffer, SceDisplaySetBufSync sync)
{
	const uint32_t entry = g_shown.load(std::memory_order_relaxed);
	// Only the queue's own flips; the text screen of the start uses this too.
	if (g_started && buffer != NULL && entry != g_queued.load(std::memory_order_acquire) &&
		buffer->base == g_queue_address[entry % FRAMES]) {
		// Without vsync the callback does not wait, so the last one ended here.
		if (g_in_callback.load(std::memory_order_relaxed)) Finish_Callback();
		g_in_callback.store(true, std::memory_order_relaxed);
	}
	if (!g_loading.active.load(std::memory_order_acquire))
		return __real_sceDisplaySetFrameBuf(buffer, sync);
	pthread_mutex_lock(&g_loading.lock);
	const int result = __real_sceDisplaySetFrameBuf(buffer, sync);
	g_loading.last.base = NULL;
	if (g_loading.active.load(std::memory_order_relaxed) && result == 0 &&
		sync == SCE_DISPLAY_SETBUF_NEXTFRAME && buffer && buffer->size == sizeof(*buffer) &&
		buffer->base && buffer->width == 960U && buffer->height == 544U &&
		buffer->pitch >= buffer->width && buffer->pixelformat == SCE_DISPLAY_PIXELFORMAT_A8B8G8R8) {
		g_loading.last = *buffer;
		g_loading.next_us = Now() + 125000U;
		++g_loading.flips;
	}
	pthread_mutex_unlock(&g_loading.lock);
	return result;
}

bool USB_Loading_Display_Start()
{
	// Called only by the game thread, independently of GPU profiling.
	if (g_loading.active.load() ||
		!Read_Switch("ux0:data/renegade/user/config/usb-loading-v1.flag", "RVUL1", false)) return false;
	pthread_attr_t attr;
	if (pthread_attr_init(&attr) != 0) return false;
	pthread_mutex_lock(&g_loading.lock);
	g_loading.last.base = NULL;
	g_loading.flips = g_loading.repeats = g_loading.skipped = 0;
	g_loading.active.store(true, std::memory_order_release);
	const bool started = pthread_attr_setstacksize(&attr, 64U * 1024U) == 0 &&
		pthread_create(&g_loading.thread, &attr, LoadingDisplay::Run, &g_loading) == 0;
	if (!started) g_loading.active.store(false, std::memory_order_release);
	pthread_mutex_unlock(&g_loading.lock);
	pthread_attr_destroy(&attr);
	return started;
}

void USB_Loading_Display_Stop()
{
	pthread_mutex_lock(&g_loading.lock);
	const bool running = g_loading.active.exchange(false);
	g_loading.last.base = NULL;
	pthread_mutex_unlock(&g_loading.lock);
	if (!running) return;
	pthread_join(g_loading.thread, NULL);
	A30_Vita_Log("A4 USB loading: flips=%u repeats=%u skipped=%u\n",
		g_loading.flips, g_loading.repeats, g_loading.skipped);
}

extern "C" int __wrap_sceDisplayWaitVblankStartMulti(unsigned int count)
{
	const int result = __real_sceDisplayWaitVblankStartMulti(count);
	if (g_started && g_in_callback.load(std::memory_order_relaxed)) Finish_Callback();
	return result;
}

extern "C" SceUID __wrap_sceKernelCreateThread(const char *name, SceKernelThreadEntry entry,
	int priority, SceSize stack, SceUInt attributes, int mask, const SceKernelThreadOptParam *option)
{
	ThreadRow *row = NULL;
	for (ThreadRow &candidate : g_threads) {
		unsigned free_state = THREAD_FREE;
		if (candidate.state.compare_exchange_strong(free_state, THREAD_RESERVED)) {
			row = &candidate;
			break;
		}
	}
	if (row == NULL) return __real_sceKernelCreateThread(name, entry, priority, stack, attributes, mask, option);
	row->entry = entry;
	unsigned used = 0U;
	for (; name != NULL && name[used] != 0 && used + 1U < sizeof(row->name); ++used) {
		const char letter = name[used];
		row->name[used] = letter <= ' ' || letter == '=' || letter == '#' ? '_' : letter;
	}
	row->name[used] = 0;
	row->priority = priority;
	row->mask = mask;
	row->role.store(nullptr, std::memory_order_relaxed);
	row->run = 0U;
	const SceUID id = __real_sceKernelCreateThread(name, Thread_Start, priority, stack,
		attributes, mask, option);
	// The system gives the number of a deleted thread out again: drop its row.
	for (ThreadRow &old : g_threads) {
		if (id >= 0 && &old != row && old.state.load(std::memory_order_acquire) >= THREAD_CREATED &&
			old.id.load(std::memory_order_relaxed) == id) old.state.store(THREAD_FREE, std::memory_order_release);
	}
	row->id.store(id, std::memory_order_relaxed);
	row->state.store(id >= 0 ? THREAD_CREATED : THREAD_FREE, std::memory_order_release);
	return id;
}

void Frame_Load_Worker_Ready(const char *role)
{
	const SceUID self = sceKernelGetThreadId();
	for (ThreadRow &row : g_threads) {
		if (row.state.load(std::memory_order_acquire) != THREAD_RUNNING ||
			row.id.load(std::memory_order_relaxed) != self ||
			row.role.load(std::memory_order_acquire) != nullptr) continue;
		// Only this thread can publish its row. No worker-side formatting or logging.
		SceKernelThreadInfo info = {};
		info.size = sizeof(info);
		row.sample_rc = sceKernelGetThreadInfo(self, &info);
		row.cpu = info.currentCpuId;
		row.actual_priority = info.currentPriority;
		row.actual_mask = info.currentCpuAffinityMask;
		row.role.store(role, std::memory_order_release);
		return;
	}
}

void Frame_Load_Log_New_Threads()
{
	for (uint32_t i = 0U; i < THREADS; ++i) {
		ThreadRow &row = g_threads[i];
		unsigned running = THREAD_RUNNING;
		if (!row.state.compare_exchange_strong(running, THREAD_LOGGED)) continue;
		const char *role = row.role.load(std::memory_order_acquire);
		int rc, cpu, priority, mask;
		if (role != nullptr) {
			rc = row.sample_rc;
			cpu = row.cpu;
			priority = row.actual_priority;
			mask = row.actual_mask;
		} else {
			// Named SDK threads and untagged workers may already be asleep or gone.
			SceKernelThreadInfo info = {};
			info.size = sizeof(info);
			rc = sceKernelGetThreadInfo(row.id.load(std::memory_order_relaxed), &info);
			cpu = info.lastExecutedCpuId;
			priority = info.currentPriority;
			mask = info.currentCpuAffinityMask;
		}
		A30_Vita_Log("A4 thread v1: index=%u name=%s priority=%08X mask=%08X fpscr=%08X FZ=%u DN=%u rmode=%u"
			" role=%s sample=%s info_rc=%08X cpu=%d effective_priority=%d effective_mask=%08X\n",
			static_cast<unsigned>(i), row.name, static_cast<unsigned>(row.priority),
			static_cast<unsigned>(row.mask), static_cast<unsigned>(row.fpscr),
			static_cast<unsigned>((row.fpscr >> 24) & 1U),
			static_cast<unsigned>((row.fpscr >> 25) & 1U),
			static_cast<unsigned>((row.fpscr >> 22) & 3U),
			role != nullptr ? role : "unknown", role != nullptr ? "self" : "last",
			static_cast<unsigned>(rc), rc < 0 ? -1 : cpu, rc < 0 ? -1 : priority,
			rc < 0 ? 0U : static_cast<unsigned>(mask));
	}
}

extern "C" uint8_t gxm_display_buffer_count;	// vitaGL, read only

void Frame_Load_Start()
{
	if (g_started) return;
	g_game_thread = sceKernelGetThreadId();
	g_buffers = gxm_display_buffer_count;
	g_reverse_order = Read_Switch("ux0:data/renegade/user/config/display-queue-order-v1.flag",
		"RVDQ1", false);
	const bool wanted = Read_Switch("ux0:data/renegade/user/config/frame-load-v1.flag",
		"RVFL1", true);
	int result = 0;
	g_window.Reset();
	g_words = sceGxmGetNotificationRegion();
	if (wanted && g_words != NULL) {
		for (uint32_t i = 0U; i < SCENES * 2U; ++i) g_words[FIRST_WORD + i] = 0U;
		// Above the log and collector threads of the same core: a late clock
		// read would count as GPU time.
		const SceUID thread = __real_sceKernelCreateThread("RenegadeGpuTiming", Timing_Thread,
			0x10000100 - 16, 0x2000, 0, SCE_KERNEL_CPU_MASK_USER_2, NULL);
		result = thread < 0 ? thread : sceKernelStartThread(thread, 0, NULL);
		g_active = result >= 0;
	}
	g_started = true;
	g_last_present = g_window_begin = Now();
	g_last_vcount = static_cast<uint32_t>(sceDisplayGetVcount());
	A30_Vita_Log("A4 frame-load v1: configured gpu=%d order=%d buffers=%u result=%08X\n",
		g_active ? 1 : 0, g_reverse_order ? 1 : 0, g_buffers, static_cast<unsigned>(result));
}

void Frame_Load_Presented(uint32_t frame_number, uint32_t vcount)
{
	if (!g_started) return;
	const uint64_t now = Now();
	FrameState &state = g_frames[g_frame % FRAMES];
	state.interval = Difference(g_last_present, now);
	state.wait = g_queue_wait;
	state.vblanks = vcount - g_last_vcount;
	g_last_present = now;
	g_last_vcount = vcount;
	g_queue_wait = 0U;
	++g_frame;
	Evaluate_Scenes();
	Report_Frames(frame_number);
}

void Frame_Load_Profile_Fields(char *text, size_t capacity)
{
	if (capacity == 0U) return;
	text[0] = 0;
	if (g_profile_gpu.count == 0U) return;
	snprintf(text, capacity, " gpu_busy_us=%u gpu_max_us=%u gpu_frames=%u",
		g_profile_gpu.Average(), g_profile_gpu.maximum, g_profile_gpu.count);
	g_profile_gpu = Total();
}

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
