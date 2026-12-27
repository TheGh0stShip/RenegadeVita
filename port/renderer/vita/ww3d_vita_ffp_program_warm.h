#pragma once

// Loading-time pre-warm and first-use telemetry for vitaGL fixed-function
// programs (vitagl-ffp-program-cache.patch, vitagl-ffp-program-set.patch).
// Every program a draw can select ships in the executable
// (ww3d_vita_ffp_program_pack.h); the likely ones and their blended variants
// are created at start. Vita-only; see ww3d_vita_ffp_program_keys.h for the
// record of programs that were not in the pack.

namespace RenegadeVitaFfpProgramWarm {

// vitaGL counter indices returned by vglRenegadeGetFfpStats. The order must
// match the RENEGADE_FFP_STAT_* enum in vitagl-ffp-program-set.patch
// (host test test_vita_ffp_program_cache checks it).
enum Stat {
	STAT_VERSION,
	STAT_VERT_COMPILES,
	STAT_FRAG_COMPILES,
	STAT_VERT_DISK_LOADS,
	STAT_FRAG_DISK_LOADS,
	STAT_DISK_REJECTS,
	STAT_COMPILE_US,
	STAT_DISK_US,
	STAT_MASK_CHANGES,
	STAT_VERT_REPATCHES,
	STAT_FRAG_REPATCHES,
	STAT_PREWARM_VERT,
	STAT_PREWARM_FRAG,
	STAT_VERT_CACHE_SIZE,
	STAT_FRAG_CACHE_SIZE,
	STAT_COMPILE_MAX_US,
	STAT_PREWARM_BYTES,
	STAT_VERT_BUILTIN,
	STAT_FRAG_BUILTIN,
	STAT_BUILTIN_US,
	STAT_VERT_LINKS,
	STAT_FRAG_LINKS,
	STAT_LINK_US,
	STAT_LINK_MAX_US,
	STAT_LINK_FAILURES,
	STAT_EVENTS_LOST,
	STAT_COUNT
};

#if defined(__vita__)
// Once, after vglInit: open the program pack and create the likely programs,
// their blended variants and every recorded program in vitaGL. Disabled by
// ux0:data/renegade/user/config/ffp-prewarm-v1.flag containing "RVPW1 0\n"
// (the pack stays available; recording and telemetry continue).
void Prewarm_From_Record(const char *owner);
// On loading screens and shutdown: add the programs now resident in vitaGL
// that did not come from the pack to the persistent record (written only
// when it grew), and close the first-use account of the level just played.
// The first loading screen also unpacks the rest of the program pack.
void Record_Resident_Keys(const char *owner);
// The loading screen of this level is about to end: first uses from here on
// are reported as play.
void Level_Ready(const char *label);
// Every presented frame: one line per program first used after the loading
// screen, with its key and cost. "kind=compile" and "kind=storage" must never
// appear in play. Development checkpoints also run a requested program batch
// from here, one program per frame.
void End_Frame(unsigned frame);
// Every 120 presented frames: first-use compile/disk-load breadcrumb.
void Sample_Window(unsigned frame);
#endif

} // namespace RenegadeVitaFfpProgramWarm

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
