#pragma once

#include <stddef.h>
#include <stdint.h>

#include <atomic>
#include <vector>
#include <memory>

namespace RenegadeVitaAudio {

// Compressed music remains encoded; callers retain cursor, mixing and looping.
class MpegPlayback {
public:
	virtual ~MpegPlayback() = default;
	virtual size_t Frame_Count() const = 0;
	virtual uint32_t Sample_Rate() const = 0;
	virtual uint16_t Channels() const = 0;
	virtual int16_t Sample(size_t frame, uint16_t channel) = 0;
	virtual size_t PCM_Storage_Bytes() const = 0;
	// Decoded frames already resident: `*frames` interleaved frames starting at
	// `*first`, all below Frame_Count(). For those frames Sample() returns the
	// same values without decoding or changing state, so reading them here is
	// equivalent to calling it. Valid until the next Sample() call.
	virtual const int16_t *Resident_Window(size_t *first, size_t *frames) const
	{
		*first = 0;
		*frames = 0;
		return nullptr;
	}
	// Whether a mix starting at `frame` finds its encoded bytes in memory. A
	// voice that is not ready keeps its cursor and contributes nothing. May
	// refine Frame_Count(), so the mixer asks before it reads the length.
	virtual bool Ready(size_t) { return true; }
};
bool Is_Mpeg_Media(const uint8_t *data, size_t bytes);
std::unique_ptr<MpegPlayback> Open_Mpeg_Playback(const uint8_t *data,
	size_t bytes, const char **error = nullptr);
// Same as above, but the playback adopts the caller's image instead of
// copying it. The image is released on failure.
std::unique_ptr<MpegPlayback> Open_Mpeg_Playback(std::unique_ptr<uint8_t[]> image,
	size_t bytes, const char **error = nullptr);

// A large MPEG file that is still being read. Playback starts from the head of
// the file while one loader thread appends the rest, so opening a music track
// does not hold the game for the whole file. The owner fills `head` bytes from
// the start and the last kMpegTailBytes before playback opens; afterwards only
// the loader writes, and `resident` publishes what it has written.
constexpr size_t kMpegHeadBytes = 64U * 1024U;
constexpr size_t kMpegTailBytes = 128U; // an ID3v1 tag, which mpg123 reads first
struct MpegDecoder;
struct MpegLoad {
	enum State { Loading, Complete, Failed };
	std::unique_ptr<uint8_t[]> data;
	size_t bytes = 0;
	std::atomic<size_t> resident{0};
	std::atomic<int> state{Loading};
	std::atomic<bool> cancelled{false}; // the playback is gone
	// Published with Complete: exact length, and a decoder with its seek index.
	size_t frame_count = 0;
	std::unique_ptr<MpegDecoder> scanned;
	MpegLoad();
	~MpegLoad();
};
std::unique_ptr<MpegPlayback> Open_Mpeg_Playback(std::shared_ptr<MpegLoad> load,
	const char **error = nullptr);
// Loader thread, once every byte is in place.
void Finish_Mpeg_Load(MpegLoad &load);

enum class WaveEncoding : uint16_t {
	Pcm = 0x0001,
	MicrosoftAdpcm = 0x0002,
	ImaAdpcm = 0x0011,
	MpegLayer3 = 0x0055
};

struct WaveInfo {
	WaveEncoding encoding = WaveEncoding::Pcm;
	uint16_t channels = 0;
	uint16_t bits_per_sample = 0;
	uint16_t block_align = 0;
	uint16_t samples_per_block = 0;
	uint32_t sample_rate = 0;
	uint32_t data_bytes = 0;
	uint32_t fact_sample_frames = 0;
	uint32_t estimated_sample_frames = 0;
	uint32_t sample_frames = 0;
	size_t data_offset = 0;
	std::vector<int16_t> coefficients;
};

struct DecodedWave {
	uint16_t channels = 0;
	uint32_t sample_rate = 0;
	uint32_t fact_sample_frames = 0;
	uint32_t estimated_sample_frames = 0;
	uint32_t untrimmed_sample_frames = 0;
	uint32_t trimmed_sample_frames = 0;
	std::vector<int16_t> samples;

	size_t Frame_Count() const
	{
		return channels == 0 ? 0 : samples.size() / channels;
	}
};

// An owned 512-byte-per-channel IMA stream. The provider serializes
// readers. Pair returns two adjacent interleaved frames, valid until the
// next call, with the final frame repeated for interpolation.
class ImaPlayback {
public:
	static std::unique_ptr<ImaPlayback> Try_Open(std::unique_ptr<uint8_t[]> &image,
		size_t bytes, DecodedWave &metadata, WaveInfo &parsed);
	size_t Frame_Count() const { return info_.sample_frames; }
	size_t Resident_Bytes() const { return sizeof(*this) + bytes_; }
	const int16_t *Pair(size_t frame)
	{
		if (frame >= Frame_Count()) return nullptr;
		if (frame >= physical_) {
			static constexpr int16_t silence[4] = {};
			return silence;
		}
		if (frame < first_ || frame - first_ >= kFrames) Refill(frame);
		return window_ + (frame - first_) * info_.channels;
	}

private:
	static constexpr size_t kFrames = 1017U;
	ImaPlayback() = default;
	void Refill(size_t frame);
	std::unique_ptr<uint8_t[]> image_;
	WaveInfo info_;
	size_t bytes_ = 0;
	size_t physical_ = 0;
	size_t first_ = static_cast<size_t>(-1);
	int16_t window_[(kFrames + 1U) * 2U];
};

// Strict by default. Retail compatibility tolerates an oversized outer length
// or malformed post-data content only after bounded format/data validation.
// Truncated-data admission remains metadata-only and is never used to decode.
bool Inspect_Wave(const uint8_t *data, size_t bytes, WaveInfo *info,
	const char **error = nullptr, bool allow_truncated_data = false,
	bool allow_retail_trailing_content = false);
bool Decode_Wave(const uint8_t *data, size_t bytes, DecodedWave *decoded,
	const char **error = nullptr);
// Return metadata from the same validated parse used for decoding. Callers
// cannot supply stale or unvalidated metadata to bypass RIFF bounds checks.
bool Decode_Wave_With_Info(const uint8_t *data, size_t bytes,
	DecodedWave *decoded, WaveInfo *info, const char **error = nullptr);

// RVAU1 bit 0 (audio-cost-v1.flag). When enabled, an ADPCM decode reserves its
// final sample count once: a header-only final block (counted as zero frames
// by the estimate) and mono IMA fact padding no longer make the vector regrow
// to about twice the decoded size and keep that capacity. Decoded samples are
// identical either way. Raises counts decodes whose reserve this enlarged.
void Set_Exact_Decode_Reserve(bool enabled);
uint32_t Exact_Decode_Reserve_Raises();

// Pure per-block ADPCM decoders: output depends only on block bytes and the
// validated format. Writes interleaved frames into a caller-provided buffer of
// output_frames capacity; fails without partial-success if it is too small.
size_t Adpcm_Block_Max_Frames(const WaveInfo &info, size_t block_bytes);
bool Decode_Ima_Block(const uint8_t *block, size_t bytes, const WaveInfo &info,
	int16_t *output, size_t output_frames, size_t *frames_written,
	const char **error = nullptr);
bool Decode_Ms_Block(const uint8_t *block, size_t bytes, const WaveInfo &info,
	int16_t *output, size_t output_frames, size_t *frames_written,
	const char **error = nullptr);

} // namespace RenegadeVitaAudio

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
