"""Host checks of the frame load module (port/developer/frame_load.cpp).

The real module runs against a fake sceGxm, display queue and clock: the test
decides when each GPU job ends and when each callback runs, so every reported
number is known in advance. Changed copies of the sources must fail.
"""
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
DEVELOPER = ROOT / "port/developer"
FILES = ("frame_load.cpp", "frame_load.h", "frame_load_policy.h")

HEADERS = {
    "psp2/kernel/processmgr.h": """
#pragma once
#include <stdint.h>
extern "C" uint64_t sceKernelGetProcessTimeWide(void);
""",
    "psp2/kernel/threadmgr.h": """
#pragma once
#include <stddef.h>
#include <stdint.h>
typedef int SceUID; typedef unsigned SceSize; typedef unsigned SceUInt; typedef unsigned SceUInt32;
typedef int (*SceKernelThreadEntry)(SceSize, void *);
struct SceKernelThreadOptParam;
struct SceKernelThreadInfo { SceSize size; uint64_t runClocks; int currentCpuId, lastExecutedCpuId, currentPriority, currentCpuAffinityMask; };
struct SceKernelSystemInfo { SceSize size; struct { uint64_t idleClock; } cpuInfo[4]; };
enum { SCE_KERNEL_CPU_MASK_USER_2 = 0x40000 };
extern "C" {
SceUID sceKernelGetThreadId(void);
int sceKernelDelayThread(unsigned);
int sceKernelStartThread(SceUID, SceSize, void *);
int sceKernelGetThreadInfo(SceUID, SceKernelThreadInfo *);
int sceKernelGetSystemInfo(SceKernelSystemInfo *);
}
""",
    "psp2/gxm.h": """
#pragma once
struct SceGxmContext; struct SceGxmSyncObject;
struct SceGxmNotification { volatile unsigned int *address; unsigned int value; };
extern "C" volatile unsigned int *sceGxmGetNotificationRegion(void);
extern "C" int sceGxmNotificationWait(const SceGxmNotification *);
""",
    "psp2/display.h": """
#pragma once
struct SceDisplayFrameBuf {
    unsigned size = sizeof(SceDisplayFrameBuf);
    void *base = nullptr;
    unsigned pitch = 960, pixelformat = 0, width = 960, height = 544;
};
enum SceDisplaySetBufSync { SCE_DISPLAY_SETBUF_IMMEDIATE, SCE_DISPLAY_SETBUF_NEXTFRAME };
enum { SCE_DISPLAY_PIXELFORMAT_A8B8G8R8 = 0 };
extern "C" int sceDisplayGetFrameBuf(SceDisplayFrameBuf *, SceDisplaySetBufSync);
extern "C" int sceDisplayGetVcount(void);
""",
}

HARNESS = r'''
#include "frame_load.h"
#include "frame_load_policy.h"
#include <psp2/display.h>
#include <psp2/gxm.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <condition_variable>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::_Exit(1); } } while (0)

static std::atomic<uint64_t> g_now{1000000};
static std::mutex g_lock;
static std::condition_variable g_wake;
static volatile unsigned g_words[512];
static unsigned g_waits = 0;		// notification waits entered
static bool g_false_return = false;
static std::vector<std::string> g_lines;
struct End { SceGxmNotification vertex, fragment; bool with_vertex; };
static std::vector<End> g_ends;
static int g_end_result = 0;
static const void *g_order[2];
static uint64_t g_queue_block = 0;
static std::map<int, SceKernelThreadEntry> g_entries;
static int g_next_thread = 100;
static thread_local int g_self = 1;
static bool g_deleted[4000];
static std::atomic<unsigned> g_ticks{0}, g_sets{0};
static std::atomic<int> g_set_result{7}, g_display_change{0};
static std::atomic<void *> g_display{nullptr};
extern "C" { uint8_t gxm_display_buffer_count = 3; }

extern "C" {
uint64_t sceKernelGetProcessTimeWide(void) { return g_now.load(); }
SceUID sceKernelGetThreadId(void) { return g_self; }
int sceKernelDelayThread(unsigned) { ++g_ticks; std::this_thread::sleep_for(std::chrono::microseconds(100)); return 0; }
int sceKernelStartThread(SceUID id, SceSize bytes, void *argument)
{
	SceKernelThreadEntry entry = g_entries.at(id);
	std::thread([=] { g_self = id; entry(bytes, argument); }).detach();
	return 0;
}
int sceKernelGetThreadInfo(SceUID id, SceKernelThreadInfo *info)
{
	if (g_deleted[id]) return -1;
	info->currentCpuId = 1; info->lastExecutedCpuId = 2; info->currentPriority = 176; info->currentCpuAffinityMask = 0x40000;
	info->runClocks = g_now.load() / 2;
	return 0;
}
int sceKernelGetSystemInfo(SceKernelSystemInfo *info)
{
	for (int i = 0; i < 4; ++i) info->cpuInfo[i].idleClock = g_now.load() / (i + 2);
	return 0;
}
volatile unsigned int *sceGxmGetNotificationRegion(void) { return g_words; }
int sceGxmNotificationWait(const SceGxmNotification *n)
{
	std::unique_lock<std::mutex> hold(g_lock);
	++g_waits;
	g_wake.notify_all();
	if (g_false_return) { g_false_return = false; return -1; }
	g_wake.wait(hold, [&] { return *n->address == n->value; });
	return 0;
}
int sceDisplayGetVcount(void) { return 0; }
int __real_sceGxmEndScene(SceGxmContext *, const SceGxmNotification *v, const SceGxmNotification *f)
{
	if (g_end_result < 0) { int r = g_end_result; g_end_result = 0; return r; }
	End end = {};
	end.with_vertex = v != NULL;
	if (v) end.vertex = *v;
	if (f) end.fragment = *f;
	g_ends.push_back(end);
	return 0;
}
int __real_sceGxmDisplayQueueAddEntry(SceGxmSyncObject *a, SceGxmSyncObject *b, const void *)
{
	g_order[0] = a; g_order[1] = b;
	g_now += g_queue_block;
	return 0;
}
int __real_sceDisplaySetFrameBuf(const SceDisplayFrameBuf *frame, SceDisplaySetBufSync sync)
{
	CHECK(sync == SCE_DISPLAY_SETBUF_NEXTFRAME);
	++g_sets;
	if (g_set_result == 0) g_display = frame ? frame->base : nullptr;
	return g_set_result;
}
int sceDisplayGetFrameBuf(SceDisplayFrameBuf *frame, SceDisplaySetBufSync sync)
{
	CHECK(frame->size == sizeof(*frame));
	frame->base = g_display.load();
	if (g_display_change == 1 && sync == SCE_DISPLAY_SETBUF_IMMEDIATE) frame->base = nullptr;
	if (g_display_change == 2 && sync == SCE_DISPLAY_SETBUF_NEXTFRAME) ++frame->pitch;
	return g_display_change == 3 ? -1 : 0;
}
int __real_sceDisplayWaitVblankStartMulti(unsigned) { return 9; }
SceUID __real_sceKernelCreateThread(const char *, SceKernelThreadEntry entry, int, SceSize, SceUInt, int, const SceKernelThreadOptParam *)
{
	if (entry == NULL) return -5;
	g_entries[g_next_thread] = entry;
	return g_next_thread++;
}
int __wrap_sceGxmEndScene(SceGxmContext *, const SceGxmNotification *, const SceGxmNotification *);
int __wrap_sceGxmDisplayQueueAddEntry(SceGxmSyncObject *, SceGxmSyncObject *, const void *);
int __wrap_sceDisplaySetFrameBuf(const SceDisplayFrameBuf *, SceDisplaySetBufSync);
int __wrap_sceDisplayWaitVblankStartMulti(unsigned);
SceUID __wrap_sceKernelCreateThread(const char *, SceKernelThreadEntry, int, SceSize, SceUInt, int, const SceKernelThreadOptParam *);
}

int A30_Vita_Log(const char *format, ...)
{
	char line[4096];
	va_list a;
	va_start(a, format);
	vsnprintf(line, sizeof(line), format, a);
	va_end(a);
	g_lines.push_back(line);
	fputs(line, stdout);
	return 0;
}

static std::string Last(const char *head)
{
	for (auto i = g_lines.rbegin(); i != g_lines.rend(); ++i) if (i->compare(0, strlen(head), head) == 0) return *i;
	return "";
}
static unsigned Field(const std::string &line, const char *key)
{
	const std::string k = std::string(" ") + key + "=";
	const size_t at = line.find(k);
	if (at == std::string::npos) { fprintf(stderr, "no field %s in %s\n", key, line.c_str()); std::_Exit(1); }
	return strtoul(line.c_str() + at + k.size(), NULL, 10);
}

// Ends one job at the given time and returns once the timing thread sleeps on
// the next word, so its clock read is over.
static void Write_Word(const SceGxmNotification &n, uint64_t at)
{
	std::unique_lock<std::mutex> hold(g_lock);
	const unsigned before = g_waits;
	const uint64_t back = g_now.exchange(at);
	*n.address = n.value;
	g_wake.notify_all();
	g_wake.wait(hold, [&] { return g_waits != before; });
	g_now = back;
}
static void Finish(size_t scene, uint64_t vertex, uint64_t fragment)
{
	Write_Word(g_ends[scene].vertex, vertex);
	Write_Word(g_ends[scene].fragment, fragment);
}

static unsigned g_query = 0;
static volatile unsigned g_query_word;
static size_t End_Scene(uint64_t at)
{
	g_now = at;
	SceGxmNotification query = {&g_query_word, ++g_query};
	CHECK(__wrap_sceGxmEndScene(NULL, NULL, &query) == 0);
	return g_ends.size() - 1;
}
static void *g_buffers[3] = {(void *)0x100, (void *)0x200, (void *)0x300};
static unsigned g_entry = 0, g_vcount = 0, g_callback = 0;
static SceGxmSyncObject *const kOld = (SceGxmSyncObject *)0x11, *const kNew = (SceGxmSyncObject *)0x22;
static void Swap(uint64_t at, uint64_t blocked, unsigned vblanks)
{
	g_now = at;
	g_queue_block = blocked;
	void *data = g_buffers[g_entry++ % 3];
	CHECK(__wrap_sceGxmDisplayQueueAddEntry(kOld, kNew, &data) == 0);
	g_vcount += vblanks;
	Frame_Load_Presented(g_entry, g_vcount);
}
static void Callback(uint64_t begin, uint64_t end)
{
	const uint64_t back = g_now.exchange(begin);
	SceDisplayFrameBuf text;
	text.base = (void *)0x999;
	CHECK(__wrap_sceDisplaySetFrameBuf(&text, SCE_DISPLAY_SETBUF_NEXTFRAME) == 7);	// not from the queue
	SceDisplayFrameBuf buffer;
	buffer.base = g_buffers[g_callback++ % 3];
	CHECK(__wrap_sceDisplaySetFrameBuf(&buffer, SCE_DISPLAY_SETBUF_NEXTFRAME) == 7);
	g_now = end;
	CHECK(__wrap_sceDisplayWaitVblankStartMulti(1) == 9);
	g_now = back;
}

static std::atomic<int> g_ran{0};
static int Entry_A(SceSize bytes, void *argument) { CHECK(bytes == 4 && argument == &g_ran); Frame_Load_Worker_Ready("mixer"); Frame_Load_Worker_Ready("duplicate"); g_ran = 1; return 3; }
static int Entry_B(SceSize, void *) { g_ran = 2; return 4; }
static void Await(int value) { while (g_ran != value) std::this_thread::yield(); std::this_thread::sleep_for(std::chrono::milliseconds(5)); }

static void Policy()
{
	using namespace FrameLoad;
	uint64_t end = 0;
	CHECK(Scene_Gpu_Us({1000, 0, 2000, 5000}, end) == 4000 && end == 5000);
	CHECK(Scene_Gpu_Us({3000, 0, 5500, 9000}, end) == 4000 && end == 9000);	// waited for the one before
	CHECK(Scene_Gpu_Us({9500, 12000, 13000, 15000}, end) == 3000);			// waited for its buffer
	CHECK(Scene_Gpu_Us({9500, 0, 10000, 11000}, end) == 0 && end == 15000);
	Frame f = {33000, 1000, 2, 9000, 1, true, 0, 9000};
	CHECK(Cause(f) == MISS_CPU); f.gpu_queued = 20000; CHECK(Cause(f) == MISS_BOTH);
	f.wait = 17000; CHECK(Cause(f) == MISS_GPU); f.gpu_queued = 0; CHECK(Cause(f) == MISS_OTHER);
	f.vblanks = 1; CHECK(Cause(f) == MISS_NONE);
	bool on = false;
	CHECK(Parse_Switch("RVFL1 1\n", 8, "RVFL1", on) && on);
	CHECK(!Parse_Switch("RVFL1 2\n", 8, "RVFL1", on) && !Parse_Switch("RVDQ1 1\n", 8, "RVFL1", on));
	CHECK(!Parse_Switch("RVFL1 1", 7, "RVFL1", on) && !Parse_Switch("RVFL1 1\n", 9, "RVFL1", on));
}

// Keep the fake clock fixed across at least two complete worker iterations.
static void Advance(unsigned us, unsigned expected)
{
	g_now += us;
	const unsigned target = g_ticks + 3;
	while (g_ticks < target) std::this_thread::yield();
	CHECK(g_sets == expected);
}

static void Loading()
{
	SceDisplayFrameBuf frame;
	frame.base = g_buffers[0];
	const auto next = SCE_DISPLAY_SETBUF_NEXTFRAME;
	g_set_result = 0;
	CHECK(__wrap_sceDisplaySetFrameBuf(&frame, next) == 0);
	CHECK(USB_Loading_Display_Start());
	CHECK(!USB_Loading_Display_Start());
	Advance(500000, 1); // previous menu image never repeated
	CHECK(__wrap_sceDisplaySetFrameBuf(&frame, next) == 0);
	Advance(124999, 2);
	Advance(1, 3);
	Advance(125000, 4);
	frame.base = g_buffers[1];
	CHECK(__wrap_sceDisplaySetFrameBuf(&frame, next) == 0);
	Advance(125000, 6);
	CHECK(g_display == g_buffers[1]);
	for (int change = 1; change <= 3; ++change) {
		CHECK(__wrap_sceDisplaySetFrameBuf(&frame, next) == 0);
		g_display_change = change;
		Advance(300000, 6 + change);
		g_display_change = 0;
		Advance(300000, 6 + change); // no further attempt until a real flip
	}
	CHECK(__wrap_sceDisplaySetFrameBuf(&frame, next) == 0);
	CHECK(__wrap_sceDisplaySetFrameBuf(nullptr, next) == 0);
	Advance(300000, 11);
	CHECK(__wrap_sceDisplaySetFrameBuf(&frame, next) == 0);
	g_set_result = -5;
	CHECK(__wrap_sceDisplaySetFrameBuf(&frame, next) == -5);
	Advance(300000, 13);
	USB_Loading_Display_Stop();
	USB_Loading_Display_Stop();
	CHECK(Field(Last("A4 USB loading:"), "repeats") == 3);
	CHECK(Field(Last("A4 USB loading:"), "skipped") == 3);
	CHECK(USB_Loading_Display_Start());
	Advance(300000, 13);
	g_set_result = 0;
	CHECK(__wrap_sceDisplaySetFrameBuf(&frame, next) == 0);
	g_set_result = -1;
	Advance(125000, 15);
	Advance(250000, 15); // failed repeat invalidates the picture
	USB_Loading_Display_Stop();
	CHECK(Field(Last("A4 USB loading:"), "skipped") == 1);
	CHECK(g_entry == 0 && g_callback == 0 && g_ends.empty());
}

int main(int argc, char **argv)
{
	if (argc > 1 && !strcmp(argv[1], "loading")) {
		Loading();
		return 0;
	}
	CHECK(!USB_Loading_Display_Start());
	const bool reversed = argc > 1 && !strcmp(argv[1], "reversed");
	const bool off = argc > 1 && !strcmp(argv[1], "off");
	Policy();
	// Threads: created before the start, each runs its own entry once.
	const SceUID a = __wrap_sceKernelCreateThread("audio mixer", Entry_A, 1, 2, 3, 0x20000, NULL);
	const SceUID b = __wrap_sceKernelCreateThread("b", Entry_B, 1, 2, 3, 4, NULL);
	CHECK(sceKernelStartThread(b, 0, NULL) == 0); Await(2);		// the later one first
	CHECK(sceKernelStartThread(a, 4, &g_ran) == 0); Await(1);
	g_ran = 0; CHECK(sceKernelStartThread(a, 4, &g_ran) == 0); Await(1);	// an ended thread may be started again
	CHECK(__wrap_sceKernelCreateThread("none", NULL, 1, 2, 3, 4, NULL) > 0);	// the entry is replaced, not checked
	// Before the start everything passes straight through.
	SceGxmNotification query = {&g_query_word, 77};
	CHECK(__wrap_sceGxmEndScene(NULL, NULL, &query) == 0 && !g_ends.back().with_vertex && g_ends.back().fragment.value == 77);
	g_ends.clear();
	Frame_Load_Start();
	CHECK(Last("A4 frame-load v1: configured").find(off ? "gpu=0" : "gpu=1") != std::string::npos);
	if (off) {
		SceGxmNotification q = {&g_query_word, 78};
		CHECK(__wrap_sceGxmEndScene(NULL, NULL, &q) == 0 && !g_ends.back().with_vertex && g_ends.back().fragment.address == &g_query_word);
		for (unsigned i = 0; i < 140; ++i) { Swap(2000000 + 16667 * i, 0, 1); if (i >= 1) Callback(g_now - 100, g_now); }
		CHECK(Field(Last("A4 frame-load v1: window=0"), "gpu_frames") == 0);
		CHECK(Field(Last("A4 frame-load v1: window=0"), "missed_vblanks") == 0);
		char text[96]; Frame_Load_Profile_Fields(text, sizeof(text)); CHECK(text[0] == 0);
		puts("frame load host checks passed"); fflush(stdout); std::_Exit(0);
	}
	{
		std::unique_lock<std::mutex> hold(g_lock);
		g_wake.wait(hold, [] { return g_waits == 1; });
	}
	// 120 frames of 20 ms: two scenes, 3 ms and 5 ms of GPU work after the last
	// submission, 1 ms blocked at the queue. Every tenth misses one vblank with
	// 24 ms on the GPU. Frame 50 is shown 700 us before its last job ends.
	uint64_t t = 2000000;
	Swap(t, 0, 1);				// the first interval counts from the start
	Callback(t, t + 100);
	for (unsigned i = 1; i <= 125; ++i) {
		t += 20000;
		const bool slow = i % 10 == 0;
		const size_t first = End_Scene(t - 12000);
		const size_t second = End_Scene(t - 9000);
		Finish(first, t - 11000, t - 9000 + 1000);		// 4 ms, 1 ms into the second
		const uint64_t end = t - 8000 + (slow ? 20000 : 5000);
		Finish(second, t - 7500, end);
		CHECK(g_query_word == g_query);					// vitaGL's fence still advances
		Swap(t - 1000, 1000, slow ? 2 : 1);
		CHECK(g_order[0] == (reversed ? (void *)kNew : (void *)kOld) && g_order[1] == (reversed ? (void *)kOld : (void *)kNew));
		Callback(end - 2000, i == 50 ? end - 700 : end + 10);
	}
	const std::string w = Last("A4 frame-load v1: window=0");
	CHECK(!w.empty() && Field(w, "frames") == 120 && Field(w, "gpu_frames") == 119);
	CHECK(Field(w, "wait_max_us") == 1000 && Field(w, "scenes") == 238);
	CHECK(Field(w, "missed_vblanks") == 11 && Field(w, "max_vblanks") == 2);
	CHECK(Field(w, "gpu_max_us") >= 24000 && Field(w, "late_both") == 11);
	CHECK(Field(w, "shown_early") == 1 && Field(w, "early_max_us") == 700);
	CHECK(Field(w, "stalls") == 1 && Field(w, "untimed") == 0 && Field(w, "wait_errors") == 0);
	CHECK(Field(w, "order") == (reversed ? 1u : 0u));
	char text[96];
	Frame_Load_Profile_Fields(text, sizeof(text));
	CHECK(Field(text, "gpu_max_us") == Field(w, "gpu_max_us") && Field(text, "gpu_frames") >= 119);
	Frame_Load_Profile_Fields(text, sizeof(text));
	CHECK(text[0] == 0);
	const std::string threads = Last("A4 thread-load v1:");
	CHECK(threads.find(" game=") != std::string::npos && threads.find(" audio_mixer#0=") != std::string::npos);
	CHECK(Last("A4 thread v1: index=0").find("name=audio_mixer") != std::string::npos);
	CHECK(Last("A4 thread v1: index=0").find("role=mixer sample=self info_rc=00000000 cpu=1 effective_priority=176 effective_mask=00040000") != std::string::npos);
	CHECK(Last("A4 thread v1: index=1").find("role=unknown sample=last info_rc=00000000 cpu=2") != std::string::npos);
	const size_t lines = g_lines.size();
	Frame_Load_Log_New_Threads();
	CHECK(lines == g_lines.size());
	// Someone else's vertex notification and a full table are passed on.
	SceGxmNotification vertex = {&g_words[100], 5};
	CHECK(__wrap_sceGxmEndScene(NULL, &vertex, NULL) == 0 && g_ends.back().vertex.address == &g_words[100]);
	const size_t base = g_ends.size();
	for (unsigned i = 0; i < 40; ++i) { SceGxmNotification q = {&g_query_word, ++g_query}; CHECK(__wrap_sceGxmEndScene(NULL, NULL, &q) == 0); }
	CHECK(g_ends[base + 31].with_vertex && !g_ends[base + 32].with_vertex && g_ends[base + 39].fragment.address == &g_query_word);
	for (unsigned i = 0; i < 32; ++i) Finish(base + i, g_now, g_now);
	Swap(g_now + 16667, 0, 1);
	// A wait that returns without the value is counted and does not count as an end.
	g_false_return = true;
	const size_t late = End_Scene(g_now + 1000);
	Finish(late, g_now + 1000, g_now + 2000);
	// A deleted thread leaves the table; its number may come back for another.
	g_deleted[a] = true;
	for (unsigned i = 0; i < 260; ++i) {
		const uint64_t at = g_now + 16667;
		const size_t s = End_Scene(at - 5000);
		Finish(s, at - 4000, at - 2000);
		Swap(at, 0, 1);
		Callback(at + 10, at + 20);
	}
	CHECK(Last("A4 thread-load v1:").find("audio_mixer") == std::string::npos);
	g_next_thread = a; g_deleted[a] = false; g_ran = 0;
	const SceUID again = __wrap_sceKernelCreateThread("again", Entry_B, 1, 2, 3, 4, NULL);
	CHECK(again == a && sceKernelStartThread(again, 0, NULL) == 0); Await(2);
	g_next_thread = 2000;
	const std::string last = Last("A4 frame-load v1: window=2");
	CHECK(Field(last, "gpu_busy_us") == 3000 && Field(last, "gpu_max_us") == 3000 && Field(last, "gpu_frames") == 120);
	CHECK(Field(last, "cpu_busy_us") == 16667 && Field(last, "missed_vblanks") == 0);
	// The system refuses the notifications: the scene is ended without them.
	g_end_result = -1;
	SceGxmNotification q = {&g_query_word, 4000};
	CHECK(__wrap_sceGxmEndScene(NULL, NULL, &q) == 0 && !g_ends.back().with_vertex);
	CHECK(__wrap_sceGxmEndScene(NULL, NULL, &q) == 0 && !g_ends.back().with_vertex);
	puts("frame load host checks passed");
	fflush(stdout);
	std::_Exit(0);
}
'''

# (file, old text, new text): each one is a mistake the checks must notice.
MISTAKES = [
    ("frame_load_policy.h", "Later(Later(scene.submitted, scene.released), previous_end)", "Later(scene.submitted, scene.released)"),
    ("frame_load_policy.h", "missed += frame.vblanks - 1U", "missed += frame.vblanks"),
    ("frame_load.cpp", "word.value = scene + 1U;", "word.value = scene % SCENES + 1U;"),
    ("frame_load.cpp", "if (row.query.address != NULL) *row.query.address = row.query.value;", ""),
    ("frame_load.cpp", "row.id.load(std::memory_order_relaxed) != self) continue;", "self < 0) continue;"),
    ("frame_load.cpp", "__real_sceGxmDisplayQueueAddEntry(new_buffer, old_buffer, data) :", "__real_sceGxmDisplayQueueAddEntry(old_buffer, new_buffer, data) :"),
]


class FrameLoad(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if shutil.which("g++") is None:
            raise unittest.SkipTest("g++ unavailable")
        # The harness is the same for every variant: compile it once.
        cls.shared = tempfile.TemporaryDirectory(prefix="frame-load-")
        cls.addClassCleanup(cls.shared.cleanup)
        cls.common = Path(cls.shared.name)
        for name, text in HEADERS.items():
            (cls.common / name).parent.mkdir(parents=True, exist_ok=True)
            (cls.common / name).write_text(text)
        (cls.common / "harness.cpp").write_text(HARNESS)
        cls.flags = ["g++", "-std=c++17", "-g", "-Wall", "-Wextra", "-Werror", "-pthread",
                     "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                     "-DRENEGADE_VITA_DEVELOPMENT_CHECKPOINT=1", "-DRENEGADE_VITA_M00_DEMO=0",
                     "-I", str(cls.common)]
        subprocess.run([*cls.flags, "-I", str(DEVELOPER), "-c", str(cls.common / "harness.cpp"),
                        "-o", str(cls.common / "harness.o")], check=True)

    def build_and_run(self, mode, change=None, timeout=60):
        with tempfile.TemporaryDirectory(prefix="frame-load-") as folder:
            folder = Path(folder)
            config = folder / "config"
            config.mkdir()
            for name in FILES:
                text = (DEVELOPER / name).read_text()
                if change and change[0] == name:
                    self.assertEqual(text.count(change[1]), 1, change[1])
                    text = text.replace(change[1], change[2])
                text = text.replace("ux0:data/renegade/user/config/", str(config) + "/")
                (folder / name).write_text(text)
            if mode == "reversed":
                (config / "display-queue-order-v1.flag").write_text("RVDQ1 1\n")
            if mode == "off":
                (config / "frame-load-v1.flag").write_text("RVFL1 0\n")
            if mode == "loading":
                (config / "usb-loading-v1.flag").write_text("RVUL1 1\n")
            binary = folder / "frame_load"
            subprocess.run([*self.flags, "-I", str(folder), str(folder / "frame_load.cpp"),
                            str(self.common / "harness.o"), "-o", str(binary)], check=True)
            try:
                return subprocess.run([str(binary), mode], capture_output=True, text=True, timeout=timeout)
            except subprocess.TimeoutExpired:
                return None

    def test_usb_loading_without_frame_profiling(self):
        result = self.build_and_run("loading", timeout=8)
        self.assertIsNotNone(result, "loading worker did not stop")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.count("A4 USB loading:"), 2)

    def test_numbers_order_and_threads(self):
        for mode in ("default", "reversed", "off"):
            with self.subTest(mode=mode):
                result = self.build_and_run(mode)
                self.assertIsNotNone(result, "no end")
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertIn("frame load host checks passed", result.stdout)

    def test_mistakes_are_noticed(self):
        for change in MISTAKES:
            with self.subTest(change=change[2] or "removed: " + change[1]):
                mode = "reversed" if "DisplayQueue" in change[1] else "default"
                result = self.build_and_run(mode, change, timeout=8)
                self.assertTrue(result is None or result.returncode != 0, "passed with the mistake")

    def test_release_build_has_none_of_it(self):
        with tempfile.TemporaryDirectory(prefix="frame-load-") as folder:
            for name, text in HEADERS.items():
                (Path(folder) / name).parent.mkdir(parents=True, exist_ok=True)
                (Path(folder) / name).write_text(text)
            for name in ("frame_load", "console_bench"):
                obj = Path(folder) / (name + ".o")
                subprocess.run(["g++", "-std=c++17", "-c", "-DRENEGADE_VITA_DEVELOPMENT_CHECKPOINT=0",
                                "-DRENEGADE_VITA_M00_DEMO=0", "-I", folder, str(DEVELOPER / (name + ".cpp")),
                                "-o", str(obj)], check=True)
                symbols = subprocess.run(["nm", str(obj)], capture_output=True, text=True, check=True).stdout
                self.assertEqual(symbols.strip(), "")

    def test_link_options_only_in_development_builds(self):
        text = (ROOT / "CMakeLists.txt").read_text()
        block = re.search(r"if\(RENEGADE_VITA_DEVELOPMENT_CHECKPOINT AND NOT RENEGADE_VITA_M00_DEMO\)"
                          r"(.*?)endif\(\)", text, re.S).group(1)
        source = "".join((DEVELOPER / name).read_text() for name in ("frame_load.cpp", "storage_time.cpp"))
        wraps = set(re.findall(r"--wrap=(\w+)", block))
        self.assertEqual(wraps, set(re.findall(r"__wrap_(\w+)\(", source)))
        self.assertFalse(wraps & set(re.findall(r"--wrap=(\w+)", text.replace(block, ""))))

    def test_nobody_uses_the_query_fence(self):
        # The module takes the place of vitaGL's fragment notification and
        # writes its fence itself; a wait on that fence would not be woken.
        for path in (ROOT / "port").rglob("*.cpp"):
            self.assertNotRegex(path.read_text(errors="replace"), r"\bgl(Begin|End|Get)Query", str(path))


if __name__ == "__main__":
    unittest.main()
