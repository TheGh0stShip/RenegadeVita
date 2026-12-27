// Large MPEG streams start playing before the whole file has been read.
// Every comparison uses the same file played from memory as the reference.
#include "mss.h"
#include "renegade_miles_runtime_stats.h"
#include "renegade_miles_test.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <thread>
#include <time.h>
#include <vector>

#define CHECK(condition) do { if (!(condition)) { \
	std::fprintf(stderr, "line %d: %s\n", __LINE__, #condition); return 1; } } while (0)

static std::vector<char> music;
static char reference_name[] = "reference.mp3";
static std::thread::id game;
static std::atomic<size_t> allowed{0};      // file offset the loader may reach
static std::atomic<int> refusals{0};        // loader reads that fail
static std::atomic<size_t> game_bytes{0};
static std::atomic<int> opens{0}, closes{0};
static std::atomic<bool> foreign_close{false};

struct Cursor { size_t at = 0; };
static U32 Open(const char *, AIL_FILE_HANDLE *handle)
{
	++opens;
	*handle = reinterpret_cast<AIL_FILE_HANDLE>(new Cursor);
	return 1;
}
static void Close(AIL_FILE_HANDLE handle)
{
	if (std::this_thread::get_id() != game) foreign_close = true;
	++closes;
	delete reinterpret_cast<Cursor *>(handle);
}
static S32 Seek(AIL_FILE_HANDLE handle, S32 offset, U32 origin)
{
	Cursor &cursor = *reinterpret_cast<Cursor *>(handle);
	const size_t base = origin == AIL_FILE_SEEK_END ? music.size() :
		origin == AIL_FILE_SEEK_CURRENT ? cursor.at : 0;
	cursor.at = base + offset;
	return static_cast<S32>(cursor.at);
}
static void Nap()
{
	struct timespec pause = { 0, 1000000L };
	nanosleep(&pause, nullptr);
}
static U32 Read(AIL_FILE_HANDLE handle, void *buffer, U32 bytes)
{
	Cursor &cursor = *reinterpret_cast<Cursor *>(handle);
	if (std::this_thread::get_id() == game) game_bytes += bytes;
	else {
		if (refusals > 0) { --refusals; return 0; }
		while (cursor.at + bytes > allowed) Nap();
	}
	if (bytes > music.size() - cursor.at) bytes = static_cast<U32>(music.size() - cursor.at);
	std::memcpy(buffer, music.data() + cursor.at, bytes);
	cursor.at += bytes;
	return bytes;
}

typedef std::vector<int16_t> Block;
static Block Mix()
{
	Block block(2048);
	Renegade_Miles_Mix_For_Test(block.data(), 1024);
	return block;
}
static bool Silent(const Block &block)
{
	for (int16_t value : block) if (value != 0) return false;
	return true;
}
// The loader has published the whole file once a mix no longer waits for it.
static uint32_t Waits()
{
	RenegadeMilesRuntimeStats stats;
	Renegade_Miles_Get_Runtime_Stats(&stats);
	return stats.mpeg_load_wait_buffers;
}

static std::vector<Block> Reference(U32 start_ms, unsigned blocks)
{
	HSAMPLE sample = AIL_allocate_sample_handle(nullptr);
	AIL_init_sample(sample);
	AIL_set_named_sample_file(sample, reference_name, music.data(),
		static_cast<S32>(music.size()), 0);
	AIL_set_sample_loop_count(sample, 0);
	AIL_set_sample_ms_position(sample, start_ms);
	AIL_start_sample(sample);
	std::vector<Block> result;
	for (unsigned i = 0; i < blocks; ++i) result.push_back(Mix());
	AIL_release_sample_handle(sample);
	return result;
}

static HSTREAM Start(HSAMPLE sample, U32 start_ms)
{
	game_bytes = 0;
	HSTREAM stream = AIL_open_stream_by_sample(nullptr, sample, "Music.MP3", 0);
	if (stream == nullptr) return nullptr;
	AIL_set_stream_loop_count(stream, 0);
	AIL_set_stream_ms_position(stream, start_ms);
	AIL_start_stream(stream);
	return stream;
}

// Mixes until `count` audible blocks arrived; each must match the reference.
static bool Matches(const std::vector<Block> &reference, size_t from, size_t count)
{
	for (size_t i = from; i < from + count; ++i) {
		Block block;
		for (;;) {
			const uint32_t before = Waits();
			block = Mix();
			if (Waits() == before) break;
			if (!Silent(block)) return false;
			Nap();
		}
		if (block != reference[i]) {
			int worst = 0;
			for (size_t k = 0; k < block.size(); ++k)
				worst = std::max(worst, std::abs(block[k] - reference[i][k]));
			std::fprintf(stderr, "block %zu differs by up to %d\n", i, worst);
			return false;
		}
	}
	return true;
}

int main(int argc, char **argv)
{
	CHECK(argc == 2);
	std::ifstream input(argv[1], std::ios::binary);
	music.assign(std::istreambuf_iterator<char>(input), {});
	CHECK(music.size() > 256U * 1024U);
	game = std::this_thread::get_id();
	AIL_startup();
	AIL_set_file_callbacks(Open, Close, Seek, Read);
	HSAMPLE sample = AIL_allocate_sample_handle(nullptr);

	S32 length = 0;
	{
		HSAMPLE whole = AIL_allocate_sample_handle(nullptr);
		AIL_set_named_sample_file(whole, reference_name, music.data(),
			static_cast<S32>(music.size()), 0);
		AIL_sample_ms_position(whole, &length, nullptr);
		AIL_release_sample_handle(whole);
	}
	CHECK(length > 2000);
	const unsigned lap = static_cast<unsigned>(length * 48 / 1024) + 40U;
	const std::vector<Block> from_start = Reference(0, lap);

	// Opening reads only the ends of the file on the calling thread, and the
	// track plays while the loader is still held back.
	allowed = 0;
	HSTREAM stream = Start(sample, 0);
	CHECK(stream != nullptr);
	CHECK(game_bytes < 80U * 1024U);
	S32 estimated = 0;
	AIL_stream_ms_position(stream, &estimated, nullptr);
	// Without a Xing tag the length before the scan is a rate estimate.
	if (std::abs(estimated - length) * 200 > length) {
		std::fprintf(stderr, "length before the scan %d ms, exact %d ms\n",
			static_cast<int>(estimated), static_cast<int>(length));
		return 1;
	}
	CHECK(Matches(from_start, 0, 20));

	// Out of data: silence, and the voice holds its place.
	size_t played = 20;
	for (;;) {
		const uint32_t before = Waits();
		const Block block = Mix();
		if (Waits() != before) { CHECK(Silent(block)); break; }
		CHECK(block == from_start[played]);
		CHECK(++played < lap);
	}
	S32 held = 0, later = 0;
	AIL_stream_ms_position(stream, nullptr, &held);
	for (int i = 0; i < 50; ++i) CHECK(Silent(Mix()));
	AIL_stream_ms_position(stream, nullptr, &later);
	CHECK(held == later && held > 0);
	// Released: it continues from there, through the loop point.
	allowed = music.size();
	CHECK(Matches(from_start, played, lap - played));
	AIL_close_stream(stream);

	// Held in the middle of the file: everything up to the data that has been
	// read plays correctly, nothing is taken from behind it.
	allowed = music.size() / 2;
	stream = Start(sample, 0);
	CHECK(stream != nullptr);
	for (int i = 0; i < 100; ++i) Nap();
	for (played = 0;;) {
		const uint32_t before = Waits();
		const Block block = Mix();
		if (Waits() != before) { CHECK(Silent(block)); break; }
		CHECK(block == from_start[played]);
		CHECK(++played < lap);
	}
	CHECK(played > lap / 4 && played < lap / 2 + 20U);
	allowed = music.size();
	CHECK(Matches(from_start, played, 40));
	AIL_close_stream(stream);

	// Returning to a paused track in its middle.
	const U32 middle = static_cast<U32>(length / 2);
	const std::vector<Block> from_middle = Reference(middle, 60);
	allowed = 0;
	stream = Start(sample, middle);
	CHECK(stream != nullptr && game_bytes < 80U * 1024U);
	for (int i = 0; i < 20; ++i) CHECK(Silent(Mix()));
	allowed = music.size();
	CHECK(Matches(from_middle, 0, 60));
	AIL_close_stream(stream);

	// A brief storage error is retried.
	refusals = 3;
	stream = Start(sample, middle);
	CHECK(stream != nullptr && Matches(from_middle, 0, 60));
	AIL_close_stream(stream);

	// Closing does not wait for the loader, and replaced tracks do not play.
	allowed = 0;
	stream = Start(sample, 0);
	CHECK(stream != nullptr);
	AIL_close_stream(stream);
	CHECK(Silent(Mix()));
	stream = Start(sample, 0);
	CHECK(stream != nullptr);
	allowed = music.size();
	CHECK(Matches(from_start, 0, 60));

	// Permanent failure stays silent, as a track that cannot be read did.
	AIL_close_stream(stream);
	refusals = 1 << 20;
	stream = Start(sample, middle);
	CHECK(stream != nullptr);
	for (int i = 0; i < 1500; ++i) { CHECK(Silent(Mix())); Nap(); }
	AIL_close_stream(stream);
	refusals = 0;

	// Shutdown in the middle of a load.
	stream = Start(sample, middle);
	CHECK(stream != nullptr);
	AIL_close_stream(stream);
	AIL_release_sample_handle(sample);
	AIL_shutdown();
	CHECK(opens == closes && !foreign_close);
	std::puts("music_background_load=passed");
	return 0;
}
