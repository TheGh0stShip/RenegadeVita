#pragma once

// The cover of unexplored squares on the EVA map as one line for the log, one
// hexadecimal word per row, bit x set where square x is open. No picture can be
// taken while that screen is open.
#include <stdio.h>

template <class Map> int Renegade_Format_Map_Cover(char *line, size_t size)
{
	unsigned open = 0U;
	unsigned rows[Map::CLOUD_HEIGHT] = {};
	static_assert(unsigned(Map::CLOUD_WIDTH) <= 32U, "one word per row");
	for (int y = 0; y < Map::CLOUD_HEIGHT; ++y) {
		for (int x = 0; x < Map::CLOUD_WIDTH; ++x) {
			if (!Map::Is_Cell_Visible(x, y)) continue;
			rows[y] |= 1U << x;
			++open;
		}
	}
	int used = snprintf(line, size, "open=%u of %u rows=", open,
		unsigned(Map::CLOUD_WIDTH) * unsigned(Map::CLOUD_HEIGHT));
	for (int y = 0; y < Map::CLOUD_HEIGHT && used >= 0 && size_t(used) < size; ++y) {
		used += snprintf(line + used, size - used, "%s%05x", y ? "/" : "", rows[y]);
	}
	return used;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
