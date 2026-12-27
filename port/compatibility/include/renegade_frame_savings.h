#pragma once

/*
** Savings found by profiling whole frames. Each gives the same results as the
** code it replaces and can be switched off, so that one build can be timed
** with and without it on the same route.
**
** user/config/frame-savings-v1.flag holds "RVFS1 h\n" with one hexadecimal
** digit, read once at start; a missing or malformed file keeps the default.
*/
enum : unsigned {
	RENEGADE_SAVE_LIST_LOCKS = 1U,	// one atomic instead of a pthread mutex around list nodes and strings
	RENEGADE_SAVE_SLERP = 2U,		// bone interpolation without range checks that cannot fail
	RENEGADE_SAVE_LIGHT_CENSUS = 4U,	// count the static lights every 120 frames, not every frame
	RENEGADE_SAVE_TREE_BOXES = 8U,	// collision trees of meshes that come without one
	// The lock waits for its measurement on the console.
	RENEGADE_SAVE_DEFAULT = RENEGADE_SAVE_SLERP | RENEGADE_SAVE_LIGHT_CENSUS | RENEGADE_SAVE_TREE_BOXES,
	RENEGADE_SAVE_ALL = 15U
};

inline unsigned g_renegade_frame_savings = RENEGADE_SAVE_DEFAULT;

inline bool Renegade_Frame_Saving(unsigned bit)
{
	return (g_renegade_frame_savings & bit) != 0U;
}

inline bool Renegade_Frame_Savings_Parse(const char *value, unsigned size, unsigned *mask)
{
	if (value == 0 || size != 8U || value[7] != '\n') return false;
	const char prefix[] = "RVFS1 ";
	for (unsigned i = 0; i < 6U; ++i) if (value[i] != prefix[i]) return false;
	const char digit = value[6];
	unsigned parsed;
	if (digit >= '0' && digit <= '9') parsed = unsigned(digit - '0');
	else if (digit >= 'A' && digit <= 'F') parsed = unsigned(digit - 'A') + 10U;
	else return false;
	if ((parsed & ~unsigned(RENEGADE_SAVE_ALL)) != 0U) return false;
	*mask = parsed;
	return true;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
