// The mixer holds every sound while the first frames of a mission run unseen.
#include "../port/audio/vita/renegade_miles_provider.cpp"

#include <cstdio>
#include <cstdlib>
#include <vector>

#define CHECK(condition) do { if (!(condition)) { \
	std::fprintf(stderr, "check failed at line %d: %s\n", __LINE__, #condition); \
	std::abort(); } } while (0)

namespace {

std::vector<uint8_t> Wave(uint32_t frames)
{
	const uint32_t data_bytes = frames * 2U;
	std::vector<uint8_t> image(44U + data_bytes);
	auto put = [&](size_t at, uint32_t value, unsigned bytes) {
		for (unsigned i = 0; i < bytes; ++i) image[at + i] = static_cast<uint8_t>(value >> (8U * i));
	};
	std::memcpy(&image[0], "RIFF", 4); put(4, 36U + data_bytes, 4);
	std::memcpy(&image[8], "WAVEfmt ", 8); put(16, 16U, 4); put(20, 1U, 2); put(22, 1U, 2);
	put(24, 22050U, 4); put(28, 44100U, 4); put(32, 2U, 2); put(34, 16U, 2);
	std::memcpy(&image[36], "data", 4); put(40, data_bytes, 4);
	for (uint32_t index = 0; index < frames; ++index) put(44U + index * 2U, (index * 2654435761U) >> 16U, 2);
	return image;
}

std::vector<int16_t> Play(bool hold_at_start, bool hold_later)
{
	static const std::vector<uint8_t> image = Wave(20000U);
	HSAMPLE sample = AIL_allocate_sample_handle(nullptr);
	CHECK(sample != nullptr);
	AIL_init_sample(sample);
	CHECK(AIL_set_named_sample_file(sample, nullptr, image.data(), static_cast<S32>(image.size()), 0) != 0);
	if (hold_at_start) Renegade_Miles_Hold_Output(true);
	AIL_start_sample(sample);
	std::vector<int16_t> heard, block(kOutputFrames * 2U);
	for (unsigned index = 0; index < 12U; ++index) {
		if (hold_later && index == 6U) Renegade_Miles_Hold_Output(true);
		const bool held = (hold_at_start && index < 4U) || (hold_later && index >= 6U && index < 9U);
		if (!held) Renegade_Miles_Hold_Output(false);
		std::fill(block.begin(), block.end(), int16_t(77));
		CHECK(Renegade_Miles_Mix_For_Test(block.data(), kOutputFrames));
		if (held) {
			for (int16_t value : block) CHECK(value == 0);
		} else heard.insert(heard.end(), block.begin(), block.end());
	}
	AIL_release_sample_handle(sample);
	return heard;
}

} // namespace

int main()
{
	AIL_startup();
	const std::vector<int16_t> plain = Play(false, false);
	const std::vector<int16_t> start = Play(true, false);
	const std::vector<int16_t> later = Play(false, true);
	CHECK(start.size() == 8U * kOutputFrames * 2U && later.size() == 9U * kOutputFrames * 2U);
	CHECK(std::equal(start.begin(), start.end(), plain.begin()));
	CHECK(std::equal(later.begin(), later.end(), plain.begin()));
	bool sounds = false;
	for (int16_t value : start) sounds = sounds || value != 0;
	CHECK(sounds);
	std::puts("first frames hold PASS");
	return 0;
}
