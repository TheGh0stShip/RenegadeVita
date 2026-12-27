#pragma once

/*
** RVRY1 rays that end once their question is settled.
**
** Two callers of the original ray cast only ask whether the way is free: a sight check, which
** also accepts its own target, and a lamp. For them a hit in front of the target settles the
** answer, so the rest of the level and of the soldiers need not be searched for a nearer one.
** A wheel update collected the objects around the vehicle although its rays never use them.
** The answers are the original ones; the switch is there to measure one build both ways.
**
** ux0:data/renegade/user/config/ray-options-v1.flag containing "RVRY1 <digit>\n" selects:
**   1 sight checks end early (combat/smartgameobj.cpp)
**   2 lamps end early (combat/combatdazzle.cpp)
**   4 wheel updates collect no objects (wwphys/vehiclephys.cpp)
** The digits add up. "RVRY1 0\n" searches everything as the original does, "RVRY1 7\n" is the
** default. A missing or malformed file keeps the default.
*/

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define RENEGADE_RAY_OPTIONS_FLAG_PATH "ux0:data/renegade/user/config/ray-options-v1.flag"

inline unsigned int Renegade_Ray_Options_Parse(const char *value, size_t size, unsigned int all)
{
	if (value == NULL || size != 8U || memcmp(value, "RVRY1 ", 6U) != 0 || value[7] != '\n') return all;
	if (value[6] < '0' || value[6] > '9') return all;
	const unsigned int options = static_cast<unsigned int>(value[6] - '0');
	return options <= all ? options : all;
}

inline unsigned int Renegade_Ray_Options_Read(const char *path, unsigned int all)
{
	FILE *file = fopen(path, "rb");
	if (file == NULL) return all;
	char value[9] = {};
	const size_t size = fread(value, 1U, sizeof(value), file);
	const bool read_ok = ferror(file) == 0;
	fclose(file);
	return read_ok ? Renegade_Ray_Options_Parse(value, size, all) : all;
}
