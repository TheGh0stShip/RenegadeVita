// The decoder's block loops against a plain nibble-by-nibble version, and the
// decoded sounds a level keeps.
#include "mss.h"
#include "renegade_miles_runtime_stats.h"
#include "renegade_miles_test.h"
#include "renegade_wave_decoder.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

using namespace RenegadeVitaAudio;
#define CHECK(condition) do { if (!(condition)) { \
	std::fprintf(stderr, "line %d: %s\n", __LINE__, #condition); return 1; } } while (0)

static const int kStep[89] = {
	7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66,
	73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449,
	494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272,
	2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442,
	11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };

struct Channel { int predictor, index; };
static int16_t Nibble(Channel &state, unsigned code)
{
	const int step = kStep[state.index];
	int difference = step >> 3;
	if (code & 1U) difference += step >> 2;
	if (code & 2U) difference += step >> 1;
	if (code & 4U) difference += step;
	if (code & 8U) difference = -difference;
	state.predictor = std::max(-32768, std::min(32767, state.predictor + difference));
	state.index = std::max(0, std::min(88, state.index + ((code & 7U) < 4U ? -1 : 2 * int(code & 7U) - 6)));
	return static_cast<int16_t>(state.predictor);
}

static std::vector<int16_t> Reference(const std::vector<uint8_t> &block, unsigned channels, size_t limit)
{
	Channel state[2] = {};
	std::vector<int16_t> output;
	for (unsigned c = 0; c < channels; ++c) {
		state[c] = { int16_t(block[c * 4U] | block[c * 4U + 1U] << 8), block[c * 4U + 2U] };
		output.push_back(static_cast<int16_t>(state[c].predictor));
	}
	std::vector<int16_t> per_channel[2];
	for (size_t at = channels * 4U, byte = 0; at < block.size(); ++at, ++byte) {
		const unsigned c = channels == 1U ? 0U : (byte / 4U) % 2U;
		per_channel[c].push_back(Nibble(state[c], block[at] & 15U));
		per_channel[c].push_back(Nibble(state[c], block[at] >> 4U));
	}
	const size_t frames = channels == 1U ? per_channel[0].size() :
		std::min(per_channel[0].size(), per_channel[1].size());
	for (size_t frame = 0; frame < frames && (limit == 0U || frame + 1U < limit); ++frame)
		for (unsigned c = 0; c < channels; ++c) output.push_back(per_channel[c][frame]);
	return output;
}

static int Blocks()
{
	std::mt19937 random(7);
	for (unsigned round = 0; round < 20000U; ++round) {
		WaveInfo info;
		info.encoding = WaveEncoding::ImaAdpcm;
		info.channels = 1U + round % 2U;
		std::vector<uint8_t> block(info.channels * 4U + random() % 80U);
		for (uint8_t &byte : block) byte = static_cast<uint8_t>(random() % 4U ? random() : 0x77U);
		for (unsigned c = 0; c < info.channels; ++c) block[c * 4U + 2U] = random() % 89U;
		info.samples_per_block = random() % 3U ? static_cast<uint16_t>(1U + random() % 170U) : 0U;
		const std::vector<int16_t> expected = Reference(block, info.channels, info.samples_per_block);
		// Exactly enough room, more than enough, and too little.
		const size_t frames = expected.size() / info.channels;
		for (const size_t room : { frames, frames + 9U, frames - 1U }) {
			std::vector<int16_t> output(room * info.channels);
			size_t written = 0;
			const char *error = nullptr;
			const bool done = Decode_Ima_Block(block.data(), block.size(), info, output.data(), room, &written, &error);
			CHECK(done == (room >= frames) && written == (done ? frames : 0U));
			CHECK(!done || std::equal(expected.begin(), expected.end(), output.begin()));
		}
	}
	return 0;
}

static std::vector<uint8_t> Wave(unsigned channels, unsigned bits, const std::vector<uint8_t> &data)
{
	std::vector<uint8_t> image;
	const auto put = [&](uint32_t value, unsigned bytes) {
		while (bytes-- > 0U) { image.push_back(static_cast<uint8_t>(value)); value >>= 8U; } };
	const auto tag = [&](const char *name) { image.insert(image.end(), name, name + 4); };
	tag("RIFF"); put(static_cast<uint32_t>(36U + data.size()), 4U); tag("WAVE");
	tag("fmt "); put(16U, 4U); put(1U, 2U); put(channels, 2U); put(22050U, 4U);
	put(22050U * channels * bits / 8U, 4U); put(channels * bits / 8U, 2U); put(bits, 2U);
	tag("data"); put(static_cast<uint32_t>(data.size()), 4U);
	image.insert(image.end(), data.begin(), data.end());
	return image;
}

static std::vector<uint8_t> Noise(size_t bytes, unsigned seed)
{
	std::mt19937 random(seed);
	std::vector<uint8_t> data(bytes);
	for (uint8_t &byte : data) byte = static_cast<uint8_t>(random());
	return data;
}

static int Pcm()
{
	const std::vector<uint8_t> data = Noise(4096U, 3U);
	DecodedWave wave;
	WaveInfo info;
	const char *error = nullptr;
	std::vector<uint8_t> image = Wave(2U, 16U, data);
	CHECK(Decode_Wave_With_Info(image.data(), image.size(), &wave, &info, &error) && wave.samples.size() == 2048U);
	for (size_t i = 0; i < 2048U; ++i) CHECK(wave.samples[i] == int16_t(data[i * 2U] | data[i * 2U + 1U] << 8));
	image = Wave(1U, 8U, data);
	CHECK(Decode_Wave_With_Info(image.data(), image.size(), &wave, &info, &error) && wave.samples.size() == 4096U);
	for (size_t i = 0; i < 4096U; ++i) CHECK(wave.samples[i] == (int(data[i]) - 128) * 256);
	return 0;
}

static unsigned Prewarm(std::vector<std::vector<uint8_t>> &images)
{
	unsigned kept = 0U;
	for (const auto &image : images) {
		size_t retained = 0U;
		const int result = Renegade_Miles_Prewarm_Pcm(image.data(), image.size(), &retained);
		if (result != RENEGADE_MILES_PREWARM_CACHED) break;
		++kept;
	}
	return kept;
}

static uint32_t Cached()
{
	RenegadeMilesRuntimeStats stats;
	Renegade_Miles_Get_Runtime_Stats(&stats);
	return stats.pcm_cache_entries;
}

static int Cache()
{
	std::vector<std::vector<uint8_t>> images;
	for (unsigned i = 0; i < 40U; ++i) images.push_back(Wave(1U, 16U, Noise(512U * 1024U, 100U + i)));
	AIL_startup();
	const unsigned usual = Prewarm(images);
	CHECK(usual >= 7U && usual <= 8U && Cached() == usual); // 4 MB
	// A voice keeps its sound; the rest of the previous level goes.
	HSAMPLE voice = AIL_allocate_sample_handle(nullptr);
	AIL_init_sample(voice);
	CHECK(AIL_set_named_sample_file(voice, const_cast<char *>("kept.wav"), images[2].data(),
		static_cast<S32>(images[2].size()), 0));
	AIL_start_sample(voice);
	Renegade_Miles_Begin_Pcm_Cache(16U * 1024U * 1024U);
	CHECK(Cached() == 1U);
	std::vector<int16_t> block(2048U);
	CHECK(Renegade_Miles_Mix_For_Test(block.data(), 1024U));
	CHECK(std::any_of(block.begin(), block.end(), [](int16_t value) { return value != 0; }));
	CHECK(Renegade_Miles_Prewarm_Pcm(images[2].data(), images[2].size(), nullptr) == RENEGADE_MILES_PREWARM_PRESENT);
	AIL_release_sample_handle(voice);
	Renegade_Miles_Begin_Pcm_Cache(16U * 1024U * 1024U);
	CHECK(Cached() == 0U);
	const unsigned large = Prewarm(images);
	CHECK(large >= 31U && large <= 32U);
	Renegade_Miles_Begin_Pcm_Cache(0U);
	CHECK(Cached() == 0U && Prewarm(images) == 0U);
	AIL_shutdown();
	return 0;
}

int main()
{
	if (Blocks() || Pcm() || Cache()) return 1;
	std::puts("wave_decoder_cache=passed");
	return 0;
}
