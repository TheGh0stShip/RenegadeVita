// Vita lifecycle edges reached by original frontend owners.
//
// The native runtime, rather than Commando's Win32 `mainloop.cpp`, owns the
// process loop. Keep the shared functions below at that one boundary so menu
// controls do not pull a second desktop message loop into the port.

#include "a4_frontend_lifecycle_boundary.h"
#include "renegade_vita_frame_profile.h"
#include "a31_client_connect_boundary.h"
#include "a31_demo_ending.h"

#include "IMEManager.h"
#include "dx8renderer.h"
#include "dialogmgr.h"
#include "dialogtests.h"
#include "renegadedialogmgr.h"
#include "resource.h"
#include "consolefunction.h"
#include "init.h"
#include "movie.h"
#include "scorescreen.h"
#include "savegame.h"
#include "gametype.h"
#include "gameinitmgr.h"
#include "systemsettings.h"
#include "textureloader.h"
#include "wwuiinput.h"
#if defined(__vita__) && !RENEGADE_VITA_M00_DEMO
#include "vita/a30_vita_runtime.h"
#include "dialogcontrol.h"
#include "dialogbase.h"
#endif

#include <stdio.h>
#include <string.h>

namespace {

A4FrontendTrace g_frontend_trace = {};
bool g_frontend_previous_keys[256] = {};
bool g_next_start_game_is_campaign_level = false;

class A4FrontendKeyDispatchInput final : public WWUIInputClass
{
public:
	A4FrontendKeyDispatchInput() : MousePosition(0, 0, 0) {}
	const Vector3 &Get_Mouse_Pos(void) const override { return MousePosition; }
	void Set_Mouse_Pos(const Vector3 &pos) override { MousePosition = pos; }
	bool Is_Button_Down(int) override { return false; }

private:
	Vector3 MousePosition;
};

A4FrontendKeyDispatchInput g_frontend_key_dispatcher;

void Copy_Text(char *dest, unsigned dest_size, const char *source)
{
	if (dest == NULL || dest_size == 0U) return;
	if (source == NULL) source = "";
	::strncpy(dest, source, dest_size - 1U);
	dest[dest_size - 1U] = '\0';
}

bool Is_Pressed_Key(int virtual_key)
{
	return virtual_key >= 0 && virtual_key < 256 &&
		(RenegadeVitaWWUIKeyState[virtual_key] & 0x80U) != 0U;
}

void Dispatch_Key_Message(UINT message, int virtual_key, LPARAM data = 0)
{
	LRESULT result = 0;
	g_frontend_key_dispatcher.ProcessMessage(NULL, message,
		static_cast<WPARAM>(virtual_key), data, result);
}

// The desktop repeats WM_KEYDOWN while a key is held and marks the repeats
// with bit 30. The original lists, sliders and text rely on that to scroll.
const LPARAM kRepeatedKey = 0x40000000;
const int kRepeatDelayMs = 400;
const int kRepeatPeriodMs = 40;
int g_frontend_repeat_key = 0;
int g_frontend_repeat_time = 0;

// START opens the pause screen as the original menu key, and on the desktop the
// same key closed it. The release closes it here, so the press that does so is
// over before gameplay reads the menu key again.
DialogBaseClass *g_frontend_start_dialog = NULL;

DialogBaseClass *Pause_Screen()
{
	DialogBaseClass *dialog = g_frontend_trace.pause_loop_active ?
		DialogMgrClass::Get_Active_Dialog() : NULL;
	return dialog != NULL && (dialog->Get_Dlg_ID() == IDD_MENU_EVA_ENCYCLOPEDIA ||
		dialog->Get_Dlg_ID() == IDD_MENU_CNC_REFERENCE) ? dialog : NULL;
}

bool Is_Arrow_Key(int key)
{
	return key == VK_UP || key == VK_DOWN || key == VK_LEFT || key == VK_RIGHT;
}

} // namespace

namespace IME {

void IMEManager::Activate(void) {}
void IMEManager::Deactivate(void) {}
void IMEManager::Disable(void) {}
void IMEManager::Enable(void) {}
void IMEManager::GetTargetClause(unsigned long &start, unsigned long &end)
{
	start = 0;
	end = 0;
}

} // namespace IME


void Get_Version_Number(unsigned long *major, unsigned long *minor)
{
	// The released source intentionally removed public version metadata.
	if (major != NULL) *major = 0;
	if (minor != NULL) *minor = 0;
}

void Stop_Main_Loop(int exit_code)
{
	// The Vita host loop consumes this request when it owns menu presentation.
	g_frontend_trace.exit_requested = true;
	g_frontend_trace.exit_code = exit_code;
}

// Vita has no Win32 message queue. CombatGameMode calls this while synchronously
// loading; retaining the call boundary keeps its original load ordering intact.
void Windows_Message_Handler(void) {}

// Full developer-console parsing and the score/movie presenters depend on
// desktop-only UI/media owners. These are explicit temporary single-player
// adapters; campaign difficulty is already applied by CombatManager before
// Parse_Input is reached, and Bink skip behavior remains logged by its boundary.
void ConsoleFunctionManager::Parse_Input(const char *) {}
#if !defined(RENEGADE_A4_ORIGINAL_MOVIE_OWNER)
void MovieGameModeClass::Start_Movie(const char *) {}
#endif
void SystemSettings::Apply_All(void) {}

bool CDVerifyClass::Get_CD_Path(StringClass &drive_path)
{
	drive_path = "";
	return false;
}

void CDVerifyClass::Display_UI(Observer<CDVerifyEvent> *observer)
{
	if (observer == NULL) return;
	AddObserver(*observer);
	CDVerifyEvent event(CDVerifyEvent::NOT_VERIFIED, this);
	NotifyObservers(event);
}

// The current Vita renderer performs texture decoding/upload synchronously at
// its DX8 boundary. Keep the original loader's scheduling contract explicit:
// these calls must not create a second desktop D3DX worker/queue.
bool TextureLoader::TextureLoadSuspended = false;
void TextureLoader::Init(void) {}
void TextureLoader::Deinit(void) {}
void TextureLoader::Validate_Texture_Size(unsigned &, unsigned &) {}
IDirect3DTexture8 *TextureLoader::Load_Thumbnail(const StringClass &) { return NULL; }
IDirect3DSurface8 *TextureLoader::Load_Surface_Immediate(const StringClass &, WW3DFormat, bool)
{
	return NULL;
}
void TextureLoader::Request_Thumbnail(TextureClass *) {}
void TextureLoader::Request_Background_Loading(TextureClass *) {}
void TextureLoader::Request_Foreground_Loading(TextureClass *) {}
void TextureLoader::Flush_Pending_Load_Tasks(void) {}
void TextureLoader::Update(void (*network_callback)(void))
{
	if (network_callback != NULL) network_callback();
}
bool TextureLoader::Is_DX8_Thread(void) { return true; }
void TextureLoader::Suspend_Texture_Load(void) { TextureLoadSuspended = true; }
void TextureLoader::Continue_Texture_Load(void) { TextureLoadSuspended = false; }

// The native bootstrap owns the rooted retail-data factories. This distinct
// original global is required only for optional MOD-package enumeration.
SimpleFileFactoryClass RenegadeBaseFileFactory;

// The desktop splash presenters are intentionally outside the Vita's
// single-player startup route.  Keep the original dialog types and factory
// ABI, but transition immediately into the genuine main-menu dialog instead
// of playing a Windows-era splash/video presentation.
SplashIntroMenuDialogClass::SplashIntroMenuDialogClass()
	: Timer(0.0F), MenuDialogClass(IDD_MENU_SPLASH1)
{
}

SplashIntroMenuDialogClass::~SplashIntroMenuDialogClass() = default;

void SplashIntroMenuDialogClass::On_Init_Dialog()
{
	MenuDialogClass::On_Init_Dialog();
	RenegadeDialogMgrClass::Goto_Location(RenegadeDialogMgrClass::LOC_MAIN_MENU);
	End_Dialog();
}

void SplashIntroMenuDialogClass::On_Frame_Update() {}
void SplashIntroMenuDialogClass::On_Command(int, int, DWORD) {}

SplashOutroMenuDialogClass::SplashOutroMenuDialogClass()
	: Timer(0.0F), MenuDialogClass(IDD_MENU_SPLASH2)
{
}

SplashOutroMenuDialogClass::~SplashOutroMenuDialogClass() = default;

void SplashOutroMenuDialogClass::On_Init_Dialog()
{
	MenuDialogClass::On_Init_Dialog();
	Stop_Main_Loop(0);
	End_Dialog();
}

void SplashOutroMenuDialogClass::On_Frame_Update() {}
void SplashOutroMenuDialogClass::On_Command(int, int, DWORD) {}

void A4_Frontend_Reset_Trace(void)
{
	::memset(&g_frontend_trace, 0, sizeof(g_frontend_trace));
	::memset(g_frontend_previous_keys, 0, sizeof(g_frontend_previous_keys));
	g_frontend_repeat_key = 0;
	g_frontend_start_dialog = NULL;
	g_next_start_game_is_campaign_level = false;
}

void A4_Frontend_Begin_Menu_Loop(void)
{
	g_frontend_trace.menu_loop_active = true;
	g_frontend_trace.pause_loop_active = false;
	g_frontend_trace.terminal_dialog_active = false;
	g_frontend_trace.reload_requested = false;
	g_frontend_trace.exit_requested = false;
	g_frontend_trace.replay_requested = false;
	g_frontend_trace.replay_difficulty = -1;
	g_frontend_trace.exit_code = 0;
	g_frontend_trace.tutorial_start_latched = false;
	g_frontend_trace.campaign_level_start = false;
	g_frontend_trace.start_game_rejected = false;
	g_frontend_trace.skirmish_selected = false;
	g_frontend_trace.client_only_selected = false;
	g_frontend_trace.lan_host_selected = false;
	g_frontend_trace.lan_client_selected = false;
	g_frontend_trace.tutorial_map[0] = '\0';
	g_frontend_trace.tutorial_team_choice = 0;
	g_frontend_trace.tutorial_clan_id = 0;
	::memset(g_frontend_previous_keys, 0, sizeof(g_frontend_previous_keys));
	g_frontend_repeat_key = 0;
	g_frontend_start_dialog = NULL;
}

void A4_Frontend_End_Menu_Loop(void)
{
	g_frontend_trace.menu_loop_active = false;
	g_frontend_trace.pause_loop_active = false;
	g_frontend_trace.terminal_dialog_active = false;
	::memset(g_frontend_previous_keys, 0, sizeof(g_frontend_previous_keys));
	g_frontend_repeat_key = 0;
	g_frontend_start_dialog = NULL;
}

void A4_Frontend_Begin_Pause_Loop(bool terminal_dialog)
{
	// Preserve the original launch identity and any pending exit request.
	g_frontend_trace.menu_loop_active = true;
	g_frontend_trace.pause_loop_active = true;
	g_frontend_trace.terminal_dialog_active = terminal_dialog;
	g_frontend_trace.reload_requested = false;
	g_frontend_trace.replay_requested = false;
	g_frontend_trace.replay_difficulty = -1;
}

void A4_Frontend_Prime_WWUI_Key_Transitions(void)
{
	// Call after Input::Update in menu mode: held Start must not dismiss EVA.
	g_frontend_repeat_key = 0;
	g_frontend_start_dialog = NULL;
	for (int key = 0; key < 256; ++key) {
		g_frontend_previous_keys[key] = Is_Pressed_Key(key);
	}
}

bool A4_Frontend_Is_Menu_Loop_Active(void)
{
	return g_frontend_trace.menu_loop_active;
}

bool A4_Frontend_Exit_Requested(void)
{
	return g_frontend_trace.exit_requested;
}

bool A4_Frontend_Latch_Direct_IP(const char *endpoint)
{
	if (!g_frontend_trace.menu_loop_active || g_frontend_trace.pause_loop_active ||
		endpoint == NULL) return false;
	const size_t length = ::strlen(endpoint);
	if (length == 0U || length >= sizeof(g_frontend_trace.direct_ip_endpoint)) return false;
	for (size_t index = 0; index < length; ++index) {
		const unsigned char value = static_cast<unsigned char>(endpoint[index]);
		if (value <= 0x20U || value >= 0x7fU) return false;
	}
	Copy_Text(g_frontend_trace.direct_ip_endpoint,
		sizeof(g_frontend_trace.direct_ip_endpoint), endpoint);
	g_frontend_trace.direct_ip_requested = true;
	return true;
}

void A4_Frontend_Record_Direct_IP_Failure(void)
{
	g_frontend_trace.direct_ip_failed = true;
}

int A4_Frontend_Exit_Code(void)
{
	return g_frontend_trace.exit_code;
}

// Classify the request before opening it. A damaged header can prevent
// Peek_Map_Name from identifying a perfectly ordinary save selection.
bool A4_Frontend_Is_Save_Path(const char *source)
{
	if (source == NULL) return false;
	const size_t length = strlen(source);
	return length > 9U && length < sizeof(g_frontend_trace.tutorial_map) &&
		strnicmp(source, "save", 4) == 0 && (source[4] == '/' || source[4] == '\\') &&
		stricmp(source + length - 4U, ".sav") == 0 &&
		strstr(source, "..") == NULL && strchr(source, ':') == NULL;
}

bool A4_Frontend_Is_Tutorial_Source(const char *map_name)
{
	if (A31Demo::IsTutorialMap(map_name)) return true;
	if (!A4_Frontend_Is_Save_Path(map_name)) return false;
	StringClass saved_map;
	if (!SaveGameManager::Peek_Map_Name(map_name, saved_map)) return false;
	return stricmp(saved_map.Peek_Buffer(), "M00_Tutorial.lsd") == 0 ||
		A31Demo::IsTutorialMap(saved_map.Peek_Buffer());
}

#if !RENEGADE_VITA_M00_DEMO
bool A4_Frontend_Resolve_Single_Player_Archive(const char *source,
	char *archive, unsigned archive_size, bool *is_save)
{
	if (archive == NULL || archive_size == 0U || is_save == NULL) return false;
	archive[0] = '\0';
	*is_save = false;
	if (source == NULL) return false;
	const size_t length = strlen(source);
	if (length == 0U || length >= sizeof(g_frontend_trace.tutorial_map)) return false;

	StringClass saved_map;
	const char *map = source;
	if (A4_Frontend_Is_Save_Path(source)) {
		if (!SaveGameManager::Peek_Map_Name(source, saved_map)) return false;
		map = saved_map.Peek_Buffer();
		*is_save = true;
	}

	if (stricmp(map, "M00_Tutorial.mix") == 0 ||
		(*is_save && stricmp(map, "M00_Tutorial.lsd") == 0)) {
		if (archive_size < sizeof("M00_Tutorial.mix")) return false;
		Copy_Text(archive, archive_size, "M00_Tutorial.mix");
		return true;
	}
	const size_t map_length = strlen(map);
	if (map_length != 7U || (map[0] != 'M' && map[0] != 'm') ||
		map[1] < '0' || map[1] > '9' || map[2] < '0' || map[2] > '9' ||
		map[3] != '.' ||
		stricmp(map + 4U, *is_save ? "lsd" : "mix") != 0 ||
		archive_size < 8U) return false;
	archive[0] = 'M';
	archive[1] = map[1];
	archive[2] = map[2];
	Copy_Text(archive + 3U, archive_size - 3U, ".mix");
	return true;
}
#endif

#if !RENEGADE_VITA_M00_DEMO
// Shared by the load-screen selector and the local/remote map boundary.
// The tutorial has a separate archive and its own presentation prewarm.
bool A4_Frontend_Is_Campaign_Mission_Archive(const char *archive)
{
	if (archive == NULL || (archive[0] != 'M' && archive[0] != 'm')) return false;
	if (archive[1] < '0' || archive[1] > '9' || archive[2] < '0' || archive[2] > '9') return false;
	if (stricmp(archive + 3, ".mix") != 0) return false;
	const int mission = (archive[1] - '0') * 10 + (archive[2] - '0');
	return mission >= 1 && mission <= 13;
}

bool A4_Frontend_Resolve_Skirmish_Archive(const char *source,
	char *archive, unsigned archive_size)
{
	if (source == NULL || archive == NULL) return false;
	const size_t length = strlen(source);
	if (length <= 4U || archive_size <= length ||
		stricmp(source + length - 4U, ".mix") != 0) return false;
	// Keep custom multiplayer basenames valid without sending a campaign
	// level through the skirmish or multiplayer initialization path.
	if (A4_Frontend_Is_Campaign_Mission_Archive(source) ||
		stricmp(source, "M00_Tutorial.mix") == 0) return false;
	for (size_t i = 0; i < length; ++i) {
		const unsigned char c = static_cast<unsigned char>(source[i]);
		if (c < 32U || c == '/' || c == '\\' || c == ':' || c == 127U) return false;
	}
	Copy_Text(archive, archive_size, source);
	return true;
}
#endif

bool A4_Frontend_Latch_Start_Game(const char *map_name, int teamChoice,
	unsigned long clanID)
{
	const bool campaign_level_start = g_next_start_game_is_campaign_level;
	g_next_start_game_is_campaign_level = false;
	g_frontend_trace.campaign_level_start = false;
	StringClass source(map_name != NULL ? map_name : "");
	const size_t source_length = strlen(source.Peek_Buffer());
	// Original LoadSPGameMenu passes a basename; preserve its save directory.
	if (source_length > 4U && stricmp(source.Peek_Buffer() + source_length - 4U, ".sav") == 0 &&
		strchr(source.Peek_Buffer(), '/') == NULL && strchr(source.Peek_Buffer(), '\\') == NULL) {
		source = "save\\";
		source += map_name;
	}
#if defined(__vita__) && RENEGADE_VITA_M00_DEMO
	// Consume rejected launches as well: false would fall through to the
	// desktop GameInitMgr path and allow campaign/other-map transitions.
	if (!g_frontend_trace.menu_loop_active || !A4_Frontend_Is_Tutorial_Source(source.Peek_Buffer())) return true;
#endif
	if (!g_frontend_trace.menu_loop_active || map_name == NULL) return false;
	if (strlen(source.Peek_Buffer()) >= sizeof(g_frontend_trace.tutorial_map)) {
		// Consume the request so the unavailable desktop Start_Game path is never
		// entered, but expose a terminal edge to the native menu/intermission pump.
		g_frontend_trace.start_game_rejected = true;
		return true;
	}
	g_frontend_trace.tutorial_start_latched = true;
	g_frontend_trace.campaign_level_start = campaign_level_start;
	g_frontend_trace.replay_requested = false;
	g_frontend_trace.replay_difficulty = -1;
#if !RENEGADE_VITA_M00_DEMO
	g_frontend_trace.skirmish_selected = cGameType::Get_Game_Type() == GAMETYPE_SKIRMISH;
	if (cGameType::Get_Game_Type() == GAMETYPE_MULTIPLAY) {
		// DlgMPConnect and the Direct-IP owner both request client=true,
		// server=false. Only a matched Direct-IP start owns remote_join.
		g_frontend_trace.lan_host_selected = GameInitMgrClass::Is_Server_Required();
		g_frontend_trace.lan_client_selected = !g_frontend_trace.lan_host_selected &&
			GameInitMgrClass::Is_Client_Required() && !A31ClientConnect::Is_Direct_Start_Request();
		g_frontend_trace.client_only_selected = !g_frontend_trace.lan_host_selected &&
			!g_frontend_trace.lan_client_selected;
	}
#endif
	Copy_Text(g_frontend_trace.tutorial_map,
		sizeof(g_frontend_trace.tutorial_map), source.Peek_Buffer());
	g_frontend_trace.tutorial_team_choice = teamChoice;
	g_frontend_trace.tutorial_clan_id = clanID;
	g_frontend_trace.reload_requested = g_frontend_trace.pause_loop_active;
	return true;
}

void A4_Frontend_Mark_Next_Start_Game_As_Campaign_Level(void)
{
	g_next_start_game_is_campaign_level = true;
}

A4FrontendTrace A4_Frontend_Get_Trace(void)
{
	return g_frontend_trace;
}

#if !RENEGADE_VITA_M00_DEMO
bool A4_Frontend_Latch_Replay_Level(const char *source, int difficulty)
{
	// Retain a UI request only. CampaignManager remains the replay owner;
	// it runs after any suspended session has completed original cleanup.
	char archive[sizeof(g_frontend_trace.tutorial_map)];
	bool is_save = false;
	if (!g_frontend_trace.menu_loop_active || difficulty < 0 || difficulty > 3 ||
		!A4_Frontend_Resolve_Single_Player_Archive(source, archive,
			sizeof(archive), &is_save) || is_save) return false;
	if (!A4_Frontend_Latch_Start_Game(archive, -1, 0)) return false;
	g_frontend_trace.skirmish_selected = false;
	g_frontend_trace.client_only_selected = false;
	g_frontend_trace.lan_host_selected = false;
	g_frontend_trace.lan_client_selected = false;
	g_frontend_trace.replay_requested = true;
	g_frontend_trace.replay_difficulty = difficulty;
	return true;
}
#endif

void A4_Frontend_Record_Bink_Init(bool initialized)
{
	g_frontend_trace.bink_initialized = initialized;
}

void A4_Frontend_Record_Bink_Play(const char *filename)
{
	++g_frontend_trace.movie_play_requests;
	Copy_Text(g_frontend_trace.last_movie, sizeof(g_frontend_trace.last_movie),
		filename);
}

void A4_Frontend_Record_Bink_Skip(const char *filename)
{
	++g_frontend_trace.movie_skip_requests;
	Copy_Text(g_frontend_trace.last_movie, sizeof(g_frontend_trace.last_movie),
		filename);
}

void A4_Frontend_Pump_WWUI_Key_Transitions(void)
{
	RENEGADE_FRAME_PROFILE("Input WWUI keys");
	static const int keys[] = {
		VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_RETURN, VK_SPACE,
		VK_ESCAPE, VK_TAB, VK_F6, VK_F7, VK_PRIOR, VK_NEXT
	};

	for (unsigned index = 0U; index < sizeof(keys) / sizeof(keys[0]); ++index) {
		const int key = keys[index];
		const bool pressed = Is_Pressed_Key(key);
		if (pressed && !g_frontend_previous_keys[key]) {
			if (Is_Arrow_Key(key)) {
				g_frontend_repeat_key = key;
				g_frontend_repeat_time = DialogMgrClass::Get_Time() + kRepeatDelayMs;
			}
			Dispatch_Key_Message(WM_KEYDOWN, key);
#if defined(__vita__) && !RENEGADE_VITA_M00_DEMO && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT
			// IDs only. Never record typed text or the contents of controls.
			if (Is_Arrow_Key(key) || key == VK_TAB) {
				DialogBaseClass *dialog = DialogMgrClass::Get_Active_Dialog();
				DialogControlClass *focus = DialogMgrClass::Get_Focus();
				if (dialog && focus && (dialog->Get_Dlg_ID() == IDD_MENU_MAIN ||
					dialog->Get_Dlg_ID() == IDD_MENU_EVA_ENCYCLOPEDIA))
					A30_Vita_Log("A4 %s menu: focus=%d navigation_key=%d\n",
						dialog->Get_Dlg_ID() == IDD_MENU_MAIN ? "main" : "pause",
						int(focus->Get_ID()), int(key));
				else if (dialog && focus &&
					(dialog->Get_Dlg_ID() == IDD_MP_LAN_GAME_LIST ||
					 dialog->Get_Dlg_ID() == IDD_MP_LAN_HOST_OPTIONS ||
					 dialog->Get_Dlg_ID() == IDD_MP_TEAM_SELECT ||
					 dialog->Get_Dlg_ID() == IDD_MENU_CNC_REFERENCE ||
					 dialog->Get_Dlg_ID() == IDD_MP_CHANGE_LAN_NICKNAME))
					A30_Vita_Log("A4 LAN: dialog=%d focus=%d key=%d\n",
						int(dialog->Get_Dlg_ID()), int(focus->Get_ID()), key);
			}
#endif
		} else if (!pressed && g_frontend_previous_keys[key]) {
			if (g_frontend_repeat_key == key) g_frontend_repeat_key = 0;
			Dispatch_Key_Message(WM_KEYUP, key);
		} else if (pressed && g_frontend_repeat_key == key &&
			DialogMgrClass::Get_Time() - g_frontend_repeat_time >= 0) {
			// One step per pass, so a slow frame cannot jump several rows.
			g_frontend_repeat_time = DialogMgrClass::Get_Time() + kRepeatPeriodMs;
			Dispatch_Key_Message(WM_KEYDOWN, key, kRepeatedKey);
		}
		g_frontend_previous_keys[key] = pressed;
	}

	const bool start = Is_Pressed_Key(VK_PAUSE);
	if (start && !g_frontend_previous_keys[VK_PAUSE]) {
		g_frontend_start_dialog = Pause_Screen();
	} else if (!start && g_frontend_previous_keys[VK_PAUSE]) {
		if (g_frontend_start_dialog != NULL && g_frontend_start_dialog == Pause_Screen()) {
			Dispatch_Key_Message(WM_KEYDOWN, VK_ESCAPE);
			Dispatch_Key_Message(WM_KEYUP, VK_ESCAPE);
		}
		g_frontend_start_dialog = NULL;
	}
	g_frontend_previous_keys[VK_PAUSE] = start;
}

void A4_Frontend_Set_Test_WWUI_Key_State(int virtual_key, bool pressed)
{
	if (virtual_key < 0 || virtual_key >= 256) return;
	RenegadeVitaWWUIKeyState[virtual_key] = pressed ? 0x80U : 0U;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
