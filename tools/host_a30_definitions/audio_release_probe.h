#pragma once

#include "Threads.h"
#include "refcount.h"
#include "mss.h"
#include "WWAudio.h"
#include "SoundScene.h"
#include "LogicalSound.h"
#include "Sound3D.h"
#include "SoundBuffer.h"
#include "realcrc.h"
#include "sound3dhandle.h"
#include "Listener.h"
#include "nullrobj.h"
#include "ccamera.h"
#include "chunkio.h"
#include "ramfile.h"
#include "ffactory.h"
#include "renegade_miles_runtime_stats.h"
#include "renegade_miles_test.h"
#include <algorithm>
#include <vector>
#include <cstring>
#include <atomic>
#include <chrono>
#include <thread>
#include <cstdio>

namespace AudioReleaseProbe {
template<class Base>
struct SceneOwnedSound : Base {
	unsigned &destroyed;
	explicit SceneOwnedSound(unsigned &count) : destroyed(count) {}
	~SceneOwnedSound() override { ++destroyed; }
	auto Probe_Cullable_Wrapper() const { return this->Peek_Cullable_Wrapper(); }
};

inline int Run_Audible_Removal() {
	WWAudioClass audio(false);
	audio.Initialize();
	if (audio.Get_Sound_Scene() == nullptr) return 2;
	WWAudioThreadsClass::Flush_Delayed_Release_Objects();
	unsigned destroyed = 0;
	for (unsigned kind = 0; kind < 3; ++kind) {
		AudibleSoundClass *sound = nullptr;
		if (kind == 0) {
			sound = new SceneOwnedSound<AudibleSoundClass>(destroyed);
		} else {
			auto *spatial = new SceneOwnedSound<Sound3DClass>(destroyed);
			spatial->Make_Static(kind == 1);
			sound = spatial;
		}
		// No sample or play-list reference: the scene must be the final owner.
		sound->Set_Position(Vector3(10000.0f, 0.0f, 0.0f));
		sound->Add_To_Scene(false);
		const bool wrapper_present = kind == 0 ?
			static_cast<SceneOwnedSound<AudibleSoundClass> *>(sound)->Probe_Cullable_Wrapper() != nullptr :
			static_cast<SceneOwnedSound<Sound3DClass> *>(sound)->Probe_Cullable_Wrapper() != nullptr;
		if (!wrapper_present) {
			sound->Release_Ref();
			return 2;
		}
		sound->Release_Ref();
		std::fprintf(stderr, "audio_audible_removal=removing kind=%u\n", kind);
		sound->Remove_From_Scene();
		if (destroyed != kind + 1) return 1;
	}
	std::printf("audio_audible_removal=finished destroyed=%u\n", destroyed);
	return destroyed == 3 ? 0 : 1;
}

inline unsigned completed_callback_count = 0;
inline void _stdcall Count_Completed_Callback(SoundSceneObjClass *, uint32) {
	++completed_callback_count;
}

inline int Run_Completed_Sounds() {
	WWAudioClass audio(false);
	audio.Initialize();
	completed_callback_count = 0;
	audio.Register_EOS_Callback(Count_Completed_Callback, 0);
	unsigned destroyed = 0;
	for (unsigned restart_before_cleanup = 0; restart_before_cleanup < 2; ++restart_before_cleanup) {
		auto *sound = new SceneOwnedSound<AudibleSoundClass>(destroyed);
		// Use the original playlist/state transitions without requiring an asset.
		for (unsigned repeat = 0; repeat < 3; ++repeat) {
			if (!sound->Play(false) || !sound->Stop()) return 2;
		}
		if (restart_before_cleanup && !sound->Play(false)) return 2;
		sound->Release_Ref();
		std::fprintf(stderr, "audio_completed_sounds=cleanup restarted=%u\n", restart_before_cleanup);
		audio.On_Frame_Update(16);
		if (restart_before_cleanup) {
			if (destroyed != 1 || sound->Get_State() != AudibleSoundClass::STATE_PLAYING) return 1;
			if (!sound->Stop()) return 2;
			audio.On_Frame_Update(16);
		}
		if (destroyed != restart_before_cleanup + 1) return 1;
	}
	audio.UnRegister_EOS_Callback(Count_Completed_Callback);
	std::printf("audio_completed_sounds=finished destroyed=%u callbacks=%u\n",
		destroyed, completed_callback_count);
	return destroyed == 2 && completed_callback_count == 7 ? 0 : 1;
}

inline std::vector<unsigned char> Loop_Wave() {
	std::vector<unsigned char> wave(44 + 960, 0);
	auto put = [&](size_t offset, uint32_t value, unsigned bytes) {
		for (unsigned i = 0; i < bytes; ++i) wave[offset + i] = (value >> (8 * i)) & 255;
	};
	std::memcpy(wave.data(), "RIFF", 4);
	put(4, wave.size() - 8, 4);
	std::memcpy(wave.data() + 8, "WAVEfmt ", 8);
	put(16, 16, 4); put(20, 1, 2); put(22, 1, 2);
	put(24, 48000, 4); put(28, 96000, 4); put(32, 2, 2); put(34, 16, 2);
	std::memcpy(wave.data() + 36, "data", 4);
	put(40, 960, 4);
	for (size_t i = 44; i < wave.size(); i += 2) put(i, 4096, 2);
	return wave;
}

inline int Run_Resident_Wave() {
	struct Files : FileFactoryClass {
		std::vector<unsigned char> wave = Loop_Wave();
		unsigned requests = 0;
		bool available = true;
		FileClass *Get_File(const char *) override {
			++requests;
			return available ? new RAMFileClass(wave.data(), int(wave.size())) : nullptr;
		}
		void Return_File(FileClass *file) override { delete file; }
	} first, second;
	struct ProbeAudio : WWAudioClass {
		ProbeAudio() : WWAudioClass(false) {}
		using WWAudioClass::Get_Sound_Buffer;
	} audio;
	audio.Initialize();
	auto wave = Loop_Wave();
	const int bytes = static_cast<int>(wave.size());
	const char *key = "effect.wav";
	audio.Set_Max_3D_Sound_Buffer(bytes - 1);
	if (audio.Prime_Resident_Wave(key, wave.data(), bytes)) return 1;
	audio.Set_Max_3D_Sound_Buffer(bytes);
	audio.Set_Max_2D_Sound_Buffer(bytes - 1);
	if (audio.Prime_Resident_Wave(key, wave.data(), bytes)) return 2;
	RAMFileClass stream(wave.data(), bytes);
	auto *original = audio.Get_Sound_Buffer(stream, key, false);
	if (!original || !original->Is_Streaming()) return 3;
	audio.Set_Max_2D_Sound_Buffer(bytes);
	if (audio.Prime_Resident_Wave(key, wave.data(), bytes)) return 4;
	original->Release_Ref();
	audio.Flush_Cache();
	if (audio.Prime_Resident_Wave("path/effect.wav", wave.data(), bytes) ||
		audio.Prime_Resident_Wave(key, wave.data(), 11) ||
		!audio.Prime_Resident_Wave(key, wave.data(), bytes)) return 5;
	auto changed = wave;
	changed.back() ^= 1;
	if (audio.Prime_Resident_Wave("EFFECT.WAV", changed.data(), bytes)) return 6;
	for (bool spatial : {false, true}) {
		RAMFileClass different(changed.data(), bytes);
		auto *hit = audio.Get_Sound_Buffer(different, key, spatial);
		const bool ok = hit && !hit->Is_Streaming() && hit->Get_Raw_Length() == wave.size() &&
			hit->Get_Raw_Buffer() != wave.data() && !std::memcmp(hit->Get_Raw_Buffer(), wave.data(), bytes);
		REF_PTR_RELEASE(hit);
		if (!ok) return 7;
	}
	audio.Flush_Cache();
	if (!audio.Prime_Resident_Wave(key, changed.data(), bytes)) return 8;
	auto *next = audio.Get_Sound_Buffer(stream, key, true);
	const bool replaced = next && !std::memcmp(next->Get_Raw_Buffer(), changed.data(), bytes);
	REF_PTR_RELEASE(next);
	if (!replaced) return 9;
	auto effect = [&](const char *name) {
		auto *sound = audio.Create_Sound_Effect(name);
		const bool success = sound && sound->Get_Filename() && !stricmp(sound->Get_Filename(), name);
		REF_PTR_RELEASE(sound);
		return success;
	};
	// A memory key is insufficient evidence of an available filename.
	first.available = false;
	audio.Set_File_Factory(&first, true);
	if (effect(key) || first.requests != 1) return 10;
	audio.Flush_Cache();
	first.available = true;
	if (!effect(key) || !effect("EFFECT.WAV") || first.requests != 2) return 11;
	second.available = false;
	audio.Set_File_Factory(&second, true);
	if (effect(key) || second.requests != 1) return 12;
	audio.Set_File_Factory(&first);
	if (!effect(key) || first.requests != 3) return 13;
	audio.Set_File_Factory(&first, true);
	if (!effect("path/effect.wav") || !effect("path/effect.wav") || first.requests != 5) return 14;
	audio.Flush_Cache();
	audio.Set_Max_2D_Sound_Buffer(bytes - 1);
	if (!effect(key) || !effect(key) || first.requests != 6) return 15;
	audio.Flush_Cache();
	first.available = false;
	if (effect(key) || first.requests != 7) return 16;
	audio.Set_File_Factory(nullptr);
	return 0;
}

inline int Run_Cache_Growth() {
	struct ProbeAudio : WWAudioClass {
		ProbeAudio() : WWAudioClass(false) {}
		using WWAudioClass::Find_Cached_Buffer;
		using WWAudioClass::Free_Cache_Space;
	} audio;
	audio.Initialize();
	auto wave = Loop_Wave();
	// Two reallocations of one original ten-entry WWAudio hash bucket.
	for (int pass = 0; pass < 2; ++pass) {
		int count = 0;
		char key[48];
		for (int i = 0; i < 65536 && count < 21; ++i) {
			std::snprintf(key, sizeof(key), "cache-growth-%d.wav", i);
			if ((CRC_Stringi(key) & 255U) != 0) continue;
			++count;
			for (int lookup = 0; lookup < 2; ++lookup) {
				auto *sound = audio.Create_Sound_Effect(key, wave.data(), wave.size());
				if (!sound) return 1;
				sound->Release_Ref();
				if (audio.Get_Current_Cache_Size() != int(count * wave.size())) return 2;
			}
		}
		WWAudioThreadsClass::Flush_Delayed_Release_Objects();
		if (count != 21) return 3;
		auto *last = audio.Find_Cached_Buffer(key);
		if (!last) return 4;
		const bool freed = audio.Free_Cache_Space(20 * wave.size());
		auto *moved = audio.Find_Cached_Buffer(key);
		const bool survived = moved == last && audio.Get_Current_Cache_Size() == int(wave.size());
		REF_PTR_RELEASE(moved);
		audio.Flush_Cache();
		const int refs = last->Num_Refs();
		last->Release_Ref();
		std::printf("audio_cache_growth pass=%d entries=%d freed=%d survived=%d refs=%d bytes_after_flush=%d\n",
			pass, count, freed, survived, refs, audio.Get_Current_Cache_Size());
		if (!freed || !survived || refs != 1 || audio.Get_Current_Cache_Size() != 0) return 5;
	}
	return 0;
}

inline int Run_Spatial_Reuse() {
	struct ShortBuffer final : SoundBufferClass {
		bool truncated = false;
		unsigned long Get_Raw_Length() const override {
			return truncated ? 8UL : SoundBufferClass::Get_Raw_Length();
		}
	};
	WWAudioClass audio(false);
	audio.Initialize();
	auto wave = Loop_Wave();
	auto *buffer = new ShortBuffer;
	auto sample = AIL_allocate_3D_sample_handle(0);
	bool ok = sample && buffer->Load_From_Memory(wave.data(), wave.size());
	if (ok) {
		Sound3DHandleClass handle;
		handle.Set_Miles_Handle(reinterpret_cast<uintptr_t>(sample));
		for (bool truncated : {false, true, false}) {
			buffer->truncated = truncated;
			handle.Initialize(buffer);
			S32 duration = -1, position = -1;
			handle.Get_Sample_MS_Position(&duration, &position);
			ok &= duration == 10 && position == 0;
			ok &= AIL_3D_sample_length(sample) == (truncated ? 0U : 960U);
			std::printf("spatial_reuse truncated=%d duration=%d position=%d bytes=%u\n",
				truncated, duration, position, unsigned(AIL_3D_sample_length(sample)));
		}
		handle.SoundHandleClass::Initialize(nullptr);
	}
	if (sample) AIL_release_3D_sample_handle(sample);
	buffer->Release_Ref();
	return ok ? 0 : 1;
}

inline int Run_Continuous_Removal() {
	auto wave = Loop_Wave();
	WWAudioClass audio(false);
	audio.Initialize();
	Sound3DClass *sound = audio.Create_3D_Sound("continuous_probe.wav", wave.data(), wave.size());
	if (!sound) return 2;
	sound->Set_Loop_Count(0);
	sound->Add_To_Scene();
	sound->Play();
	int16_t output[2048] = {};
	bool passed = Renegade_Miles_Mix_For_Test(output, 1024) &&
		std::any_of(std::begin(output), std::end(output), [](int16_t v) { return v != 0; });
	// Match BeaconGameObj::Stop_Armed_Sound, without skipping scene ownership.
	sound->Remove_From_Scene();
	sound->Release_Ref();
	audio.On_Frame_Update(16);
	passed = Renegade_Miles_Mix_For_Test(output, 1024) && passed;
	passed = std::all_of(std::begin(output), std::end(output), [](int16_t v) { return v == 0; }) && passed;
	AudibleSoundClass *ending = audio.Create_Sound_Effect("ending_probe.wav", wave.data(), wave.size());
	if (!ending) return 2;
	ending->Play();
	passed = Renegade_Miles_Mix_For_Test(output, 1024) && passed;
	passed = std::any_of(std::begin(output), std::end(output), [](int16_t v) { return v != 0; }) && passed;
	passed = Renegade_Miles_Mix_For_Test(output, 1024) && passed;
	passed = std::all_of(std::begin(output), std::end(output), [](int16_t v) { return v == 0; }) && passed;
	ending->Stop();
	ending->Release_Ref();
	std::printf("audio_continuous_removal=%s\n", passed ? "passed" : "failed");
	return passed ? 0 : 1;
}

inline int Run_Scene_Motion() {
	auto wave = Loop_Wave();
	WWAudioClass audio(false);
	audio.Initialize();
	SoundSceneClass *scene = audio.Get_Sound_Scene();
	if (!scene) return 2;
	int failures = 0;
	auto check = [&](bool ok, const char *step) {
		if (ok) return;
		std::fprintf(stderr, "audio_scene_motion failed at %s\n", step);
		++failures;
	};
	auto samples = [] {
		RenegadeMilesRuntimeStats stats{};
		Renegade_Miles_Get_Runtime_Stats(&stats);
		return stats.active_samples;
	};
	auto audible = [&] {
		int16_t out[512]{};
		check(Renegade_Miles_Mix_For_Test(out, 256), "mix");
		return std::any_of(std::begin(out), std::end(out), [](int16_t v) { return v != 0; });
	};
	for (int kind : {CLASSID_3D, CLASSID_PSEUDO3D}) {
		auto *parent = new Null3DObjClass;
		parent->Set_Position(Vector3(0, 0, 0));
		scene->Set_Listener_Position(Vector3(0, 0, 0));
		auto *sound = audio.Create_3D_Sound("motion.wav", wave.data(), wave.size(), kind);
		if (!sound) { parent->Release_Ref(); return 2; }
		check(sound->Get_Class_ID() == kind, "original 3D class");
		sound->Set_Loop_Count(0);
		sound->Set_DropOff_Radius(4.0f);
		sound->Attach_To_Object(parent);
		sound->Add_To_Scene();
		for (float x : {12.0f, -16.0f, 32.0f}) {
			parent->Set_Position(Vector3(x, 0, 0));
			scene->Set_Listener_Position(Vector3(x + 0.25f, 0, 0));
			audio.On_Frame_Update(17);
			check(sound->Get_Position().X == x && !sound->Is_Sound_Culled(), "attached move");
			check(samples() == 1 && audible(), "moving loop");
		}
		parent->Set_Position(Vector3(0, 0, 0));
		audio.On_Frame_Update(16);
		check(sound->Is_Sound_Culled() && !audible(), "leave radius");
		audio.Push_Active_Sound_Page(WWAudioClass::PAGE_SECONDARY);
		audio.Pop_Active_Sound_Page();
		check(sound->Is_Playing() && samples() == 0 && !audible(), "offscreen resume");
		audio.Allow_Sound_Effects(false);
		audio.Allow_Sound_Effects(true);
		check(samples() == 0, "offscreen effects re-enable");
		auto *ear = new Listener3DClass;
		ear->Set_Position(Vector3(0.5f, 0, 0));
		scene->Set_2nd_Listener(ear);
		audio.On_Frame_Update(16);
		check(!sound->Is_Sound_Culled() && samples() == 1 && audible(), "auxiliary only");
		for (float x : {2.0f, -0.5f, 0.25f, 3.0f}) {
			scene->Set_Listener_Position(Vector3(x, 0, 0));
			audio.On_Frame_Update(16);
			float closest = (x == 0.25f ? 0.25f : 0.5f);
			float expected = 1.0f - Vector3(closest, 0, 0).Quick_Length() / 4.0f;
			check(sound->Get_Runtime_Priority() == expected, "nearest priority");
			check(samples() == 1 && audible(), "one mixed voice");
		}
		scene->Set_2nd_Listener(nullptr);
		ear->Release_Ref();
		scene->Set_Listener_Position(Vector3(0, 0, 0));
		audio.On_Frame_Update(16);
		audio.Push_Active_Sound_Page(WWAudioClass::PAGE_SECONDARY);
		check(samples() == 0, "paused");
		audio.Pop_Active_Sound_Page();
		check(samples() == 1 && audible(), "onscreen resume");
		sound->Remove_From_Scene();
		sound->Release_Ref();
		parent->Release_Ref();
		audio.On_Frame_Update(16);
		check(samples() == 0, "cleanup");
	}
	// Check selection before the first playlist tick and after swapping ears.
	// All three sources are in range of both listeners, with one exact tie.
	struct PositionedSound : Sound3DClass {
		explicit PositionedSound(const Sound3DClass &source) : Sound3DClass(source) {}
		float Ear_X() const { return m_ListenerTransform.Get_Translation().X; }
	};
	auto *source = audio.Create_3D_Sound("selection.wav", wave.data(), wave.size());
	if (!source) return 2;
	for (bool fixed : {false, true}) {
		auto *ear = new Listener3DClass;
		ear->Set_Position(Vector3(1, 0, 0));
		scene->Set_Listener_Position(Vector3(-1, 0, 0));
		scene->Set_2nd_Listener(ear);
		PositionedSound *voices[3]{};
		for (int i = 0; i < 3; ++i) {
			auto *voice = voices[i] = new PositionedSound(*source);
			voice->Make_Static(fixed);
			voice->Set_Loop_Count(0);
			voice->Set_DropOff_Radius(4.0f);
			voice->Set_Position(Vector3(float(i - 1), 0, 0));
			voice->Add_To_Scene();
			check(voice->Ear_X() == (i == 2 ? 1.0f : -1.0f), "initial listener");
		}
		if (fixed) scene->Re_Partition(Vector3(-500, -500, -500), Vector3(500, 500, 500));
		for (int frame = 0; frame < 16; ++frame) {
			const float primary = frame % 2 ? 1.0f : -1.0f;
			scene->Set_Listener_Position(Vector3(primary, 0, 0));
			ear->Set_Position(Vector3(-primary, 0, 0));
			audio.On_Frame_Update(16);
			check(voices[0]->Ear_X() == -1.0f && voices[1]->Ear_X() == primary &&
			      voices[2]->Ear_X() == 1.0f, "nearest transform and primary tie");
			check(samples() == 3 && audible(), "three overlapping voices");
		}
		for (auto *voice : voices) {
			voice->Remove_From_Scene();
			voice->Release_Ref();
		}
		scene->Set_2nd_Listener(nullptr);
		ear->Release_Ref();
		audio.On_Frame_Update(16);
		check(samples() == 0, "overlap cleanup");
	}
	source->Release_Ref();
	std::printf("audio_scene_motion failures=%d\n", failures);
	return failures ? 1 : 0;
}

inline int Run_Camera_Listener() {
	WWAudioClass audio(false);
	audio.Initialize();
	auto *scene = audio.Get_Sound_Scene();
	if (!scene || scene->Peek_2nd_Listener()) return 2;
	unsigned char bytes[4096]{};
	int length = 0;
	bool passed = true;
	{
		CCameraClass camera;
		camera.Set_Transform(Matrix3D(Vector3(8, 9, 10)));
		camera.Set_Sniper_Distance(2.0f);
		camera.Set_Is_Star_Sniping(true);
		auto *ear = scene->Peek_2nd_Listener();
		passed &= ear && ear->Get_Position() == Vector3(8, 9, 8);
		camera.Set_Transform(Matrix3D(Vector3(14, 2, 7)));
		camera.Set_Is_Star_Sniping(true);
		passed &= ear && scene->Peek_2nd_Listener() == ear && ear->Get_Position() == Vector3(14, 2, 5);
		RAMFileClass file(bytes, sizeof(bytes));
		if (!file.Open(FileClass::WRITE)) return 2;
		ChunkSaveClass save(&file);
		passed &= camera.Save(save) && !save.Has_Error();
		length = file.Tell();
		file.Close();
		camera.Set_Is_Star_Sniping(false);
		passed &= scene->Peek_2nd_Listener() == nullptr;
	}
	if (length < 8 || length > int(sizeof(bytes))) return 2;
	{
		CCameraClass camera;
		camera.Set_Transform(Matrix3D(Vector3(1, 2, 3)));
		RAMFileClass source(bytes, length);
		if (!source.Open(FileClass::READ)) return 2;
		ChunkLoadClass load(&source);
		passed &= camera.Load(load) && !load.Has_Error();
		source.Close();
		auto *ear = scene->Peek_2nd_Listener();
		passed &= camera.Is_Star_Sniping() && ear && ear->Get_Position() == Vector3(1, 2, 1);
	}
	passed &= scene->Peek_2nd_Listener() == nullptr;
	auto *other = new Listener3DClass;
	{
		CCameraClass camera;
		camera.Set_Is_Star_Sniping(true);
		scene->Set_2nd_Listener(other);
		camera.Set_Is_Star_Sniping(false);
		passed &= scene->Peek_2nd_Listener() == other;
	}
	passed &= scene->Peek_2nd_Listener() == other;
	scene->Set_2nd_Listener(nullptr);
	other->Release_Ref();
	std::printf("audio_camera_listener=%s\n", passed ? "passed" : "failed");
	return passed ? 0 : 1;
}

struct LogicalObject : LogicalSoundClass {
	unsigned &destroyed;
	explicit LogicalObject(unsigned &count) : destroyed(count) {}
	~LogicalObject() override { ++destroyed; }
};

inline int Run_Logical_Removal() {
	WWAudioClass audio(false);
	audio.Initialize();
	if (audio.Get_Sound_Scene() == nullptr) return 2;
	// Exercise immediate release, also reached after audio shutdown/recreation.
	WWAudioThreadsClass::Flush_Delayed_Release_Objects();
	unsigned destroyed = 0;
	for (unsigned i = 0; i < 3; ++i) {
		LogicalObject *sound = new LogicalObject(destroyed);
		sound->Set_Single_Shot(true);
		sound->Add_To_Scene();
		sound->Set_Listener_Timestamp(0);
		sound->Release_Ref();
	}
	audio.Get_Sound_Scene()->Collect_Logical_Sounds(0);
	std::printf("audio_logical_removal=finished destroyed=%u\n", destroyed);
	return destroyed == 3 ? 0 : 1;
}

struct Object : RefCountClass {
	std::atomic<bool> *entered;
	std::atomic<unsigned> &destroyed;
	Object(std::atomic<bool> *flag, std::atomic<unsigned> &count)
		: entered(flag), destroyed(count) {}
	~Object() override {
		if (entered) entered->store(true);
		AIL_lock();
		++destroyed;
		AIL_unlock();
	}
};

inline int Run_Flush_Enqueue() {
	std::atomic<unsigned> destroyed{0};
	std::atomic<unsigned> ready{0};
	std::atomic<bool> go{false};
	// Start the worker before racing producers, isolating the queue/flush contract.
	WWAudioThreadsClass::Add_Delayed_Release_Object(new Object(nullptr, destroyed), 60000);
	std::vector<std::thread> producers;
	for (unsigned producer = 0; producer < 4; ++producer) {
		producers.emplace_back([&] {
			++ready;
			while (!go.load()) std::this_thread::yield();
			for (unsigned i = 0; i < 512; ++i)
				WWAudioThreadsClass::Add_Delayed_Release_Object(new Object(nullptr, destroyed), 60000);
		});
	}
	while (ready.load() != 4) std::this_thread::yield();
	go.store(true);
	WWAudioThreadsClass::Flush_Delayed_Release_Objects();
	for (auto &producer : producers) producer.join();
	// Check before End's additional flush can conceal a stranded late enqueue.
	const unsigned after_flush = destroyed.load();
	WWAudioThreadsClass::End_Delayed_Release_Thread();
	std::printf("audio_flush_enqueue=finished destroyed_before_end=%u expected=2049\n", after_flush);
	return after_flush == 2049 ? 0 : 1;
}

inline int Run() {
	std::atomic<bool> entered{false};
	std::atomic<unsigned> destroyed{0};
	AIL_lock();
	WWAudioThreadsClass::Add_Delayed_Release_Object(new Object(&entered, destroyed), 0);
	const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
	while (!entered.load() && std::chrono::steady_clock::now() < deadline)
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	if (!entered.load()) {
		AIL_unlock();
		WWAudioThreadsClass::End_Delayed_Release_Thread();
		return 2;
	}
	// The worker is inside destruction, waiting for our audio lock. Enqueue
	// must not wait for a list lock retained by that destructor.
	std::fprintf(stderr, "audio_release_probe=worker_destructor_entered\n");
	WWAudioThreadsClass::Add_Delayed_Release_Object(new Object(nullptr, destroyed), 0);
	AIL_unlock();
	WWAudioThreadsClass::End_Delayed_Release_Thread();
	std::printf("audio_release_probe=finished destroyed=%u\n", destroyed.load());
	return destroyed.load() == 2 ? 0 : 1;
}
}
