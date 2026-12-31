#pragma once

// Development diagnostic: plays a mission through ordinary controller input.
// The pilot reads engine state but only ever answers with a controller sample,
// which DirectInput treats exactly like the player's own. On the console it
// is empty unless RENEGADE_VITA_DEVELOPMENT_CHECKPOINT is set. See tools/campaign_pilot/README.md.
#include <stdint.h>

// Same bit layout as SceCtrlData.buttons.
enum CampaignPilotButton : uint32_t {
	PILOT_PAD_UP = 0x10, PILOT_PAD_RIGHT = 0x20, PILOT_PAD_DOWN = 0x40, PILOT_PAD_LEFT = 0x80,
	PILOT_PAD_LTRIGGER = 0x100, PILOT_PAD_RTRIGGER = 0x200,
	PILOT_PAD_TRIANGLE = 0x1000, PILOT_PAD_CIRCLE = 0x2000,
	PILOT_PAD_CROSS = 0x4000, PILOT_PAD_SQUARE = 0x8000
};

struct CampaignPilotPad {
	uint32_t buttons = 0;
	uint8_t lx = 128, ly = 128, rx = 128, ry = 128;
};

enum CampaignPilotState {
	PILOT_IDLE,		// not started, or stopped
	PILOT_PLAYING,
	PILOT_ROUTE_DONE,	// every goal reached; still defends itself
	PILOT_BLOCKED		// a goal ran out of time; the pad is released
};

// Implemented by DirectInput. The source is asked once per Read and answers
// false to leave the player's controller alone; NULL removes it.
typedef bool (*CampaignPilotPadSource)(CampaignPilotPad &pad);
void Renegade_Set_Pad_Source(CampaignPilotPadSource source);

#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT || defined(RENEGADE_HOST_ABI_TEST)
// From the main menu: sets the original campaign flow to the entry before this
// level and lets the original Continue select it, so that the score screen and
// the next mission follow by themselves. False if the campaign has no such level.
bool Campaign_Pilot_Enter_Level(const char *archive, bool easy = false);
// Once the level is loaded. The text is a route file; it is copied. The mission
// name only labels the log.
//
// Assisted runs find crashes and blocked objectives quickly: health, armour and
// ammunition stay full, all weapons are given, and a goal that cannot be walked
// to is reached by teleport. Every use is logged as "assist ...", and scripts
// and objectives stay untouched. Unassisted runs are the evidence that a player
// can finish the mission.
bool Campaign_Pilot_Start(const char *route_text, const char *mission = "", bool assisted = false);
// Once per frame, before input is read.
CampaignPilotState Campaign_Pilot_Frame();
#if defined(RENEGADE_HOST_ABI_TEST)
// Finish this goal's input frame without starting the next goal in it.
void Campaign_Pilot_Stop_After_Goal(unsigned number);
// Continue the same pilot after saving, without replaying the completed goal.
bool Campaign_Pilot_Continue_From_Checkpoint(unsigned saved, unsigned through);
// Only the interactive host forwards the live player from ScriptZoneGameObj::Entered.
void Campaign_Pilot_Zone_Entered(int zone, int player, float x, float y, float z);
// One-based within the current attempt. Skipping a goal never completes it.
bool Campaign_Pilot_Completed_Goal(unsigned number);
#endif
// Before the level is unloaded, and to hand control back. "mission_won" and
// "restart" mean play goes on; every other reason logs the end of the session.
void Campaign_Pilot_Stop(const char *reason);
#else
inline bool Campaign_Pilot_Enter_Level(const char *, bool = false) { return false; }
inline bool Campaign_Pilot_Start(const char *, const char * = "", bool = false) { return false; }
inline CampaignPilotState Campaign_Pilot_Frame() { return PILOT_IDLE; }
inline void Campaign_Pilot_Stop(const char *) {}
#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
