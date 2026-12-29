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
#include "ww3d.h"
#include "ccamera.h"
#include "chunkio.h"
#include "ramfile.h"
#include "ffactory.h"
#include "renegade_miles_runtime_stats.h"
#include "renegade_miles_test.h"
#include "a35_start_sounds.h"
#include <algorithm>
#include <vector>
#include <string>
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

// Exercise scene ownership, listener space, WWAudio's volume ramp and the
// native mixer together. Loop_Wave contains a constant mono sample of 4096.
inline int Run_Spatial_Mix() {
	auto wave = Loop_Wave();
	WWAudioClass audio(false);
	audio.Initialize();
	auto *scene = audio.Get_Sound_Scene();
	if (!scene) return 2;
	audio.Set_Sound_Effects_Volume(1.0f);
	scene->Set_Listener_Transform(Matrix3D(1));
	auto *sound = audio.Create_3D_Sound("spatial.wav", wave.data(), wave.size(), CLASSID_3D);
	if (!sound || sound->Get_Class_ID() != CLASSID_3D) return 3;
	sound->Set_Type(AudibleSoundClass::TYPE_SOUND_EFFECT);
	sound->Set_Loop_Count(0);
	sound->Set_Volume(0.8f);
	sound->Set_DropOff_Radius(20.0f);
	sound->Set_Max_Vol_Radius(2.0f);
	unsigned failures = 0, checks = 0;
	auto check = [&](const char *step, int left, int right, bool update = true) {
		if (update) audio.On_Frame_Update(16);
		int16_t out[2] = {};
		bool ok = Renegade_Miles_Mix_For_Test(out, 1) && out[0] == left && out[1] == right;
		std::printf("spatial %s pcm=%d/%d expected=%d/%d ok=%d\n",
			step, out[0], out[1], left, right, ok);
		++checks;
		failures += !ok;
	};
	const int full = int(4096.0f * (101.0f / 127.0f));
	const int half = int(4096.0f * (50.0f / 127.0f));
	const int edge = int(4096.0f * ((50.0f / 127.0f) * (2.0f / 18.5f)));
	sound->Set_Position(Vector3(18.5f, 0, 0));
	sound->Add_To_Scene();
	check("first-block", edge, edge, false);
	sound->Set_Position(Vector3(1, 0, 0));
	check("front", full, full);
	sound->Set_Position(Vector3(0, -1, 0));
	check("right", 0, full);
	sound->Set_Position(Vector3(0, 1, 0));
	check("left", full, 0);
	Matrix3D turned(1);
	turned.Rotate_Z(WWMATH_PI);
	scene->Set_Listener_Transform(turned);
	check("turn", 0, full);
	scene->Set_Listener_Transform(Matrix3D(1));
	sound->Set_Position(Vector3(0, 0, 1));
	check("above", full, full);
	sound->Set_Position(Vector3(18.5f, 0, 0));
	check("edge", edge, edge);
	// This diagonal is audible by the scene's sphere test but Quick_Length
	// estimates 20.0625. Its louder channel must match the axial level.
	sound->Set_Position(Vector3(17, 6, 4));
	check("diagonal", 178, 116);
	sound->Set_Position(Vector3(WWMath::Sqrt(341.0f), 0, 0));
	check("same-distance", 178, 178);
	sound->Set_Position(Vector3(18.5f, 0, 0));
	check("edge-repeat", edge, edge);
	scene->Set_Listener_Position(Vector3(18, 0, 0));
	check("return", full, full);
	sound->Set_Volume(0.8f);
	scene->Set_Listener_Position(Vector3(0, 0, 0));
	check("edge-again", edge, edge);
	audio.Set_Sound_Effects_Volume(0.5f);
	scene->Set_Listener_Position(Vector3(18, 0, 0));
	check("category", half, half);
	// Reading a voice must not feed the scaled hardware level back into it.
	float observed = sound->Get_Volume();
	failures += observed != 50.0f / 127.0f;
	audio.Set_Sound_Effects_Volume(1.0f);
	check("readback-first-block", full, full, false);
	check("readback", full, full);
	scene->Set_Listener_Position(Vector3(0, 0, 0));
	check("before-cull", edge, edge);
	scene->Set_Listener_Position(Vector3(-10, 0, 0));
	check("culled", 0, 0);
	scene->Set_Listener_Position(Vector3(18, 0, 0));
	// Only update the scene. There is a real interval before the playlist
	// update during which the mixer can consume the reacquired handle.
	struct SceneProbe : SoundSceneClass {
		static void Tick(SoundSceneClass *s) {
			auto update = &SceneProbe::On_Frame_Update;
			(s->*update)(16);
		}
	};
	SceneProbe::Tick(scene);
	check("reacquire-first-block", full, full, false);
	check("reacquire", full, full);
	sound->Fade_Out(64);
	WW3D::Sync(WW3D::Get_Sync_Time() + 16U);
	const int three_quarters = int(4096.0f * (76.0f / 127.0f));
	check("fade", three_quarters, three_quarters);
	audio.Set_Sound_Effects_Volume(0.5f);
	WW3D::Sync(WW3D::Get_Sync_Time() + 16U);
	const int quarter = int(4096.0f * (25.0f / 127.0f));
	check("fade-category", quarter, quarter);
	WW3D::Sync(WW3D::Get_Sync_Time() + 32U);
	check("fade-stop", 0, 0);
	sound->Remove_From_Scene();
	sound->Release_Ref();
	audio.On_Frame_Update(16);
	std::printf("spatial_mix checks=%u failures=%u\n", checks, failures);
	return failures ? 1 : 0;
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

		// The same level voice survives EVA Resume, but Quit must leave it
		// paused until the level owner disposes of the primary playlist.
		for (bool resume : {true, false}) {
			audio.Set_Active_Sound_Page(WWAudioClass::PAGE_SECONDARY);
			check(sound->Get_State() == AudibleSoundClass::STATE_PAUSED && samples() == 0,
				"EVA pause");
			audio.Finish_Menu_Sound_Page(resume);
			check(audio.Get_Active_Sound_Page() == WWAudioClass::PAGE_PRIMARY &&
				audio.Get_Playlist_Count() == 1 && audio.Peek_Playlist_Entry(0) == sound,
				"EVA playlist owner");
			check(sound->Get_State() == (resume ? AudibleSoundClass::STATE_PLAYING :
				AudibleSoundClass::STATE_PAUSED), "EVA voice state");
			check(samples() == (resume ? 1 : 0) && audible() == resume, "EVA mix");
		}
		audio.Push_Active_Sound_Page(WWAudioClass::PAGE_PRIMARY);
		audio.Flush_Playlist(WWAudioClass::PAGE_PRIMARY);
		audio.Pop_Active_Sound_Page();
		check(sound->Get_State() == AudibleSoundClass::STATE_STOPPED &&
			audio.Get_Playlist_Count() == 0 && samples() == 0, "EVA teardown");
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
	std::atomic<bool> locked{false};
	WWAudioThreadsClass::Add_Delayed_Release_Object(new Object(&entered, destroyed), 0);
	// Another thread owns the audio lock while the destructor waits for it.
	// Its enqueue must not wait for a list lock retained by that destructor.
	std::thread holder([&] {
		AIL_lock();
		locked.store(true);
		const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
		while (!entered.load() && std::chrono::steady_clock::now() < deadline)
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		if (entered.load()) {
			std::fprintf(stderr, "audio_release_probe=destructor_entered\n");
			WWAudioThreadsClass::Add_Delayed_Release_Object(new Object(nullptr, destroyed), 0);
		}
		AIL_unlock();
	});
	while (!locked.load()) std::this_thread::yield();
	WWAudioThreadsClass::Release_Expired_Objects();
	holder.join();
	WWAudioThreadsClass::Release_Expired_Objects();
	std::printf("audio_release_probe=finished destroyed=%u\n", destroyed.load());
	return destroyed.load() == 2 ? 0 : 1;
}

// What a finished sound holds (models, game object references) belongs to the
// game thread: only its audio update may release it, and not before the delay.
// Every way a sound can stay silent, and how long a listener that registered
// for its end waits. -1: the end did not arrive within the limit.
struct SilentSoundProbe {
	enum Data { READABLE, ABSENT, UNREADABLE, UNDECODABLE, UNOPENABLE };
	static constexpr int WAVE_MS = 200, SILENT_MS = 2000, LIMIT_MS = 2600;

	struct ShortFile : RAMFileClass {
		using RAMFileClass::RAMFileClass;
		int Read(void *data, int bytes) override { return RAMFileClass::Read(data, bytes / 2); }
	};
	struct Files : FileFactoryClass {
		std::vector<unsigned char> wave = Loop_Wave(), cut;
		Data data = READABLE;
		unsigned requests = 0;
		Files() {
			const unsigned bytes = 48000 / 1000 * WAVE_MS * 2;
			wave.resize(44 + bytes, 1);
			const unsigned riff = bytes + 36;
			std::memcpy(wave.data() + 4, &riff, 4);
			std::memcpy(wave.data() + 40, &bytes, 4);
			cut.assign(wave.begin(), wave.begin() + wave.size() / 2);
		}
		FileClass *Get_File(const char *) override {
			++requests;
			if (data == ABSENT || (data == UNOPENABLE && requests > 1)) return nullptr;
			if (data == UNREADABLE) return new ShortFile(wave.data(), int(wave.size()));
			auto &bytes = data == UNDECODABLE ? cut : wave;
			return new RAMFileClass(bytes.data(), int(bytes.size()));
		}
		void Return_File(FileClass *file) override { delete file; }
	} files;
	struct Ended : AudioCallbackClass {
		unsigned count = 0;
		void On_Sound_Ended(SoundSceneObjClass *) override { ++count; }
	};
	WWAudioClass audio{false};
	unsigned failures = 0;

	void Frames(int ms, const Ended *until = nullptr) {
		const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
		while (std::chrono::steady_clock::now() < end && !(until && until->count)) {
			audio.On_Frame_Update(16);
			std::this_thread::sleep_for(std::chrono::milliseconds(2));
		}
	}
	AudibleSoundClass *Start(Data data, bool spatial, float distance, Ended &ended, float priority = 0.5f) {
		audio.Flush_Cache();
		files.data = data;
		files.requests = 0;
		audio.Set_Max_2D_Sound_Buffer(data == UNOPENABLE ? 64 : 1 << 20);
		AudibleSoundClass *sound = spatial ? audio.Create_3D_Sound("line.wav") : audio.Create_Sound_Effect("line.wav");
		if (!sound) return nullptr;
		sound->Set_Type(AudibleSoundClass::TYPE_SOUND_EFFECT);
		sound->Set_Priority(priority);
		sound->Set_Loop_Count(1);
		sound->Set_DropOff_Radius(20.0f);
		sound->Set_Position(Vector3(distance, 0.0f, 0.0f));
		sound->Register_Callback(AudioCallbackClass::EVENT_SOUND_ENDED, &ended);
		if (spatial) sound->Add_To_Scene(); else sound->Play();
		return sound;
	}
	// expected: 0 no sound object, -1 no end, otherwise the playing time.
	void Case(const char *name, Data data, bool spatial, int expected, float distance = 0.0f, int paused = 0) {
		Ended ended;
		const auto begin = std::chrono::steady_clock::now();
		AudibleSoundClass *sound = Start(data, spatial, distance, ended);
		if (paused && sound) {
			Frames(WAVE_MS / 4);
			audio.Set_Active_Sound_Page(WWAudioClass::PAGE_SECONDARY);
			Frames(paused);
			if (ended.count) ended.count = 100;
			audio.Set_Active_Sound_Page(WWAudioClass::PAGE_PRIMARY);
		}
		if (sound) Frames(LIMIT_MS, &ended);
		const int waited = int(std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::steady_clock::now() - begin).count());
		const int result = !sound ? 0 : ended.count ? waited : -1;
		const bool ok = expected > 0 ? ended.count == 1 && result >= expected && result < expected + 400 : result == expected;
		std::printf("sound_end case=%s result=%s ends=%u\n", name, result == 0 ? "no_object" : result < 0 ? "never" :
			waited < expected ? "early" : waited < expected + 400 ? "on_time" : "late", ended.count);
		failures += !ok;
		if (sound) {
			sound->Register_Callback(AudioCallbackClass::EVENT_NONE, nullptr);
			sound->Stop();
			sound->Remove_From_Scene();
			sound->Release_Ref();
		}
		Frames(20);
	}
	int Run() {
		audio.Initialize();
		audio.Set_File_Factory(&files, true);
		for (const bool spatial : {false, true}) {
			Case(spatial ? "readable_3d" : "readable_2d", READABLE, spatial, WAVE_MS);
			Case(spatial ? "undecodable_3d" : "undecodable_2d", UNDECODABLE, spatial, WAVE_MS);
			Case(spatial ? "unreadable_3d" : "unreadable_2d", UNREADABLE, spatial, SILENT_MS);
			Case(spatial ? "unopenable_3d" : "unopenable_2d", UNOPENABLE, spatial, WAVE_MS);
			// Retail: a preset whose file was never shipped plays nothing and
			// has no end. Ambience with such a preset stays silent for good.
			Case(spatial ? "absent_3d" : "absent_2d", ABSENT, spatial, spatial ? -1 : 0);
		}
		Case("out_of_range", READABLE, true, WAVE_MS, 500.0f);
		Case("menu_open", READABLE, false, WAVE_MS + 400, 0.0f, 400);
		audio.Allow_Sound_Effects(false);
		Case("effects_off", READABLE, false, WAVE_MS);
		audio.Allow_Sound_Effects(true);

		std::vector<AudibleSoundClass *> louder;
		Ended ignored;
		for (int i = 0; i < 2 * DEF_2D_SAMPLE_COUNT; ++i) {
			auto *sound = Start(READABLE, false, 0.0f, ignored, 1.0f);
			sound->Set_Loop_Count(INFINITE_LOOPS);
			louder.push_back(sound);
		}
		Case("no_free_voice", READABLE, false, WAVE_MS);
		for (auto *sound : louder) {
			sound->Register_Callback(AudioCallbackClass::EVENT_NONE, nullptr);
			sound->Stop();
			sound->Release_Ref();
		}
		Frames(20);
		audio.Set_File_Factory(nullptr);
		std::printf("sound_end=finished failures=%u\n", failures);
		return failures ? 1 : 0;
	}
};

inline int Run_Sound_Ends() { SilentSoundProbe probe; return probe.Run(); }

// The first update of a level starts the ambience around the player and
// releases what the level before left. The loading screen does both earlier.
inline int Run_Start_Sounds() {
	struct Files : FileFactoryClass {
		FileClass *Get_File(const char *name) override {
			auto wave = Loop_Wave();
			wave[44] = static_cast<unsigned char>(name[4]);
			held.push_back(std::move(wave));
			return new RAMFileClass(held.back().data(), int(held.back().size()));
		}
		void Return_File(FileClass *file) override { delete file; }
		std::vector<std::vector<unsigned char>> held;
	} files;
	files.held.reserve(16);
	const auto decodes = [] {
		RenegadeMilesRuntimeStats stats = {};
		Renegade_Miles_Get_Runtime_Stats(&stats);
		return stats.pcm_decodes;
	};
	unsigned in_update[2] = {}, released_early[2] = {};
	for (const bool prepare : {false, true}) {
		WWAudioClass audio(false);
		audio.Initialize();
		audio.Set_File_Factory(&files);
		unsigned released = 0;
		struct Old : RefCountClass {
			unsigned &count;
			explicit Old(unsigned &c) : count(c) {}
			~Old() override { ++count; }
		};
		WWAudioThreadsClass::Add_Delayed_Release_Object(new Old(released), 0);
		// While a level loads, the listener is not at the player yet.
		audio.Get_Sound_Scene()->Set_Listener_Position(Vector3(-900.0f, 0.0f, 0.0f));
		// Near placed, near moving, the same file again, and one out of reach.
		const char *names[] = {"amb_1.wav", "amb_2.wav", "amb_1.wav", "amb_3.wav"};
		std::vector<Sound3DClass *> placed;
		for (int i = 0; i < 4; ++i) {
			std::string name = names[i];
			name[4] = static_cast<char>(name[4] + (prepare ? 4 : 0));
			auto *sound = audio.Create_3D_Sound(name.c_str());
			if (!sound) return 2;
			sound->Set_Type(AudibleSoundClass::TYPE_SOUND_EFFECT);
			sound->Set_Loop_Count(INFINITE_LOOPS);
			sound->Set_DropOff_Radius(30.0f);
			sound->Make_Static(i != 1);
			sound->Set_Position(Vector3(i == 3 ? 300.0f : 5.0f * i, 0.0f, 0.0f));
			sound->Add_To_Scene(true);
			placed.push_back(sound);
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(5));
		A35StartSounds sounds;
		if (prepare) {
			A35_Release_Previous_Level_Sounds();
			sounds = A35_Prepare_Start_Sounds(Vector3(0.0f, 0.0f, 0.0f));
		}
		released_early[prepare] = released;
		audio.Get_Sound_Scene()->Set_Listener_Position(Vector3(0.0f, 0.0f, 0.0f));
		const unsigned before = decodes();
		audio.On_Frame_Update(16);
		in_update[prepare] = decodes() - before;
		std::printf("start_sounds prepared=%d audible=%u decoded=%u left=%u decodes_in_update=%u released_before_update=%u released=%u\n",
			prepare, sounds.audible, sounds.decoded, sounds.left, in_update[prepare], released_early[prepare], released);
		for (auto *sound : placed) { sound->Stop(); sound->Remove_From_Scene(); sound->Release_Ref(); }
		audio.On_Frame_Update(16);
		audio.Set_File_Factory(nullptr);
	}
	return in_update[0] == 2 && in_update[1] == 0 && !released_early[0] && released_early[1] == 1 ? 0 : 1;
}

inline int Run_Release_Owner() {
	struct Held : RefCountClass {
		std::atomic<unsigned> &here, &elsewhere;
		const std::thread::id game = std::this_thread::get_id();
		Held(std::atomic<unsigned> &a, std::atomic<unsigned> &b) : here(a), elsewhere(b) {}
		~Held() override { ++(std::this_thread::get_id() == game ? here : elsewhere); }
	};
	std::atomic<unsigned> here{0}, elsewhere{0};
	WWAudioClass audio(false);
	audio.Initialize();
	Held *expired = new Held(here, elsewhere), *waiting = new Held(here, elsewhere);
	std::thread([&] { WWAudioThreadsClass::Add_Delayed_Release_Object(expired, 0); }).join();
	WWAudioThreadsClass::Add_Delayed_Release_Object(waiting, 60000);
	// Longer than the longest interval of a releasing thread.
	std::this_thread::sleep_for(std::chrono::milliseconds(3500));
	const unsigned before = here.load() + elsewhere.load();
	audio.On_Frame_Update(16);
	const unsigned after = here.load();
	WWAudioThreadsClass::End_Delayed_Release_Thread();
	std::printf("audio_release_owner=finished before_update=%u after_update=%u at_end=%u other_thread=%u\n",
		before, after, here.load(), elsewhere.load());
	return before == 0 && after == 1 && here.load() == 2 && elsewhere.load() == 0 ? 0 : 1;
}
}
