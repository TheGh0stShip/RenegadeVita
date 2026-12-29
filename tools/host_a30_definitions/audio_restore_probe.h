#pragma once

#include "audio_release_probe.h"
#include "SoundPseudo3D.h"

namespace AudioReleaseProbe {

// Use the original scene loader on the two persisted classes. A filename
// is enough to exercise lookup without putting pointer IDs into a save.
template<class Base>
struct RestoredSound : Base {
	using Base::Peek_Buffer;
	float Target() const { return this->m_RealVolume; }
	// Read the actual save's nested VARID_VOLUME without relying on the
	// writer's idea of the field width or loading an object ID twice.
	float Saved_Level() {
		unsigned char image[2048] = {};
		RAMFileClass file(image, sizeof(image));
		if (!file.Open(FileClass::WRITE)) return -1;
		ChunkSaveClass save(&file);
		const bool ok = this->Save(save) && !save.Has_Error();
		const int length = file.Tell();
		file.Close();
		if (!ok || length <= 0 || length > int(sizeof(image))) return -1;
		RAMFileClass source(image, length);
		if (!source.Open(FileClass::READ)) return -1;
		ChunkLoadClass load(&source);
		float value = -1;
		while (load.Open_Chunk()) {
			if (load.Cur_Chunk_ID() == 0x11090956) while (load.Open_Chunk()) {
				if (load.Cur_Chunk_ID() == 0x100) while (load.Open_Micro_Chunk()) {
					if (load.Cur_Micro_Chunk_ID() == 4 && load.Cur_Micro_Chunk_Length() == sizeof(value))
						load.Read(&value, sizeof(value));
					load.Close_Micro_Chunk();
				}
				load.Close_Chunk();
			}
			load.Close_Chunk();
		}
		source.Close();
		return load.Has_Error() ? -1 : value;
	}
	bool Read_Name(const char *key) {
		unsigned char image[256] = {};
		RAMFileClass file(image, sizeof(image));
		if (!file.Open(FileClass::WRITE)) return false;
		ChunkSaveClass save(&file);
		save.Begin_Chunk(0x11090956); // Sound3DClass base
		save.Begin_Chunk(0x100);      // AudibleSoundClass variables
		const float level = 0.625f;
		save.Begin_Micro_Chunk(4);    // volume
		save.Write(&level, sizeof(level));
		save.End_Micro_Chunk();
		save.Begin_Micro_Chunk(15);   // filename
		save.Write(key, std::strlen(key) + 1);
		save.End_Micro_Chunk();
		save.End_Chunk();
		save.End_Chunk();
		const int length = file.Tell();
		file.Close();
		if (save.Has_Error() || length <= 0 || length > int(sizeof(image))) return false;
		RAMFileClass source(image, length);
		if (!source.Open(FileClass::READ)) return false;
		ChunkLoadClass load(&source);
		const bool ok = this->Load(load) && !load.Has_Error();
		source.Close();
		return ok && this->Peek_Buffer();
	}
};

inline int Run_Restored_Sound() {
	SilentSoundProbe t;
	auto &audio = t.audio;
	audio.Initialize();
	audio.Set_File_Factory(&t.files, true);
	const auto stats = [] {
		RenegadeMilesRuntimeStats value = {};
		Renegade_Miles_Get_Runtime_Stats(&value);
		return value;
	};
	bool all_ok = true;
	for (int test = 0; test < 5; ++test) {
		bool ok = true;
		const bool large = test >= 3, first_2d = test == 1 || test == 2 || test == 4;
		const unsigned bytes = large ? 201600 : 38400;
		auto &wave = t.files.wave;
		wave.resize(44 + bytes, 1);
		const unsigned riff = bytes + 36;
		std::memcpy(wave.data() + 4, &riff, 4);
		std::memcpy(wave.data() + 40, &bytes, 4);
		char name[32];
		std::snprintf(name, sizeof(name), "restored_%d.wav", test);
		t.files.requests = 0;
		AudibleSoundClass *prior = first_2d ? audio.Create_Sound_Effect(name) : nullptr;
		if (first_2d && !prior) return 1;
		if (prior) prior->Play();
		t.Frames(20);
		const auto before = stats();
		if (prior && !before.active_streams) ok = false;
		if (test == 1) {
			// A failed promotion must preserve the stream and allow a retry.
			// Try a missing source, short read, changed size, corrupt header
			// and a valid but inconsistent duration in a same-sized file.
			const auto cached = audio.Get_Current_Cache_Size();
			for (int attempt = 0; attempt < 5; ++attempt) {
				if (attempt == 3) {
					t.files.cut = wave;
					std::memset(t.files.cut.data(), 0, 44);
				} else if (attempt == 4) {
					t.files.cut = wave;
					const unsigned one_ms = 96;
					std::memcpy(t.files.cut.data() + 40, &one_ms, 4);
				}
				t.files.data = attempt == 0 ? SilentSoundProbe::ABSENT :
					attempt == 1 ? SilentSoundProbe::UNREADABLE : SilentSoundProbe::UNDECODABLE;
				const auto requests = t.files.requests;
				auto *retry = new RestoredSound<Sound3DClass>;
				ok &= retry->Read_Name(name) && retry->Peek_Buffer()->Is_Streaming() &&
					retry->Peek_Buffer()->Get_Duration() == bytes / 96 &&
					t.files.requests == requests + 1 && audio.Get_Current_Cache_Size() == cached;
				retry->Release_Ref();
			}
			t.files.data = SilentSoundProbe::READABLE;
		}
		Sound3DClass *sound = nullptr;
		if (large) {
			// Large mono sounds use pseudo-3D and the original stream handle.
			auto *definition = audio.Create_3D_Sound(name);
			if (!definition || !definition->As_SoundPseudo3DClass()) return 2;
			definition->Release_Ref();
			auto *saved = new RestoredSound<SoundPseudo3DClass>;
			if (!saved->Read_Name(name) || !saved->Peek_Buffer()->Is_Streaming()) return 3;
			sound = saved;
		} else {
			const unsigned requests = t.files.requests;
			auto *saved = new RestoredSound<Sound3DClass>;
			if (!saved->Read_Name(name) || saved->Target() != 0.625f) return 4;
			ok &= t.files.requests == requests + 1;
			auto *image = saved->Peek_Buffer();
			ok &= !image->Is_Streaming() && image->Get_Raw_Buffer() && image->Get_Raw_Length() == wave.size();
			const unsigned opened = t.files.requests;
			for (int n = 0; n < 32; ++n) {
				auto *other = new RestoredSound<Sound3DClass>;
				ok &= other->Read_Name(name) && other->Peek_Buffer() == image;
				other->Release_Ref();
			}
			ok &= t.files.requests == opened;
			if (prior) {
				auto *pseudo = new RestoredSound<SoundPseudo3DClass>;
				ok &= pseudo->Read_Name(name) && pseudo->Peek_Buffer()->Is_Streaming();
				pseudo->Release_Ref();
			}
			sound = saved;
		}
		SilentSoundProbe::Ended ended;
		sound->Set_Type(AudibleSoundClass::TYPE_SOUND_EFFECT);
		sound->Set_Priority(0.5f);
		sound->Set_Loop_Count(1);
		sound->Set_DropOff_Radius(20.0f);
		sound->Set_Position(Vector3(0.0f, 0.0f, 0.0f));
		sound->Register_Callback(AudioCallbackClass::EVENT_SOUND_ENDED, &ended);
		if (!large) sound->Set_Position(Vector3(18.5f, 0, 0));
		sound->Add_To_Scene();
		if (!large) {
			auto *voice = static_cast<RestoredSound<Sound3DClass> *>(sound);
			ok &= voice->Get_Volume() < 0.4f && voice->Saved_Level() == 0.625f;
		}
		t.Frames(60);
		const auto active = stats();
		if (test == 2) audio.Flush_Cache();
		t.Frames(bytes / 96 + 450, &ended);
		t.Frames(20);
		const unsigned started = active.sample_start_successes - before.sample_start_successes;
		const unsigned streams = active.stream_start_successes - before.stream_start_successes;
		const unsigned silent = active.sample_start_silent - before.sample_start_silent;
		ok &= started == 1 && streams == unsigned(large) && silent == 0 && ended.count == 1;
		ok &= active.active_streams == unsigned(first_2d) + unsigned(large);
		sound->Register_Callback(AudioCallbackClass::EVENT_NONE, nullptr);
		sound->Stop();
		sound->Remove_From_Scene();
		if (prior && test == 2) { prior->Stop(); prior->Release_Ref(); prior = nullptr; }
		sound->Release_Ref();
		if (prior) { prior->Stop(); prior->Release_Ref(); }
		t.Frames(20);
		audio.Flush_Cache();
		ok &= audio.Get_Current_Cache_Size() == 0;
		std::printf("sound_route case=%d prior=%d pseudo=%d starts=%u streams=%u silent=%u ends=%u ok=%d\n",
			test, first_2d, large, started, streams, silent, ended.count, ok);
		all_ok &= ok;
	}
	audio.Set_File_Factory(nullptr);
	return all_ok ? 0 : 5;
}

} // namespace AudioReleaseProbe

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
