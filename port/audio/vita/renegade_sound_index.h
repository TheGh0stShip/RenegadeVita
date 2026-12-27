#pragma once

// What the header of every sound in the archives says: its format and how long
// it plays. With that a sound can be created, and its end planned, before a
// single byte of it has been read, so the game thread does not have to read.
//
// The index is made once, on a background thread, from the archives the player
// has, and kept in a file. An entry holds for one place in one archive: another
// archive, or another size there, does not match and is read again.

#include "renegade_wave_decoder.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

namespace RenegadeVitaAudio {

struct SoundFacts {
	WaveEncoding encoding = WaveEncoding::Pcm;
	uint16_t channels = 0, bits_per_sample = 0;
	uint32_t sample_rate = 0;
	uint32_t data_bytes = 0;     // encoded
	uint32_t sample_frames = 0;  // by the header; the engine's duration
	uint32_t frames = 0;         // by the opened source; the provider's length
};

class SoundIndex {
public:
	// Archive members are found by their name alone, without regard to case.
	static uint64_t Key(const char *name)
	{
		if (const char *slash = std::strrchr(name, '/')) name = slash + 1;
		if (const char *slash = std::strrchr(name, '\\')) name = slash + 1;
		uint64_t hash = UINT64_C(0xcbf29ce484222325);
		for (; *name != 0; ++name) {
			const unsigned char c = static_cast<unsigned char>(*name);
			hash = (hash ^ (c >= 'A' && c <= 'Z' ? c + 32U : c)) * UINT64_C(0x100000001b3);
		}
		return hash;
	}

	bool Find(uint64_t key, uint32_t start, uint32_t bytes, SoundFacts *facts) const
	{
		const Entry wanted = { static_cast<uint32_t>(key), Place(key, start, bytes), 0U, 0U, 0U, 0U };
		const auto found = std::lower_bound(entries.begin(), entries.end(), wanted, Before);
		if (found == entries.end() || found->name != wanted.name || found->place != wanted.place) return false;
		const Format &format = formats[found->format];
		facts->encoding = static_cast<WaveEncoding>(format.encoding);
		facts->channels = format.channels;
		facts->bits_per_sample = format.bits;
		facts->sample_rate = format.rate;
		facts->frames = facts->sample_frames = found->frames;
		facts->data_bytes = bytes - found->Extra();
		if (facts->encoding == WaveEncoding::MpegLayer3) {
			facts->sample_frames = mpeg_samples[found->Extra()];
			facts->data_bytes = bytes;
		}
		return true;
	}

	// False when the few bits kept for it cannot describe this sound.
	bool Add(uint64_t key, uint32_t start, uint32_t bytes, const SoundFacts &facts)
	{
		const bool mpeg = facts.encoding == WaveEncoding::MpegLayer3;
		uint32_t extra = bytes - facts.data_bytes;
		if (mpeg) extra = static_cast<uint32_t>(mpeg_samples.size());
		else if (facts.data_bytes > bytes || facts.frames != facts.sample_frames) return false;
		if (extra > 0xffffffU || facts.sample_rate == 0U) return false;
		const Format format = { static_cast<uint16_t>(facts.encoding), facts.channels, facts.bits_per_sample, 0U,
			facts.sample_rate };
		size_t at = 0U;
		while (at < formats.size() && std::memcmp(&formats[at], &format, sizeof(format)) != 0) ++at;
		if (at > UINT8_MAX) return false;
		if (at == formats.size()) formats.push_back(format);
		if (mpeg) mpeg_samples.push_back(facts.sample_frames);
		entries.push_back({ static_cast<uint32_t>(key), Place(key, start, bytes), facts.frames,
			static_cast<uint16_t>(extra), static_cast<uint8_t>(at), static_cast<uint8_t>(extra >> 16U) });
		return true;
	}

	// After the last Add for an archive. The archive is not scanned again.
	void Finish_Archive(uint32_t archive, uint32_t bytes)
	{
		archives.push_back({ archive, bytes });
		std::stable_sort(entries.begin(), entries.end(), Before);
		entries.erase(std::unique(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
			return a.name == b.name && a.place == b.place;
		}), entries.end());
		entries.shrink_to_fit();
	}

	bool Has_Archive(uint32_t archive, uint32_t bytes) const
	{
		for (const Archive &known : archives) if (known.name == archive && known.bytes == bytes) return true;
		return false;
	}

	size_t Count() const { return entries.size(); }
	size_t Archives() const { return archives.size(); }
	size_t Bytes() const
	{
		return entries.capacity() * sizeof(Entry) + formats.capacity() * sizeof(Format) +
			mpeg_samples.capacity() * sizeof(uint32_t) + archives.capacity() * sizeof(Archive);
	}

	std::vector<uint8_t> Save() const
	{
		Header header = { kMagic, static_cast<uint32_t>(archives.size()), static_cast<uint32_t>(formats.size()),
			static_cast<uint32_t>(mpeg_samples.size()), static_cast<uint32_t>(entries.size()), 0U };
		std::vector<uint8_t> file(sizeof(header));
		Append(file, archives);
		Append(file, formats);
		Append(file, mpeg_samples);
		Append(file, entries);
		header.check = Checksum(file.data() + sizeof(header), file.size() - sizeof(header));
		std::memcpy(file.data(), &header, sizeof(header));
		return file;
	}

	// Leaves the index empty unless the whole file is right.
	bool Load(const uint8_t *file, size_t bytes)
	{
		*this = SoundIndex();
		Header header;
		if (bytes < sizeof(header)) return false;
		std::memcpy(&header, file, sizeof(header));
		const uint64_t expected = sizeof(header) + uint64_t(header.archives) * sizeof(Archive) +
			uint64_t(header.formats) * sizeof(Format) + uint64_t(header.mpeg) * sizeof(uint32_t) +
			uint64_t(header.entries) * sizeof(Entry);
		if (header.magic != kMagic || expected != bytes ||
			header.check != Checksum(file + sizeof(header), bytes - sizeof(header))) return false;
		const uint8_t *at = file + sizeof(header);
		Take(at, archives, header.archives);
		Take(at, formats, header.formats);
		Take(at, mpeg_samples, header.mpeg);
		Take(at, entries, header.entries);
		for (const Entry &entry : entries) {
			if (entry.format < formats.size() && (formats[entry.format].encoding !=
				static_cast<uint16_t>(WaveEncoding::MpegLayer3) || entry.Extra() < mpeg_samples.size())) continue;
			*this = SoundIndex();
			return false;
		}
		return true;
	}

private:
	static constexpr uint32_t kMagic = 0x31495352U; // RSI1
	struct Header { uint32_t magic, archives, formats, mpeg, entries, check; };
	struct Archive { uint32_t name, bytes; };
	struct Format { uint16_t encoding, channels, bits, unused; uint32_t rate; };
	// extra: file bytes that are not sound data, for MPEG the number in
	// mpeg_samples.
	struct Entry {
		uint32_t name, place, frames;
		uint16_t extra_low;
		uint8_t format, extra_high;
		uint32_t Extra() const { return extra_low | uint32_t(extra_high) << 16U; }
	};
	static_assert(sizeof(Entry) == 16U && sizeof(Format) == 12U, "the file stores these as they are");

	std::vector<Archive> archives;
	std::vector<Format> formats;
	std::vector<uint32_t> mpeg_samples;
	std::vector<Entry> entries; // by name, then place

	static uint32_t Place(uint64_t key, uint32_t start, uint32_t bytes)
	{
		uint64_t mixed = (static_cast<uint64_t>(start) << 32U | bytes) ^ key;
		mixed = (mixed ^ (mixed >> 33U)) * UINT64_C(0xff51afd7ed558ccd);
		return static_cast<uint32_t>(mixed >> 32U);
	}
	static bool Before(const Entry &a, const Entry &b)
	{
		return a.name != b.name ? a.name < b.name : a.place < b.place;
	}
	static uint32_t Checksum(const uint8_t *data, size_t bytes)
	{
		uint32_t hash = UINT32_C(0x811c9dc5);
		for (size_t i = 0U; i < bytes; ++i) hash = (hash ^ data[i]) * UINT32_C(0x01000193);
		return hash;
	}
	template<class T> static void Append(std::vector<uint8_t> &file, const std::vector<T> &from)
	{
		const uint8_t *data = reinterpret_cast<const uint8_t *>(from.data());
		file.insert(file.end(), data, data + from.size() * sizeof(T));
	}
	template<class T> static void Take(const uint8_t *&at, std::vector<T> &to, size_t count)
	{
		to.resize(count);
		if (count != 0U) std::memcpy(to.data(), at, count * sizeof(T));
		at += count * sizeof(T);
	}
};

} // namespace RenegadeVitaAudio

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
