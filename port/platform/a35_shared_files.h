#pragma once

// The session's asset store (renegade_asset_store.h): started once at the
// menu, finished at the latest on the first loading screen, kept to the end.
//
// With the shared files in memory, the loading screen can do again what the
// original did before every level: read the whole list of files that any level
// may need. From the card that takes seven seconds, from memory well under one.
// All calls belong to the game thread.

#include "a35_first_use_recorder.h"
#include "assetmgr.h"
#include "renegade_asset_store.h"
#include "renegade_file_factory.h"
#include "renegade_paths.h"
#include <new>

class A35SharedFiles {
public:
	struct Prepared {
		unsigned named, present, loaded, failed;
		bool stopped;
		// The completed store owns the immutable list for the session. Keep
		// a bounded sample even when a malformed archive rejects every load.
		static constexpr unsigned SampleLimit = 4U;
		const char *rejected[SampleLimit];
	};

	static A35SharedFiles &Get()
	{
		// Files may still be read while the process ends, so it is never freed.
		static A35SharedFiles *const shared = new A35SharedFiles;
		return *shared;
	}

	bool Tried() const { return tried; }
	bool Ready() const { return store.Finished(); }
	bool Started() const { return store.Started(); }
	RenegadeAssetStore::Statistics Get_Statistics() const { return store.Get_Statistics(); }

	// Once per session. A successful reader keeps its block until exit.
	// On failure the caller can free it and reads continue from the card.
	bool Start(const RenegadePathRoots &roots, const char *const *archives, unsigned count,
		void *memory, size_t bytes)
	{
		if (tried) return store.Started();
		tried = true;
		RenegadeResolvedPath resolved[RenegadeAssetStore::MaxArchives];
		const char *paths[RenegadeAssetStore::MaxArchives];
		if (memory == nullptr || count > RenegadeAssetStore::MaxArchives) return false;
		for (unsigned i = 0U; i < count; ++i) {
			resolved[i] = Renegade_Resolve_Path(roots, archives[i], RENEGADE_PATH_READ);
			if (!resolved[i].success || resolved[i].confirmed_missing) return false;
			paths[i] = resolved[i].physical;
		}
		if (!store.Start(paths, count, memory, bytes)) return false;
		Renegade_File_Factory_Set_Asset_Store(&store);
		return true;
	}

	void Hold(bool wait) { store.Hold(wait); }

	// For a loading screen: until the thread is through, or the time is up. Then
	// the rest waits for the next menu or loading screen, and not in play.
	template<class Meanwhile>
	unsigned Finish(unsigned limit_ms, Meanwhile meanwhile)
	{
		if (!store.Started() || store.Finished()) return 0U;
		const uint64_t start = A35FirstUseRecorder::Now();
		unsigned waited = 0U;
		store.Hold(false);
		while (!store.Finished() && waited < limit_ms) {
			meanwhile();
			usleep(5000);
			waited = static_cast<unsigned>((A35FirstUseRecorder::Now() - start) / 1000U);
		}
		if (!store.Finished()) store.Hold(true);
		return waited;
	}

	// Loads the listed files that the level does not have yet, as their first
	// use would. Nothing is created or played.
	template<class Continue>
	Prepared Load_Listed(Continue go_on) const
	{
		Prepared result = {};
		WW3DAssetManager *const assets = WW3DAssetManager::Get_Instance();
		if (assets == nullptr) return result;
		store.For_Each_Listed([&](const char *file) {
			++result.named;
			if (A35FirstUseRecorder::Get().Has(file)) { ++result.present; return true; }
			if (!go_on()) { result.stopped = true; return false; }
			if (assets->Load_3D_Assets(file)) ++result.loaded;
			else {
				if (result.failed < Prepared::SampleLimit) result.rejected[result.failed] = file;
				++result.failed;
			}
			return true;
		});
		return result;
	}

private:
	RenegadeAssetStore store;
	bool tried = false;
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
