#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO
#include "frame_load.h"
#endif
#include "run_recorder.h"

#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO

#include "run_recorder_policy.h"
#include "run_recorder_video.h"
#include "a30_vita_runtime.h"
#include "a31_capture_telemetry.h"
#include "renegade_find_files.h"
#include "ww3d_vita_renderer.h"

#include <atomic>
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#if defined(__vita__)
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#else
#include <sys/stat.h>
#endif

#if !defined(RENEGADE_RUN_RECORDER_USER)
#define RENEGADE_RUN_RECORDER_USER "ux0:data/renegade/user"
#endif

using RunRecorderPolicy::Stills;

namespace {

const char kRequest[] = RENEGADE_RUN_RECORDER_USER "/config/run-recorder-v1.txt";
const char kCaptures[] = RENEGADE_RUN_RECORDER_USER "/captures";
const unsigned kWidth = RenegadeVitaRenderer::DISPLAY_WIDTH;
const unsigned kHeight = RenegadeVitaRenderer::DISPLAY_HEIGHT;
const size_t kPixelBytes = static_cast<size_t>(kWidth) * kHeight * 4U;
const uint64_t kBmpBytes = 54U + static_cast<uint64_t>(kWidth) * kHeight * 3U;
const Stills::Limits kLimits = {
	320U,					// one hour at the default period, and the events
	512ULL * 1024U * 1024U,
	256ULL * 1024U * 1024U,
	500000U,
	3U
};
const RunRecorderVideo::Limits kVideoLimits = {1024ULL * 1024U * 1024U, 256ULL * 1024U * 1024U,
	32ULL * 1024U * 1024U};

const int kLowestUserPriority = 191;	// 64 is the highest; the SDK header has no name for it

enum WriterState { IDLE, QUEUED, DONE };

// The game thread fills the job while the writer is IDLE and reads the answer
// when it is DONE; in between it belongs to the writer.
struct Job {
	char path[256];
	Stills::Shot shot;
	uint32_t wait_us, readback_us, write_us;
	uint64_t free_space;
	bool written;
};

struct Recorder {
	Stills stills;
	char folder[128];
	uint8_t *pixels;
	Job job;
	std::atomic<int> writer;
	sem_t work;
	bool limit_logged, timer_logged;
	uint64_t readback_us, longest_readback_us, longest_write_us;
};
Recorder g_recorder;

uint64_t Now_Us()
{
#if defined(__vita__)
	return sceKernelGetProcessTimeWide();
#else
	struct timespec now = {};
	clock_gettime(CLOCK_MONOTONIC, &now);
	return static_cast<uint64_t>(now.tv_sec) * 1000000ULL + now.tv_nsec / 1000;
#endif
}

bool Make_New_Folder(const char *path)
{
#if defined(__vita__)
	return sceIoMkdir(path, 0777) >= 0;
#else
	return mkdir(path, 0777) == 0;
#endif
}

// Converting and writing 1.5 MB takes far longer than reading it back, so it
// happens beside the log writer, behind everything else on that core.
void *Writer(void *)
{
#if defined(__vita__)
	(void)sceKernelChangeThreadCpuAffinityMask(SCE_KERNEL_THREAD_ID_SELF, SCE_KERNEL_CPU_MASK_USER_2);
	(void)sceKernelChangeThreadPriority(SCE_KERNEL_THREAD_ID_SELF, kLowestUserPriority);
#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO
	Frame_Load_Worker_Ready("capture_writer");
#endif
#endif
	uint64_t written = 0U;
	for (;;) {
		while (sem_wait(&g_recorder.work) != 0) {}
		if (g_recorder.writer.load(std::memory_order_acquire) != QUEUED) continue;
		Job &job = g_recorder.job;
		const uint64_t begin = Now_Us();
		uint64_t free_space = 0U;
		if (!Renegade_Get_User_Free_Space(free_space))
			free_space = RunRecorderPolicy::Assumed_Free_Space(kLimits.free_space, written);
		job.written = free_space >= kLimits.free_space &&
			A31_Write_Bmp(job.path, g_recorder.pixels, kWidth, kHeight);
		if (job.written) written += kBmpBytes;
		else (void)remove(job.path);
		job.free_space = job.written ? free_space - kBmpBytes : free_space;
		job.write_us = static_cast<uint32_t>(Now_Us() - begin);
		g_recorder.writer.store(DONE, std::memory_order_release);
	}
	return NULL;
}

void Log_Still(const Job &job)
{
	char file[160];
	(void)RunRecorderPolicy::Still_File_Name(job.shot, file, sizeof(file));
	A30_Vita_Log("Run recorder: still %s n=%u file=%s/%s frame=%u requested_frame=%u merged=%u wait_us=%u readback_us=%u write_us=%u bytes=%llu\n",
		job.written ? "PASS" : "FAIL", job.shot.number, g_recorder.folder, file,
		job.shot.frame, job.shot.requested_frame, job.shot.merged, static_cast<unsigned>(job.wait_us),
		static_cast<unsigned>(job.readback_us), static_cast<unsigned>(job.write_us),
		static_cast<unsigned long long>(job.written ? kBmpBytes : 0U));
}

void Finish_Job()
{
	const Job &job = g_recorder.job;
	Stills &stills = g_recorder.stills;
	stills.Finished(job.written, kBmpBytes, job.free_space);
	Log_Still(job);
	if (job.write_us > g_recorder.longest_write_us) g_recorder.longest_write_us = job.write_us;
	if (stills.Reached() != Stills::NONE && !g_recorder.limit_logged) {
		g_recorder.limit_logged = true;
		A30_Vita_Log("Run recorder: limit reached reason=%s stills=%u bytes=%llu free=%llu; no more pictures in this run\n",
			Stills::Name(stills.Reached()), stills.Written(),
			static_cast<unsigned long long>(stills.Bytes()),
			static_cast<unsigned long long>(job.free_space));
	} else if (stills.Timer_Stopped() && !g_recorder.timer_logged) {
		g_recorder.timer_logged = true;
		A30_Vita_Log("Run recorder: timer stopped stills=%u bytes=%llu; the rest is kept for events\n",
			stills.Written(), static_cast<unsigned long long>(stills.Bytes()));
	}
}

bool Writer_Idle()
{
	if (g_recorder.writer.load(std::memory_order_acquire) == DONE) {
		Finish_Job();
		g_recorder.writer.store(IDLE, std::memory_order_relaxed);
	}
	return g_recorder.writer.load(std::memory_order_relaxed) == IDLE;
}

uint32_t Wait_For_Writer(uint32_t limit_us)
{
	const uint64_t begin = Now_Us();
	while (!Writer_Idle() && Now_Us() - begin < limit_us) usleep(2000U);
	return static_cast<uint32_t>(Now_Us() - begin);
}

void Take(const char *mission, unsigned frame, bool at_once, uint32_t wait_us)
{
	Job &job = g_recorder.job;
	const bool idle = Writer_Idle();
	Stills::Shot shot;
	const uint64_t begin = Now_Us();
	if (!g_recorder.stills.Next(mission, frame, begin, idle, at_once, shot)) return;
	job = Job();
	job.shot = shot;
	job.wait_us = wait_us;
	char file[160];
	const bool named = RunRecorderPolicy::Still_File_Name(shot, file, sizeof(file)) &&
		snprintf(job.path, sizeof(job.path), "%s/%s/%s", kCaptures, g_recorder.folder, file) <
			static_cast<int>(sizeof(job.path));
	const bool read = named && RenegadeVitaRenderer::Capture_Resolved_Frame_RGBA(
		g_recorder.pixels, kPixelBytes, true);
	job.readback_us = static_cast<uint32_t>(Now_Us() - begin);
	g_recorder.readback_us += job.readback_us;
	if (job.readback_us > g_recorder.longest_readback_us) g_recorder.longest_readback_us = job.readback_us;
	if (!read) {
		Finish_Job();
		return;
	}
	g_recorder.writer.store(QUEUED, std::memory_order_release);
	sem_post(&g_recorder.work);
}

bool Read_Request(RunRecorderPolicy::Options &options)
{
	FILE *file = fopen(kRequest, "rb");
	if (file == NULL) return false;
	char text[48];
	const size_t bytes = fread(text, 1U, sizeof(text), file);
	const bool read_failed = ferror(file) != 0;
	const bool close_failed = fclose(file) != 0;
	// One request is one run: what cannot be removed is not used either.
	if (remove(kRequest) == 0 && !read_failed && !close_failed &&
		RunRecorderPolicy::Parse_Request(text, bytes, options)) return true;
	A30_Vita_Log("Run recorder: off reason=invalid_request\n");
	return false;
}

const char *Prepare(uint64_t &free_space, bool &known)
{
	known = Renegade_Get_User_Free_Space(free_space);
	if (!known) free_space = RunRecorderPolicy::Assumed_Free_Space(kLimits.free_space, 0U);
	if (free_space < kLimits.free_space + kBmpBytes) return "free_space";
	(void)Make_New_Folder(kCaptures);
	const time_t now = time(NULL);
	struct tm date = {};
	(void)localtime_r(&now, &date);
	char stamp[32], path[256];
	strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", &date);
	bool made = false;
	for (unsigned attempt = 1U; !made && attempt <= 9U; ++attempt) {
		snprintf(g_recorder.folder, sizeof(g_recorder.folder), attempt == 1U ? "run-%s" : "run-%s-%u",
			stamp, attempt);
		snprintf(path, sizeof(path), "%s/%s", kCaptures, g_recorder.folder);
		made = Make_New_Folder(path);
	}
	if (!made) return "folder";
	g_recorder.pixels = static_cast<uint8_t *>(malloc(kPixelBytes));
	if (g_recorder.pixels == NULL) return "memory";
	pthread_t thread;
	pthread_attr_t attributes;
	const bool started = sem_init(&g_recorder.work, 0, 0U) == 0 &&
		pthread_attr_init(&attributes) == 0 &&
		pthread_attr_setstacksize(&attributes, 64U * 1024U) == 0 &&
		pthread_create(&thread, &attributes, Writer, NULL) == 0;
	if (started) return NULL;
	free(g_recorder.pixels);
	g_recorder.pixels = NULL;
	return "thread";
}

} // namespace

void Run_Recorder_Latch()
{
	static bool looked = false;
	if (looked) return;
	looked = true;
	RunRecorderPolicy::Options options;
	if (!Read_Request(options)) return;
	uint64_t free_space = 0U;
	bool known = false;
	const char *failure = Prepare(free_space, known);
	if (failure != NULL) {
		A30_Vita_Log("Run recorder: off reason=%s free=%llu\n", failure,
			static_cast<unsigned long long>(free_space));
		return;
	}
	Stills::Limits limits = kLimits;
	if (!known) limits.errors = 1U;	// the card may be full
	g_recorder.stills.Start(options, limits, Now_Us());
	A30_Vita_Log("Run recorder: begin folder=%s stills_every=%us video_rate=%u limit=%u/%lluMB free=%lluMB%s; frame times of this run include the recorder\n",
		g_recorder.folder, options.still_seconds, options.video_rate, kLimits.stills,
		static_cast<unsigned long long>(kLimits.bytes >> 20U),
		static_cast<unsigned long long>(free_space >> 20U), known ? "" : " (assumed, the console does not say)");
	char video[256];
	if (options.video_rate != 0U && snprintf(video, sizeof(video), "%s/%s", kCaptures,
			g_recorder.folder) < static_cast<int>(sizeof(video)))
		RunRecorderVideo::Start(video, options.video_rate, kVideoLimits, options.audio);
}

bool Run_Recorder_Active()
{
	return g_recorder.stills.Active();
}

void Run_Recorder_Note(const char *pilot_line)
{
	char reason[40];
	if (g_recorder.stills.Active() &&
		RunRecorderPolicy::Reason_From_Line(pilot_line, reason, sizeof(reason))) Run_Recorder_Event(reason);
}

void Run_Recorder_Event(const char *reason, unsigned wait_ms)
{
	if (g_recorder.stills.Active()) g_recorder.stills.Request(reason, Now_Us(), wait_ms * 1000U);
}

void Run_Recorder_Frame(const char *mission, unsigned frame)
{
	if (!g_recorder.stills.Active()) return;
	RunRecorderVideo::Frame(mission, frame, Now_Us());
	Take(mission, frame, false, 0U);
}

void Run_Recorder_Event_Now(const char *reason, const char *mission, unsigned frame)
{
	if (!g_recorder.stills.Active()) return;
	g_recorder.stills.Set_Frame(frame);
	Run_Recorder_Event(reason);
	const uint32_t wait_us = Wait_For_Writer(3000000U);
	Take(mission, frame, true, wait_us);
}

void Run_Recorder_Settle()
{
	if (!g_recorder.stills.Active()) return;
	RunRecorderVideo::Settle();
	(void)Wait_For_Writer(10000000U);
	const Stills &stills = g_recorder.stills;
	const unsigned taken = stills.Written() + stills.Failed();
	A30_Vita_Log("Run recorder: total folder=%s stills=%u failed=%u skipped=%u bytes=%llu readback_us mean=%llu max=%llu write_us max=%llu\n",
		g_recorder.folder, stills.Written(), stills.Failed(), stills.Skipped(),
		static_cast<unsigned long long>(stills.Bytes()),
		static_cast<unsigned long long>(taken != 0U ? g_recorder.readback_us / taken : 0U),
		static_cast<unsigned long long>(g_recorder.longest_readback_us),
		static_cast<unsigned long long>(g_recorder.longest_write_us));
}

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
