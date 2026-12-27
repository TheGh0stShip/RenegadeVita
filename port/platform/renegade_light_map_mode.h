#pragma once

/*
** RVLM1 how the light maps of the level models are drawn.
**
** Most level models carry their light map twice: as a pass of its own over the finished surface,
** and as a second texture in the same pass. WW3D selects one while a model loads. The original's
** options start with the second texture on every card that takes two textures at once (the
** performance page of WWConfig, and the default of "Prelit_Mode" in commando/shutdown.cpp). WW3D
** itself starts with the extra pass, and stays there if nobody applies the options.
**
** Both variants of a model have the same textures, texture coordinates and materials, but the
** second one needs about half the passes and mixes the fog in after the light map instead of
** before. Some models (ladders, windows, the waterfall of M01) have only that one: with the extra
** pass they lose their light map and are lit by vertex.
**
** ux0:data/renegade/user/config/light-maps-v1.flag selects:
**   "RVLM1 1\n" a pass of its own
**   "RVLM1 2\n" a second texture, the default
** A missing or malformed file keeps the default. The mode counts for models loaded after it was
** set, so it is set once, before the first one.
*/

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define RENEGADE_LIGHT_MAP_MODE_FLAG_PATH "ux0:data/renegade/user/config/light-maps-v1.flag"

enum { RENEGADE_LIGHT_MAP_PASS = 1, RENEGADE_LIGHT_MAP_TEXTURE = 2 };

inline int Renegade_Light_Map_Mode_Parse(const char *value, size_t size)
{
	if (value != NULL && size == 8U && memcmp(value, "RVLM1 1\n", 8U) == 0) return RENEGADE_LIGHT_MAP_PASS;
	return RENEGADE_LIGHT_MAP_TEXTURE;
}

inline int Renegade_Light_Map_Mode_Read(const char *path)
{
	FILE *file = fopen(path, "rb");
	if (file == NULL) return RENEGADE_LIGHT_MAP_TEXTURE;
	char value[9] = {};
	const size_t size = fread(value, 1U, sizeof(value), file);
	const bool read_ok = ferror(file) == 0;
	fclose(file);
	return read_ok ? Renegade_Light_Map_Mode_Parse(value, size) : static_cast<int>(RENEGADE_LIGHT_MAP_TEXTURE);
}
