#ifndef RENEGADE_VITA_LOADING_CAPS_H
#define RENEGADE_VITA_LOADING_CAPS_H

// The keys and the mouse in the retail loading pictures, in pixels of the
// 960 x 544 screen, and the button that does the same. The names are the ones
// of the default assignment; Renegade_Vita_Name_Buttons writes the current.
struct RenegadeVitaLoadingCap {
	const char *model;
	short left, top, right, bottom;
	const char *button;
};

static const RenegadeVitaLoadingCap Renegade_Vita_Loading_Caps[] = {
	{ "IF_LVL00LOAD", 56, 178, 105, 219, "START" },				// F1
	{ "IF_LVL00LOAD", 39, 227, 117, 273, "R stick" },			// the mouse
	{ "IF_LVL00LOAD", 465, 173, 547, 220, "L stick" },			// W, A, S, D
	{ "IF_LVL90LOAD", 62, 179, 110, 220, "START" },				// F1
	{ "IF_LVL90LOAD", 454, 179, 513, 220, "SELECT+D-pad Up" },	// M
	{ "IF_LVL01LOAD", 55, 226, 104, 267, "START" },				// Esc
	{ "IF_LVL02LOAD", 59, 226, 107, 268, "START" },				// Esc
	{ "IF_LVL02LOAD", 477, 175, 536, 217, "SELECT+Square" },	// F6
	{ "IF_LVL03LOAD", 53, 178, 101, 219, "START" },				// Esc
	{ "IF_LVL04LOAD", 55, 178, 104, 219, "START" },				// Esc
	{ "IF_LVL11LOAD", 256, 228, 315, 270, "SELECT+Square" },	// F6
	{ "IF_LVL94LOAD", 489, 179, 537, 220, "START" }				// Esc
};
static const unsigned RENEGADE_VITA_LOADING_CAP_COUNT =
	sizeof(Renegade_Vita_Loading_Caps) / sizeof(Renegade_Vita_Loading_Caps[0]);

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
