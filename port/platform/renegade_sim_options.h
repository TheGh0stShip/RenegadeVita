#pragma once

/*
** RVSM1 repeated work of the simulation whose outcome is already known.
**
** The results are the original ones; the switch is there to measure one build both ways.
**
** ux0:data/renegade/user/config/sim-options-v1.flag containing "RVSM1 <digit>\n" selects:
**   1 dirty bits that all clients already hold are not written again (wwnet/networkobject.cpp)
**   2 an oriented and an aligned box test their face axes first (wwmath/colmathobbobb.cpp)
** The digits add up. "RVSM1 0\n" does everything as the original does, "RVSM1 3\n" is the
** default. A missing or malformed file keeps the default.
*/

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define RENEGADE_SIM_OPTIONS_FLAG_PATH "ux0:data/renegade/user/config/sim-options-v1.flag"

enum
{
	RENEGADE_SIM_OPTION_DIRTY_BITS = 0x01,
	RENEGADE_SIM_OPTION_BOX_AXES = 0x02,
	RENEGADE_SIM_OPTIONS_ALL = 0x03
};

extern bool g_renegade_skip_known_dirty_bits;
extern bool g_renegade_box_face_axes_first;

inline void Renegade_Sim_Options_Apply(unsigned int options)
{
	g_renegade_skip_known_dirty_bits = (options & RENEGADE_SIM_OPTION_DIRTY_BITS) != 0U;
	g_renegade_box_face_axes_first = (options & RENEGADE_SIM_OPTION_BOX_AXES) != 0U;
}

inline unsigned int Renegade_Sim_Options_Parse(const char *value, size_t size)
{
	if (value == NULL || size != 8U || memcmp(value, "RVSM1 ", 6U) != 0 || value[7] != '\n' ||
		value[6] < '0' || value[6] > '0' + RENEGADE_SIM_OPTIONS_ALL) return RENEGADE_SIM_OPTIONS_ALL;
	return static_cast<unsigned int>(value[6] - '0');
}

inline unsigned int Renegade_Sim_Options_Read(const char *path)
{
	FILE *file = fopen(path, "rb");
	if (file == NULL) return RENEGADE_SIM_OPTIONS_ALL;
	char value[9] = {};
	const size_t size = fread(value, 1U, sizeof(value), file);
	const bool read_ok = ferror(file) == 0;
	fclose(file);
	return read_ok ? Renegade_Sim_Options_Parse(value, size) : RENEGADE_SIM_OPTIONS_ALL;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
