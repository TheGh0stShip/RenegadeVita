#ifndef RENEGADE_VITA_HELP_SCREEN_H
#define RENEGADE_VITA_HELP_SCREEN_H

#include "renegade_vita_device.h"
#include "resource.h"
#include "string_ids.h"

// The controls on the EVA Help screen, in units of its 400 x 300 dialog. The
// boxes and the weapon pictures are part of the backdrop. A box with a width
// of 0 stays where the template has it.
struct RenegadeVitaHelpText { int x, y, width, height; };

struct RenegadeVitaHelpKey {
	int control_id;
	const WCHAR *vita, *pstv;
	RenegadeVitaHelpText box;
};

struct RenegadeVitaHelpCaption {
	int string_id;	// the retail caption that it replaces
	const WCHAR *text;
	RenegadeVitaHelpText box;
};

struct RenegadeVitaHelpLine {
	const WCHAR *vita, *pstv;
	RenegadeVitaHelpText box;
};

static const RenegadeVitaHelpKey Renegade_Vita_Help_Keys[] = {
	{ IDC_HELP_KEY_FORWARD, L"L stick", L"L stick", { 0, 0, 0, 0 } },
	{ IDC_HELP_KEY_BACKWARD, L"R stick", L"R stick", { 0, 0, 0, 0 } },
	{ IDC_HELP_KEY_LEFT, L"L", L"L1", { 0, 0, 0, 0 } },
	{ IDC_HELP_KEY_RIGHT, L"R", L"R1", { 0, 0, 0, 0 } },
	{ IDC_HELP_KEY_RETURN, L"START", L"START", { 0, 0, 0, 0 } },
	{ IDC_HELP_KEY_WALK, L"Square", L"Square", { 0, 0, 0, 0 } },
	{ IDC_HELP_KEY_CROUCH, L"Circle", L"Circle, L3", { 0, 0, 0, 0 } },
	{ IDC_HELP_KEY_JUMP, L"Cross", L"Cross", { 0, 0, 0, 0 } },
	{ IDC_HELP_KEY_OBJECTIVES, L"START", L"START", { 0, 0, 0, 0 } },
	{ IDC_HELP_KEY_NEXT_WEAPON, L"D-pad Right", L"D-pad Right", { 0, 0, 0, 0 } },
	{ IDC_HELP_KEY_ACTION, L"Triangle", L"Triangle", { 0, 0, 0, 0 } },
	{ IDC_HELP_KEY_CYCLE_POGS, L"SELECT", L"SELECT", { 0, 0, 0, 0 } },
	{ IDC_HELP_KEY_WEAPON1, L"D-pad Left / Right", L"D-pad Left / Right", { 78, 28, 70, 20 } },
	{ IDC_HELP_KEY_WEAPON2, L"", L"", { 0, 0, 0, 0 } },
	{ IDC_HELP_KEY_WEAPON3, L"", L"", { 0, 0, 0, 0 } },
	{ IDC_HELP_KEY_WEAPON4, L"", L"", { 0, 0, 0, 0 } },
	{ IDC_HELP_KEY_WEAPON5, L"", L"", { 0, 0, 0, 0 } },
};

static const RenegadeVitaHelpCaption Renegade_Vita_Help_Captions[] = {
	{ IDS_MENU_TEXT840, L"Move", { 184, 101, 44, 10 } },
	{ IDS_MENU_TEXT841, L"Look", { 184, 160, 44, 10 } },
	{ IDS_MENU_TEXT842, L"Scope, detonate", { 58, 143, 74, 10 } },
	{ IDS_MENU_TEXT843, L"Fire", { 279, 148, 32, 10 } },
	{ IDS_MENU_TEXT844, L"Reload", { 132, 202, 46, 10 } },
	{ IDS_MENU_TEXT847, L"EVA", { 242, 239, 36, 12 } },
};

static const RenegadeVitaHelpLine Renegade_Vita_Help_Lines[] = {
	{ L"%sRear touch or SELECT+Circle: view", L"%sR3 or SELECT+Circle: view", { 64, 91, 116, 9 } },
	{ L"%sD-pad Up/Down: zoom", L"%sD-pad Up/Down: zoom", { 64, 100, 118, 9 } },
	{ L"%sSELECT+D-pad Up: map", L"%sSELECT+D-pad Up: map", { 64, 109, 116, 9 } },
	{ L"%sSELECT+D-pad Down: objectives", L"%sSELECT+D-pad Down: objectives", { 64, 118, 116, 9 } },
	{ L"%sSELECT+Square: quicksave", L"%sSELECT+Square: quicksave", { 64, 127, 116, 9 } },
};

enum {
	RENEGADE_VITA_HELP_KEY_COUNT = sizeof(Renegade_Vita_Help_Keys) / sizeof(Renegade_Vita_Help_Keys[0]),
	RENEGADE_VITA_HELP_CAPTION_COUNT = sizeof(Renegade_Vita_Help_Captions) / sizeof(Renegade_Vita_Help_Captions[0]),
	RENEGADE_VITA_HELP_LINE_COUNT = sizeof(Renegade_Vita_Help_Lines) / sizeof(Renegade_Vita_Help_Lines[0])
};

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
