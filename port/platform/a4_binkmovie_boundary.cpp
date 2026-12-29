#include "binkmovie.h"
#include "a4_frontend_lifecycle_boundary.h"
#include "renegade_movie_subtitles.h"

#if defined(__vita__) && defined(RENEGADE_A4_BINK_FFMPEG)

#include "renegade_paths.h"
#include "ww3d_vita_renderer.h"
#include "shader.h"
#include "vita/a30_vita_runtime.h"

#include <algorithm>
#include <atomic>
#include <deque>
#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <vector>

#include <psp2/audioout.h>
#include "../audio/vita/renegade_audio_output_buffers.h"
#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include "vita/renegade_vita_clocks.h"
#include <vitaGL.h>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/channel_layout.h>
#include <libavutil/error.h>
#include <libavutil/mathematics.h>
#include <libavutil/pixfmt.h>
#include <libavutil/tx.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}

static_assert(sizeof(AVTXType) == 4, "FFmpeg requires int-sized transform enums");
static_assert(static_cast<AVTXType>(INT32_MAX) == INT32_MAX,
    "FFmpeg transform wildcard must not truncate");

namespace {

constexpr int kAudioRate = 48000;
constexpr int kAudioChannels = 2;
constexpr int kAudioFramesPerBuffer = 1024;
constexpr size_t kAudioStartupBufferCount = 6U;
constexpr size_t kAudioStartupSamples =
	kAudioStartupBufferCount * static_cast<size_t>(kAudioFramesPerBuffer) *
	kAudioChannels;
constexpr size_t kAudioRingFrames = 2U * kAudioRate;
constexpr int64_t kPresentationToleranceUs = 2000;
constexpr int64_t kUpdateBudgetUs = 6000;
constexpr unsigned kMaxBinkUpdateIterations = 4U;
constexpr size_t kMaxPrefetchedVideoPackets = 16U;
constexpr size_t kMaxPrefetchedVideoBytes = 8U * 1024U * 1024U;
constexpr int64_t kVideoDropLatenessUs = 25000;
constexpr int kMaxMovieUploadWidth = 320;
constexpr int kMaxMovieUploadHeight = 240;
constexpr AVPixelFormat kVideoUploadPixelFormat = AV_PIX_FMT_RGBA;
constexpr size_t kVideoUploadBytesPerPixel = 4U;
constexpr uint32_t kSkipButtonMask =
	SCE_CTRL_START | SCE_CTRL_CROSS | SCE_CTRL_CIRCLE | SCE_CTRL_TRIANGLE;
constexpr uint32_t kMovieButtonMask = kSkipButtonMask | SCE_CTRL_SQUARE;

// The player's choice lasts across movies until the application exits.
bool g_original_movie_aspect = false;
uint32_t g_last_movie_buttons = 0U;

const RenegadePathRoots kVitaRoots = {
	"ux0:data/renegade/retail",
	"ux0:data/renegade/user",
	"ux0:data/renegade/cache",
	"ux0:data/renegade/mods"
};

bool g_initialized = false;
bool g_active = false;
bool g_complete = true;
bool g_user_skipped = false;
std::atomic<bool> g_playback_error(false);
std::atomic<bool> g_demux_eof(false);
std::atomic<bool> g_audio_decode_eof(false);
bool g_decoders_flushed = false;
char g_movie_name[160] = {};
RenegadeMovieSubtitles *g_subtitles = NULL;

AVFormatContext *g_format = NULL;
AVCodecContext *g_video_decoder = NULL;
AVCodecContext *g_audio_decoder = NULL;
AVFrame *g_video_frame = NULL;
AVFrame *g_audio_frame = NULL;
AVPacket *g_packet = NULL;
bool g_packet_pending = false;
std::deque<AVPacket *> g_prefetched_video_packets;
size_t g_prefetched_video_bytes = 0U;
size_t g_prefetched_video_high_water = 0U;
bool g_video_prefetch_failed = false;
SwsContext *g_scaler = NULL;
SwrContext *g_resampler = NULL;
int g_video_stream = -1;
int g_audio_stream = -1;
int g_source_video_width = 0;
int g_source_video_height = 0;
int g_video_width = 0;
int g_video_height = 0;
std::atomic<int64_t> g_presentation_start_us(0);
int64_t g_first_video_pts = AV_NOPTS_VALUE;
AVRational g_frame_period = {1, 30};
int64_t g_frame_duration_us = 33333;
uint64_t g_decoded_video_frames = 0U;
uint64_t g_uploaded_video_frames = 0U;
// Source frame numbers. A dropped frame advances only the decoder.
uint64_t g_last_uploaded_frame = 0U;
uint64_t g_last_drawn_frame = 0U;
uint64_t g_dropped_video_frames = 0U;
int64_t g_last_video_upload_elapsed_us = 0;
uint32_t g_pending_subtitle_ticks = 0;
uint32_t g_uploaded_subtitle_ticks = 0;

GLuint g_video_texture = 0U;
bool g_texture_allocated = false;
int g_texture_width = 0;
int g_texture_height = 0;
bool g_pending_video = false;
int64_t g_pending_video_pts_us = 0;
/* Decoded frames are converted in memory to the active GPU upload format.
** This is deliberately not a conversion or replacement of retail BINK data. */
std::vector<uint8_t> g_pending_video_pixels;

pthread_mutex_t g_audio_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_t g_audio_thread;
bool g_audio_thread_running = false;
int g_audio_port = -1;
std::atomic<bool> g_audio_stop(false);
std::atomic<bool> g_audio_drained(true);
std::vector<int16_t> g_audio_ring;
std::vector<int16_t> g_audio_conversion;
size_t g_audio_read = 0U;
size_t g_audio_write = 0U;
size_t g_audio_count = 0U;
bool g_audio_enabled = false;
bool g_audio_drop_logged = false;
SceAudioOutPortType g_audio_port_type = SCE_AUDIO_OUT_PORT_TYPE_MAIN;
bool g_update_budget_logged = false;
bool g_update_entry_logged = false;
bool g_render_entry_logged = false;
bool g_demux_read_entry_logged = false;
bool g_audio_thread_entry_logged = false;
bool g_audio_first_output_logged = false;
bool g_audio_first_frame_logged = false;
bool g_video_first_frame_logged = false;
bool g_video_first_upload_logged = false;
bool g_video_drop_logged = false;
bool g_playback_statistics_logged = false;

struct BinkStageTiming
{
	uint64_t calls;
	uint64_t total_us;
	uint64_t worst_us;
};

BinkStageTiming g_audio_decode_timing = {};
BinkStageTiming g_video_decode_timing = {};
BinkStageTiming g_video_upload_timing = {};
BinkStageTiming g_video_send_timing = {};
BinkStageTiming g_audio_send_timing = {};
BinkStageTiming g_video_render_timing = {};
BinkStageTiming g_video_conversion_timing = {};
std::atomic<uint64_t> g_audio_wait_count(0U);
std::atomic<uint64_t> g_audio_output_buffers(0U);
std::atomic<uint64_t> g_audio_output_samples(0U);
std::atomic<uint64_t> g_audio_partial_output_buffers(0U);
std::atomic<uint64_t> g_audio_high_water_samples(0U);
std::atomic<uint64_t> g_audio_nonzero_samples(0U);
std::atomic<unsigned> g_audio_peak(0U);

void Record_Bink_Stage(BinkStageTiming &timing, uint64_t elapsed_us)
{
	++timing.calls;
	timing.total_us += elapsed_us;
	if (timing.worst_us < elapsed_us) timing.worst_us = elapsed_us;
}

class BinkStageTimer
{
public:
	explicit BinkStageTimer(BinkStageTiming &timing) :
		Timing(timing), StartedUs(sceKernelGetProcessTimeWide())
	{
	}

	~BinkStageTimer()
	{
		Record_Bink_Stage(Timing,
			sceKernelGetProcessTimeWide() - StartedUs);
	}

private:
	BinkStageTiming &Timing;
	uint64_t StartedUs;
};



void Configure_Video_Upload_Dimensions(int source_width, int source_height)
{
	g_source_video_width = source_width;
	g_source_video_height = source_height;
	g_video_width = source_width;
	g_video_height = source_height;
	if (source_width <= 0 || source_height <= 0) return;
	if (source_width <= kMaxMovieUploadWidth &&
		source_height <= kMaxMovieUploadHeight) {
		return;
	}
	int upload_width = kMaxMovieUploadWidth;
	int upload_height =
		(source_height * upload_width + source_width / 2) / source_width;
	if (upload_height > kMaxMovieUploadHeight) {
		upload_height = kMaxMovieUploadHeight;
		upload_width =
			(source_width * upload_height + source_height / 2) / source_height;
	}
	g_video_width = std::max(1, upload_width);
	g_video_height = std::max(1, upload_height);
}

void Log_FFmpeg_Error(const char *operation, int error)
{
	char message[AV_ERROR_MAX_STRING_SIZE] = {};
	av_strerror(error, message, sizeof(message));
	A30_Vita_Log("A4 Bink: %s failed code=%d error=%s movie=%s\n",
		operation, error, message,
		g_movie_name[0] != '\0' ? g_movie_name : "none");
}

void Copy_Movie_Name(const char *filename)
{
	if (filename == NULL) filename = "";
	strncpy(g_movie_name, filename, sizeof(g_movie_name) - 1U);
	g_movie_name[sizeof(g_movie_name) - 1U] = '\0';
}

const char *Audio_Port_Name(SceAudioOutPortType port_type)
{
	switch (port_type) {
		case SCE_AUDIO_OUT_PORT_TYPE_MAIN: return "main";
		case SCE_AUDIO_OUT_PORT_TYPE_BGM: return "bgm";
		case SCE_AUDIO_OUT_PORT_TYPE_VOICE: return "voice";
		default: return "unknown";
	}
}

const char *Build_FFmpeg_File_URL(const RenegadeResolvedPath &resolved,
	char *url, size_t capacity)
{
	if (strncmp(resolved.physical, "file:", 5) == 0) return resolved.physical;
	if (strchr(resolved.physical, ':') == NULL) return resolved.physical;
	if (snprintf(url, capacity, "file:%s", resolved.physical) <= 0) {
		return resolved.physical;
	}
	url[capacity - 1U] = '\0';
	return url;
}

// Render and update run on the game thread. The PCM worker only uses the
// atomic start stamp as a latch, never the media clock below.
uint32_t g_movie_resume_epoch = 0;
int64_t g_movie_sample_us = 0;
int64_t g_movie_elapsed_us = 0;

bool Start_Presentation_Clock(const char *reason)
{
	int64_t expected = 0;
	const int64_t now = static_cast<int64_t>(sceKernelGetProcessTimeWide());
	if (!g_presentation_start_us.compare_exchange_strong(expected, now,
			std::memory_order_acq_rel, std::memory_order_acquire)) {
		return false;
	}
	g_movie_resume_epoch = A31_Vita_Resume_Epoch();
	g_movie_sample_us = now;
	g_movie_elapsed_us = 0;
	A30_Vita_Log("A4 Bink: presentation clock started reason=%s movie=%s\n",
		reason != NULL ? reason : "unknown",
		g_movie_name[0] != '\0' ? g_movie_name : "none");
	return true;
}

int64_t Current_Movie_Elapsed_Us()
{
	const int64_t start_us =
		g_presentation_start_us.load(std::memory_order_acquire);
	if (start_us <= 0) {
		return 0;
	}
	const int64_t now = static_cast<int64_t>(sceKernelGetProcessTimeWide());
	const uint32_t epoch = A31_Vita_Resume_Epoch();
	// Ignore the interval spanning a resume. Ordinary stalls still count so
	// the late-frame policy keeps the stream synchronized with audio.
	if (epoch == g_movie_resume_epoch && now > g_movie_sample_us)
		g_movie_elapsed_us += now - g_movie_sample_us;
	g_movie_resume_epoch = epoch;
	g_movie_sample_us = now;
	return g_movie_elapsed_us;
}

size_t Queued_Audio_Samples()
{
	if (!g_audio_enabled) return 0U;
	pthread_mutex_lock(&g_audio_mutex);
	const size_t queued = g_audio_count;
	pthread_mutex_unlock(&g_audio_mutex);
	return queued;
}

bool Audio_Output_Under_Pressure()
{
	if (!g_audio_enabled || !g_audio_thread_running) return false;
	// Once all packets have been read, the output queue drains normally.
	// Dropping a picture can no longer bring another audio packet forward.
	if (g_demux_eof.load(std::memory_order_acquire)) return false;
	const size_t queued = Queued_Audio_Samples();
	const size_t pressure_threshold =
		static_cast<size_t>(kAudioFramesPerBuffer) * kAudioChannels * 3U;
	return pressure_threshold > queued;
}

uint32_t Read_Movie_Buttons()
{
	SceCtrlData controller = {};
	// A missed poll must not turn a held button into another press.
	if (sceCtrlPeekBufferPositive(0, &controller, 1) <= 0) return g_last_movie_buttons;
	return controller.buttons & kMovieButtonMask;
}

void Prime_Skip_Button_Latch()
{
	g_last_movie_buttons = kMovieButtonMask;
	g_last_movie_buttons = Read_Movie_Buttons();
}

bool Check_Skip_Request()
{
	const uint32_t buttons = Read_Movie_Buttons();
	const uint32_t newly_pressed = buttons & ~g_last_movie_buttons;
	g_last_movie_buttons = buttons;
	if ((newly_pressed & kSkipButtonMask) == 0U) {
		if ((newly_pressed & SCE_CTRL_SQUARE) != 0U) {
			g_original_movie_aspect = !g_original_movie_aspect;
			A30_Vita_Log("A4 Bink: framing=%s movie=%s\n",
				g_original_movie_aspect ? "original" : "full", g_movie_name);
		}
		return false;
	}
	A30_Vita_Log("A4 Bink: skip requested buttons=%08X movie=%s\n",
		static_cast<unsigned>(newly_pressed),
		g_movie_name[0] != '\0' ? g_movie_name : "none");
	A4_Frontend_Record_Bink_Skip(g_movie_name);
	g_user_skipped = true;
	g_complete = true;
	return true;
}

void Reset_Audio_Ring()
{
	pthread_mutex_lock(&g_audio_mutex);
	g_audio_ring.assign(kAudioRingFrames * kAudioChannels, 0);
	g_audio_read = 0U;
	g_audio_write = 0U;
	g_audio_count = 0U;
	pthread_mutex_unlock(&g_audio_mutex);
	g_audio_drained.store(false, std::memory_order_release);
	g_audio_drop_logged = false;
}

bool Start_Audio_Output_Thread();

void Queue_Audio(const int16_t *samples, size_t sample_count)
{
	if (!g_audio_enabled || samples == NULL || sample_count == 0U) return;
	pthread_mutex_lock(&g_audio_mutex);
	const size_t capacity = g_audio_ring.size();
	if (capacity == 0U || g_audio_count >= capacity) {
		const size_t queued = g_audio_count;
		pthread_mutex_unlock(&g_audio_mutex);
		g_playback_error.store(true, std::memory_order_relaxed);
		if (!g_audio_drop_logged) {
			A30_Vita_Log("A4 Bink: audio ring unavailable/full capacity=%u count=%u samples=%u movie=%s\n",
				static_cast<unsigned>(capacity),
				static_cast<unsigned>(queued),
				static_cast<unsigned>(sample_count), g_movie_name);
			g_audio_drop_logged = true;
		}
		return;
	}
	const size_t available = capacity - g_audio_count;
	const size_t accepted = std::min(sample_count, available);
	const size_t first = std::min(accepted, capacity - g_audio_write);
	std::copy_n(samples, first, g_audio_ring.data() + g_audio_write);
	std::copy_n(samples + first, accepted - first, g_audio_ring.data());
	g_audio_write = (g_audio_write + accepted) % capacity;
	g_audio_count += accepted;
	const bool start_output = !g_audio_thread_running &&
		g_audio_count >= kAudioStartupSamples;
	uint64_t high_water = g_audio_high_water_samples.load(std::memory_order_relaxed);
	while (g_audio_count > high_water &&
		!g_audio_high_water_samples.compare_exchange_weak(high_water,
			g_audio_count, std::memory_order_relaxed)) {
	}
	pthread_mutex_unlock(&g_audio_mutex);
	/* Do not create a polling audio worker until six decoded hardware buffers
	** exist.  One 21 ms buffer is shorter than the returned BINK upload/decode
	** stalls, which immediately starves the device and produces the reported
	** buzzy audio.  This keeps a bounded 128 ms cushion of original decoded
	** samples; it never inserts synthetic silence. */
	if (start_output && !Start_Audio_Output_Thread()) {
		g_playback_error.store(true, std::memory_order_relaxed);
		A30_Vita_Log("A4 Bink: audio output worker start failed; video continues\n");
		g_audio_enabled = false;
		g_audio_drained.store(true, std::memory_order_release);
	}
	if (accepted != sample_count && !g_audio_drop_logged) {
		g_playback_error.store(true, std::memory_order_relaxed);
		A30_Vita_Log("A4 Bink: audio ring full; dropped=%u samples movie=%s\n",
			static_cast<unsigned>(sample_count - accepted), g_movie_name);
		g_audio_drop_logged = true;
	}
}

void *Audio_Output_Thread(void *)
{
	// RVCK1 mask 2: join the Miles mixer on user core 1 instead of inheriting
	// the creating game thread's core 0, where the video decode runs.
	RenegadeVitaClocks::Place_Audio_Worker_Thread();
	if (!g_audio_thread_entry_logged) {
		A30_Vita_Log("A4 Bink: audio output thread entry port=%d ring_samples=%u\n",
			g_audio_port, static_cast<unsigned>(g_audio_ring.size()));
		g_audio_thread_entry_logged = true;
	}
	RenegadeAudioOutputBuffers<kAudioFramesPerBuffer * kAudioChannels> buffers;
	while (!g_audio_stop.load(std::memory_order_acquire)) {
		// Queue startup audio, but do not consume it while the first movie
		// draw compiles its lazy native shader. Otherwise that cold cost puts
		// every video PTS behind the clock before a visible frame can appear.
		if (g_presentation_start_us.load(std::memory_order_acquire) <= 0) {
			sceKernelDelayThread(1000U);
			continue;
		}
		pthread_mutex_lock(&g_audio_mutex);
		const size_t capacity = g_audio_ring.size();
		const bool eof = g_audio_decode_eof.load(std::memory_order_acquire);
		const bool full_output_ready = capacity > 0U &&
			g_audio_count >= kAudioFramesPerBuffer * kAudioChannels;
		if (eof && g_audio_count == 0U) {
			pthread_mutex_unlock(&g_audio_mutex);
			break;
		}
		/* Never submit a zero-filled startup/starvation buffer.  A BINK decode
		** may occupy the frontend thread for longer than one hardware buffer;
		** wait for real samples and record the wait instead of turning that
		** decoder latency into audible buzz. */
		if (!full_output_ready && !eof) {
			pthread_mutex_unlock(&g_audio_mutex);
			g_audio_wait_count.fetch_add(1U, std::memory_order_relaxed);
			sceKernelDelayThread(1000U);
			continue;
		}
		auto &output = buffers.Next();
		const size_t copied = capacity > 0U ? std::min(output.size(), g_audio_count) : 0U;
		if (capacity > 0U) {
			const size_t first = std::min(copied, capacity - g_audio_read);
			std::copy_n(g_audio_ring.data() + g_audio_read, first, output.data());
			std::copy_n(g_audio_ring.data(), copied - first, output.data() + first);
			g_audio_read = (g_audio_read + copied) % capacity;
		}
		std::fill(output.begin() + copied, output.end(), 0);
		g_audio_count -= copied;
		const bool drained = eof && g_audio_count == 0U;
		pthread_mutex_unlock(&g_audio_mutex);
		if (g_audio_port >= 0) {
			unsigned peak = 0U;
			uint64_t nonzero = 0U;
			for (size_t index = 0; index < copied; ++index) {
				const int value = output[index];
				if (value != 0) ++nonzero;
				peak = std::max(peak, static_cast<unsigned>(value < 0 ? -value : value));
			}
			if (!g_audio_first_output_logged) {
				A30_Vita_Log("A4 Bink: audio output first buffer port=%d copied=%u drained=%d waits=%llu movie=%s\n",
					g_audio_port, static_cast<unsigned>(copied),
					drained ? 1 : 0,
					static_cast<unsigned long long>(g_audio_wait_count.load(
						std::memory_order_relaxed)), g_movie_name);
				g_audio_first_output_logged = true;
			}
			const int result = sceAudioOutOutput(g_audio_port, output.data());
			if (result < 0) {
				g_playback_error.store(true, std::memory_order_relaxed);
				A30_Vita_Log("A4 Bink: sceAudioOutOutput failed code=%08X\n",
					static_cast<unsigned>(result));
				break;
			}
			g_audio_output_buffers.fetch_add(1U, std::memory_order_relaxed);
			g_audio_nonzero_samples.fetch_add(nonzero, std::memory_order_relaxed);
			if (peak > g_audio_peak.load(std::memory_order_relaxed))
				g_audio_peak.store(peak, std::memory_order_relaxed);
			g_audio_output_samples.fetch_add(copied, std::memory_order_relaxed);
			if (copied != output.size()) {
				g_audio_partial_output_buffers.fetch_add(1U,
					std::memory_order_relaxed);
			}
		}
	}
	// Drain while both aligned blocks still exist, including the final partial.
	if (g_audio_port >= 0 && sceAudioOutOutput(g_audio_port, NULL) < 0) {
		g_playback_error.store(true, std::memory_order_relaxed);
		A30_Vita_Log("A4 Bink: audio port drain failed movie=%s\n", g_movie_name);
	}
	g_audio_drained.store(true, std::memory_order_release);
	return NULL;
}

bool Start_Audio_Output_Thread()
{
	if (g_audio_thread_running) return true;
	if (g_audio_port < 0) return false;
	if (pthread_create(&g_audio_thread, NULL, Audio_Output_Thread, NULL) != 0) {
		return false;
	}
	g_audio_thread_running = true;
	A30_Vita_Log("A4 Bink: audio output worker armed after decoded startup samples=%u movie=%s\n",
		static_cast<unsigned>(kAudioStartupSamples), g_movie_name);
	return true;
}

void Drain_Deferred_Audio_Output()
{
	if (!g_audio_enabled || g_audio_thread_running) return;
	pthread_mutex_lock(&g_audio_mutex);
	const bool has_queued_samples = g_audio_count != 0U;
	pthread_mutex_unlock(&g_audio_mutex);
	if (!has_queued_samples) {
		g_audio_drained.store(true, std::memory_order_release);
		return;
	}
	/* The final decoded packet can be shorter than the normal startup target.
	** At EOF it is still real movie audio, so drain it as a recorded partial
	** final buffer rather than leaving the original MovieGameMode waiting. */
	if (!Start_Audio_Output_Thread()) {
		g_playback_error.store(true, std::memory_order_relaxed);
		A30_Vita_Log("A4 Bink: final audio drain worker start failed; video continues\n");
		g_audio_enabled = false;
		g_audio_drained.store(true, std::memory_order_release);
	}
}

void Stop_Audio_Output()
{
	if (g_audio_thread_running) {
		g_audio_stop.store(true, std::memory_order_release);
		pthread_join(g_audio_thread, NULL);
		g_audio_thread_running = false;
	}
	if (g_audio_port >= 0) {
		sceAudioOutReleasePort(g_audio_port);
		g_audio_port = -1;
	}
	g_audio_enabled = false;
	g_audio_drained.store(true, std::memory_order_release);
}

bool Start_Audio_Output()
{
	Reset_Audio_Ring();
	const SceAudioOutPortType port_types[] = {
		SCE_AUDIO_OUT_PORT_TYPE_MAIN,
		SCE_AUDIO_OUT_PORT_TYPE_VOICE,
		SCE_AUDIO_OUT_PORT_TYPE_BGM
	};
	for (size_t index = 0U; index < sizeof(port_types) / sizeof(port_types[0]);
		++index) {
		g_audio_port_type = port_types[index];
		g_audio_port = sceAudioOutOpenPort(g_audio_port_type,
			kAudioFramesPerBuffer, kAudioRate, SCE_AUDIO_OUT_MODE_STEREO);
		if (g_audio_port >= 0) {
			A30_Vita_Log("A4 Bink: audio output port opened type=%s handle=%d\n",
				Audio_Port_Name(g_audio_port_type), g_audio_port);
			break;
		}
		A30_Vita_Log("A4 Bink: sceAudioOutOpenPort type=%s failed code=%08X%s\n",
			Audio_Port_Name(g_audio_port_type),
			static_cast<unsigned>(g_audio_port),
			static_cast<unsigned>(g_audio_port) ==
				static_cast<unsigned>(SCE_AUDIO_OUT_ERROR_PORT_FULL) ?
				" port_full" : "");
	}
	if (g_audio_port < 0) {
		A30_Vita_Log("A4 Bink: all audio output ports unavailable last_code=%08X; video continues\n",
			static_cast<unsigned>(g_audio_port));
		g_audio_drained.store(true, std::memory_order_release);
		return false;
	}
	g_audio_stop.store(false, std::memory_order_release);
	g_audio_enabled = true;
	A30_Vita_Log("A4 Bink: audio output armed; waiting for decoded startup samples=%u movie=%s\n",
		static_cast<unsigned>(kAudioStartupSamples), g_movie_name);
	return true;
}

void Release_Decoder_State()
{
	Stop_Audio_Output();
	// Original sentence/font/texture ownership ends with this movie on the
	// main thread, including replacement, skip and decoder failure paths.
	Renegade_Movie_Subtitles_Destroy(g_subtitles);
	g_subtitles = NULL;
	for (AVPacket *packet : g_prefetched_video_packets) av_packet_free(&packet);
	// Release capacity, not just contents: the campaign plays one movie per
	// level transition and then runs the next mission in the same process.
	// clear() would keep the 320x240 RGBA upload buffer (300 KiB) and the 2 s
	// stereo ring (375 KiB) allocated through every following mission.
	std::deque<AVPacket *>().swap(g_prefetched_video_packets);
	g_prefetched_video_bytes = 0U;
	g_prefetched_video_high_water = 0U;
	g_video_prefetch_failed = false;
	if (g_video_texture != 0U) glDeleteTextures(1, &g_video_texture);
	g_video_texture = 0U;
	g_texture_allocated = false;
	g_texture_width = 0;
	g_texture_height = 0;
	g_pending_video = false;
	std::vector<uint8_t>().swap(g_pending_video_pixels);
	std::vector<int16_t>().swap(g_audio_ring);
	std::vector<int16_t>().swap(g_audio_conversion);
	if (g_resampler != NULL) swr_free(&g_resampler);
	if (g_scaler != NULL) sws_freeContext(g_scaler);
	g_scaler = NULL;
	av_frame_free(&g_video_frame);
	av_frame_free(&g_audio_frame);
	if (g_packet != NULL) {
		av_packet_unref(g_packet);
	}
	av_packet_free(&g_packet);
	g_packet_pending = false;
	avcodec_free_context(&g_video_decoder);
	avcodec_free_context(&g_audio_decoder);
	if (g_format != NULL) avformat_close_input(&g_format);
	g_video_stream = -1;
	g_audio_stream = -1;
	g_source_video_width = 0;
	g_source_video_height = 0;
	g_video_width = 0;
	g_video_height = 0;
	g_demux_eof.store(false, std::memory_order_release);
	g_audio_decode_eof.store(false, std::memory_order_release);
	g_decoders_flushed = false;
	g_first_video_pts = AV_NOPTS_VALUE;
	g_frame_period = AVRational{1, 30};
	g_frame_duration_us = 33333;
	g_decoded_video_frames = 0U;
	g_uploaded_video_frames = 0U;
	g_last_uploaded_frame = g_last_drawn_frame = 0U;
	g_dropped_video_frames = 0U;
	g_pending_subtitle_ticks = g_uploaded_subtitle_ticks = 0;
	g_last_movie_buttons = 0U;
	g_user_skipped = false;
	g_playback_error.store(false, std::memory_order_relaxed);
	g_presentation_start_us.store(0, std::memory_order_release);
	g_update_budget_logged = false;
	g_update_entry_logged = false;
	g_render_entry_logged = false;
	g_demux_read_entry_logged = false;
	g_audio_thread_entry_logged = false;
	g_audio_first_output_logged = false;
	g_audio_first_frame_logged = false;
	g_video_first_frame_logged = false;
	g_video_first_upload_logged = false;
	g_video_drop_logged = false;
}

bool Open_Decoder(AVCodecContext **context, AVStream *stream)
{
	const AVCodec *codec = avcodec_find_decoder(stream->codecpar->codec_id);
	if (codec == NULL) return false;
	AVCodecContext *decoder = avcodec_alloc_context3(codec);
	if (decoder == NULL) return false;
	int result = avcodec_parameters_to_context(decoder, stream->codecpar);
	const char *stage = "avcodec_parameters_to_context";
	if (result >= 0) {
		decoder->thread_count = 1;
		stage = "avcodec_open2";
		result = avcodec_open2(decoder, codec, NULL);
	}
	if (result < 0) {
		Log_FFmpeg_Error(stage, result);
		avcodec_free_context(&decoder);
		return false;
	}
	*context = decoder;
	return true;
}

bool Configure_Audio()
{
	if (g_audio_stream < 0 || g_audio_decoder == NULL) return false;
	AVChannelLayout output_layout;
	av_channel_layout_default(&output_layout, kAudioChannels);
	AVChannelLayout input_layout;
	memset(&input_layout, 0, sizeof(input_layout));
	const int input_channels =
		g_audio_decoder->ch_layout.nb_channels > 0 ?
			g_audio_decoder->ch_layout.nb_channels : kAudioChannels;
	if (g_audio_decoder->ch_layout.nb_channels > 0 &&
		av_channel_layout_copy(&input_layout,
			&g_audio_decoder->ch_layout) < 0) {
		memset(&input_layout, 0, sizeof(input_layout));
	}
	if (input_layout.nb_channels <= 0) {
		av_channel_layout_default(&input_layout, input_channels);
	}
	const int input_rate =
		g_audio_decoder->sample_rate > 0 ? g_audio_decoder->sample_rate :
		kAudioRate;
	const int result = swr_alloc_set_opts2(&g_resampler, &output_layout,
		AV_SAMPLE_FMT_S16, kAudioRate, &input_layout,
		g_audio_decoder->sample_fmt, input_rate, 0, NULL);
	av_channel_layout_uninit(&output_layout);
	av_channel_layout_uninit(&input_layout);
	if (result < 0 || g_resampler == NULL || swr_init(g_resampler) < 0) {
		A30_Vita_Log("A4 Bink: audio resampler unavailable; video continues\n");
		if (g_resampler != NULL) swr_free(&g_resampler);
		return false;
	}
	A30_Vita_Log("A4 Bink: audio resampler configured input_rate=%d input_channels=%d output_rate=%d output_channels=%d movie=%s\n",
		input_rate, input_channels, kAudioRate, kAudioChannels, g_movie_name);
	return Start_Audio_Output();
}

void Decode_Audio_Frames()
{
	BinkStageTimer timing(g_audio_decode_timing);
	if (g_audio_decoder == NULL || g_audio_frame == NULL || g_resampler == NULL) return;
	for (;;) {
		const int result = avcodec_receive_frame(g_audio_decoder, g_audio_frame);
		if (result == AVERROR(EAGAIN) || result == AVERROR_EOF) break;
		if (result < 0) {
			g_playback_error.store(true, std::memory_order_relaxed);
			Log_FFmpeg_Error("audio receive", result);
			break;
		}
		const int input_rate = std::max(1, g_audio_decoder->sample_rate);
		const int output_frames = static_cast<int>(av_rescale_rnd(
			swr_get_delay(g_resampler, input_rate) + g_audio_frame->nb_samples,
			kAudioRate, input_rate, AV_ROUND_UP));
		if (output_frames <= 0) {
			av_frame_unref(g_audio_frame);
			continue;
		}
		g_audio_conversion.resize(static_cast<size_t>(output_frames) * kAudioChannels);
		uint8_t *output[] = { reinterpret_cast<uint8_t *>(g_audio_conversion.data()) };
		const int frames = swr_convert(g_resampler, output, output_frames,
			reinterpret_cast<const uint8_t *const *>(g_audio_frame->extended_data),
			g_audio_frame->nb_samples);
		if (frames < 0) {
			g_playback_error.store(true, std::memory_order_relaxed);
			Log_FFmpeg_Error("audio convert", frames);
		} else if (frames > 0) {
			if (!g_audio_first_frame_logged) {
				A30_Vita_Log("A4 Bink: first decoded audio frame input_samples=%d output_frames=%d movie=%s\n",
					g_audio_frame->nb_samples, frames, g_movie_name);
				g_audio_first_frame_logged = true;
			}
			Queue_Audio(g_audio_conversion.data(), static_cast<size_t>(frames) * kAudioChannels);
		}
		av_frame_unref(g_audio_frame);
	}
}

bool Receive_Video_Frame()
{
	BinkStageTimer timing(g_video_decode_timing);
	if (g_video_decoder == NULL || g_video_frame == NULL || g_pending_video) return false;
	const int result = avcodec_receive_frame(g_video_decoder, g_video_frame);
	if (result == AVERROR(EAGAIN) || result == AVERROR_EOF) return false;
	if (result < 0) {
		g_playback_error.store(true, std::memory_order_relaxed);
		Log_FFmpeg_Error("video receive", result);
		return false;
	}


	const int64_t pts = g_video_frame->best_effort_timestamp;
	AVRational period = g_format->streams[g_video_stream]->time_base;
	if (g_first_video_pts == AV_NOPTS_VALUE) g_first_video_pts = pts;
	uint64_t elapsed = static_cast<uint64_t>(pts) - static_cast<uint64_t>(g_first_video_pts);
	if (pts == AV_NOPTS_VALUE || pts < g_first_video_pts || elapsed > INT64_MAX ||
		period.num <= 0 || period.den <= 0) {
		elapsed = g_decoded_video_frames;
		period = g_frame_period;
	}
	const int64_t pts_us = av_rescale_q(static_cast<int64_t>(elapsed), period, AVRational{1, 1000000});
	if (pts_us < 0) {
		av_frame_unref(g_video_frame);
		return false;
	}
	g_pending_subtitle_ticks = Renegade_Movie_Subtitle_Ticks(elapsed, period.num, period.den);
	g_pending_video_pts_us = pts_us;
	g_pending_video = true;
	++g_decoded_video_frames;
	if (!g_video_first_frame_logged) {
			A30_Vita_Log("A4 Bink: first decoded video frame source=%dx%d upload=%dx%d format=rgba8888 pts_us=%lld movie=%s\n",
				g_video_frame->width, g_video_frame->height, g_video_width,
				g_video_height, static_cast<long long>(pts_us), g_movie_name);
		g_video_first_frame_logged = true;
	}
	// Retain the native frame until presentation or an explicit late-frame drop.
	return true;
}

bool Convert_Pending_Video()
{
	BinkStageTimer timing(g_video_conversion_timing);
	if (!g_pending_video || g_video_frame == NULL) return false;
	g_scaler = sws_getCachedContext(g_scaler, g_video_frame->width,
		g_video_frame->height, static_cast<AVPixelFormat>(g_video_frame->format),
		g_video_width, g_video_height, kVideoUploadPixelFormat, SWS_FAST_BILINEAR,
		NULL, NULL, NULL);
	if (g_scaler == NULL) {
		A30_Vita_Log("A4 Bink: sws_getCachedContext failed\n");
		av_frame_unref(g_video_frame);
		return false;
	}
	g_pending_video_pixels.resize(static_cast<size_t>(g_video_width) * g_video_height *
		kVideoUploadBytesPerPixel);
	uint8_t *destination[] = { g_pending_video_pixels.data() };
	int destination_stride[] = {
		g_video_width * static_cast<int>(kVideoUploadBytesPerPixel)
	};
	const int rows = sws_scale(g_scaler, g_video_frame->data, g_video_frame->linesize, 0,
		g_video_frame->height, destination, destination_stride);
	if (rows != g_video_height) {
		A30_Vita_Log("A4 Bink: video conversion failed rows=%d expected=%d\n", rows, g_video_height);
		return false;
	}

	return true;
}

bool Upload_Pending_Video()
{
	if (!Convert_Pending_Video()) return false;
	BinkStageTimer timing(g_video_upload_timing);
	if (g_video_texture == 0U) glGenTextures(1, &g_video_texture);
	if (g_video_texture == 0U) return false;
	GLenum stale_error = GL_NO_ERROR;
	for (unsigned index = 0U; index < 8U; ++index) {
		const GLenum error = glGetError();
		if (error == GL_NO_ERROR) break;
		stale_error = error;
	}
	GLint previous_active_texture = GL_TEXTURE0;
	GLint previous_texture = 0;
	glGetIntegerv(GL_ACTIVE_TEXTURE, &previous_active_texture);
	glActiveTexture(GL_TEXTURE0);
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous_texture);
	const int intended_texture_width = g_texture_allocated ?
		g_texture_width : g_video_width;
	const int intended_texture_height = g_texture_allocated ?
		g_texture_height : g_video_height;
	glBindTexture(GL_TEXTURE_2D, g_video_texture);
	RenegadeVitaRenderer::Invalidate_Texture_State_Cache();
	if (!g_texture_allocated) {
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}
	const GLenum setup_error = glGetError();
	if (setup_error != GL_NO_ERROR) {
		glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previous_texture));
		glActiveTexture(static_cast<GLenum>(previous_active_texture));
		A30_Vita_Log("A4 Bink: texture setup failed error=%08X stale_error=%08X video=%dx%d storage=%dx%d texture=%u movie=%s\n",
			static_cast<unsigned>(setup_error), static_cast<unsigned>(stale_error),
			g_video_width, g_video_height, intended_texture_width, intended_texture_height,
			static_cast<unsigned>(g_video_texture), g_movie_name);
		return false;
	}
	if (!g_texture_allocated) {
		// Pinned vitaGL uses native linear textures with an 8-pixel row stride.
		// It accepts these NPOT dimensions; no power-of-two padding is required.
		g_texture_width = g_video_width;
		g_texture_height = g_video_height;
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, g_texture_width, g_texture_height,
			0, GL_RGBA, GL_UNSIGNED_BYTE, g_pending_video_pixels.data());
	} else {
		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, g_video_width, g_video_height,
			GL_RGBA, GL_UNSIGNED_BYTE, g_pending_video_pixels.data());
	}
	const GLenum upload_error = glGetError();
	glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previous_texture));
	glActiveTexture(static_cast<GLenum>(previous_active_texture));
	RenegadeVitaRenderer::Invalidate_Texture_State_Cache();
	if (upload_error != GL_NO_ERROR) {
		const int attempted_texture_width = g_texture_width;
		const int attempted_texture_height = g_texture_height;
		if (!g_texture_allocated && g_video_texture != 0U) {
			glDeleteTextures(1, &g_video_texture);
			g_video_texture = 0U;
		}
		g_texture_allocated = false;
		g_texture_width = 0;
		g_texture_height = 0;
		A30_Vita_Log("A4 Bink: texture upload failed error=%08X stale_error=%08X video=%dx%d storage=%dx%d movie=%s\n",
			static_cast<unsigned>(upload_error), static_cast<unsigned>(stale_error),
			g_video_width, g_video_height, attempted_texture_width, attempted_texture_height,
			g_movie_name);
		return false;
	}
	g_texture_allocated = true;
	if (!g_video_first_upload_logged) {
			A30_Vita_Log("A4 Bink: first video texture upload complete texture=%u source=%dx%d upload=%dx%d storage=%dx%d format=rgba8888 movie=%s\n",
				static_cast<unsigned>(g_video_texture), g_source_video_width,
				g_source_video_height, g_video_width, g_video_height,
				g_texture_width, g_texture_height, g_movie_name);
		g_video_first_upload_logged = true;
	}
	av_frame_unref(g_video_frame);
	++g_uploaded_video_frames;
	g_last_uploaded_frame = g_decoded_video_frames;
	g_uploaded_subtitle_ticks = g_pending_subtitle_ticks;
	g_last_video_upload_elapsed_us = Current_Movie_Elapsed_Us();
	g_pending_video = false;
	return true;
}

bool Drop_Pending_Video_If_Late(int64_t elapsed_us)
{
	if (!g_pending_video) return false;
	if (!g_texture_allocated && g_uploaded_video_frames == 0U) return false;
	// Bink timestamps start at zero and duration is the header's frame count.
	// Read-ahead EOF alone can still leave a FIFO of pictures to catch up on.
	const int64_t duration = g_format->streams[g_video_stream]->duration;
	if (duration > 0 && g_video_frame->best_effort_timestamp == duration - 1) return false;
	const int64_t late_us = elapsed_us - g_pending_video_pts_us;
	// Audio pressure is not permission to discard a frame before its PTS.
	if (late_us < 0) return false;
	// Catch-up must not freeze the screen when decoding cannot overtake the
	// wall clock. Once two source-frame intervals pass without an upload,
	// present this due frame. This is a progress guard, not a target FPS cap.
	if (elapsed_us - g_last_video_upload_elapsed_us >=
		std::max<int64_t>(1, g_frame_duration_us) * 2) return false;
	const int64_t threshold_us = std::max(g_frame_duration_us,
		kVideoDropLatenessUs);
	const bool audio_pressure = Audio_Output_Under_Pressure();
	const size_t queued_audio = Queued_Audio_Samples();
	if (late_us <= threshold_us && !audio_pressure) return false;
	g_pending_video = false;
	// This frame was never converted. Retain the staging buffer's size so the
	// next presentation does not zero-fill it before sws_scale overwrites it.
	av_frame_unref(g_video_frame);
	++g_dropped_video_frames;
	if (!g_video_drop_logged || (g_dropped_video_frames % 30U) == 0U) {
		A30_Vita_Log("A4 Bink: dropped late video frame decoded=%llu uploaded=%llu dropped=%llu late_us=%lld threshold_us=%lld audio_pressure=%d queued_audio_samples=%u movie=%s\n",
			static_cast<unsigned long long>(g_decoded_video_frames),
			static_cast<unsigned long long>(g_uploaded_video_frames),
			static_cast<unsigned long long>(g_dropped_video_frames),
			static_cast<long long>(late_us),
			static_cast<long long>(threshold_us), audio_pressure ? 1 : 0,
			static_cast<unsigned>(queued_audio), g_movie_name);
		g_video_drop_logged = true;
	}
	return true;
}

bool Submit_Video_Packet()
{
	if (g_video_decoder == NULL || g_packet == NULL) return true;
	for (unsigned attempt = 0U; attempt < 2U; ++attempt) {
		int result;
		{
			// FFmpeg may decode synchronously in send_packet, before receive.
			BinkStageTimer timing(g_video_send_timing);
			result = avcodec_send_packet(g_video_decoder, g_packet);
		}
		if (result == AVERROR(EAGAIN)) {
			Receive_Video_Frame();
			if (g_pending_video) return false;
			continue;
		}
		if (result < 0) {
			g_playback_error.store(true, std::memory_order_relaxed);
			Log_FFmpeg_Error("video send", result);
		}
		Receive_Video_Frame();
		return true;
	}
	return false;
}

bool Submit_Audio_Packet()
{
	if (g_audio_decoder == NULL || g_packet == NULL || !g_audio_enabled) return true;
	for (unsigned attempt = 0U; attempt < 2U; ++attempt) {
		int result;
		{
			BinkStageTimer timing(g_audio_send_timing);
			result = avcodec_send_packet(g_audio_decoder, g_packet);
		}
		if (result == AVERROR(EAGAIN)) {
			Decode_Audio_Frames();
			continue;
		}
		if (result < 0) {
			g_playback_error.store(true, std::memory_order_relaxed);
			Log_FFmpeg_Error("audio send", result);
		}
		Decode_Audio_Frames();
		return true;
	}
	return false;
}

void End_Demux(int result)
{
	if (result != AVERROR_EOF) {
		g_playback_error.store(true, std::memory_order_relaxed);
		Log_FFmpeg_Error("demux", result);
	}
	g_demux_eof.store(true, std::memory_order_release);
}

bool Prefetch_Audio_For_Pending_Video()
{
	// A future video frame must not prevent demuxing the audio packets behind
	// it. Keep compressed video packets in original order, bounded in both
	// count and bytes; decoding and all VitaGL work stay on the frontend thread.
	if (!g_audio_enabled || g_packet_pending ||
		g_demux_eof.load(std::memory_order_acquire) ||
		Queued_Audio_Samples() >= kAudioStartupSamples ||
		g_prefetched_video_packets.size() >= kMaxPrefetchedVideoPackets ||
		g_prefetched_video_bytes >= kMaxPrefetchedVideoBytes) return false;
	const int result = av_read_frame(g_format, g_packet);
	if (result < 0) {
		End_Demux(result);
		return false;
	}
	g_packet_pending = true;
	if (g_packet->stream_index == g_video_stream) {
		if (g_packet->size < 0 || static_cast<size_t>(g_packet->size) >
			kMaxPrefetchedVideoBytes - g_prefetched_video_bytes) {
			g_video_prefetch_failed = true;
			return false;
		}
		AVPacket *saved = av_packet_clone(g_packet);
		if (saved == NULL) {
			g_video_prefetch_failed = true;
			return false;
		}
		g_prefetched_video_packets.push_back(saved);
		g_prefetched_video_bytes += static_cast<size_t>(saved->size);
		g_prefetched_video_high_water = std::max(g_prefetched_video_high_water,
			g_prefetched_video_bytes);
	} else if (g_packet->stream_index == g_audio_stream) {
		if (!Submit_Audio_Packet()) return false;
	}
	av_packet_unref(g_packet);
	g_packet_pending = false;
	return true;
}

void Flush_Decoders()
{
	if (!g_decoders_flushed) {
		g_decoders_flushed = true;
		if (g_video_decoder != NULL) {
			const int result = avcodec_send_packet(g_video_decoder, NULL);
			if (result < 0 && result != AVERROR_EOF) {
				g_playback_error.store(true, std::memory_order_relaxed);
				Log_FFmpeg_Error("video flush", result);
			}
		}
		if (g_audio_enabled && g_audio_decoder != NULL) {
			const int result = avcodec_send_packet(g_audio_decoder, NULL);
			if (result < 0 && result != AVERROR_EOF) {
				g_playback_error.store(true, std::memory_order_relaxed);
				Log_FFmpeg_Error("audio flush", result);
			}
			Decode_Audio_Frames();
		}
	}
	if (g_audio_decode_eof.load(std::memory_order_acquire)) return;
	if (g_audio_enabled && g_resampler != NULL &&
		!g_audio_drained.load(std::memory_order_acquire)) {
		// Only this thread produces PCM. The worker can only increase the
		// space we reserve here. Never block the movie loop on a full ring.
		pthread_mutex_lock(&g_audio_mutex);
		const size_t free_frames = (g_audio_ring.size() - g_audio_count) / kAudioChannels;
		pthread_mutex_unlock(&g_audio_mutex);
		const int limit = static_cast<int>(std::min<size_t>(free_frames, kAudioFramesPerBuffer));
		if (limit == 0) return;
		g_audio_conversion.resize(static_cast<size_t>(limit) * kAudioChannels);
		uint8_t *output[] = { reinterpret_cast<uint8_t *>(g_audio_conversion.data()) };
		// Let a short tail and its zero confirmation fit in the same update.
		// At most one hardware block and two calls, even on a stalled output.
		int remaining = limit;
		for (int attempt = 0; attempt < 2; ++attempt) {
			const int frames = swr_convert(g_resampler, output, remaining, NULL, 0);
			if (frames <= 0) {
				if (frames < 0) {
					g_playback_error.store(true, std::memory_order_relaxed);
					Log_FFmpeg_Error("audio resampler drain", frames);
				}
				break;
			}
			Queue_Audio(g_audio_conversion.data(), static_cast<size_t>(frames) * kAudioChannels);
			remaining -= frames;
			if (remaining == 0 || attempt == 1) return;
		}
	}
	g_audio_decode_eof.store(true, std::memory_order_release);
}

void Reset_Playback_Statistics()
{
	g_audio_decode_timing = {};
	g_video_decode_timing = {};
	g_video_upload_timing = {};
	g_video_send_timing = {};
	g_audio_send_timing = {};
	g_video_render_timing = {};
	g_video_conversion_timing = {};
	g_uploaded_video_frames = 0U;
	g_last_uploaded_frame = g_last_drawn_frame = 0U;
	g_dropped_video_frames = 0U;
	g_last_video_upload_elapsed_us = 0;
	g_audio_wait_count.store(0U, std::memory_order_relaxed);
	g_audio_output_buffers.store(0U, std::memory_order_relaxed);
	g_audio_output_samples.store(0U, std::memory_order_relaxed);
	g_audio_partial_output_buffers.store(0U, std::memory_order_relaxed);
	g_audio_high_water_samples.store(0U, std::memory_order_relaxed);
	g_audio_nonzero_samples.store(0U, std::memory_order_relaxed);
	g_audio_peak.store(0U, std::memory_order_relaxed);
	g_video_drop_logged = false;
	g_playback_statistics_logged = false;
}

void Log_Playback_Statistics(const char *reason)
{
	if (g_playback_statistics_logged) return;
	g_playback_statistics_logged = true;
	const int64_t start_us =
		g_presentation_start_us.load(std::memory_order_acquire);
	const int64_t now_us = static_cast<int64_t>(sceKernelGetProcessTimeWide());
	const uint64_t wall_us = start_us > 0 && now_us > start_us ?
		static_cast<uint64_t>(now_us - start_us) : 0U;
	const size_t queued_audio = Queued_Audio_Samples();
	A30_Vita_Log("A4 Bink: presentation conversion calls/total/worst_us=%llu/%llu/%llu movie=%s\n",
		static_cast<unsigned long long>(g_video_conversion_timing.calls),
		static_cast<unsigned long long>(g_video_conversion_timing.total_us),
		static_cast<unsigned long long>(g_video_conversion_timing.worst_us), g_movie_name);
	A30_Vita_Log("A4 Bink: submitted PCM nonzero=%llu peak=%u adopt=%d aligned_buffers=2 movie=%s\n",
		static_cast<unsigned long long>(g_audio_nonzero_samples.load(std::memory_order_relaxed)),
		g_audio_peak.load(std::memory_order_relaxed),
		sceAudioOutGetAdopt(g_audio_port_type), g_movie_name);
	A30_Vita_Log("A4 Bink: native pipeline movie=%s video_send_calls/total/worst_us=%llu/%llu/%llu audio_send_calls/total/worst_us=%llu/%llu/%llu draw_calls/total/worst_us=%llu/%llu/%llu receive_video_includes_scale=0\n",
		g_movie_name,
		static_cast<unsigned long long>(g_video_send_timing.calls),
		static_cast<unsigned long long>(g_video_send_timing.total_us),
		static_cast<unsigned long long>(g_video_send_timing.worst_us),
		static_cast<unsigned long long>(g_audio_send_timing.calls),
		static_cast<unsigned long long>(g_audio_send_timing.total_us),
		static_cast<unsigned long long>(g_audio_send_timing.worst_us),
		static_cast<unsigned long long>(g_video_render_timing.calls),
		static_cast<unsigned long long>(g_video_render_timing.total_us),
		static_cast<unsigned long long>(g_video_render_timing.worst_us));
	A30_Vita_Log("A4 Bink: bounded read-ahead video_packets=%u video_bytes=%u high_water_bytes=%u max_packets=%u max_bytes=%u movie=%s\n",
		static_cast<unsigned>(g_prefetched_video_packets.size()),
		static_cast<unsigned>(g_prefetched_video_bytes),
		static_cast<unsigned>(g_prefetched_video_high_water),
		static_cast<unsigned>(kMaxPrefetchedVideoPackets),
		static_cast<unsigned>(kMaxPrefetchedVideoBytes), g_movie_name);
	A30_Vita_Log("A4 Bink: playback stats reason=%s movie=%s upload_format=rgba8888 source=%dx%d upload=%dx%d storage=%dx%d wall_ms=%llu frames=%llu video_uploaded/dropped=%llu/%llu audio_waits=%llu output_buffers/samples/partial=%llu/%llu/%llu audio_high_water_samples=%llu audio_queued_samples=%u audio_decode_calls/total/worst_us=%llu/%llu/%llu video_decode_calls/total/worst_us=%llu/%llu/%llu video_upload_calls/total/worst_us=%llu/%llu/%llu\n",
				reason != NULL ? reason : "unknown", g_movie_name,
				g_source_video_width, g_source_video_height,
				g_video_width, g_video_height, g_texture_width, g_texture_height,
				static_cast<unsigned long long>(wall_us / 1000U),
			static_cast<unsigned long long>(g_decoded_video_frames),
		static_cast<unsigned long long>(g_uploaded_video_frames),
		static_cast<unsigned long long>(g_dropped_video_frames),
		static_cast<unsigned long long>(g_audio_wait_count.load(std::memory_order_relaxed)),
			static_cast<unsigned long long>(g_audio_output_buffers.load(std::memory_order_relaxed)),
			static_cast<unsigned long long>(g_audio_output_samples.load(std::memory_order_relaxed)),
			static_cast<unsigned long long>(g_audio_partial_output_buffers.load(std::memory_order_relaxed)),
			static_cast<unsigned long long>(g_audio_high_water_samples.load(std::memory_order_relaxed)),
			static_cast<unsigned>(queued_audio),
			static_cast<unsigned long long>(g_audio_decode_timing.calls),
			static_cast<unsigned long long>(g_audio_decode_timing.total_us),
			static_cast<unsigned long long>(g_audio_decode_timing.worst_us),
		static_cast<unsigned long long>(g_video_decode_timing.calls),
		static_cast<unsigned long long>(g_video_decode_timing.total_us),
		static_cast<unsigned long long>(g_video_decode_timing.worst_us),
		static_cast<unsigned long long>(g_video_upload_timing.calls),
		static_cast<unsigned long long>(g_video_upload_timing.total_us),
		static_cast<unsigned long long>(g_video_upload_timing.worst_us));
}

void Mark_Failed(const char *reason)
{
	Log_Playback_Statistics("failed");
	A30_Vita_Log("A4 Bink: playback skipped reason=%s movie=%s; original menu route continues\n",
		reason, g_movie_name[0] != '\0' ? g_movie_name : "unnamed");
	A4_Frontend_Record_Bink_Skip(g_movie_name);
	/* A failure belongs to this movie.  Closing the original provider boundary
	** safely permits the next startup movie to run; it must not silently turn
	** a failed EA movie upload into a forced skip of the Renegade intro. */
	Release_Decoder_State();
	g_active = false;
	g_complete = true;
}

} // namespace

void BINKMovie::Init()
{
	g_initialized = true;
	av_log_set_level(AV_LOG_ERROR);
	A4_Frontend_Record_Bink_Init(true);
}

void BINKMovie::Shutdown()
{
	Stop();
	g_initialized = false;
	A4_Frontend_Record_Bink_Init(false);
}

void BINKMovie::Play(const char *filename, const char *subtitle_name, FontCharsClass *font)
{
	Stop();
	Copy_Movie_Name(filename);
	Reset_Playback_Statistics();
	A4_Frontend_Record_Bink_Play(filename);
	g_complete = false;
	if (!g_initialized || filename == NULL) {
		Mark_Failed("provider not initialized or filename missing");
		return;
	}
	const RenegadeResolvedPath resolved = Renegade_Resolve_Path(kVitaRoots,
		filename, RENEGADE_PATH_READ);
	if (!resolved.success || !resolved.existing_case_matched) {
		Mark_Failed("retail movie path unavailable");
		return;
	}
	char ffmpeg_url[sizeof(resolved.physical) + 6U] = {};
	const char *open_url = Build_FFmpeg_File_URL(resolved, ffmpeg_url,
		sizeof(ffmpeg_url));
	int result = avformat_open_input(&g_format, open_url, NULL, NULL);
	if (result < 0) {
		Log_FFmpeg_Error("avformat_open_input", result);
		A30_Vita_Log("A4 Bink: movie open path logical=%s physical=%s url=%s\n",
			resolved.normalized_logical, resolved.physical, open_url);
		Mark_Failed("movie open failed");
		return;
	}
	result = avformat_find_stream_info(g_format, NULL);
	if (result < 0) {
		Log_FFmpeg_Error("avformat_find_stream_info", result);
		Mark_Failed("stream discovery failed");
		return;
	}
	g_video_stream = av_find_best_stream(g_format, AVMEDIA_TYPE_VIDEO,
		-1, -1, NULL, 0);
	g_audio_stream = av_find_best_stream(g_format, AVMEDIA_TYPE_AUDIO,
		-1, -1, NULL, 0);
	if (g_video_stream < 0 || !Open_Decoder(&g_video_decoder,
			g_format->streams[g_video_stream])) {
		Mark_Failed("Bink video decoder unavailable");
		return;
	}
	Configure_Video_Upload_Dimensions(g_video_decoder->width,
		g_video_decoder->height);
	if (g_source_video_width <= 0 || g_source_video_height <= 0 ||
		g_video_width <= 0 || g_video_height <= 0) {
		Mark_Failed("invalid movie dimensions");
		return;
	}
	const AVRational rate = av_guess_frame_rate(g_format,
		g_format->streams[g_video_stream], NULL);
	if (rate.num > 0 && rate.den > 0) {
		g_frame_period = av_inv_q(rate);
		g_frame_duration_us = av_rescale_q(1, g_frame_period,
			AVRational{1, 1000000});
	}
	g_video_frame = av_frame_alloc();
	g_audio_frame = av_frame_alloc();
	g_packet = av_packet_alloc();
	g_packet_pending = false;
	if (g_video_frame == NULL || g_audio_frame == NULL || g_packet == NULL) {
		Mark_Failed("could not allocate Bink frame or packet storage");
		return;
	}

	bool audio_ready = false;
	if (g_audio_stream >= 0 && Open_Decoder(&g_audio_decoder,
			g_format->streams[g_audio_stream])) {
		audio_ready = Configure_Audio();
	}
	if (!audio_ready) {
		if (g_audio_stream >= 0) g_playback_error.store(true, std::memory_order_relaxed);
		g_audio_enabled = false;
		g_audio_drained.store(true, std::memory_order_release);
	}
	// Create before returning to the original caller, which releases its
	// font reference after Play. The original sentence owner retains its own.
	g_subtitles = Renegade_Movie_Subtitles_Create(filename, subtitle_name, font);
	if (subtitle_name != NULL) {
		A30_Vita_Log("A4 Bink: original subtitles %s movie=%s source=%s font=%d\n",
			g_subtitles != NULL ? "loaded" : "unavailable", g_movie_name,
			subtitle_name, font != NULL ? 1 : 0);
	}
	Prime_Skip_Button_Latch();
	g_active = true;
	g_complete = false;
	A30_Vita_Log("A4 Bink: playback started movie=%s path=%s source=%dx%d upload=%dx%d max_upload=%dx%d frame_us=%lld audio=%d\n",
		g_movie_name, resolved.physical, g_source_video_width,
		g_source_video_height, g_video_width, g_video_height,
		kMaxMovieUploadWidth, kMaxMovieUploadHeight,
		static_cast<long long>(g_frame_duration_us), audio_ready ? 1 : 0);
}

void BINKMovie::Stop()
{
	const bool skipped = g_active && !g_complete;
	if (skipped) A4_Frontend_Record_Bink_Skip(g_movie_name);
	if (g_active) Log_Playback_Statistics(g_user_skipped ? "skip" : skipped ? "stop" : "complete");
	Release_Decoder_State();
	g_active = false;
	g_complete = true;
	if (skipped) A30_Vita_Log("A4 Bink: playback stopped early movie=%s\n", g_movie_name);
}

void BINKMovie::Update()
{
	if (!g_active || g_complete || g_format == NULL) return;
	if (!g_update_entry_logged) {
		A30_Vita_Log("A4 Bink: update entry movie=%s audio=%d pending_packet=%d pending_video=%d texture=%d\n",
			g_movie_name, g_audio_enabled ? 1 : 0,
			g_packet_pending ? 1 : 0, g_pending_video ? 1 : 0,
			g_texture_allocated ? 1 : 0);
		g_update_entry_logged = true;
		}
		/* Movies take no gameplay input; keep the display from dimming. */
		sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
		sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_OLED_DIMMING);
		if (Check_Skip_Request()) return;
		const int64_t update_start_us = static_cast<int64_t>(sceKernelGetProcessTimeWide());
		for (unsigned iteration = 0U; iteration < kMaxBinkUpdateIterations;
			++iteration) {
		if (iteration != 0U) {
			if (Check_Skip_Request()) return;
			const int64_t update_elapsed_us =
				static_cast<int64_t>(sceKernelGetProcessTimeWide()) - update_start_us;
			if (update_elapsed_us >= kUpdateBudgetUs) {
				if (!g_update_budget_logged) {
					A30_Vita_Log("A4 Bink: update budget yield after %u iterations elapsed_us=%lld movie=%s\n",
						iteration, static_cast<long long>(update_elapsed_us),
						g_movie_name[0] != '\0' ? g_movie_name : "none");
					g_update_budget_logged = true;
				}
					break;
				}
			}
			const int64_t elapsed_us = Current_Movie_Elapsed_Us();
			if (g_pending_video) {
				if (Prefetch_Audio_For_Pending_Video()) continue;
				if (g_video_prefetch_failed) {
					Mark_Failed("bounded video read-ahead allocation/size limit");
					return;
				}
				if (Drop_Pending_Video_If_Late(elapsed_us)) continue;
				if (g_pending_video_pts_us > elapsed_us + kPresentationToleranceUs &&
					g_texture_allocated) break;
			if (!Upload_Pending_Video()) {
				Mark_Failed("video texture upload failed");
				return;
			}
			continue;
		}
		if (!g_packet_pending && !g_prefetched_video_packets.empty()) {
			AVPacket *saved = g_prefetched_video_packets.front();
			g_prefetched_video_packets.pop_front();
			g_prefetched_video_bytes -= static_cast<size_t>(saved->size);
			av_packet_move_ref(g_packet, saved);
			av_packet_free(&saved);
			g_packet_pending = true;
		}
		if (!g_packet_pending && g_demux_eof.load(std::memory_order_acquire)) {
			Flush_Decoders();
			if (Receive_Video_Frame()) continue;
			if (g_uploaded_video_frames == 0U) {
				Mark_Failed("movie ended before first video frame");
				return;
			}
			if (!g_audio_decode_eof.load(std::memory_order_acquire)) break;
			Drain_Deferred_Audio_Output();
			const bool audio_done = !g_audio_enabled ||
				g_audio_drained.load(std::memory_order_acquire);
			// The movie and game mode can both update before the next draw.
			// Their completion handlers may immediately release the texture.
			if (audio_done && g_last_drawn_frame == g_last_uploaded_frame) {
				if (g_playback_error.load(std::memory_order_acquire)) {
					Mark_Failed("movie stream or output error");
					return;
				}
				g_complete = true;
				A30_Vita_Log("A4 Bink: playback complete movie=%s frames=%llu drawn_frame=%llu\n",
					g_movie_name, static_cast<unsigned long long>(g_decoded_video_frames),
					static_cast<unsigned long long>(g_last_drawn_frame));
			}
			break;
		}

			if (!g_packet_pending) {
				if (!g_demux_read_entry_logged) {
					A30_Vita_Log("A4 Bink: first av_read_frame entry movie=%s\n", g_movie_name);
					g_demux_read_entry_logged = true;
				}
				const int read_result = av_read_frame(g_format, g_packet);
				if (read_result < 0) {
					End_Demux(read_result);
					continue;
			}
			g_packet_pending = true;
		}
		bool packet_consumed = true;
		if (g_packet->stream_index == g_video_stream) {
			packet_consumed = Submit_Video_Packet();
		} else if (g_packet->stream_index == g_audio_stream &&
			g_audio_decoder != NULL && g_audio_enabled) {
			packet_consumed = Submit_Audio_Packet();
		}
		if (!packet_consumed) {
			break;
		}
		av_packet_unref(g_packet);
		g_packet_pending = false;
	}
}

void BINKMovie::Render()
{
	BinkStageTimer render_timing(g_video_render_timing);
	if (g_active && !g_render_entry_logged) {
		A30_Vita_Log("A4 Bink: render entry movie=%s texture=%d pending_video=%d\n",
			g_movie_name, g_texture_allocated ? 1 : 0,
			g_pending_video ? 1 : 0);
		g_render_entry_logged = true;
	}
	if (!g_active || !g_texture_allocated || g_video_texture == 0U) return;
	const GLfloat max_u = g_texture_width > 0 ?
		static_cast<GLfloat>(g_video_width) / static_cast<GLfloat>(g_texture_width) : 1.0F;
	const GLfloat max_v = g_texture_height > 0 ?
		static_cast<GLfloat>(g_video_height) / static_cast<GLfloat>(g_texture_height) : 1.0F;
	GLint previous_viewport[4] = {};
	GLint previous_matrix_mode = GL_MODELVIEW;
	GLint previous_active_texture = GL_TEXTURE0;
	GLint previous_texture = 0;
	GLboolean texture0_enabled = GL_FALSE;
	GLfloat previous_color[4] = {1.0F, 1.0F, 1.0F, 1.0F};
	// The picture is one plain texture. Without this it takes the fog, alpha
	// test and second stage of whatever was drawn last, which changes both the
	// picture and the program it needs.
	RenegadeVitaRenderer::Apply_Indexed_Shader_State(
		ShaderClass::_PresetOpaque2DShader, true, false);
	glGetIntegerv(GL_VIEWPORT, previous_viewport);
	glGetIntegerv(GL_MATRIX_MODE, &previous_matrix_mode);
	glGetIntegerv(GL_ACTIVE_TEXTURE, &previous_active_texture);
	glGetFloatv(GL_CURRENT_COLOR, previous_color);
	const GLboolean depth_enabled = glIsEnabled(GL_DEPTH_TEST);
	const GLboolean cull_enabled = glIsEnabled(GL_CULL_FACE);
	const GLboolean blend_enabled = glIsEnabled(GL_BLEND);
	// Keep the full viewport. vitaGL halves integer viewport dimensions,
	// which loses a pixel on an odd-width fitted picture.
	uint32_t physical_width = 960U;
	uint32_t physical_height = 544U;
	RenegadeVitaRenderer::Get_Physical_Display_Size(physical_width, physical_height);
	glViewport(0, 0, static_cast<GLsizei>(physical_width),
		static_cast<GLsizei>(physical_height));
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glDisable(GL_BLEND);
	const bool fit = g_original_movie_aspect &&
		g_source_video_width > 0 && g_source_video_height > 0;
	const bool restore_scissor = fit && glIsEnabled(GL_SCISSOR_TEST);
	if (restore_scissor) glDisable(GL_SCISSOR_TEST);
	glActiveTexture(GL_TEXTURE0);
	texture0_enabled = glIsEnabled(GL_TEXTURE_2D);
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous_texture);
	glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, g_video_texture);
	RenegadeVitaRenderer::Invalidate_Texture_State_Cache();
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	if (fit) {
		// The display buffer always scans out at the logical aspect. Use
		// source dimensions before the upload size was rounded.
		const float display = static_cast<float>(RenegadeVitaRenderer::DISPLAY_WIDTH) /
			RenegadeVitaRenderer::DISPLAY_HEIGHT;
		const float source = static_cast<float>(g_source_video_width) / g_source_video_height;
		const float pad_x = 0.5F * std::max(0.0F, display / source - 1.0F);
		const float pad_y = 0.5F * std::max(0.0F, source / display - 1.0F);
		// GameModeManager can draw dialogs between the two movie draws.
		// Cover them on each pass without clearing depth or stencil.
		GLfloat clear_color[4] = {};
		glGetFloatv(GL_COLOR_CLEAR_VALUE, clear_color);
		glClearColor(0.0F, 0.0F, 0.0F, 1.0F);
		glClear(GL_COLOR_BUFFER_BIT);
		glClearColor(clear_color[0], clear_color[1], clear_color[2], clear_color[3]);
		glOrtho(-pad_x, 1.0 + pad_x, 1.0 + pad_y, -pad_y, -1.0, 1.0);
	} else {
		glOrtho(0.0, 1.0, 1.0, 0.0, -1.0, 1.0);
	}
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();
	glColor4ub(255, 255, 255, 255);
	glBegin(GL_TRIANGLE_STRIP);
	glTexCoord2f(0.0F, 0.0F); glVertex3f(0.0F, 0.0F, 0.0F);
	glTexCoord2f(max_u, 0.0F); glVertex3f(1.0F, 0.0F, 0.0F);
	glTexCoord2f(0.0F, max_v); glVertex3f(0.0F, 1.0F, 0.0F);
	glTexCoord2f(max_u, max_v); glVertex3f(1.0F, 1.0F, 0.0F);
	glEnd();
	g_last_drawn_frame = g_last_uploaded_frame;
	// glEnd performs the first lazy shader compilation synchronously. Share
	// one epoch with the waiting audio worker only after that cold draw.
	Start_Presentation_Clock("first-video-draw");
	glPopMatrix();
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glColor4f(previous_color[0], previous_color[1], previous_color[2], previous_color[3]);
	glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previous_texture));
	if (texture0_enabled) {
		glEnable(GL_TEXTURE_2D);
	} else {
		glDisable(GL_TEXTURE_2D);
	}
	glActiveTexture(static_cast<GLenum>(previous_active_texture));
	RenegadeVitaRenderer::Invalidate_Texture_State_Cache();
	glMatrixMode(static_cast<GLenum>(previous_matrix_mode));
	if (depth_enabled) glEnable(GL_DEPTH_TEST);
	if (cull_enabled) glEnable(GL_CULL_FACE);
	if (blend_enabled) glEnable(GL_BLEND);
	if (restore_scissor) glEnable(GL_SCISSOR_TEST);
	glViewport(previous_viewport[0], previous_viewport[1],
		previous_viewport[2], previous_viewport[3]);
	// The original owner draws after the movie and after restoring GL state.
	// Use the last uploaded frame's PTS: prefetched or dropped frames must not
	// advance captions ahead of the image actually shown.
	Renegade_Movie_Subtitles_Process(g_subtitles, g_uploaded_subtitle_ticks);
	Renegade_Movie_Subtitles_Render(g_subtitles);
}

bool BINKMovie::Is_Complete()
{
	return g_complete;
}

#else

#if defined(RENEGADE_HOST_ABI_TEST)
#include <stdio.h>
#else
#include "vita/a30_vita_runtime.h"
#endif

namespace {
bool g_initialized = false;

void Log_Unsupported_Playback(const char *filename)
{
#if defined(RENEGADE_HOST_ABI_TEST)
	fprintf(stderr,
		"A4 Bink boundary: playback skipped (%s); decoder provider unavailable; original menu route continues\n",
		filename != NULL ? filename : "unnamed");
#else
	A30_Vita_Log(
		"A4 Bink boundary: playback skipped (%s); decoder provider unavailable; original menu route continues\n",
		filename != NULL ? filename : "unnamed");
#endif
}
} // namespace

void BINKMovie::Init()
{
	g_initialized = true;
	A4_Frontend_Record_Bink_Init(true);
}

void BINKMovie::Shutdown()
{
	g_initialized = false;
	A4_Frontend_Record_Bink_Init(false);
}

void BINKMovie::Play(const char *filename, const char *, FontCharsClass *)
{
	A4_Frontend_Record_Bink_Play(filename);
	Log_Unsupported_Playback(filename);
	A4_Frontend_Record_Bink_Skip(filename);
}

void BINKMovie::Stop() {}
void BINKMovie::Update() {}
void BINKMovie::Render() {}
bool BINKMovie::Is_Complete() { return true; }

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
