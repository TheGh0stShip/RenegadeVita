#include "mss.h"
#include "renegade_miles_runtime_stats.h"
#include "renegade_miles_test.h"
#include "renegade_wave_decoder.h"

#include <algorithm>
#include <cstring>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace {

void Write_U16(std::vector<uint8_t> &data, uint16_t value)
{
	data.push_back(static_cast<uint8_t>(value));
	data.push_back(static_cast<uint8_t>(value >> 8U));
}

void Write_U32(std::vector<uint8_t> &data, uint32_t value)
{
	data.push_back(static_cast<uint8_t>(value));
	data.push_back(static_cast<uint8_t>(value >> 8U));
	data.push_back(static_cast<uint8_t>(value >> 16U));
	data.push_back(static_cast<uint8_t>(value >> 24U));
}

void FourCC(std::vector<uint8_t> &data, const char text[5])
{
	for (int index = 0; index < 4; ++index) data.push_back(text[index]);
}

std::vector<uint8_t> Wave(uint16_t encoding, uint16_t channels,
	uint32_t rate, uint16_t block_align, uint16_t bits,
	const std::vector<uint8_t> &extension, const std::vector<uint8_t> &samples,
	uint32_t fact_frames = 0U)
{
	std::vector<uint8_t> result;
	FourCC(result, "RIFF");
	Write_U32(result, 0);
	FourCC(result, "WAVE");
	FourCC(result, "fmt ");
	Write_U32(result, static_cast<uint32_t>(16U + extension.size()));
	Write_U16(result, encoding);
	Write_U16(result, channels);
	Write_U32(result, rate);
	Write_U32(result, rate * block_align);
	Write_U16(result, block_align);
	Write_U16(result, bits);
	result.insert(result.end(), extension.begin(), extension.end());
	if (fact_frames != 0U) {
		FourCC(result, "fact");
		Write_U32(result, 4U);
		Write_U32(result, fact_frames);
	}
	FourCC(result, "data");
	Write_U32(result, static_cast<uint32_t>(samples.size()));
	result.insert(result.end(), samples.begin(), samples.end());
	if ((samples.size() & 1U) != 0U) result.push_back(0);
	const uint32_t riff_bytes = static_cast<uint32_t>(result.size() - 8U);
	result[4] = static_cast<uint8_t>(riff_bytes);
	result[5] = static_cast<uint8_t>(riff_bytes >> 8U);
	result[6] = static_cast<uint8_t>(riff_bytes >> 16U);
	result[7] = static_cast<uint8_t>(riff_bytes >> 24U);
	return result;
}

bool Require(bool condition, const char *message)
{
	if (!condition) std::fprintf(stderr, "audio provider test: %s\n", message);
	return condition;
}

std::vector<uint8_t> g_stream_fixture;
size_t g_stream_position = 0;
bool g_stream_open = false;

U32 AILCALLBACK Stream_Open(const char *name, AIL_FILE_HANDLE *handle)
{
	if (handle == nullptr || name == nullptr ||
		std::strcmp(name, "logan_test.wav") != 0) return 0U;
	g_stream_position = 0;
	g_stream_open = true;
	*handle = reinterpret_cast<AIL_FILE_HANDLE>(&g_stream_fixture);
	return 1U;
}

void AILCALLBACK Stream_Close(AIL_FILE_HANDLE handle)
{
	if (handle == reinterpret_cast<AIL_FILE_HANDLE>(&g_stream_fixture)) g_stream_open = false;
}

S32 AILCALLBACK Stream_Seek(AIL_FILE_HANDLE handle, S32 offset, U32 type)
{
	if (handle != reinterpret_cast<AIL_FILE_HANDLE>(&g_stream_fixture) || !g_stream_open) return -1;
	size_t next = g_stream_position;
	if (type == AIL_FILE_SEEK_BEGIN) {
		if (offset < 0) return -1;
		next = static_cast<size_t>(offset);
	} else if (type == AIL_FILE_SEEK_CURRENT) {
		const S32 current = static_cast<S32>(g_stream_position);
		if (offset < 0 && current < -offset) return -1;
		next = static_cast<size_t>(current + offset);
	} else if (type == AIL_FILE_SEEK_END) {
		const S32 end = static_cast<S32>(g_stream_fixture.size());
		if (offset < 0 && end < -offset) return -1;
		next = static_cast<size_t>(end + offset);
	} else {
		return -1;
	}
	if (next > g_stream_fixture.size()) return -1;
	g_stream_position = next;
	return static_cast<S32>(g_stream_position);
}

U32 AILCALLBACK Stream_Read(AIL_FILE_HANDLE handle, void *buffer, U32 bytes)
{
	if (handle != reinterpret_cast<AIL_FILE_HANDLE>(&g_stream_fixture) || !g_stream_open || buffer == nullptr) return 0U;
	const size_t available = g_stream_fixture.size() - g_stream_position;
	const size_t count = std::min<size_t>(available, bytes);
	std::memcpy(buffer, g_stream_fixture.data() + g_stream_position, count);
	g_stream_position += count;
	return static_cast<U32>(count);
}

} // namespace

int main()
{
	using RenegadeVitaAudio::DecodedWave;
	bool passed = true;

	std::vector<uint8_t> pcm_samples;
	for (int16_t sample : { int16_t(1000), int16_t(-1000), int16_t(2000), int16_t(-2000) }) {
		Write_U16(pcm_samples, static_cast<uint16_t>(sample));
	}
	const std::vector<uint8_t> pcm = Wave(1, 1, 48000, 2, 16, {}, pcm_samples);
	DecodedWave decoded;
	passed &= Require(RenegadeVitaAudio::Decode_Wave(
		pcm.data(), pcm.size(), &decoded), "PCM decode failed");
	passed &= Require(decoded.channels == 1 && decoded.sample_rate == 48000 &&
		decoded.samples == std::vector<int16_t>({ 1000, -1000, 2000, -2000 }),
		"PCM decode values differ");
	AILSOUNDINFO pcm_info = {};
	passed &= Require(AIL_WAV_info_bounded(pcm.data(), pcm.size(), &pcm_info) != 0 &&
		pcm_info.samples == 4 && pcm_info.rate == 48000,
		"PCM WAVE frame count differs");
	const std::vector<uint8_t> pcm_fact = Wave(1, 1, 48000, 2, 16, {},
		pcm_samples, 3);
	passed &= Require(RenegadeVitaAudio::Decode_Wave(
		pcm_fact.data(), pcm_fact.size(), &decoded),
		"PCM fact-count decode failed");
	passed &= Require(decoded.Frame_Count() == 3 &&
		decoded.fact_sample_frames == 3 &&
		decoded.estimated_sample_frames == 4 &&
		decoded.untrimmed_sample_frames == 4 &&
		decoded.trimmed_sample_frames == 1,
		"PCM fact-count metadata differs");

	const std::vector<uint8_t> pcm8 = Wave(1, 2, 22050, 2, 8, {},
		{ 128, 255, 0, 128 });
	passed &= Require(RenegadeVitaAudio::Decode_Wave(
		pcm8.data(), pcm8.size(), &decoded), "8-bit stereo PCM decode failed");
	passed &= Require(decoded.samples ==
		std::vector<int16_t>({ 0, 32512, -32768, 0 }),
		"8-bit stereo PCM values differ");

	std::vector<uint8_t> ima_extension;
	Write_U16(ima_extension, 2);
	Write_U16(ima_extension, 9);
	const std::vector<uint8_t> ima = Wave(0x11, 1, 8000, 8, 4,
		ima_extension, { 0, 0, 0, 0, 0, 0, 0, 0 });
	passed &= Require(RenegadeVitaAudio::Decode_Wave(
		ima.data(), ima.size(), &decoded), "IMA ADPCM decode failed");
	passed &= Require(decoded.Frame_Count() == 9 && decoded.samples.front() == 0 &&
		decoded.samples.back() == 0, "IMA ADPCM frame contract differs");
	AILSOUNDINFO ima_info = {};
	passed &= Require(AIL_WAV_info_bounded(ima.data(), ima.size(), &ima_info) != 0 &&
		ima_info.samples == 9 && ima_info.rate == 8000,
		"IMA ADPCM WAVE frame count differs");
	const std::vector<uint8_t> ima_fact = Wave(0x11, 1, 8000, 8, 4,
		ima_extension, { 0, 0, 0, 0, 0, 0, 0, 0 }, 5);
	passed &= Require(RenegadeVitaAudio::Decode_Wave(
		ima_fact.data(), ima_fact.size(), &decoded),
		"IMA ADPCM fact-count decode failed");
	passed &= Require(decoded.Frame_Count() == 5,
		"IMA ADPCM fact-count trim differs");
	AILSOUNDINFO ima_fact_info = {};
	passed &= Require(AIL_WAV_info_bounded(
		ima_fact.data(), ima_fact.size(), &ima_fact_info) != 0 &&
		ima_fact_info.samples == 5 && ima_fact_info.rate == 8000,
		"IMA ADPCM fact-count WAVE metadata differs");
	for (size_t tail = 0; tail <= 3; ++tail) {
		std::vector<uint8_t> samples = {0, 0, 0, 0, 17, 17, 17, 17};
		if (tail != 0) samples.push_back(0x34);
		if (tail > 1) samples.push_back(0x12);
		if (tail > 2) samples.push_back(0);
		std::vector<uint8_t> image = Wave(0x11, 1, 8000, 8, 4, ima_extension, samples, 15);
		if (tail == 1) image.back() = 0x12; // Physical RIFF pad participates in predictor.
		passed &= Require(RenegadeVitaAudio::Decode_Wave(image.data(), image.size(), &decoded),
			"mono IMA final predictor/fact padding decode failed");
		std::vector<int16_t> expected = {0, 1, 2, 3, 4, 5, 6, 7, 8};
		if (tail != 0) expected.push_back(0x1234);
		expected.resize(15, 0);
		passed &= Require(decoded.samples == expected &&
			decoded.untrimmed_sample_frames == (tail == 0 ? 9U : 10U),
			"mono IMA final predictor or zero padding differs");
		if (tail == 1) {
			image.pop_back();
			passed &= Require(!RenegadeVitaAudio::Decode_Wave(image.data(), image.size(), &decoded),
				"mono IMA predictor read beyond missing RIFF pad");
		}
	}
	const auto standalone_ima_tail = Wave(0x11, 1, 8000, 8, 4, ima_extension, {1, 2, 0}, 15);
	passed &= Require(!RenegadeVitaAudio::Decode_Wave(standalone_ima_tail.data(), standalone_ima_tail.size(), &decoded),
		"mono IMA admitted an unverified standalone partial block");
	const auto huge_ima_fact = Wave(0x11, 1, 8000, 8, 4, ima_extension,
		{0, 0, 0, 0, 17, 17, 17, 17}, UINT32_MAX);
	passed &= Require(!RenegadeVitaAudio::Decode_Wave(huge_ima_fact.data(), huge_ima_fact.size(), &decoded),
		"mono IMA fact count bypassed decoded sample ceiling");

	const std::vector<uint8_t> ima_stereo = Wave(0x11, 2, 8000, 16, 4,
		ima_extension, {
			0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0
		});
	passed &= Require(RenegadeVitaAudio::Decode_Wave(
		ima_stereo.data(), ima_stereo.size(), &decoded),
		"stereo IMA ADPCM decode failed");
	passed &= Require(decoded.channels == 2 && decoded.Frame_Count() == 9 &&
		decoded.samples == std::vector<int16_t>(18, 0),
		"stereo IMA ADPCM frame contract differs");
	std::vector<uint8_t> short_stereo_samples(16, 0);
	short_stereo_samples.insert(short_stereo_samples.end(), {1, 2, 0});
	const auto short_stereo = Wave(0x11, 2, 8000, 16, 4, ima_extension, short_stereo_samples, 15);
	passed &= Require(!RenegadeVitaAudio::Decode_Wave(short_stereo.data(), short_stereo.size(), &decoded),
		"unverified stereo partial block was admitted");
	const auto no_fact_tail = Wave(0x11, 1, 8000, 8, 4, ima_extension,
		{0, 0, 0, 0, 17, 17, 17, 17, 1, 2, 0});
	passed &= Require(!RenegadeVitaAudio::Decode_Wave(no_fact_tail.data(), no_fact_tail.size(), &decoded),
		"partial mono block without a fact count was admitted");

	std::vector<uint8_t> ms_extension;
	Write_U16(ms_extension, 8);
	Write_U16(ms_extension, 4);
	Write_U16(ms_extension, 1);
	Write_U16(ms_extension, 256);
	Write_U16(ms_extension, 0);
	const std::vector<uint8_t> ms = Wave(2, 1, 8000, 8, 4, ms_extension,
		{ 0, 16, 0, 0xe8, 3, 0xf4, 1, 0 });
	passed &= Require(RenegadeVitaAudio::Decode_Wave(
		ms.data(), ms.size(), &decoded), "Microsoft ADPCM decode failed");
	passed &= Require(decoded.samples == std::vector<int16_t>({ 500, 1000, 1000, 1000 }),
		"Microsoft ADPCM values differ");
	AILSOUNDINFO ms_info = {};
	passed &= Require(AIL_WAV_info_bounded(ms.data(), ms.size(), &ms_info) != 0 &&
		ms_info.samples == 4 && ms_info.rate == 8000,
		"Microsoft ADPCM WAVE frame count differs");
	const std::vector<uint8_t> ms_fact = Wave(2, 1, 8000, 8, 4, ms_extension,
		{ 0, 16, 0, 0xe8, 3, 0xf4, 1, 0 }, 3);
	passed &= Require(RenegadeVitaAudio::Decode_Wave(
		ms_fact.data(), ms_fact.size(), &decoded),
		"Microsoft ADPCM fact-count decode failed");
	passed &= Require(decoded.Frame_Count() == 3,
		"Microsoft ADPCM fact-count trim differs");
	AILSOUNDINFO ms_fact_info = {};
	passed &= Require(AIL_WAV_info_bounded(
		ms_fact.data(), ms_fact.size(), &ms_fact_info) != 0 &&
		ms_fact_info.samples == 3 && ms_fact_info.rate == 8000,
		"Microsoft ADPCM fact-count WAVE metadata differs");

	std::vector<uint8_t> ms_stereo_extension;
	Write_U16(ms_stereo_extension, 8);
	Write_U16(ms_stereo_extension, 4);
	Write_U16(ms_stereo_extension, 1);
	Write_U16(ms_stereo_extension, 256);
	Write_U16(ms_stereo_extension, 0);
	const std::vector<uint8_t> ms_stereo = Wave(2, 2, 8000, 16, 4,
		ms_stereo_extension, {
			0, 0, 16, 0, 16, 0,
			0xe8, 3, 0x18, 0xfc, 0xf4, 1, 0x0c, 0xfe,
			0, 0
		});
	passed &= Require(RenegadeVitaAudio::Decode_Wave(
		ms_stereo.data(), ms_stereo.size(), &decoded),
		"stereo Microsoft ADPCM decode failed");
	passed &= Require(decoded.channels == 2 && decoded.Frame_Count() == 4,
		"stereo Microsoft ADPCM frame contract differs");

	std::vector<uint8_t> large_pcm_samples(10000, 128);
	const std::vector<uint8_t> large_pcm = Wave(1, 1, 8000, 1, 8, {},
		large_pcm_samples);
	AILSOUNDINFO bounded_info = {};
	passed &= Require(AIL_WAV_info_bounded(large_pcm.data(), 64, &bounded_info) != 0 &&
		bounded_info.data_len == large_pcm_samples.size() &&
		bounded_info.samples == large_pcm_samples.size(),
		"bounded WAVE header inspection failed");
	passed &= Require(!RenegadeVitaAudio::Decode_Wave(
		large_pcm.data(), 64, &decoded),
		"strict WAVE decode accepted a truncated payload");
	std::vector<uint8_t> trailing_pcm = pcm;
	const uint8_t invalid_trailer[] = {'j', 'u', 'n', 'k', 255, 255, 255, 255};
	trailing_pcm.insert(trailing_pcm.end(), invalid_trailer, invalid_trailer + sizeof(invalid_trailer));
	const uint32_t trailing_riff_bytes = static_cast<uint32_t>(trailing_pcm.size() - 8U);
	for (size_t index = 0; index < 4; ++index) trailing_pcm[4U + index] =
		static_cast<uint8_t>(trailing_riff_bytes >> (index * 8U));
	passed &= Require(AIL_WAV_info_bounded(trailing_pcm.data(), trailing_pcm.size(), &bounded_info) != 0 &&
		bounded_info.data_len == pcm_samples.size(),
		"bounded duration inspection rejected intact audio before malformed trailing content");

	AIL_startup();
	Renegade_Miles_Reset_Runtime_Stats();
	WAVEFORMAT format = { WAVE_FORMAT_PCM, 2, 48000, 192000, 4 };
	HDIGDRIVER driver = nullptr;
	passed &= Require(AIL_waveOutOpen(&driver, nullptr, 0, &format) == AIL_NO_ERROR,
		"manual output driver open failed");
	HSAMPLE sample = AIL_allocate_sample_handle(driver);
	passed &= Require(sample != nullptr, "sample allocation failed");
	AIL_init_sample(sample);
	static_assert(sizeof(AIL_USER_DATA) == sizeof(void *), "audio association must preserve pointers");
	const AIL_USER_DATA association = reinterpret_cast<AIL_USER_DATA>(&driver);
	AIL_set_sample_user_data(sample, 0, association);
	passed &= Require(AIL_sample_user_data(sample, 0) == association,
		"2D audio object pointer truncated");
	AIL_set_3D_object_user_data(sample, 1, association);
	passed &= Require(AIL_3D_object_user_data(sample, 1) == association,
		"3D audio object pointer truncated");
	passed &= Require(AIL_set_named_sample_file(sample, nullptr, pcm.data(),
		static_cast<uint32_t>(pcm.size()), 0) != 0, "provider PCM load failed");
	AIL_set_sample_pan(sample, 0);
	AIL_set_sample_volume(sample, 127);
	AIL_set_sample_loop_count(sample, 1);
	AIL_start_sample(sample);
	int16_t mixed[8] = {};
	passed &= Require(Renegade_Miles_Mix_For_Test(mixed, 4), "manual mix failed");
	passed &= Require(mixed[0] == 1000 && mixed[1] == 0 && mixed[2] == -1000 &&
		mixed[3] == 0 && mixed[4] == 2000 && mixed[5] == 0 &&
		mixed[6] == -2000 && mixed[7] == 0,
		"provider volume/pan mix differs");
	AIL_start_sample(sample);
	int16_t restarted[2] = {};
	passed &= Require(Renegade_Miles_Mix_For_Test(restarted, 1) &&
		restarted[0] == 1000 && restarted[1] == 0,
		"provider exhausted sample restart did not rewind");
	AIL_release_sample_handle(sample);
	H3DSAMPLE sample3d = AIL_allocate_3D_sample_handle(1);
	passed &= Require(sample3d != nullptr &&
		AIL_set_3D_sample_file(sample3d, ima.data()) != 0,
		"provider 3D ADPCM load failed");
	passed &= Require(AIL_3D_sample_length(sample3d) == 8,
		"3D provider exposed decoded rather than encoded byte length");
	AIL_set_3D_sample_offset(sample3d, 4);
	passed &= Require(AIL_3D_sample_offset(sample3d) == 4,
		"3D provider encoded-byte seek contract differs");
	AIL_release_3D_sample_handle(sample3d);
	sample3d = AIL_allocate_3D_sample_handle(1);
	passed &= Require(sample3d != nullptr &&
		AIL_set_3D_sample_file(sample3d, pcm.data()) != 0,
		"provider 3D PCM load failed");
	AIL_set_3D_sample_volume(sample3d, 127);
	AIL_set_3D_sample_distances(sample3d, 10.0F, 2.0F);
	AIL_set_3D_position(sample3d, 0.0F, 4.0F, 0.0F);
	AIL_start_3D_sample(sample3d);
	int16_t spatial[2] = {};
	passed &= Require(Renegade_Miles_Mix_For_Test(spatial, 1) &&
		spatial[0] == 500 && spatial[1] == 500,
		"3D provider inverse-distance rolloff differs");
	AIL_end_3D_sample(sample3d);
	AIL_set_3D_position(sample3d, 0.0F, 20.0F, 0.0F);
	AIL_start_3D_sample(sample3d);
	spatial[0] = spatial[1] = 1;
	passed &= Require(Renegade_Miles_Mix_For_Test(spatial, 1) &&
		spatial[0] == 200 && spatial[1] == 200,
		"3D provider beyond-maximum hold differs");
	AIL_release_3D_sample_handle(sample3d);
	g_stream_fixture = pcm_fact;
	AIL_set_file_callbacks(Stream_Open, Stream_Close, Stream_Seek, Stream_Read);
	HSTREAM stream = AIL_open_stream(driver, "logan_test.wav", 0);
	passed &= Require(stream != nullptr, "provider stream open failed");
	AIL_set_stream_loop_count(stream, 2);
	passed &= Require(AIL_stream_loop_count(stream) == 2,
		"provider stream loop-count query differs");
	AIL_set_stream_loop_count(stream, 1);
	AIL_set_stream_volume(stream, 127);
	AIL_set_stream_pan(stream, 64);
	AIL_start_stream(stream);
	int16_t streamed[8] = {};
	passed &= Require(Renegade_Miles_Mix_For_Test(streamed, 4),
		"manual stream mix failed");
	passed &= Require(streamed[0] == 1000 && streamed[1] == 1000 &&
		streamed[2] == -1000 && streamed[3] == -1000 &&
		streamed[4] == 2000 && streamed[5] == 2000 && streamed[6] == 0 &&
		streamed[7] == 0,
		"provider stream mix differs");
	passed &= Require(AIL_stream_loop_count(stream) == 0,
		"provider exhausted stream loop count stayed nonzero");
	AIL_close_stream(stream);

	std::vector<uint8_t> long_pcm_samples;
	for (int frame = 0; frame < 960; ++frame) {
		Write_U16(long_pcm_samples,
			static_cast<uint16_t>(int16_t(1000 + (frame % 32) * 32)));
	}
	const std::vector<uint8_t> long_pcm = Wave(1, 1, 48000, 2, 16, {},
		long_pcm_samples);
	g_stream_fixture = long_pcm;
	stream = AIL_open_stream(driver, "logan_test.wav", 0);
	passed &= Require(stream != nullptr, "provider long stream open failed");
	AIL_set_stream_loop_count(stream, 1);
	AIL_set_stream_volume(stream, 127);
	AIL_set_stream_pan(stream, 64);
	AIL_start_stream(stream);
	int16_t long_streamed[480] = {};
	passed &= Require(Renegade_Miles_Mix_For_Test(long_streamed, 240),
		"manual long stream mix failed");
	S32 stream_length = 0;
	S32 stream_position = 0;
	AIL_stream_ms_position(stream, &stream_length, &stream_position);
	passed &= Require(stream_length == 20 && stream_position == 5,
		"provider long stream position after mix differs");
	RenegadeMilesRuntimeStats active_stats = {};
	Renegade_Miles_Get_Runtime_Stats(&active_stats);
	passed &= Require(active_stats.active_streams == 1 &&
		active_stats.active_stream_position_ms == 5 &&
		active_stats.active_stream_length_ms == 20 &&
		active_stats.active_stream_cursor_frame == 240 &&
		active_stats.active_stream_total_frames == 960 &&
		active_stats.active_stream_loop_count == 1 &&
		active_stats.active_stream_volume == 127 &&
		active_stats.active_stream_pan == 64 &&
		active_stats.last_stream_mix_active == 1 &&
		active_stats.last_stream_mix_frames == 240 &&
		active_stats.last_stream_mix_nonzero == 1 &&
		active_stats.last_stream_mix_peak_abs >= 1000,
		"provider active stream telemetry differs");
	AIL_pause_stream(stream, 1);
	int16_t paused_streamed[32] = {};
	std::fill(std::begin(paused_streamed), std::end(paused_streamed), 123);
	passed &= Require(Renegade_Miles_Mix_For_Test(paused_streamed, 16) &&
		std::all_of(std::begin(paused_streamed), std::end(paused_streamed),
			[](int16_t value) { return value == 0; }),
		"provider paused stream still mixed audio");
	AIL_stream_ms_position(stream, &stream_length, &stream_position);
	passed &= Require(stream_length == 20 && stream_position == 5,
		"provider paused stream position advanced");
	RenegadeMilesRuntimeStats paused_stats = {};
	Renegade_Miles_Get_Runtime_Stats(&paused_stats);
	passed &= Require(paused_stats.last_stream_mix_active == 0 &&
		paused_stats.last_stream_mix_frames == 0 &&
		paused_stats.last_stream_mix_nonzero == 0 &&
		paused_stats.last_stream_mix_peak_abs == 0,
		"provider paused stream mix telemetry differs");
	AIL_pause_stream(stream, 0);
	passed &= Require(Renegade_Miles_Mix_For_Test(long_streamed, 240),
		"manual resumed stream mix failed");
	AIL_stream_ms_position(stream, &stream_length, &stream_position);
	passed &= Require(stream_length == 20 && stream_position == 10,
		"provider resumed stream position differs");
	AIL_close_stream(stream);

	g_stream_fixture = pcm;
	stream = AIL_open_stream(driver, "logan_test.wav", 0);
	passed &= Require(stream != nullptr, "provider finite-loop stream open failed");
	AIL_set_stream_loop_count(stream, 2);
	passed &= Require(AIL_stream_loop_count(stream) == 2,
		"provider finite-loop query before start differs");
	AIL_set_stream_volume(stream, 127);
	AIL_set_stream_pan(stream, 64);
	AIL_start_stream(stream);
	int16_t looped_streamed[18] = {};
	passed &= Require(Renegade_Miles_Mix_For_Test(looped_streamed, 9),
		"manual finite-loop stream mix failed");
	passed &= Require(looped_streamed[0] == 1000 &&
		looped_streamed[8] == 1000 && looped_streamed[16] == 0 &&
		AIL_stream_loop_count(stream) == 0,
		"provider finite-loop exhaustion differs");
	AIL_close_stream(stream);
	RenegadeMilesRuntimeStats stats = {};
	Renegade_Miles_Get_Runtime_Stats(&stats);
	passed &= Require(stats.output_start_attempts == 1 &&
		stats.output_start_successes == 1 && stats.output_start_failures == 0 &&
		stats.output_stream_buffers_written == 0 &&
		stats.last_output_stream_active == 0,
		"provider output stats differ");
	passed &= Require(stats.sample_file_load_attempts == 1 &&
		stats.sample_file_load_successes == 1 &&
		stats.sample_3d_file_load_attempts == 2 &&
		stats.sample_3d_file_load_successes == 2,
		"provider decode stats differ");
	passed &= Require(stats.stream_open_attempts == 3 &&
		stats.stream_open_successes == 3 &&
		stats.stream_start_attempts == 3 &&
		stats.stream_start_successes == 3 &&
		stats.stream_bytes_read == pcm_fact.size() + long_pcm.size() + pcm.size() &&
		stats.stream_decoded_frames == 967 &&
		stats.stream_mixed_buffers == 4 &&
		stats.stream_mixed_frames == 493 &&
		stats.stream_mixed_nonzero_buffers == 4 &&
		stats.stream_mixed_peak_abs >= 1000 &&
		stats.last_stream_mix_active == 1 &&
		stats.last_stream_mix_frames == 9 &&
		stats.last_stream_mix_nonzero == 1 &&
		stats.last_stream_mix_peak_abs >= 1000 &&
		stats.last_stream_frames == 4 &&
		stats.last_stream_fact_frames == 0 &&
		stats.last_stream_estimated_frames == 4 &&
		stats.last_stream_untrimmed_frames == 4 &&
		stats.last_stream_trimmed_frames == 0 &&
		std::strcmp(stats.last_stream_name, "logan_test.wav") == 0,
		"provider stream stats differ");
	passed &= Require(stats.sample_start_attempts == 7 &&
		stats.sample_start_successes == 7 &&
		stats.mixed_buffers == 9 &&
		stats.mixed_nonzero_buffers == 8 &&
		stats.mixed_peak_abs >= 1000 &&
		stats.active_streams == 0 &&
		stats.active_stream_position_ms == 0 &&
		stats.active_stream_loop_count == 0,
		"provider start stats differ");
	// Exact-size malformed allocations exercise the bounded API under ASan.
	sample3d = AIL_allocate_3D_sample_handle(1);
	passed &= Require(sample3d != nullptr &&
		AIL_set_3D_sample_file_bounded(sample3d, pcm.data(), pcm.size()) != 0,
		"bounded 3D PCM load failed");
	std::vector<uint8_t> oversized_riff = pcm;
	for (size_t index = 4; index < 8; ++index) oversized_riff[index] = 0xff;
	passed &= Require(AIL_set_3D_sample_file_bounded(sample3d,
		oversized_riff.data(), oversized_riff.size()) != 0,
		"bounded 3D rejected intact audio with an oversized declared RIFF");
	passed &= Require(AIL_set_3D_sample_file_bounded(sample3d,
		oversized_riff.data(), oversized_riff.size() - 1U) == 0,
		"bounded 3D accepted a truncated audio payload");
	const uint8_t short_header[4] = {'R', 'I', 'F', 'F'};
	passed &= Require(AIL_set_3D_sample_file_bounded(sample3d,
		short_header, sizeof(short_header)) == 0,
		"bounded 3D accepted an undersized header");
	AIL_release_3D_sample_handle(sample3d);
	// Continuous effects must stop immediately and must not contaminate a
	// subsequently allocated voice after a level/save transition.
	sample3d = AIL_allocate_3D_sample_handle(1);
	passed &= Require(sample3d != nullptr && AIL_set_3D_sample_file(sample3d, pcm.data()) != 0,
		"continuous 3D fixture load failed");
	AIL_set_3D_sample_volume(sample3d, 127);
	AIL_set_3D_position(sample3d, 0.0F, 0.0F, 0.0F);
	AIL_set_3D_sample_loop_count(sample3d, 0);
	AIL_start_3D_sample(sample3d);
	int16_t continuous[32] = {};
	passed &= Require(Renegade_Miles_Mix_For_Test(continuous, 16) && continuous[24] != 0,
		"infinite 3D sound did not continue across loop boundaries");
	AIL_stop_3D_sample(sample3d);
	const U32 stopped_offset = AIL_3D_sample_offset(sample3d);
	passed &= Require(Renegade_Miles_Mix_For_Test(continuous, 16) &&
		std::all_of(std::begin(continuous), std::end(continuous), [](int16_t v) { return v == 0; }) &&
		AIL_3D_sample_offset(sample3d) == stopped_offset,
		"stopped infinite 3D sound remained audible or advanced");
	AIL_resume_3D_sample(sample3d);
	passed &= Require(Renegade_Miles_Mix_For_Test(continuous, 1) && continuous[0] != 0,
		"paused infinite 3D sound did not resume");
	AIL_end_3D_sample(sample3d);
	passed &= Require(Renegade_Miles_Mix_For_Test(continuous, 16) &&
		std::all_of(std::begin(continuous), std::end(continuous), [](int16_t v) { return v == 0; }) &&
		AIL_3D_sample_offset(sample3d) == 0,
		"ended infinite 3D sound remained audible or failed to rewind");
	// The synthetic mono sample starts at 1000. Miles uses X right, Y up,
	// Z forward. Match WWAudio's azimuth, independently of radial rolloff.
	auto direction = [&](float x, float y, float z, float radius, int pan, int left, int right) {
		AIL_end_3D_sample(sample3d);
		AIL_set_3D_position(sample3d, x, y, z);
		AIL_set_3D_sample_distances(sample3d, radius, 2.0F);
		AIL_start_3D_sample(sample3d);
		return AIL_sample_pan(sample3d) == pan && Renegade_Miles_Mix_For_Test(spatial, 1)
			&& spatial[0] == left && spatial[1] == right;
	};
	passed &= Require(direction(1,0,0,40,127,0,1000) && direction(-1,0,0,40,0,1000,0)
		&& direction(0,0,1,40,64,1000,1000) && direction(0,0,-1,40,64,1000,1000)
		&& direction(0,0,0,40,64,1000,1000) && direction(-0.0F,-4,0,40,64,500,500)
		&& direction(0.00001F,4,-0.00001F,40,64,500,500)
		&& direction(-0.00001F,4,0.00001F,40,64,500,500)
		&& direction(3,0,4,40,102,158,400) && direction(3,0,-4,80,102,158,400)
		&& direction(-3,4,0,80,0,400,0) && direction(6,0,8,80,102,79,200),
		"3D position must separate direction from distance");
	AIL_release_3D_sample_handle(sample3d);
	sample3d = AIL_allocate_3D_sample_handle(1);
	passed &= Require(sample3d != nullptr && AIL_set_3D_sample_file(sample3d, pcm.data()) != 0 &&
		AIL_3D_sample_loop_count(sample3d) == 1,
		"new 3D voice inherited the released infinite loop");
	AIL_set_3D_sample_volume(sample3d, 127);
	AIL_start_3D_sample(sample3d);
	passed &= Require(Renegade_Miles_Mix_For_Test(continuous, 16) && continuous[0] != 0 &&
		std::all_of(std::begin(continuous) + 8, std::end(continuous), [](int16_t v) { return v == 0; }),
		"reallocated one-shot voice repeated unexpectedly");
	AIL_release_3D_sample_handle(sample3d);
	passed &= Require(Renegade_Miles_Mix_For_Test(continuous, 16) &&
		std::all_of(std::begin(continuous), std::end(continuous), [](int16_t v) { return v == 0; }),
		"released 3D voice remained audible");
	AIL_waveOutClose(driver);
	AIL_shutdown();

	// Valid empty PCM is admitted without activating a voice. Replacing a
	// playing sample must also discard its previous audible payload.
	const auto empty_pcm = Wave(1, 1, 22050, 2, 16, {}, {});
	for (uint16_t channels : {uint16_t(1), uint16_t(2)}) {
		for (uint16_t bits : {uint16_t(8), uint16_t(16)}) {
			const auto empty = Wave(1, channels, 22050, channels * bits / 8, bits, {}, {});
			passed &= Require(RenegadeVitaAudio::Decode_Wave(empty.data(), empty.size(), &decoded) &&
				decoded.channels == channels && decoded.sample_rate == 22050 && decoded.Frame_Count() == 0,
				"empty PCM metadata or admission differs");
		}
	}
	const auto invalid_empty = Wave(1, 1, 0, 2, 16, {}, {});
	const auto empty_ima = Wave(17, 1, 22050, 8, 4, ima_extension, {});
	passed &= Require(!RenegadeVitaAudio::Decode_Wave(invalid_empty.data(), invalid_empty.size(), &decoded) &&
		!RenegadeVitaAudio::Decode_Wave(empty_ima.data(), empty_ima.size(), &decoded),
		"empty admission relaxed invalid PCM or compressed audio");
	AIL_startup();
	HSAMPLE empty_sample = AIL_allocate_sample_handle(nullptr);
	passed &= Require(empty_sample != nullptr &&
		AIL_set_named_sample_file(empty_sample, nullptr, pcm.data(), pcm.size(), 0) != 0,
		"empty replacement fixture setup failed");
	AIL_set_sample_loop_count(empty_sample, 0);
	AIL_start_sample(empty_sample);
	RenegadeMilesRuntimeStats empty_stats{};
	Renegade_Miles_Get_Runtime_Stats(&empty_stats);
	passed &= Require(empty_stats.active_samples == 1, "replacement fixture was not active");
	passed &= Require(AIL_set_named_sample_file(empty_sample, nullptr, empty_pcm.data(), empty_pcm.size(), 0) != 0,
		"empty PCM sample replacement failed");
	AIL_start_sample(empty_sample);
	AIL_resume_sample(empty_sample);
	Renegade_Miles_Get_Runtime_Stats(&empty_stats);
	passed &= Require(empty_stats.active_samples == 0, "empty replacement retained an active voice");
	AIL_release_sample_handle(empty_sample);
	H3DSAMPLE empty_spatial = AIL_allocate_3D_sample_handle(1);
	passed &= Require(empty_spatial != nullptr &&
		AIL_set_3D_sample_file_bounded(empty_spatial, empty_pcm.data(), empty_pcm.size()) != 0 &&
		AIL_3D_sample_length(empty_spatial) == 0, "empty 3D PCM admission or duration differs");
	AIL_set_3D_sample_loop_count(empty_spatial, 0);
	AIL_start_3D_sample(empty_spatial);
	AIL_resume_3D_sample(empty_spatial);
	Renegade_Miles_Get_Runtime_Stats(&empty_stats);
	std::fill(std::begin(continuous), std::end(continuous), 1234);
	passed &= Require(empty_stats.active_samples == 0 &&
		Renegade_Miles_Mix_For_Test(continuous, 16) &&
		std::all_of(std::begin(continuous), std::end(continuous), [](int16_t v) { return v == 0; }),
		"empty looping PCM activated or mixed stale audio");
	AIL_release_3D_sample_handle(empty_spatial);
	AIL_shutdown();

	// Loading-screen PCM prewarm: the first in-game load of a prewarmed image
	// is a cache hit that publishes exactly the PCM a cold decode produces.
	{
		std::vector<uint8_t> warm_samples;
		for (int index = 0; index < 64; ++index)
			Write_U16(warm_samples, static_cast<uint16_t>(index * 977 - 20000));
		const auto warm = Wave(1, 1, 48000, 2, 16, {}, warm_samples);
		DecodedWave cold;
		passed &= Require(RenegadeVitaAudio::Decode_Wave(warm.data(), warm.size(), &cold),
			"prewarm fixture decode failed");
		AIL_startup();
		Renegade_Miles_Reset_Runtime_Stats();
		size_t retained = 0U;
		passed &= Require(Renegade_Miles_Prewarm_Pcm(warm.data(), warm.size(), &retained) ==
			RENEGADE_MILES_PREWARM_CACHED && retained > 0U, "prewarm did not retain PCM");
		size_t repeated = 1U;
		passed &= Require(Renegade_Miles_Prewarm_Pcm(warm.data(), warm.size(), &repeated) ==
			RENEGADE_MILES_PREWARM_PRESENT && repeated == 0U, "repeated prewarm was not present");
		passed &= Require(Renegade_Miles_Prewarm_Pcm(warm.data(), 8U, &repeated) ==
			RENEGADE_MILES_PREWARM_SKIPPED, "truncated prewarm image was not skipped");
		RenegadeMilesRuntimeStats warm_stats{};
		Renegade_Miles_Get_Runtime_Stats(&warm_stats);
		passed &= Require(warm_stats.pcm_cache_entries == 1U && warm_stats.pcm_decodes == 0U &&
			warm_stats.pcm_cache_bytes == retained, "prewarm cache accounting differs");
		WAVEFORMAT warm_format = { WAVE_FORMAT_PCM, 2, 48000, 192000, 4 };
		HDIGDRIVER warm_driver = nullptr;
		passed &= Require(AIL_waveOutOpen(&warm_driver, nullptr, 0, &warm_format) == AIL_NO_ERROR,
			"prewarm driver open failed");
		HSAMPLE warm_sample = AIL_allocate_sample_handle(warm_driver);
		passed &= Require(warm_sample != nullptr &&
			AIL_set_named_sample_file(warm_sample, nullptr, warm.data(),
				static_cast<uint32_t>(warm.size()), 0) != 0, "prewarmed sample load failed");
		Renegade_Miles_Get_Runtime_Stats(&warm_stats);
		passed &= Require(warm_stats.pcm_cache_hits == 1U && warm_stats.pcm_decodes == 0U,
			"prewarmed sample load decoded again");
		AIL_set_sample_pan(warm_sample, 0);
		AIL_set_sample_volume(warm_sample, 127);
		AIL_set_sample_loop_count(warm_sample, 1);
		AIL_start_sample(warm_sample);
		int16_t warm_mixed[128] = {};
		passed &= Require(Renegade_Miles_Mix_For_Test(warm_mixed, 64), "prewarm mix failed");
		bool equal = cold.samples.size() == 64U;
		for (size_t index = 0; equal && index < 64U; ++index)
			equal = warm_mixed[index * 2U] == cold.samples[index];
		passed &= Require(equal, "prewarmed PCM differs from a cold decode");
		AIL_release_sample_handle(warm_sample);
		AIL_waveOutClose(warm_driver);
		AIL_shutdown();
	}

	if (!passed) return 1;
	std::puts("vita_audio_continuous_lifecycle=passed stop=1 resume=1 end=1 reuse=1 release=1");
	std::puts("vita_audio_empty_pcm=passed formats=4 invalid=2 replacement=1 spatial=1");
	std::puts("vita_audio_provider=passed pcm=3 ima_adpcm=2 ms_adpcm=2 bounds=2 mixer=1 spatial=2 stream=3");
	return 0;
}
