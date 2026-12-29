// AIL_set_3D_position publishes instead of waiting while another thread (the
// mixer) holds the provider lock. Deterministic interleavings check that it
// does not block, that a published position is applied in call order before
// anything observes it, and that released samples never stay queued. The
// provider is included directly to reach its internal state.
#include "renegade_wave_decoder.h"
namespace RenegadeVitaAudio {
static void (*on_decode)() = nullptr;
static void (*on_inspect)() = nullptr;
static bool Checked_Inspect(const uint8_t *data, size_t bytes, WaveInfo *info,
	const char **error, bool truncated, bool trailing)
{
	if (on_inspect) on_inspect();
	return Inspect_Wave(data, bytes, info, error, truncated, trailing);
}
static bool Checked_Decode(const uint8_t *data, size_t bytes, DecodedWave *wave,
	WaveInfo *info, const char **error)
{
	if (on_decode) on_decode();
	return Decode_Wave_With_Info(data, bytes, wave, info, error);
}
}
#define Decode_Wave_With_Info Checked_Decode
#define Inspect_Wave Checked_Inspect
#define RENEGADE_VITA_DEVELOPMENT_CHECKPOINT 1
static uint32_t fake_clock_us = 7;
static uint32_t sceKernelGetProcessTimeLow() { return fake_clock_us; }
#include "../port/audio/vita/renegade_miles_provider.cpp"
#undef Decode_Wave_With_Info
#undef Inspect_Wave
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunknown-pragmas"
#include "../staging/wwaudio/utils.h"
#pragma GCC diagnostic pop

#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <mutex>
#include <thread>
#include <vector>

#define CHECK(condition) do { if (!(condition)) { \
	std::fprintf(stderr, "check failed at line %d: %s\n", __LINE__, #condition); \
	std::abort(); } } while (0)

namespace {

// Holds the provider lock on another thread, as the mixer does during a mix,
// until Release() (or a timeout, which the test reports as a blocked call).
class LockHolder {
public:
	explicit LockHolder(int release_delay_ms = 0) : delay_(release_delay_ms)
	{
		thread_ = std::thread([this] {
			AIL_lock();
			{
				std::unique_lock<std::mutex> guard(mutex_);
				held_ = true;
				changed_.notify_all();
				if (!changed_.wait_for(guard, std::chrono::seconds(20), [this] { return release_; }))
					timed_out_ = true;
			}
			if (delay_ > 0) std::this_thread::sleep_for(std::chrono::milliseconds(delay_));
			released_.store(true);
			AIL_unlock();
		});
		std::unique_lock<std::mutex> guard(mutex_);
		changed_.wait(guard, [this] { return held_; });
	}
	void Release()
	{
		{
			std::lock_guard<std::mutex> guard(mutex_);
			release_ = true;
		}
		changed_.notify_all();
	}
	~LockHolder()
	{
		Release();
		thread_.join();
		CHECK(!timed_out_);
	}
	bool Released() const { return released_.load(); }
private:
	int delay_;
	std::thread thread_;
	std::mutex mutex_;
	std::condition_variable changed_;
	bool held_ = false, release_ = false, timed_out_ = false;
	std::atomic<bool> released_{false};
};

std::vector<uint8_t> Pcm_Wave(uint32_t frames)
{
	const uint32_t data_bytes = frames * 2U;
	std::vector<uint8_t> image(44U + data_bytes);
	auto put32 = [&](size_t at, uint32_t value) {
		for (unsigned i = 0; i < 4U; ++i) image[at + i] = static_cast<uint8_t>(value >> (8U * i));
	};
	auto put16 = [&](size_t at, uint16_t value) {
		image[at] = static_cast<uint8_t>(value);
		image[at + 1U] = static_cast<uint8_t>(value >> 8U);
	};
	std::memcpy(&image[0], "RIFF", 4); put32(4, 36U + data_bytes);
	std::memcpy(&image[8], "WAVEfmt ", 8); put32(16, 16U);
	put16(20, 1U); put16(22, 1U); put32(24, 22050U);
	put32(28, 44100U); put16(32, 2U);
	put16(34, 16U); std::memcpy(&image[36], "data", 4); put32(40, data_bytes);
	for (uint32_t index = 0; index < frames; ++index)
		put16(44U + index * 2U, static_cast<uint16_t>((index * 2654435761U) >> 16U));
	return image;
}

// Model the output thread at a precise point inside a blocking file read.
// An unrelated voice must continue while the pooled stream is detached.
static const auto stream_image = Pcm_Wave(38408U);
static bool short_read;
static HSAMPLE opening;
static unsigned mixed_reads;

bool Output_Tick(bool mix)
{
	bool acquired = false;
	std::thread worker([&] {
		if (pthread_mutex_trylock(&g_mutex) != 0) return;
		acquired = true;
		if (mix) {
			// Other API clients still cannot release or reuse the handle.
			CHECK(pthread_mutex_trylock(&g_api_mutex) == EBUSY);
			CHECK(!opening->playing && !opening->streaming);
			int16_t output[256 * 2] = {};
			Apply_Pending_Positions_Locked();
			Mix_Locked(output, 256U);
			CHECK(std::any_of(std::begin(output), std::end(output),
				[](int16_t v) { return v != 0; }));
		}
		pthread_mutex_unlock(&g_mutex);
	});
	worker.join();
	return acquired;
}

U32 AILCALLBACK Open_Test(const char *, AIL_FILE_HANDLE *handle) { *handle = 1; return 1; }
void AILCALLBACK Close_Test(AIL_FILE_HANDLE) {}
S32 AILCALLBACK Seek_Test(AIL_FILE_HANDLE, S32 offset, U32 type)
{
	return type == AIL_FILE_SEEK_END ? static_cast<S32>(stream_image.size()) : offset;
}
U32 AILCALLBACK Read_Test(AIL_FILE_HANDLE, void *out, U32 bytes)
{
	CHECK(bytes == stream_image.size());
	// Callback re-entry must restore the window for the output thread.
	AIL_lock();
	CHECK(!Output_Tick(false));
	AIL_unlock();
	if (Output_Tick(true)) ++mixed_reads;
	std::memcpy(out, stream_image.data(), bytes);
	return short_read ? bytes - 1U : bytes;
}

void Check_Flight_Sampling()
{
	RenegadeMilesRuntimeStats stats = {};
	CHECK(!Renegade_Miles_Try_Runtime_Stats(nullptr));
	for (pthread_mutex_t *lock : {&g_api_mutex, &g_mutex}) {
		stats.output_buffers_written = 98765U;
		CHECK(pthread_mutex_lock(lock) == 0);
		std::thread sampler([&] {
			CHECK(!Renegade_Miles_Try_Runtime_Stats(&stats));
			CHECK(stats.output_buffers_written == 98765U);
		});
		sampler.join();
		CHECK(pthread_mutex_unlock(lock) == 0);
		CHECK(Renegade_Miles_Try_Runtime_Stats(&stats));
		CHECK(stats.output_buffers_written == 0U);
	}
	auto voice = AIL_allocate_3D_sample_handle(kNative3DProvider);
	CHECK(voice && Publish_Pending_Position(voice, 1, 2, 3));
	CHECK(!Renegade_Miles_Try_Runtime_Stats(&stats));
	CHECK(voice->position_pending);
	Renegade_Miles_Get_Runtime_Stats(&stats);
	CHECK(!voice->position_pending && voice->position[1] == 2);
	CHECK(Renegade_Miles_Try_Runtime_Stats(&stats));
	CHECK(stats.allocated_samples == 1U);
	AIL_release_3D_sample_handle(voice);
}

// Force a mixer turn from inside decoder destruction. No file, timing
// assumption or decoder library is needed to exercise AIL_close_stream.
void Check_Stream_Close()
{
	struct Playback final : RenegadeVitaAudio::MpegPlayback {
		HSAMPLE other;
		HSAMPLE pooled;
		unsigned &closed;

		Playback(HSAMPLE other, HSAMPLE pooled, unsigned &closed)
			: other(other), pooled(pooled), closed(closed) {}
		size_t Frame_Count() const override { return 1024U; }
		uint32_t Sample_Rate() const override { return 48000U; }
		uint16_t Channels() const override { return 1U; }
		size_t PCM_Storage_Bytes() const override { return 0U; }
		int16_t Sample(size_t, uint16_t) override { CHECK(false); return 0; }

		~Playback() override
		{
			std::thread mixer([this] {
				CHECK(pthread_mutex_trylock(&g_api_mutex) == EBUSY);
				CHECK(pthread_mutex_trylock(&g_mutex) == 0);
				// Never retain the freed address of an owned sample.
				CHECK(g_samples.size() == (pooled ? 2U : 1U));
				CHECK(g_samples.begin()[0] == other);
				if (pooled) {
					CHECK(g_samples.begin()[1] == pooled);
					CHECK(!pooled->playing && !pooled->streaming && !pooled->paused);
					CHECK(!pooled->load && !pooled->pcm && !pooled->mpeg);
				}
				const double cursor = other->cursor;
				int16_t output[256 * 2] = {};
				Apply_Pending_Positions_Locked();
				Mix_Locked(output, 256U);
				CHECK(other->cursor > cursor);
				CHECK(std::any_of(std::begin(output), std::end(output),
					[](int16_t v) { return v != 0; }));
				CHECK(pthread_mutex_unlock(&g_mutex) == 0);
			});
			mixer.join();
			++closed;
		}
	};

	CHECK(g_samples.size() == 0U);
	HSAMPLE other = AIL_allocate_sample_handle(nullptr);
	CHECK(other && AIL_set_named_sample_file(other, nullptr, stream_image.data(), stream_image.size(), 0));
	AIL_start_sample(other);
	unsigned closed = 0;
	for (unsigned depth : {0U, 1U, 2U}) {
		for (bool owns : {false, true}) {
			HSAMPLE sample = AIL_allocate_sample_handle(nullptr);
			CHECK(sample);
			sample->mpeg.reset(new Playback(other, owns ? nullptr : sample, closed));
			sample->streaming = sample->playing = true;
			auto *stream = new RenegadeMilesStream{sample, owns};
			for (unsigned i = 0; i < depth; ++i) AIL_lock();
			AIL_close_stream(stream);
			CHECK(g_api_depth == depth && g_suspended_preparations == 0U);
			for (unsigned i = 0; i < depth; ++i) {
				CHECK(!Output_Tick(false));
				AIL_unlock();
			}
			CHECK(Output_Tick(false));
			if (!owns) {
				CHECK(AIL_set_named_sample_file(sample, nullptr, stream_image.data(), stream_image.size(), 0));
				AIL_start_sample(sample);
				CHECK(sample->playing && sample->pcm && !sample->mpeg);
				AIL_release_sample_handle(sample);
			}
		}
	}
	AIL_release_sample_handle(other);
	CHECK(closed == 6U && g_samples.size() == 0U);
	std::puts("stream close audible ticks 6/6 PASS");
}

void Check_Stream_Read()
{
	AIL_set_file_callbacks(Open_Test, Close_Test, Seek_Test, Read_Test);
	opening = AIL_allocate_sample_handle(nullptr);
	H3DSAMPLE voice = AIL_allocate_3D_sample_handle(kNative3DProvider);
	CHECK(opening && voice);
	CHECK(AIL_set_3D_sample_file_bounded(voice, stream_image.data(), stream_image.size()));
	AIL_set_3D_sample_volume(voice, 127);
	AIL_start_3D_sample(voice);
	const unsigned previous_mode = Renegade_Miles_Get_Audio_Cost_Mode();
	for (unsigned mode : {0U, static_cast<unsigned>(RENEGADE_AUDIO_COST_ALL)}) {
		Renegade_Miles_Set_Audio_Cost_Mode(mode);
		mixed_reads = 0;
		for (int depth : {0, 1, 2}) {
			for (bool fail : {false, true}) {
				short_read = fail;
				for (int i = 0; i < depth; ++i) AIL_lock();
				HSTREAM stream = AIL_open_stream_by_sample(nullptr, opening, "test.wav", 0);
				CHECK((stream != nullptr) == !fail);
				RenegadeMilesRuntimeStats stats = {};
				CHECK(Renegade_Miles_Try_Runtime_Stats(&stats));
				CHECK(stats.last_image_bytes == (fail ? 0U : stream_image.size()));
				if (fail) CHECK(!stats.last_image_read_us && !stats.last_source_prepare_us);
				for (int i = 0; i < depth; ++i) {
					CHECK(!Output_Tick(false));
					AIL_unlock();
				}
				CHECK(Output_Tick(false));
				if (stream) AIL_close_stream(stream);
			}
		}
		std::fprintf(stderr, "mode %u stream read audible ticks %u/6\n", mode, mixed_reads);
		CHECK(mixed_reads == 6U);
	}
	Renegade_Miles_Set_Audio_Cost_Mode(previous_mode);
	AIL_release_sample_handle(opening);
	AIL_release_3D_sample_handle(voice);
	AIL_set_file_callbacks(nullptr, nullptr, nullptr, nullptr);
}

void Check_Private_Stream_Prefix()
{
	auto voice = AIL_allocate_3D_sample_handle(kNative3DProvider);
	CHECK(voice && AIL_set_3D_sample_file_bounded(voice, stream_image.data(), stream_image.size()));
	AIL_start_3D_sample(voice);
	opening = AIL_allocate_sample_handle(nullptr);
	CHECK(opening);
	const unsigned before = mixed_reads;
	uint8_t prefix[4096];
	std::memcpy(prefix, stream_image.data(), sizeof(prefix));
	for (bool invalid : {false, true}) {
		prefix[0] = invalid ? 0 : 'R';
		MMSLockClass outer;
		{
			MMSLockClass inner;
			AILSOUNDINFO borrowed = {}, owned = {};
			RenegadeVitaAudio::on_inspect = [] { CHECK(!Output_Tick(false)); };
			const S32 expected = AIL_WAV_info_bounded(prefix, sizeof(prefix), &borrowed);
			CHECK((expected != 0) == !invalid);
			Set_Error("unchanged during inspect");
			RenegadeVitaAudio::on_inspect = [] {
				CHECK(g_api_depth == 0 && g_suspended_preparations == 1);
				CHECK(std::strcmp(AIL_last_error(), "unchanged during inspect") == 0);
				if (Output_Tick(true)) ++mixed_reads;
			};
			CHECK(Renegade_Miles_Locked_Stream_Info(inner, prefix, sizeof(prefix), &owned) == expected);
			CHECK(g_api_depth == 2 && !g_suspended_preparations && !Output_Tick(false));
			CHECK((std::strcmp(AIL_last_error(), "unchanged during inspect") != 0) == invalid);
			CHECK(std::strcmp(g_stats.last_error, AIL_last_error()) == 0);
			CHECK(std::memcmp(&borrowed, &owned, sizeof(owned)) == 0);
			RenegadeVitaAudio::on_inspect = nullptr;
		}
		CHECK(g_api_depth == 1 && !Output_Tick(false));
	}
	CHECK(Output_Tick(false) && mixed_reads - before == 2);
	AIL_release_sample_handle(opening);
	AIL_release_3D_sample_handle(voice);
	std::printf("stream prefix audible ticks 2/2 PASS\n");
}

void Check_Effect_Decode()
{
	auto voice = AIL_allocate_3D_sample_handle(kNative3DProvider);
	CHECK(voice && AIL_set_3D_sample_file_bounded(voice, stream_image.data(), stream_image.size()));
	AIL_start_3D_sample(voice);
	auto effect = Pcm_Wave(4321);
	const unsigned before = mixed_reads;
	RenegadeVitaAudio::on_decode = [] { if (Output_Tick(true)) ++mixed_reads; };
	for (bool spatial : {false, true}) {
		opening = spatial ? AIL_allocate_3D_sample_handle(kNative3DProvider)
			: AIL_allocate_sample_handle(nullptr);
		CHECK(opening);
		auto load = [&] {
			return spatial ? AIL_set_3D_sample_file_bounded(opening, effect.data(), effect.size())
				: AIL_set_named_sample_file(opening, nullptr, effect.data(), effect.size(), 0);
		};
		AIL_lock();
		AIL_lock();
		effect.back() ^= 1;
		CHECK(load() && opening->pcm);
		auto *previous = opening->pcm;
		CHECK(load() && opening->pcm == previous);
		// A failed replacement of an active voice cannot expose half of a
		// transition. Record the callback separately from the idle cases.
		AIL_start_sample(opening);
		CHECK(opening->playing);
		auto idle_probe = RenegadeVitaAudio::on_decode;
		RenegadeVitaAudio::on_decode = [] { CHECK(!Output_Tick(false)); };
		effect[0] = 0;
		CHECK(!load());
		CHECK(opening->playing == !spatial);
		CHECK(opening->pcm == (spatial ? nullptr : previous));
		RenegadeVitaAudio::on_decode = idle_probe;
		effect[0] = 'R';
		AIL_end_sample(opening);
		CHECK(load() && opening->pcm == previous);
		effect[0] = 0;
		CHECK(!load());
		CHECK(opening->pcm == (spatial ? nullptr : previous));
		effect[0] = 'R';
		CHECK(!Output_Tick(false));
		AIL_unlock();
		CHECK(!Output_Tick(false));
		AIL_unlock();
		if (spatial) AIL_release_3D_sample_handle(opening);
		else AIL_release_sample_handle(opening);
	}
	RenegadeVitaAudio::on_decode = nullptr;
	AIL_release_3D_sample_handle(voice);
	std::fprintf(stderr, "effect decode audible ticks %u/4\n", mixed_reads - before);
	CHECK(mixed_reads - before == 4);
}

S32 Expected_Pan(F32 x, F32 z)
{
	// WWAudio's azimuth formula, with true-3D nearest-integer rounding.
	const double angle = std::atan2(-static_cast<double>(x), static_cast<double>(z));
	return static_cast<S32>(std::lround((1.0 - std::sin(angle)) * 63.5));
}

void Check_Does_Not_Block_And_Applies_Before_Observation()
{
	H3DSAMPLE sample = AIL_allocate_3D_sample_handle(kNative3DProvider);
	CHECK(sample != nullptr);
	{
		LockHolder mixer;
		AIL_set_3D_position(sample, 30.0F, 1.0F, 2.0F);   // returns while held
		CHECK(!mixer.Released());
		CHECK(sample->position_pending && sample->position[0] == 0.0F);
	}
	// Any locked access applies it first.
	CHECK(AIL_sample_pan(sample) == Expected_Pan(30.0F, 2.0F));
	CHECK(!sample->position_pending && sample->position[0] == 30.0F &&
		sample->position[1] == 1.0F && sample->position[2] == 2.0F);
	AIL_release_3D_sample_handle(sample);
	std::printf("deferred position non-blocking PASS\n");
}

void Check_Call_Order_Is_Preserved()
{
	H3DSAMPLE sample = AIL_allocate_3D_sample_handle(kNative3DProvider);
	// A deferred position and the new radius must describe the same sound.
	{
		LockHolder mixer;
		AIL_set_3D_position(sample, 50.0F, 0.0F, 0.0F);
	}
	AIL_set_3D_sample_distances(sample, 10.0F, 1.0F);
	CHECK(sample->pan == 127);
	AIL_set_3D_sample_distances(sample, 100.0F, 1.0F);
	CHECK(sample->pan == 127);
	// An explicit pan after the position wins.
	{
		LockHolder mixer;
		AIL_set_3D_position(sample, -5.0F, 0.0F, 0.0F);
	}
	AIL_set_sample_pan(sample, 3);
	AIL_set_3D_sample_distances(sample, 5.0F, 1.0F);
	CHECK(AIL_sample_pan(sample) == 3 && sample->position[0] == -5.0F);
	// Reinitialising after the position resets it.
	{
		LockHolder mixer;
		AIL_set_3D_position(sample, 7.0F, 8.0F, 9.0F);
	}
	AIL_init_sample(sample);
	CHECK(sample->position[0] == 0.0F && sample->pan == 64 && !sample->position_pending);
	// The last of several published positions wins, queued once.
	{
		LockHolder mixer;
		for (int step = 1; step <= 5; ++step)
			AIL_set_3D_position(sample, static_cast<F32>(step), 0.0F, 0.0F);
		CHECK(g_pending_position_count == 1U);
	}
	AIL_lock();
	CHECK(sample->position[0] == 5.0F && g_pending_position_count == 0U);
	AIL_unlock();
	// The caller already holding the lock (WWAudio MMSLockClass) applies directly.
	AIL_lock();
	AIL_set_3D_position(sample, 11.0F, 0.0F, 0.0F);
	CHECK(sample->position[0] == 11.0F && !sample->position_pending);
	AIL_unlock();
	// The listener handle is not a registered sample.
	H3DPOBJECT listener = AIL_3D_open_listener(kNative3DProvider);
	{
		LockHolder mixer;
		AIL_set_3D_position(listener, 4.0F, 0.0F, 0.0F);
	}
	AIL_lock();
	CHECK(listener->position[0] == 4.0F);
	AIL_unlock();
	AIL_release_3D_sample_handle(sample);
	std::printf("deferred position ordering PASS\n");
}

void Check_Mix_Uses_Published_Position()
{
	const std::vector<uint8_t> image = Pcm_Wave(4000U);
	H3DSAMPLE deferred = AIL_allocate_3D_sample_handle(kNative3DProvider);
	H3DSAMPLE direct = AIL_allocate_3D_sample_handle(kNative3DProvider);
	for (H3DSAMPLE sample : {deferred, direct}) {
		CHECK(AIL_set_3D_sample_file_bounded(sample, image.data(), image.size()) == 1U);
		AIL_set_3D_sample_distances(sample, 60.0F, 2.0F);
		AIL_set_3D_sample_volume(sample, 120);
	}
	AIL_set_3D_position(direct, -12.0F, 3.0F, 25.0F);
	{
		LockHolder mixer;
		AIL_set_3D_position(deferred, -12.0F, 3.0F, 25.0F);
	}
	int16_t a[512 * 2], b[512 * 2];
	AIL_start_3D_sample(deferred);
	CHECK(Renegade_Miles_Mix_For_Test(a, 512U));
	AIL_end_3D_sample(deferred);
	AIL_start_3D_sample(direct);
	CHECK(Renegade_Miles_Mix_For_Test(b, 512U));
	CHECK(std::memcmp(a, b, sizeof(a)) == 0);
	bool audible = false;
	for (int16_t value : a) audible |= value != 0;
	CHECK(audible);
	AIL_release_3D_sample_handle(deferred);
	AIL_release_3D_sample_handle(direct);
	std::printf("deferred position mix PASS\n");
}

void Check_Release_Forgets_Queued_Sample()
{
	H3DSAMPLE kept = AIL_allocate_3D_sample_handle(kNative3DProvider);
	H3DSAMPLE released = AIL_allocate_3D_sample_handle(kNative3DProvider);
	CHECK(Publish_Pending_Position(kept, 1.0F, 0.0F, 0.0F));
	CHECK(Publish_Pending_Position(released, 2.0F, 0.0F, 0.0F));
	// Raw lock: no application on entry, so the release sees a queued sample.
	pthread_mutex_lock(&g_mutex);
	Release_Sample(released);
	CHECK(g_pending_position_count == 1U && g_pending_positions[0] == kept);
	Apply_Pending_Positions_Locked();   // ASan: no use of the freed sample
	CHECK(kept->position[0] == 1.0F);
	pthread_mutex_unlock(&g_mutex);
	AIL_release_3D_sample_handle(kept);
	std::printf("deferred position release PASS\n");
}

void Check_Full_Queue_Falls_Back_To_Waiting()
{
	std::vector<H3DSAMPLE> samples;
	for (size_t index = 0; index <= kPendingPositionSlots; ++index)
		samples.push_back(AIL_allocate_3D_sample_handle(kNative3DProvider));
	{
		LockHolder mixer(100);
		for (size_t index = 0; index < kPendingPositionSlots; ++index)
			AIL_set_3D_position(samples[index], static_cast<F32>(index), 0.0F, 0.0F);
		CHECK(g_pending_position_count == kPendingPositionSlots);
		mixer.Release();
		// No free slot: this call waits for the lock like the original.
		AIL_set_3D_position(samples.back(), 999.0F, 0.0F, 0.0F);
		CHECK(mixer.Released());
		CHECK(samples.back()->position[0] == 999.0F && g_pending_position_count == 0U);
	}
	for (size_t index = 0; index < kPendingPositionSlots; ++index)
		CHECK(samples[index]->position[0] == static_cast<F32>(index));
	for (H3DSAMPLE sample : samples) AIL_release_3D_sample_handle(sample);
	std::printf("deferred position full queue PASS\n");
}

// A free-running mixer thread against random game-thread calls: whatever the
// interleaving, the observed state equals sequential application.
void Check_Concurrent_Mixer_Matches_Sequential()
{
	const std::vector<uint8_t> image = Pcm_Wave(3000U);
	constexpr int kVoices = 6;
	H3DSAMPLE samples[kVoices];
	for (H3DSAMPLE &sample : samples) {
		sample = AIL_allocate_3D_sample_handle(kNative3DProvider);
		CHECK(AIL_set_3D_sample_file_bounded(sample, image.data(), image.size()) == 1U);
		AIL_set_3D_sample_loop_count(sample, 0U);
		AIL_start_3D_sample(sample);
	}
	pthread_mutex_lock(&g_position_mutex);
	const uint64_t published_before = g_published_positions;
	pthread_mutex_unlock(&g_position_mutex);
	std::atomic<bool> stop{false};
	std::atomic<uint32_t> mixes{0U};
	std::atomic<int> completed{0};
	// Schedule the first position update during a real mix even when both
	// threads share one CPU. Subsequent calls race the free-running mixer.
	std::promise<void> requested, locked, published_first;
	auto request = requested.get_future();
	auto held = locked.get_future();
	auto submitted = published_first.get_future();
	const auto deadline = std::chrono::seconds(20);
	std::thread mixer([&] {
		int16_t output[256 * 2];
		CHECK(request.wait_for(deadline) == std::future_status::ready);
		AIL_lock();
		locked.set_value();
		CHECK(submitted.wait_for(deadline) == std::future_status::ready);
		Apply_Pending_Positions_Locked();
		Mix_Locked(output, 256U);
		AIL_unlock();
		mixes.fetch_add(1U);
		int last = -1;
		unsigned burst = 0U;
		while (!stop.load()) {
			// Unlike the device thread, this mixer has no blocking audio
			// submission. Don't let it monopolize an unfair host mutex while
			// the game thread is waiting to check a published position.
			const int progress = completed.load(std::memory_order_relaxed);
			if (progress != last) {
				last = progress;
				burst = 0U;
			}
			if (burst == 4U) {
				std::this_thread::yield();
				continue;
			}
			++burst;
			AIL_lock();
			Mix_Locked(output, 256U);
			AIL_unlock();
			mixes.fetch_add(1U);
		}
	});
	uint64_t state = 0x1234567ULL;
	auto next = [&state] {
		state = state * 6364136223846793005ULL + 1442695040888963407ULL;
		return static_cast<uint32_t>(state >> 33U);
	};
	struct Expected { F32 x = 0.0F, y = 0.0F, z = 0.0F, maximum = 100.0F; S32 pan = 64; };
	Expected expected[kVoices];
	bool first_position = true;
	uint32_t checks = 0U;
	for (int step = 0; step < 200000; ++step) {
		const int voice = static_cast<int>(next() % kVoices);
		H3DSAMPLE sample = samples[voice];
		Expected &model = expected[voice];
		const uint32_t action = next() % 16U;
		if (action < 12U) {
			model.x = static_cast<F32>(static_cast<int>(next() % 400U) - 200);
			model.y = static_cast<F32>(next() % 50U);
			model.z = static_cast<F32>(next() % 70U);
			if (first_position) {
				requested.set_value();
				CHECK(held.wait_for(deadline) == std::future_status::ready);
			}
			AIL_set_3D_position(sample, model.x, model.y, model.z);
			if (first_position) {
				CHECK(sample->position_pending);
				published_first.set_value();
				first_position = false;
			}
			model.pan = Expected_Pan(model.x, model.z);
		} else if (action == 12U) {
			model.maximum = static_cast<F32>(1U + next() % 150U);
			AIL_set_3D_sample_distances(sample, model.maximum, 1.0F);
		} else if (action == 13U) {
			model.pan = static_cast<S32>(next() % 128U);
			AIL_set_sample_pan(sample, model.pan);
		} else {
			CHECK(AIL_sample_pan(sample) == model.pan);
			AIL_lock();
			CHECK(sample->position[0] == model.x && sample->position[1] == model.y &&
				sample->position[2] == model.z && sample->maximum_distance == model.maximum);
			AIL_unlock();
			++checks;
		}
		completed.store(step + 1, std::memory_order_relaxed);
	}
	stop.store(true);
	mixer.join();
	pthread_mutex_lock(&g_position_mutex);
	const uint64_t published = g_published_positions - published_before;
	pthread_mutex_unlock(&g_position_mutex);
	CHECK(published != 0U);   // the interleaving reached the non-waiting path
	AIL_lock();
	for (int voice = 0; voice < kVoices; ++voice) {
		CHECK(samples[voice]->position[0] == expected[voice].x &&
			samples[voice]->pan == expected[voice].pan);
	}
	AIL_unlock();
	for (H3DSAMPLE sample : samples) AIL_release_3D_sample_handle(sample);
	std::printf("deferred position concurrent PASS mixes=%u checks=%u published=%llu\n",
		mixes.load(), checks, static_cast<unsigned long long>(published));
}

} // namespace

static void Check_Locked_Scan()
{
	HSAMPLE sample = AIL_allocate_sample_handle(nullptr);
	CHECK(sample != nullptr);
	const AIL_USER_DATA owner = reinterpret_cast<AIL_USER_DATA>(sample);
	AIL_set_sample_user_data(sample, 7, owner);
	{
		MMSLockClass lock;
		CHECK(g_api_depth == 1);
		std::thread other([&] {
			CHECK(pthread_mutex_trylock(&g_api_mutex) == EBUSY);
			CHECK(pthread_mutex_trylock(&g_mutex) == EBUSY);
			AIL_set_3D_position(sample, 5.0f, 4.0f, -6.0f);
		});
		other.join();
		CHECK(g_positions_pending.load());
		CHECK(Renegade_Miles_Locked_User_Data(lock, sample, 7) == owner);
		CHECK(!g_positions_pending.load() && sample->position[0] == 5.0f);
		CHECK(Renegade_Miles_Locked_User_Data(lock, nullptr, 7) == 0U);
		CHECK(Renegade_Miles_Locked_User_Data(lock, sample, -1) == 0U);
		CHECK(Renegade_Miles_Locked_User_Data(lock, sample, 8) == 0U);
		{
			MMSLockClass nested;
			CHECK(Renegade_Miles_Locked_User_Data(nested, sample, 7) == AIL_3D_object_user_data(sample, 7));
			CHECK(g_api_depth == 2);
		}
		CHECK(g_api_depth == 1);
	}
	CHECK(g_api_depth == 0 && AIL_sample_user_data(sample, 7) == owner);
	AIL_release_sample_handle(sample);
	std::puts("deferred position locked scan PASS");
}

int main()
{
	AIL_startup();
	Check_Locked_Scan();
	Check_Stream_Close();
	AIL_lock();
	std::thread device([] {
		CHECK(pthread_mutex_trylock(&g_mutex) == EBUSY);
		Record_Mix_Miss(UINT32_MAX - 8, UINT32_MAX - 2, 37);
		Record_Mix_Miss(0, 2, 600);
		Record_Output_Result(0);
		Record_Output_Result(1);
		Record_Output_Result(-1);
	});
	device.join();
	AIL_lock();
	AIL_unlock();
	CHECK(g_stats.contention_samples == 0);
	AIL_unlock();
	RenegadeMilesRuntimeStats totals = {};
	Renegade_Miles_Get_Runtime_Stats(&totals);
	CHECK(totals.output_buffers_written == 2 && totals.output_write_failures == 1);
	CHECK(totals.contention_samples == 1 && totals.contention_last_queue == 37);
	CHECK(totals.contention_decision_low_us == UINT32_MAX - 2);
	CHECK(totals.contention_retry_us == 6 && totals.contention_boundary_us == 10);
	CHECK(totals.contention_boundary == ApiExit && totals.contention_peak_us == 10);
	AIL_lock();
	Record_Mix_Miss(UINT32_MAX, 1, -1);
	{ SourcePreparation release; }
	CHECK(g_stats.contention_boundary == PrepareExit && g_stats.contention_samples == 2);
	CHECK(g_stats.contention_decision_low_us == 1);
	CHECK(g_stats.contention_retry_us == 2 && g_stats.contention_last_queue == -1);
	CHECK(g_stats.contention_boundary_us == 6 && g_stats.contention_peak_us == 10);
	AIL_unlock();
	Renegade_Miles_Reset_Runtime_Stats();
	Renegade_Miles_Get_Runtime_Stats(&totals);
	CHECK(!totals.output_buffers_written && !totals.output_write_failures);
	CHECK(!totals.contention_samples && !totals.contention_peak_us && !totals.contention_decision_low_us);
	Check_Flight_Sampling();
	Check_Stream_Read();
	Check_Effect_Decode();
	Check_Private_Stream_Prefix();
	Check_Does_Not_Block_And_Applies_Before_Observation();
	Check_Call_Order_Is_Preserved();
	Check_Mix_Uses_Published_Position();
	Check_Release_Forgets_Queued_Sample();
	Check_Full_Queue_Falls_Back_To_Waiting();
	Check_Concurrent_Mixer_Matches_Sequential();
	AIL_shutdown();
	CHECK(g_pending_position_count == 0U);
	return 0;
}
