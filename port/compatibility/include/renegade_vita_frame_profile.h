#pragma once

// Per-frame subsystem timing for the Vita game thread.
//
// The original engine already brackets its subsystems with WWPROFILE scopes
// (CombatManager::Think, Bullets, Game Obj Think, Scene, Soldier Think,
// PhysicsScene, WWAudio, ...). Desktop builds compiled them only with
// WWDEBUG into a hierarchical, single-threaded profiler. On Vita the staged
// wwprofile.h routes them here instead: a flat, inclusive, main-thread-only
// accumulator keyed by the scope's name pointer. Nested scopes therefore
// each report their own inclusive time; children are not subtracted.
//
// Many original scopes sit on per-object, per-wheel, per-integration-step or
// per-draw paths, so one frame can open thousands of them. Every scope is
// counted, but only the first two calls of a scope in a frame are timed
// exactly, or the first eight if the previous frame had no more than eight;
// later calls are timed with probability 1/16 and the scope's frame time is
// the exact part plus the sampled mean times the remaining calls.
// Once-per-frame subsystem scopes therefore stay exact, while the clock (a
// kernel call on Vita) is read for a bounded share of hot scopes.
//
// Development checkpoint builds collect from the start, builds for play do
// not. ux0:data/renegade/user/config/frame-profile-v1.flag = "RVFP1 0|1\n"
// switches either kind at launch.
// Every 120 profiled frames one "A3.6 frame-profile:" line reports the top
// scopes by window time plus the breakdown of the window's worst frame.
// Disabled collection costs one load and branch per scope.

#include <stdint.h>

#if defined(RENEGADE_VITA_FRAME_PROFILE)

extern bool g_renegade_frame_profile_active;

// Only checkpoint builds instantiate this in the DX8 boundary. Other
// users of this shared header never need the checkpoint definition.
class RenegadeTextureRequestProfile {
	const char *name = nullptr;
	uint32_t start = 0;
public:
	explicit RenegadeTextureRequestProfile(const char *filename);
	~RenegadeTextureRequestProfile();
	RenegadeTextureRequestProfile(const RenegadeTextureRequestProfile &) = delete;
	RenegadeTextureRequestProfile &operator=(const RenegadeTextureRequestProfile &) = delete;
};

// Named WW3D requests may recurse. Record the outer interval only.
struct RenegadeLoadCounters {
	uint64_t clocks;
	uint32_t releases, preemptions, valid;
};
class RenegadeW3DLoadProfile {
	RenegadeLoadCounters before;
	bool active;
	bool found = false;
	uint32_t start = 0, lookup = 0;
public:
	RenegadeW3DLoadProfile();
	~RenegadeW3DLoadProfile();
	RenegadeW3DLoadProfile(const RenegadeW3DLoadProfile &) = delete;
	RenegadeW3DLoadProfile &operator=(const RenegadeW3DLoadProfile &) = delete;
	void Found();
	void Finish(const char *name, bool ok);
};

// Counts one scope entry on the profiled thread. Returns 0 when this entry
// is not timed, otherwise an opaque token to pass to End.
uint64_t Renegade_Frame_Profile_Begin(const char *name);
void Renegade_Frame_Profile_End(uint64_t token);
// Reads the flag, records the calling thread as the profiled game thread and
// logs the measured cost of the candidate clock reads once.
void Renegade_Frame_Profile_Configure(void);
// Opens one game frame, discarding scopes recorded since the previous frame
// closed (loading, pause and skipped iterations are not attributed).
void Renegade_Frame_Profile_Begin_Frame(void);
// Closes one game frame; logs every 120 profiled frames.
void Renegade_Frame_Profile_End_Frame(uint32_t frame_us);
void Renegade_Frame_Profile_Stages(uint64_t begin, uint64_t simulation,
	uint64_t render, uint64_t end);

// Sequential boundaries in the resident WWAudio loader. Only the game
// thread measures loads during a profiled frame. No file writes in the loader.
class RenegadeSoundRequestProfile {
public:
	explicit RenegadeSoundRequestProfile(const char *name);
	~RenegadeSoundRequestProfile();
	RenegadeSoundRequestProfile(const RenegadeSoundRequestProfile &) = delete;
	RenegadeSoundRequestProfile &operator=(const RenegadeSoundRequestProfile &) = delete;
private:
	bool active;
	const char *previous;
};

// A successful idle-stream reposition is included in the Open interval.
void Renegade_Frame_Profile_Archive_Seek(uint32_t elapsed_us);
class RenegadeSoundLoadProfile {
public:
	enum Phase { Open, Allocate, Read, Lock, Publish, Close, Count };
	RenegadeSoundLoadProfile();
	void Mark(Phase phase);
	void Finish(const char *name, int bytes, bool ok);
private:
	bool active;
	uint32_t last;
	uint32_t elapsed[Count];
	uint32_t seeks, seek_us;
	RenegadeLoadCounters before;
};

// One ray through the whole scene, charged to the code that cast it. Time up
// to Moving_Objects() is the static world, the rest the moving objects. The
// few rays through a collected collision region count as static.
class RenegadeRayProfile {
public:
	explicit RenegadeRayProfile(const void *caller);
	~RenegadeRayProfile();
	void Moving_Objects();
	RenegadeRayProfile(const RenegadeRayProfile &) = delete;
	RenegadeRayProfile &operator=(const RenegadeRayProfile &) = delete;
private:
	int record;
	uint32_t start, moving;
};

class RenegadeVitaFrameProfileScope {
public:
	explicit RenegadeVitaFrameProfileScope(const char *name)
		: Token(g_renegade_frame_profile_active ? Renegade_Frame_Profile_Begin(name) : 0U) {}
	~RenegadeVitaFrameProfileScope()
	{
		if (Token != 0U) Renegade_Frame_Profile_End(Token);
	}

private:
	RenegadeVitaFrameProfileScope(const RenegadeVitaFrameProfileScope &);
	RenegadeVitaFrameProfileScope &operator=(const RenegadeVitaFrameProfileScope &);
	uint64_t Token;
};

#define RENEGADE_FRAME_PROFILE_CONCAT2(a, b) a##b
#define RENEGADE_FRAME_PROFILE_CONCAT(a, b) RENEGADE_FRAME_PROFILE_CONCAT2(a, b)
#define RENEGADE_FRAME_PROFILE(name) \
	RenegadeVitaFrameProfileScope RENEGADE_FRAME_PROFILE_CONCAT(_renegade_frame_profile_, __LINE__)(name)

#else

#define RENEGADE_FRAME_PROFILE(name) do {} while (0)

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
