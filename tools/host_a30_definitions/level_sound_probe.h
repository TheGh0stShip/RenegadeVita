#pragma once
#include "a35_level_sounds.h"
#include "a35_m13_voices.h"
#include "a35_opening_streams.h"
#include "renegade_audio_cost.h"
#include "audiblesound.h"
#include <chrono>

class HostLevelAudio : public WWAudioClass {
public:
	HostLevelAudio() : WWAudioClass(false) {}
	bool Measure_Repeat_2D(FileFactoryClass *factory, unsigned &requests, unsigned cycle) {
		using Clock = std::chrono::steady_clock;
		// Fixed retail samples from the campaign lookup trace. Compare
		// both paths against the same buffer, reversing order each pair.
		for (const char *name : {"00-n000e.wav", "interface_rollover.wav", "menu.mp3"}) {
			Flush_Cache();
			const unsigned before = requests;
			auto *cold = Create_Sound_Effect(name);
			if (!cold) return false;
			const unsigned long duration = cold->Get_Duration();
			cold->Release_Ref();
			if (requests != before + 1) return false;
			bool verified = false;
			auto *original = Find_Cached_Buffer(name, &verified);
			if (!original || !verified) {
				REF_PTR_RELEASE(original);
				return false;
			}
			const bool streaming = original->Is_Streaming();
			long long timings[2][256];
			unsigned lookups[2] = {};
			bool ok = true;
			for (int i = 0; i < 256 && ok; ++i) {
				for (int pass = 0; pass < 2; ++pass) {
					const int fast = (pass + i + cycle) & 1;
					Set_File_Factory(factory, fast != 0);
					const unsigned start_count = requests;
					const auto start = Clock::now();
					auto *sound = Create_Sound_Effect(name);
					timings[fast][i] = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count();
					lookups[fast] += requests - start_count;
					if (!sound || !sound->Get_Filename() || stricmp(sound->Get_Filename(), name) ||
							sound->Get_Duration() != duration) ok = false;
					REF_PTR_RELEASE(sound);
				}
			}
			Set_File_Factory(factory, true);
			auto *current = Find_Cached_Buffer(name);
			ok = ok && current == original && lookups[0] == 256 && !lookups[1];
			REF_PTR_RELEASE(current);
			REF_PTR_RELEASE(original);
			if (!ok) return false;
			for (int fast = 0; fast < 2; ++fast) {
				auto *ns = timings[fast];
				std::sort(ns, ns + 256);
				printf("a31.repeat2d cycle=%u name=%s stream=%d fast=%d requests=%u median_ns=%lld p95_ns=%lld p99_ns=%lld worst_ns=%lld\n",
					cycle, name, streaming, fast, lookups[fast], (ns[127] + ns[128]) / 2, ns[243], ns[253], ns[255]);
			}
		}
		return true;
	}
	bool Check_Opening_Lifetime() {
		A35OpeningStreams opening;
		unsigned char data[] = {'R','I','F','F',4,0,0,0,'W','A','V','E'};
		auto *owned = static_cast<unsigned char *>(std::malloc(sizeof(data)));
		if (!owned) return false;
		std::memcpy(owned, data, sizeof(data));
		if (!opening.Remember("one.wav", owned, sizeof(data))) {
			std::free(owned);
			return false;
		}
		auto *copy = opening.Get("ONE.WAV");
		opening.Clear();
		unsigned char result[sizeof(data)]{};
		auto *stale = opening.Get("one.wav");
		const bool ok = !owned && !stale && !opening.Bytes() && !opening.Hits() &&
			copy && copy->Open() && copy->Read(result, sizeof(result)) == sizeof(result) &&
			!std::memcmp(result, data, sizeof(result));
		if (copy) Return_File(copy);
		if (stale) Return_File(stale);
		return ok;
	}
	bool Measure_Opening_Voices(bool prepare, A35OpeningStreams *opening = nullptr) {
		const auto mode = Renegade_Miles_Get_Audio_Cost_Mode();
		Renegade_Miles_Set_Audio_Cost_Mode(mode | RENEGADE_AUDIO_COST_STREAM_CACHE_PROBE);
		unsigned checked = 0;
		size_t bytes = 0;
		Visit_M13_Opening_Voices([&](int id) {
			printf("a31.voice_lookup id=%d\n", id);
			auto *def = DefinitionMgrClass::Find_Definition(id, false);
			if (!def || def->Get_Class_ID() != CLASSID_SOUND) return false;
			const auto &filename = static_cast<AudibleSoundDefinitionClass *>(def)->Get_Filename();
			const char *name = filename.Peek_Buffer();
			const char *delimiter = strrchr(name, '\\');
			if (delimiter && filename.Get_Length() > 2 && name[1] != ':') name = delimiter + 1;
			if (prepare) {
				auto *file = Get_File(name);
				std::vector<unsigned char> image;
				if (file && file->Open(FileClass::READ)) {
					const int length = file->Size();
					if (length >= 12 && length <= 256 * 1024) {
						image.resize(length);
						if (file->Read(image.data(), length) != length) image.clear();
					}
					file->Close();
				}
				if (file) Return_File(file);
				size_t retained = 0;
				const int result = Renegade_Miles_Prewarm_Pcm(image.data(), image.size(), &retained);
				if (result != RENEGADE_MILES_PREWARM_CACHED && result != RENEGADE_MILES_PREWARM_PRESENT)
					return false;
				bytes += retained;
				if (opening) {
					auto *owned = static_cast<unsigned char *>(std::malloc(image.size()));
					if (!owned) return false;
					std::memcpy(owned, image.data(), image.size());
					if (!opening->Remember(name, owned, image.size())) {
						std::free(owned);
						return false;
					}
					if (owned) return false;
					auto *a = opening->Get(name);
					auto *b = opening->Get(name);
					std::vector<unsigned char> copy(image.size());
					const bool valid = a && b && a->Open() && b->Open() &&
						a->Read(copy.data(), 4096) == 4096 && b->Seek(0, SEEK_CUR) == 0 &&
						b->Read(copy.data(), int(copy.size())) == int(copy.size()) &&
						copy == image && a->Seek(0, SEEK_CUR) == 4096;
					if (a) Return_File(a);
					if (b) Return_File(b);
					if (!valid) return false;
				}
			}
			RenegadeMilesAudioCostStats before{}, after{};
			Renegade_Miles_Get_Audio_Cost_Stats(&before);
			auto stream = AIL_open_stream(Get_2D_Driver(), name, 0);
			if (!stream) { printf("a31.voice_error %s %s\n", name, AIL_last_error()); return false; }
			RenegadeMilesRuntimeStats stats{};
			Renegade_Miles_Get_Runtime_Stats(&stats);
			Renegade_Miles_Get_Audio_Cost_Stats(&after);
			AIL_close_stream(stream);
			const unsigned hits = after.stream_probe_hits - before.stream_probe_hits;
			printf("a31.voice prep=%d id=%d frames=%u hits=%u read_us=%u prepare_us=%u retained=%zu\n",
				prepare, id, stats.last_stream_frames, hits, stats.last_image_read_us,
				stats.last_source_prepare_us, bytes);
			if (!stats.last_stream_frames || hits != unsigned(prepare)) return false;
			++checked;
			return true;
		});
		Renegade_Miles_Set_Audio_Cost_Mode(mode);
		return checked == 6 && (!opening || opening->Hits() == 3 * checked);
	}
	bool Measure_First_Use(bool prepare, const unsigned &requests) {
		unsigned lookups = 0, eligible = 0, prepared = 0, verified = 0;
		unsigned bytes_prepared = 0;
		uint64_t first_use_ns = 0;
		const auto sounds = Collect_Level_Sound_References();
		for (const auto &entry : sounds) {
			auto *def = DefinitionMgrClass::Find_Definition(entry.first, false);
			if (!def || def->Get_Class_ID() != CLASSID_SOUND) continue;
			const auto &filename = static_cast<AudibleSoundDefinitionClass *>(def)->Get_Filename();
			const char *name = filename.Peek_Buffer();
			const char *delimiter = strrchr(name, '\\');
			if (delimiter && filename.Get_Length() > 2 && name[1] != ':') name = delimiter + 1;
			if (!*name || strpbrk(name, "/\\:")) continue;
			auto *existing = Find_Cached_Buffer(name);
			if (existing) { existing->Release_Ref(); continue; }
			FileClass *source = Get_File(name);
			std::vector<unsigned char> data;
			if (source && source->Is_Available() && source->Open(FileClass::READ)) {
				const int len = source->Size();
				if (len >= 12 && len <= DEF_MAX_2D_BUFFER_SIZE) {
					data.resize(len);
					if (source->Read(data.data(), len) != len) data.clear();
				}
				source->Close();
			}
			Return_File(source);
			if (data.empty()) continue;
			size_t retained = 0;
			const int result = Renegade_Miles_Prewarm_Pcm(data.data(), data.size(), &retained);
			if (result != RENEGADE_MILES_PREWARM_CACHED && result != RENEGADE_MILES_PREWARM_PRESENT) continue;
			++eligible;
			using Clock = std::chrono::steady_clock;
			const auto prep_start = Clock::now();
			const bool primed = prepare && data.size() <= LevelWaveBudget - bytes_prepared &&
				Prime_Resident_Wave(name, data.data(), data.size());
			const auto prep_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - prep_start).count();
			if (primed) {
				++prepared;
				bytes_prepared += data.size();
			}
			const unsigned before = requests;
			const auto start = Clock::now();
			auto *buffer = Get_Sound_Buffer(name, true);
			const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count();
			first_use_ns += ns;
			lookups += requests - before;
			if (!buffer) return false;
			printf("a31.wave_sample prepared=%d id=%d bytes=%zu requests=%u prep_ns=%lld lookup_ns=%lld\n",
				primed, entry.first, data.size(), requests - before, (long long)prep_ns, (long long)ns);
			const bool equal = !buffer->Is_Streaming() && buffer->Get_Raw_Length() == data.size() &&
				buffer->Get_Raw_Buffer() && !std::memcmp(buffer->Get_Raw_Buffer(), data.data(), data.size());
			buffer->Release_Ref();
			if (!equal) return false;
			++verified;
		}
		printf("a31.wave_first_use prepare=%d references=%zu eligible=%u retained=%u bytes=%u lookups=%u verified=%u time_ns=%llu\n",
			prepare, sounds.size(), eligible, prepared, bytes_prepared, lookups, verified,
			(unsigned long long)first_use_ns);
		return eligible && lookups + prepared == eligible && verified == eligible && (!prepare || prepared);
	}
};
