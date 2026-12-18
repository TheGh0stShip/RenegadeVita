#pragma once
#include "a35_level_sounds.h"
#include "audiblesound.h"
#include <chrono>

class HostLevelAudio : public WWAudioClass {
public:
	HostLevelAudio() : WWAudioClass(false) {}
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
