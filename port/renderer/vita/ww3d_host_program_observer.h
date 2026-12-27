#pragma once

// Host engine only: writes each distinct set of inputs that would select a
// fixed-function program on the console, in the line format of
// tools/census_ffp_programs.py. Off unless RENEGADE_HOST_PROGRAM_INPUTS names
// the output file.

#if !defined(__vita__)
#include <set>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

namespace RenegadeVitaHostProgramObserver {

inline FILE *Output()
{
	static FILE *const file = []() -> FILE * {
		const char *path = getenv("RENEGADE_HOST_PROGRAM_INPUTS");
		return path != NULL && path[0] != '\0' ? fopen(path, "w") : NULL;
	}();
	return file;
}

inline bool Enabled() { return Output() != NULL; }

// stage1 is 2 for a second texture bound under any shader (indexed path).
inline void Observe(uint32_t shader_bits, bool scene_fog, bool stage0, unsigned stage1,
	bool projected)
{
	static std::set<uint64_t> seen;
	const uint64_t key = (static_cast<uint64_t>(shader_bits) << 8) | (scene_fog ? 1U : 0U) |
		(stage0 ? 2U : 0U) | (stage1 << 2) | (projected ? 16U : 0U);
	if (!seen.insert(key).second) return;
	fprintf(Output(), "%08X %d %u %d fog=%d\n", static_cast<unsigned>(shader_bits),
		stage0 ? 1 : 0, stage1, projected ? 1 : 0, scene_fog ? 1 : 0);
	fflush(Output());
}

} // namespace RenegadeVitaHostProgramObserver
#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
