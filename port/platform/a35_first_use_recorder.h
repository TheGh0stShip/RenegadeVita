#pragma once

// Notes which files play had to read, and prepares them on the mission's next
// loading screen, so that a hitch happens at most once per console. Nothing is
// written while a frame of play is running: the owner saves when the game is
// paused, when the console resumes and when the mission ends.

#include "a35_first_use_list.h"
#include "assetmgr.h"
#include "ffactory.h"
#include "wwfile.h"
#include "renegade_mission_ranks.h" // RENEGADE_STORE_REPLACE
#include <atomic>
#include <pthread.h>
#include <sys/stat.h>
#include <unordered_set>
#include <vector>
#if defined(__vita__)
#include <psp2/kernel/processmgr.h>
#else
#include <chrono>
#endif

class A35FirstUseRecorder {
public:
	struct Prepared { unsigned named, present, loaded, missing; bool stopped; };

	static A35FirstUseRecorder &Get()
	{
		static A35FirstUseRecorder recorder;
		return recorder;
	}

	static uint64_t Now()
	{
#if defined(__vita__)
		return sceKernelGetProcessTimeWide();
#else
		return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(
			std::chrono::steady_clock::now().time_since_epoch()).count());
#endif
	}

	const A35FirstUseList &List() const { return list; }
	unsigned Noted() const { return noted; }

	// On the loading screen. An empty folder switches the recorder off.
	bool Begin(const char *archive, const char *folder)
	{
		playing = false;
		list.Clear();
		mission = archive != nullptr ? archive : "";
		noted = 0U;
		changed = handed_out = false;
		path.clear();
		if (mission.empty() || folder == nullptr || *folder == 0) return false;
		(void)mkdir(folder, 0777);
		path = std::string(folder) + "/" + mission.substr(0U, mission.rfind('.')) + ".first-use";
		RENEGADE_STORE_RECOVER(path.c_str());
		std::FILE *file = std::fopen(path.c_str(), "rb");
		if (file == nullptr) return false;
		const bool read = list.Read(file, mission.c_str());
		std::fclose(file);
		return read;
	}

	// True only while a frame of the mission runs.
	void Playing(bool on)
	{
		// Other threads compare it: written once, before play starts.
		if (on && !pthread_equal(player, pthread_self())) player = pthread_self();
		playing = on && !path.empty();
	}

	// Test help gave the player every weapon: what only that brings into view
	// says nothing about the mission.
	void Weapons_Handed_Out() { handed_out = true; }

	template<class Visitor>
	void For_Each_Sound(Visitor visit) const
	{
		for (unsigned i = 0U; i < list.Count(); ++i) if (list.Kind(i) == 's') visit(list.Name(i));
	}

	bool Active() const { return playing && pthread_equal(player, pthread_self()); }

	void Note(char kind, const char *name, uint64_t us)
	{
		if (!Active()) return;
		const char *leaf = name != nullptr ? name : "";
		for (const char *c = leaf; *c != 0; ++c) if (*c == '/' || *c == '\\' || *c == ':') leaf = c + 1;
		if (handed_out && (!strncasecmp(leaf, "f_", 2U) || !strncasecmp(leaf, "w_", 2U) ||
				!strncasecmp(leaf, "xg_ion", 6U))) return;
		if (!list.Add(kind, leaf, us < UINT32_MAX ? static_cast<uint32_t>(us) : UINT32_MAX)) return;
		++noted;
		changed = true;
	}

	// The file does not hold what the list holds.
	bool Unsaved() const { return changed && !path.empty(); }

	// Writes the list if it changed. Returns the names written.
	unsigned Save()
	{
		playing = false;
		if (!changed || path.empty()) return 0U;
		const std::string text = list.Write(mission.c_str()), fresh = path + ".new";
		std::FILE *file = std::fopen(fresh.c_str(), "wb");
		bool written = file != nullptr && std::fwrite(text.data(), 1U, text.size(), file) == text.size();
		if (file != nullptr) written = std::fclose(file) == 0 && written;
		if (written) written = RENEGADE_STORE_REPLACE(fresh.c_str(), path.c_str());
		if (!written) { (void)std::remove(fresh.c_str()); return 0U; }
		changed = false;
		return list.Count();
	}

	// Loads the listed models and animations that the level does not have yet,
	// as play would. A name that no archive holds any more leaves the list.
	template<class Continue>
	Prepared Prepare_Models(Continue go_on)
	{
		Prepared result = {};
		WW3DAssetManager *const assets = WW3DAssetManager::Get_Instance();
		static uint16_t order[A35FirstUseList::Capacity];
		std::vector<uint16_t> gone;
		result.named = list.Order('m', order);
		for (unsigned i = 0U; i < result.named && assets != nullptr; ++i) {
			const char *const name = list.Name(order[i]);
			if (loaded.count(Key(name)) != 0U) { ++result.present; continue; }
			if (!go_on()) { result.stopped = true; break; }
			if (assets->Load_3D_Assets(name)) ++result.loaded;
			else gone.push_back(order[i]);
		}
		result.missing = static_cast<unsigned>(gone.size());
		std::sort(gone.rbegin(), gone.rend());
		for (const uint16_t i : gone) list.Remove(i);
		if (!gone.empty()) changed = true;
		return result;
	}

	// From the asset manager: which files the level already has.
	void Asset_File(const char *name, bool ok, uint64_t us)
	{
		if (!ok || name == nullptr) return;
		loaded.insert(Key(name));
		Note('m', name, us);
	}
	void Assets_Freed() { loaded.clear(); }
	// Has the level read this file already?
	bool Has(const char *name) const { return loaded.count(Key(name)) != 0U; }

	// From the sound file factory: no prepared image exists for this name.
	void Sound_File(const char *name, FileClass *file)
	{
		if (Active() && file != nullptr && file->Is_Available()) Note('s', name, 0U);
	}

private:
	A35FirstUseList list;
	std::string mission, path;
	std::unordered_set<uint32_t> loaded;
	pthread_t player = pthread_t();
	unsigned noted = 0U;
	std::atomic<bool> playing{false}; // also read by the threads that stream music
	bool changed = false, handed_out = false;

	static uint32_t Key(const char *name)
	{
		const char *leaf = name;
		for (const char *c = name; *c != 0; ++c) if (*c == '/' || *c == '\\') leaf = c + 1;
		uint32_t hash = 2166136261U;
		for (; *leaf != 0; ++leaf)
			hash = (hash ^ static_cast<unsigned char>(*leaf >= 'A' && *leaf <= 'Z' ? *leaf + 32 : *leaf)) * 16777619U;
		return hash;
	}
};

// Loads as the original does and tells the recorder.
class A35RecordingAssetManager : public WW3DAssetManager {
public:
	// The base class frees its assets without calling Free_Assets below.
	~A35RecordingAssetManager() override { A35FirstUseRecorder::Get().Assets_Freed(); }
	using WW3DAssetManager::Load_3D_Assets;
	bool Load_3D_Assets(const char *filename) override
	{
		const uint64_t start = A35FirstUseRecorder::Now();
		const bool ok = WW3DAssetManager::Load_3D_Assets(filename);
		A35FirstUseRecorder::Get().Asset_File(filename, ok, A35FirstUseRecorder::Now() - start);
		return ok;
	}
	void Free_Assets() override
	{
		WW3DAssetManager::Free_Assets();
		A35FirstUseRecorder::Get().Assets_Freed();
	}
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
