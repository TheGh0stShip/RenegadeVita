#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO
#include "frame_load.h"
#endif
#include "run_recorder_video.h"

#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO

#include "run_recorder_policy.h"
#include "a30_vita_runtime.h"
#include "renegade_find_files.h"

#include <new>
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#if defined(__vita__)
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#endif

namespace {

enum { BATCH_BYTES = 256 * 1024, BATCH_FULL = 160 * 1024 };
const uint64_t kBatchAge = 2000000U;		// what a sudden end may cost
const uint64_t kReportPeriod = 60000000U;

enum Stop { RUNNING, OPEN_FAILED, FILE_FAILED, COPY_FAILED, ENCODE_FAILED, WRITE_FAILED, LIMIT_BYTES, LIMIT_SPACE };
const char *const kStops[] = {"running", "hardware", "file", "copy", "encode", "write", "limit_bytes", "limit_free_space"};

struct Taken {
	uint64_t time_us;
	unsigned frame, attempt;
	char mission[RunRecorderPolicy::Stills::MISSION_CAPACITY];
};

// Written by one thread, read by the other.
struct Encoder_State {
	std::atomic<unsigned> pictures{0U}, encoded{0U}, lost{0U}, kilobytes{0U}, encode_ms{0U}, longest_encode_us{0U}, longest_write_us{0U};
	std::atomic<int> stop{RUNNING}, error{0};
	std::atomic<unsigned> failed_attempt{0U};	// attempts whose first picture could not be encoded
	std::atomic<unsigned> settle_wanted{0U}, settle_done{0U};
	std::atomic<bool> copies_refused{false};	// set by the game thread
};

struct Video {
	bool active, open, stop_logged;
	char folder[224];
	unsigned rate, attempt, dropped, taken, copy_errors;
	uint64_t start_us, copy_us, report_us;
	uint32_t longest_copy_us;
	RunRecorderVideo::Limits limits;
	RunRecorderPolicy::Video_Clock clock;
	Taken slots[RunRecorderVideo::SLOTS];
	uint8_t *batch;
	FILE *file;
	sem_t work;
};
Video g_video;
RunRecorderPolicy::Video_Queue<RunRecorderVideo::SLOTS> g_queue;
Encoder_State g_encoder;

// Single producer on the output thread, single consumer on the JPEG thread.
// RV audio blocks are little-endian u64 microseconds from the video origin
// followed by 1024 stereo s16 frames at 48 kHz. No microphone or movie audio.
struct AudioBlock {
	uint64_t time_us;
	int16_t samples[2048];
};
static_assert(sizeof(AudioBlock) == 4104U, "recorded stereo layout");
// The first PSTV trial stalled the encoder for seconds writing individual
// audio blocks. Keep one bounded session in memory and write after play.
enum { AUDIO_LIMIT = 3750 }; // 80 seconds, less than 15 MiB
struct AudioCapture {
	std::atomic<bool> requested{false}, enabled{false};
	std::atomic<uint32_t> last_frame{0U};
	std::atomic<unsigned> published{0U};
	AudioBlock *blocks;
	FILE *file;
};
AudioCapture g_audio;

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

void Raise(std::atomic<unsigned> &value, uint64_t candidate)
{
	if (candidate > value.load(std::memory_order_relaxed))
		value.store(static_cast<unsigned>(candidate), std::memory_order_relaxed);
}

void Add(std::atomic<unsigned> &value, unsigned more)
{
	value.store(value.load(std::memory_order_relaxed) + more, std::memory_order_relaxed);
}

void Drain_Audio(bool finish)
{
	if (!finish || !g_audio.file) return;
	g_audio.enabled.store(false, std::memory_order_release);
	// Read only the published prefix. A concurrent last submit owns the
	// next block. The allocation remains valid for the process lifetime.
	const unsigned count = g_audio.published.load(std::memory_order_acquire);
	const unsigned written = static_cast<unsigned>(
		fwrite(g_audio.blocks, sizeof(AudioBlock), count, g_audio.file));
	const int closed = fclose(g_audio.file);
	g_audio.file = NULL;
	A30_Vita_Log("Run recorder: stereo blocks=%u dropped=%u close=%d limit=%u\n",
		written, count - written, closed, count == AUDIO_LIMIT ? 1U : 0U);
}

void Stop_Encoder(Stop reason, int error)
{
	g_encoder.error.store(error, std::memory_order_relaxed);
	g_encoder.stop.store(reason, std::memory_order_release);
}

// The video comes in files of a size that is quick to copy from the console.
FILE *Open_File(unsigned number)
{
	char path[256];
	snprintf(path, sizeof(path), "%s/video-%03u.mjpeg", g_video.folder, number);
	FILE *file = fopen(path, "wb");
	if (file != NULL) (void)setvbuf(file, NULL, _IONBF, 0U);
	return file;
}

// Everything that belongs to the encoder thread alone.
struct Encoder {
	size_t used;
	uint64_t oldest_us, bytes, file_bytes, encode_us;
	unsigned encoded, waiting, errors_in_row, files;	// waiting: in the batch

	bool Running() const { return g_encoder.stop.load(std::memory_order_relaxed) == RUNNING; }

	void Write()
	{
		if (used == 0U || !Running()) return;
		uint64_t free_space = 0U;
		if (!Renegade_Get_User_Free_Space(free_space))
			free_space = RunRecorderPolicy::Assumed_Free_Space(g_video.limits.free_space, bytes);
		if (free_space < g_video.limits.free_space + used)
			return Give_Up(LIMIT_SPACE, 0);
		if (bytes + used > g_video.limits.bytes) return Give_Up(LIMIT_BYTES, 0);
		const uint64_t begin = Now_Us();
		if (file_bytes != 0U && file_bytes + used > g_video.limits.file_bytes) {
			(void)fclose(g_video.file);
			g_video.file = Open_File(++files + 1U);
			if (g_video.file == NULL) return Give_Up(FILE_FAILED, 0);
			file_bytes = 0U;
		}
		if (fwrite(g_video.batch, 1U, used, g_video.file) != used || fflush(g_video.file) != 0)
			return Give_Up(WRITE_FAILED, ferror(g_video.file));
		Raise(g_encoder.longest_write_us, Now_Us() - begin);
		bytes += used;
		file_bytes += used;
		g_encoder.kilobytes.store(static_cast<unsigned>(bytes >> 10U), std::memory_order_relaxed);
		Add(g_encoder.pictures, waiting);
		used = waiting = 0U;
	}

	void Give_Up(Stop reason, int error)
	{
		Add(g_encoder.lost, waiting);
		used = waiting = 0U;
		Stop_Encoder(reason, error);
	}

	void Too_Many_Errors(Stop reason, int error)
	{
		if (++errors_in_row < 5U) return;
		Write();		// what is good so far
		if (Running()) Stop_Encoder(reason, error);
	}

	void Picture(unsigned slot)
	{
		if (!RunRecorderVideo::Hardware_Wait(slot, 500U)) {
			Add(g_encoder.lost, 1U);
			return Too_Many_Errors(COPY_FAILED, 0);
		}
		const uint64_t begin = Now_Us();
		const uint8_t *data = NULL;
		const int size = RunRecorderVideo::Hardware_Encode(slot, data);
		const bool picture = size > 4 && data != NULL && data[0] == 0xFFU && data[1] == 0xD8U;
		if (!picture) {
			Add(g_encoder.lost, 1U);
			g_encoder.error.store(size, std::memory_order_relaxed);
			// The very first one decides whether this memory suits the encoder.
			if (encoded == 0U) g_encoder.failed_attempt.store(g_video.slots[slot].attempt + 1U, std::memory_order_release);
			else Too_Many_Errors(ENCODE_FAILED, size);
			return;
		}
		errors_in_row = 0U;
		const Taken &taken = g_video.slots[slot];
		uint8_t head[96];
		const size_t head_bytes = RunRecorderPolicy::Video_Picture_Head(head, sizeof(head), taken.time_us,
			taken.frame, taken.mission);
		const size_t rest = static_cast<size_t>(size) - 2U;
		if (used + head_bytes + rest > BATCH_BYTES) Write();
		if (!Running()) return;
		if (head_bytes + rest > BATCH_BYTES) return Add(g_encoder.lost, 1U);
		if (used == 0U) oldest_us = begin;
		memcpy(g_video.batch + used, head, head_bytes);
		memcpy(g_video.batch + used + head_bytes, data + 2U, rest);
		used += head_bytes + rest;
		++encoded;
		++waiting;
		const uint64_t cost = Now_Us() - begin;
		encode_us += cost;
		g_encoder.encode_ms.store(static_cast<unsigned>(encode_us / 1000U), std::memory_order_relaxed);
		g_encoder.encoded.store(encoded, std::memory_order_relaxed);
		Raise(g_encoder.longest_encode_us, cost);
		if (used >= BATCH_FULL || begin - oldest_us >= kBatchAge) Write();
	}

	void Run()
	{
		for (;;) {
			while (sem_wait(&g_video.work) != 0) {}
			for (int slot; (slot = g_queue.Next()) >= 0; g_queue.Pop()) {
				// Pictures copied for an attempt that failed are of no use.
				if (Running() && g_video.slots[slot].attempt == g_encoder.failed_attempt.load(std::memory_order_relaxed))
					Picture(static_cast<unsigned>(slot));
			}
			if (Running() && g_encoder.copies_refused.load(std::memory_order_acquire)) {
				Write();
				if (Running()) Stop_Encoder(COPY_FAILED, 0);
			}
			const unsigned wanted = g_encoder.settle_wanted.load(std::memory_order_acquire);
			Drain_Audio(!Running() || wanted != g_encoder.settle_done.load(std::memory_order_relaxed));
			if (wanted != g_encoder.settle_done.load(std::memory_order_relaxed)) {
				Write();
				g_encoder.settle_done.store(wanted, std::memory_order_release);
			}
		}
	}
};
Encoder g_encoder_thread;

void *Encoder_Thread(void *)
{
#if defined(__vita__)
	// With the log writer, away from the game and the audio mixer.
	(void)sceKernelChangeThreadCpuAffinityMask(SCE_KERNEL_THREAD_ID_SELF, SCE_KERNEL_CPU_MASK_USER_2);
	(void)sceKernelChangeThreadPriority(SCE_KERNEL_THREAD_ID_SELF, 191);	// the lowest
#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO
	Frame_Load_Worker_Ready("video_encoder");
#endif
#endif
	g_encoder_thread.Run();
	return NULL;
}

void Log_Totals(const char *what)
{
	const unsigned pictures = g_encoder.pictures.load(std::memory_order_relaxed);
	const unsigned encoded = g_encoder.encoded.load(std::memory_order_relaxed);
	A30_Vita_Log("Run recorder: video %s taken=%u written=%u dropped=%u lost=%u kilobytes=%u copy_us mean=%u max=%u encode_us mean=%u max=%u write_us max=%u\n",
		what, g_video.taken, pictures, g_video.dropped, g_encoder.lost.load(std::memory_order_relaxed),
		g_encoder.kilobytes.load(std::memory_order_relaxed),
		static_cast<unsigned>(g_video.taken != 0U ? g_video.copy_us / g_video.taken : 0U),
		static_cast<unsigned>(g_video.longest_copy_us),
		static_cast<unsigned>(encoded != 0U ? g_encoder.encode_ms.load(std::memory_order_relaxed) * 1000ULL / encoded : 0U),
		g_encoder.longest_encode_us.load(std::memory_order_relaxed),
		g_encoder.longest_write_us.load(std::memory_order_relaxed));
}

void Log_Stop()
{
	if (g_video.stop_logged) return;
	g_video.stop_logged = true;
	A30_Vita_Log("Run recorder: video stopped reason=%s error=%08X; the game goes on without it\n",
		kStops[g_encoder.stop.load(std::memory_order_acquire)],
		static_cast<unsigned>(g_encoder.error.load(std::memory_order_relaxed)));
	Log_Totals("total");
}

bool Open_Hardware()
{
	RunRecorderVideo::Hardware_Info info = {};
	if (!RunRecorderVideo::Hardware_Open(g_video.attempt, info)) return false;
	A30_Vita_Log("Run recorder: video begin folder=%s size=%ux%u rate=%u memory=%s attempt=%u last_error=%08X\n",
		g_video.folder, info.width, info.height, g_video.rate, info.memory, g_video.attempt + 1U,
		static_cast<unsigned>(g_encoder.error.load(std::memory_order_relaxed)));
	return true;
}

Stop Open()
{
	if (!Open_Hardware()) return OPEN_FAILED;
	g_video.batch = static_cast<uint8_t *>(malloc(BATCH_BYTES));
	g_video.file = Open_File(1U);
	if (g_video.batch == NULL || g_video.file == NULL) return FILE_FAILED;
	if (g_audio.requested.load(std::memory_order_acquire)) {
		uint64_t space = 0U;
		if (!Renegade_Get_User_Free_Space(space))
			space = RunRecorderPolicy::Assumed_Free_Space(g_video.limits.free_space, 0U);
		if (space > g_video.limits.free_space + AUDIO_LIMIT * sizeof(AudioBlock)) {
			char path[256];
			snprintf(path, sizeof(path), "%s/stereo.rvpcm", g_video.folder);
			g_audio.blocks = new (std::nothrow) AudioBlock[AUDIO_LIMIT];
			if (g_audio.blocks) g_audio.file = fopen(path, "wb");
		}
		if (!g_audio.file) A30_Vita_Log("Run recorder: stereo unavailable\n");
	}
	pthread_t thread;
	pthread_attr_t attributes;
	const bool started = sem_init(&g_video.work, 0, 0U) == 0 && pthread_attr_init(&attributes) == 0 &&
		pthread_attr_setstacksize(&attributes, 64U * 1024U) == 0 &&
		pthread_create(&thread, &attributes, Encoder_Thread, NULL) == 0;
	g_video.clock.Start(g_video.rate, Now_Us());
	return started ? RUNNING : FILE_FAILED;
}

} // namespace

void RunRecorderVideo::Start(const char *folder, unsigned rate, const Limits &limits, bool audio)
{
	if (rate == 0U || g_video.active) return;
	g_video.active = snprintf(g_video.folder, sizeof(g_video.folder), "%s", folder) <
		static_cast<int>(sizeof(g_video.folder));
	g_video.rate = rate;
	g_video.limits = limits;
	g_video.start_us = g_video.report_us = Now_Us();
	g_audio.requested.store(audio && g_video.active, std::memory_order_release);
}

bool RunRecorderVideo::Exclude_Music()
{
	return g_audio.requested.load(std::memory_order_acquire);
}

void RunRecorderVideo::Audio_Submitted(const int16_t *samples, size_t frames)
{
	if (!g_audio.enabled.load(std::memory_order_acquire) || frames != 1024U || !samples) return;
	const uint64_t now = Now_Us();
	// Loading and movies may leave the encoder asleep for many seconds.
	if (static_cast<uint32_t>(now) - g_audio.last_frame.load(std::memory_order_relaxed) > 250000U) return;
	const unsigned slot = g_audio.published.load(std::memory_order_relaxed);
	if (slot >= AUDIO_LIMIT) return;
	AudioBlock &block = g_audio.blocks[slot];
	block.time_us = now - g_video.start_us;
	memcpy(block.samples, samples, sizeof(block.samples));
	g_audio.published.store(slot + 1U, std::memory_order_release);
}

void RunRecorderVideo::Frame(const char *mission, unsigned frame, uint64_t now_us)
{
	if (!g_video.active) return;
	if (!g_video.open) {
		g_video.open = true;
		const Stop result = Open();
		if (result != RUNNING) Stop_Encoder(result, 0);
		else if (g_audio.file) g_audio.enabled.store(true, std::memory_order_release);
	}
	if (g_audio.enabled.load(std::memory_order_relaxed))
		g_audio.last_frame.store(static_cast<uint32_t>(now_us), std::memory_order_relaxed);
	if (g_encoder.stop.load(std::memory_order_acquire) != RUNNING) {
		g_video.active = false;
		return Log_Stop();
	}
	if (g_encoder.failed_attempt.load(std::memory_order_acquire) != g_video.attempt) {
		if (!g_queue.Empty()) return;	// the encoder still looks at the old memory
		++g_video.attempt;
		if (!Open_Hardware()) return Stop_Encoder(OPEN_FAILED, g_encoder.error.load(std::memory_order_relaxed));
	}
	if (now_us - g_video.report_us >= kReportPeriod) {
		g_video.report_us = now_us;
		Log_Totals("status");
	}
	if (g_encoder.copies_refused.load(std::memory_order_relaxed) ||
		(g_video.rate != 60U && !g_video.clock.Due(now_us))) return;
	const int slot = g_queue.Free_Slot();
	if (slot < 0) {
		++g_video.dropped;
		return;
	}
	const uint64_t begin = Now_Us();
	const bool copied = Hardware_Copy(static_cast<unsigned>(slot));
	const uint32_t cost = static_cast<uint32_t>(Now_Us() - begin);
	if (!copied) {
		++g_video.dropped;
		if (++g_video.copy_errors >= 5U) {	// the encoder writes what it has and stops
			g_encoder.copies_refused.store(true, std::memory_order_release);
			sem_post(&g_video.work);
		}
		return;
	}
	g_video.copy_errors = 0U;
	++g_video.taken;
	g_video.copy_us += cost;
	if (cost > g_video.longest_copy_us) g_video.longest_copy_us = cost;
	Taken &taken = g_video.slots[slot];
	taken.time_us = now_us - g_video.start_us;
	taken.frame = frame;
	taken.attempt = g_video.attempt;
	RunRecorderPolicy::Mission_Name(mission, taken.mission, sizeof(taken.mission));
	g_queue.Push();
	sem_post(&g_video.work);
}

void RunRecorderVideo::Settle()
{
	if (!g_video.active || !g_video.open) return;
	const unsigned wanted = g_encoder.settle_wanted.load(std::memory_order_relaxed) + 1U;
	g_encoder.settle_wanted.store(wanted, std::memory_order_release);
	sem_post(&g_video.work);
	for (unsigned left = Exclude_Music() ? 6000U : 1500U; left != 0U &&
		g_encoder.settle_done.load(std::memory_order_acquire) != wanted; --left) usleep(2000U);
	if (g_encoder.stop.load(std::memory_order_acquire) != RUNNING) {
		g_video.active = false;
		Log_Stop();
	} else Log_Totals("total");
}

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
