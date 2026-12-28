#ifndef RENEGADE_A4_FRONTEND_LIFECYCLE_BOUNDARY_H
#define RENEGADE_A4_FRONTEND_LIFECYCLE_BOUNDARY_H

#include "always.h"

struct A4FrontendTrace
{
	bool menu_loop_active;
	bool pause_loop_active;
	bool terminal_dialog_active;
	bool reload_requested;
	bool replay_requested;
	int replay_difficulty;
	bool exit_requested;
	int exit_code;
	bool tutorial_start_latched;
	bool campaign_level_start;
	bool start_game_rejected;
	bool skirmish_selected;
	bool client_only_selected;
	bool lan_host_selected;
	bool lan_client_selected;
	bool direct_ip_requested;
	bool direct_ip_failed;
	char direct_ip_endpoint[64];
	char tutorial_map[96];
	int tutorial_team_choice;
	unsigned long tutorial_clan_id;
	unsigned movie_play_requests;
	unsigned movie_skip_requests;
	char last_movie[160];
	bool bink_initialized;
};

void A4_Frontend_Reset_Trace(void);
void A4_Frontend_Begin_Menu_Loop(void);
void A4_Frontend_End_Menu_Loop(void);
void A4_Frontend_Begin_Pause_Loop(bool terminal_dialog = false);
void A4_Frontend_Prime_WWUI_Key_Transitions(void);
bool A4_Frontend_Is_Menu_Loop_Active(void);
bool A4_Frontend_Exit_Requested(void);
int A4_Frontend_Exit_Code(void);
bool A4_Frontend_Is_Tutorial_Source(const char *map_name);
bool A4_Frontend_Is_Save_Path(const char *source);
#if !RENEGADE_VITA_M00_DEMO
bool A4_Frontend_Is_Campaign_Mission_Archive(const char *archive);
bool A4_Frontend_Resolve_Skirmish_Archive(const char *source,
	char *archive, unsigned archive_size);
bool A4_Frontend_Resolve_Single_Player_Archive(const char *source,
	char *archive, unsigned archive_size, bool *is_save);
bool A4_Frontend_Latch_Replay_Level(const char *source, int difficulty);
#endif
bool A4_Frontend_Latch_Start_Game(const char *map_name, int teamChoice, unsigned long clanID);
bool A4_Frontend_Latch_Direct_IP(const char *endpoint);
void A4_Frontend_Record_Direct_IP_Failure(void);
void A4_Frontend_Mark_Next_Start_Game_As_Campaign_Level(void);
A4FrontendTrace A4_Frontend_Get_Trace(void);
void A4_Frontend_Record_Bink_Init(bool initialized);
void A4_Frontend_Record_Bink_Play(const char *filename);
void A4_Frontend_Record_Bink_Skip(const char *filename);
void A4_Frontend_Pump_WWUI_Key_Transitions(void);
void A4_Frontend_Set_Test_WWUI_Key_State(int virtual_key, bool pressed);

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
