#pragma once
#include "a35_level_sounds.h"
#include "a35_m13_voices.h"
#include "renegade_audio_cost.h"
#include "audiblesound.h"
#include <chrono>

class HostLevelAudio : public WWAudioClass {
public:
	HostLevelAudio() : WWAudioClass(false) {}
	bool Measure_Opening_Voices(bool prepare) {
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
		return checked == 6;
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
