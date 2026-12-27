#ifndef RENEGADE_VITA_MENU_TEXT_H
#define RENEGADE_VITA_MENU_TEXT_H

#include "string_ids.h"

// The buttons of the radio pages belong to the pad and not to a function, so
// this text does not follow the assignment.
inline bool Renegade_Vita_Is_Fixed_Text(int string_id)
{
	return string_id == IDS_MENU_TEXT890;
}

// Menus, dialogs and network games: English texts of the string database that
// name PC equipment. The hints and captions of the campaign are in
// renegade_vita_tutorial_help.h. An empty text hides a caption that belongs
// to the text before it.
inline const char *Renegade_Vita_Menu_Text(int string_id, bool pstv)
{
	switch (string_id) {
	// Main menu and saving
	case IDS_MENU_TEXT056:
		return "Are you sure you want to Quit the Game?";
	case IDS_MENU_SAVE_NO_DISK_SPACE_TITLE:
		return "Low Storage Space";
	case IDS_MENU_SAVE_NO_DISK_SPACE_MSG:
		return pstv ? "Not enough storage space available to save game.  Please free some space and try again." :
			"Not enough memory card space available to save game.  Please free some space and try again.";
	case IDS_MP_UNABLE_INITIALIZE_LAN:
		return "No Network Connection";
	case IDS_MP_NO_LAN_IP_ADDRESSES_FOUND:
		return pstv ? "Connect to a network with a LAN cable or Wi-Fi and try again." :
			"Connect to a Wi-Fi network and try again.";

	// Options, Controls
	case IDS_MENU_TEXT128:
		return "Look";
	case IDS_MENU_TEXT151:
		return "Invert Look";
	case IDS_MENU_TEXT154:
		return "Look Sensitivity:";

	// Options, Video
	case IDS_MENU_TEXT740:
		return "Device:";
	case IDS_MENU_TEXT745:
		return pstv ? "The game runs at 960 x 544 and is scaled to your TV.  Adjust brightness and contrast on the TV." :
			"The game uses the full 960 x 544 screen.  Adjust brightness in the quick menu (hold the PS button).";
	case IDS_MENU_TEXT746:
		return "Resolution:";

	// Options, Performance
	case IDS_MENU_TEXT737:
		return "Curved Surfaces";
	case IDS_READ_ONLY:
		return "*Lighting and texture filtering use fixed settings in this version.";

	// Practice and network games
	case IDS_LoadScreen_Item_03_Title:
		return "START BUTTON";
	case IDS_LoadScreen_Item_03_Text:
		return "Press Start to view the Multiplayer Reference screen.";
	case IDS_MP_PURCHASE_NOD:
		return "Nod units can face this Purchase Terminal and press Triangle to buy new classes, vehicles, and equipment.\n";
	case IDS_MP_PURCHASE_GDI:
		return "GDI Units can face this Purchase Terminal and press Triangle to buy new classes, vehicles and equipment.\n";
	case IDS_MENU_TEXT889:
		return "Radio Commands:";
	case IDS_MENU_TEXT890:
		return pstv ? "Hold SELECT with L1, R1 or both, then press a button" :
			"Hold SELECT with L, R or both, then press a button";
	case IDS_MENU_TEXT892:
	case IDS_MENU_TEXT893:
	case IDS_MENU_TEXT894:
	case IDS_MENU_TEXT895:
		return "";
	case IDS_MENU_TEXT891:
		return "Controls:";
	case IDS_MENU_RADIO_KEY:
		return "Button:";
	case IDS_MENU_EXE_MISMATCH:
		return "Game version mismatch";
	case IDS_MENU_STRINGS_MISMATCH:
		return "Game text version mismatch";
	default:
		return nullptr;
	}
}

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
