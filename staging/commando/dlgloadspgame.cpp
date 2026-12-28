/*
**	Command & Conquer Renegade(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Combat																		  *
 *                                                                                             *
 *                     $Archive:: /Commando/Code/Commando/dlgloadspgame.cpp       $*
 *                                                                                             *
 *                       Author:: Patrick Smith                                                *
 *                                                                                             *
 *                     $Modtime:: 2/23/02 12:05p                                              $*
 *                                                                                             *
 *                    $Revision:: 29                                                          $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */


#include "dlgloadspgame.h"
#include "renegade_ui_pointer_tokens.h"
#include "listctrl.h"
#include "dialogresource.h"
#include "gamedata.h"
#include "gamemode.h"
#include "gameinitmgr.h"
#include "savegame.h"
#if defined(RENEGADE_VITA_PORT)
#include "renegade_file_factory.h"
#include "renegade_mission_ranks.h"
#endif
#if defined(RENEGADE_A4_ORIGINAL_FRONTEND) && !RENEGADE_VITA_M00_DEMO
#include "a4_frontend_lifecycle_boundary.h"
#include "renegade_retail_mix_mounts.h"
#if defined(__vita__)
#include "a30_vita_runtime.h"
#endif
#endif
#include "renegade_find_files.h"
#include "devoptions.h"
#include "translatedb.h"
#include "string_ids.h"
#include "campaign.h"
#include "dialogmgr.h"
#include "renegadedialogmgr.h"
#include "god.h"
#include "registry.h"
#include "debug.h"
#include "_globals.h"
#include "dialogtests.h"
#include "specialbuilds.h"
#include "dlgmessagebox.h"


////////////////////////////////////////////////////////////////
//	Local constants
////////////////////////////////////////////////////////////////
enum
{
	MBEVENT_DELETE_PROMPT	= 1,
};

enum
{
	COL_DATE	= 0,
	COL_TIME,
	COL_NAME
};

////////////////////////////////////////////////////////////////
//	Static member initialization
////////////////////////////////////////////////////////////////
LoadSPGameMenuClass *	LoadSPGameMenuClass::_TheInstance	= NULL;


////////////////////////////////////////////////////////////////
//
//	On_Init_Dialog
//
////////////////////////////////////////////////////////////////
void
LoadSPGameMenuClass::On_Init_Dialog (void)
{
	//
	//	Get a pointer to the list control
	//
	ListCtrlClass *list_ctrl = (ListCtrlClass *)Get_Dlg_Item (IDC_LOAD_GAME_LIST_CTRL);
	if (list_ctrl != NULL) {

		//
		//	Configure the columns
		//
		list_ctrl->Add_Column (TRANSLATE (IDS_MENU_TIME), 0.25F, Vector3 (1, 1, 1));
		list_ctrl->Add_Column (TRANSLATE (IDS_MENU_DATE), 0.25F, Vector3 (1, 1, 1));
		list_ctrl->Add_Column (TRANSLATE (IDS_MENU_TEXT177), 0.5F, Vector3 (1, 1, 1));

		//
		//	Build the lists
		//
		int start_index = 0;
		//start_index = Build_List ("data\\*.mix", start_index);
		//start_index = Build_List ("data\\m??_*.mix", start_index);
		StringClass file_filter;
		file_filter = "data\\m*.mix";

#ifdef WWDEBUG
		if (cDevOptions::FilterLevelFiles.Is_False()) {
			file_filter = "data\\*.mix";
		}
#endif // WWDEBUG

		start_index = Build_List (file_filter, start_index);
		Build_List ("data\\save\\*.sav", start_index);

		//
		//	Sort the list and select the first entry
		//
		list_ctrl->Sort (LoadListSortCallback, MAKELONG (CurrSortCol, IsSortAscending));
		list_ctrl->Set_Curr_Sel (0);
		Update_Button_State ();

		//
		//	Update the sort marker
		//
		ListCtrlClass::SORT_TYPE type = IsSortAscending ? ListCtrlClass::SORT_ASCENDING : ListCtrlClass::SORT_DESCENDING;
		list_ctrl->Set_Sort_Designator (CurrSortCol, type);
	}

	MenuDialogClass::On_Init_Dialog ();
	return ;
}


////////////////////////////////////////////////////////////////
//
//	Build_List
//
////////////////////////////////////////////////////////////////
int
LoadSPGameMenuClass::Build_List (const char *search_string, int start_index)
{
	ListCtrlClass *list_ctrl = (ListCtrlClass *)Get_Dlg_Item (IDC_LOAD_GAME_LIST_CTRL);

	WIN32_FIND_DATA find_info	= { 0 };
	BOOL keep_going				= TRUE;
	HANDLE file_find			= NULL;

	//
	//	Get the path to the directory we'll be searching
	//
	StringClass path_name;
	const char *search_dir = ::strrchr (search_string, '\\');
	if (search_dir != NULL) {

		//
		//	Strip the search mask from the string
		//
		path_name	= search_string;
		int len		= ::strlen (search_string);
		int index	= search_dir - search_string;
		path_name.Erase (index, len - index);
	}
	
	//
	//	Build a list of all the saved games we know about
	//
	int index = start_index;
	for (file_find = ::FindFirstFile (search_string, &find_info);
		 (file_find != INVALID_HANDLE_VALUE) && keep_going;
		  keep_going = ::FindNextFile (file_find, &find_info))
	{
//		if (1 || Is_Game_Allowed( find_info.cFileName ) ) {
		if ( Is_Game_Allowed( find_info.cFileName ) ) {

			//
			//	Get the user description and map name from the file
			//
			WideStringClass description;
			WideStringClass map_name;
			bool description_valid = SaveGameManager::Smart_Peek_Description (
				find_info.cFileName, description, map_name);
			int filename_length = ::strlen(find_info.cFileName);
			bool is_save_file = filename_length > 4 &&
				::stricmp(find_info.cFileName + filename_length - 4, ".SAV") == 0;
			if (is_save_file && !description_valid) {
				Debug_Say(( "Skipping unreadable save file %s\n", find_info.cFileName ));
				continue;
			}

			//
			//	Default to the map name if we don't have a description
			//
			if (description.Is_Empty ()) {
				description = map_name;
			}

			// Get rank
			int rank = Get_Game_Rank( find_info.cFileName );

			// Modify description for games with a rank
			if ( rank ) {
				int mission = atoi( find_info.cFileName+1 );
				switch ( mission ) {
					case 0:	description = TRANSLATE( IDS_LoadScreen_Tutorial_Item_00_Title ); break;
					case 1:	description = TRANSLATE( IDS_Enc_Miss_Title_M01_01 ); break;
					case 2:	description = TRANSLATE( IDS_Enc_Miss_Title_M02_01 ); break;
					case 3:	description = TRANSLATE( IDS_Enc_Miss_Title_M03_01 ); break;
					case 4:	description = TRANSLATE( IDS_Enc_Miss_Title_M04_01 ); break;
					case 5:	description = TRANSLATE( IDS_Enc_Miss_Title_M05_01 ); break;
					case 6:	description = TRANSLATE( IDS_Enc_Miss_Title_M06_01 ); break;
					case 7:	description = TRANSLATE( IDS_Enc_Miss_Title_M07_01 ); break;
					case 8:	description = TRANSLATE( IDS_Enc_Miss_Title_M08_01 ); break;
					case 9:	description = TRANSLATE( IDS_Enc_Miss_Title_M09_01 ); break;
					case 10:	description = TRANSLATE( IDS_Enc_Miss_Title_M10_01 ); break;
					case 11:	description = TRANSLATE( IDS_Enc_Miss_Title_M11_01 ); break;
					case 13:	description = TRANSLATE( IDS_LoadScreen_MX0_Title ); break;
				}
			}
			
			//
			//	Get the time this file was last written
			//
			SYSTEMTIME system_time	= { 0 };
			FILETIME local_time		= { 0 };
			::FileTimeToLocalFileTime (&find_info.ftLastWriteTime, &local_time);
			::FileTimeToSystemTime (&local_time, &system_time);

			//
			//	Build the time and date strings
			//
			WideStringClass time_string;
			WideStringClass date_string;
			time_string.Format (L"%d:%02d:%02d", system_time.wHour, system_time.wMinute, system_time.wSecond);
			date_string.Format (L"%d/%d/%d", system_time.wMonth, system_time.wDay, system_time.wYear);

			//
			//	Add this entry to the list control
			//
			int item_index = list_ctrl->Insert_Entry (index ++, time_string);
			if (item_index >= 0) {
				list_ctrl->Set_Entry_Text (item_index, 1, date_string);
				list_ctrl->Set_Entry_Text (item_index, 2, description);
				for ( int i = 0; i < rank; i++ ) {
					list_ctrl->Add_Icon (item_index, 2, "IF_LRGSTAR.TGA");
				}

				//
				//	Build the full path to the file
				//
				StringClass file_path = path_name;
				file_path += "\\";
				file_path += find_info.cFileName;
				
				list_ctrl->Set_Entry_Data (item_index, 0, Renegade_Ui_Pointer_To_Token(new FILETIME(local_time)));
				list_ctrl->Set_Entry_Data (item_index, 1, Renegade_Ui_Pointer_To_Token(new StringClass(file_path)));
				list_ctrl->Set_Entry_Data (item_index, 2, Renegade_Ui_Pointer_To_Token(new StringClass(find_info.cFileName)));
			}
		}
	}

	if (file_find != INVALID_HANDLE_VALUE) {			  
		::FindClose (file_find); 
	}

	return index;
}

////////////////////////////////////////////////////////////////
//
//	Is_Game_Allowed
//
////////////////////////////////////////////////////////////////
bool		
LoadSPGameMenuClass::Is_Game_Allowed
(
	const char * filename
)
{
	// Determine if this game is valid to present in the load game menu

	// All save games (.SAV) are allowed
	if ( ::strlen( filename ) > 4 && ::stricmp( filename + (::strlen( filename ) - 4), ".SAV" ) == 0 ) {
		return true;
	}

	// All save games not in the form Mxx.MIX are allowed
	if ( ( ::strlen( filename ) != 7 ) ||
		 ( ::stricmp( filename + (::strlen( filename ) - 4), ".MIX" ) != 0 ) ||
		 ( ::toupper( *filename ) != 'M' ) ) {
		return true;
	}

	// if we have a rank, allow it
	return ( Get_Game_Rank( filename ) > 0 );
}

////////////////////////////////////////////////////////////////
//
//	Get_Game_Rank
//
////////////////////////////////////////////////////////////////
int	
LoadSPGameMenuClass::Get_Game_Rank
(
	const char * filename
)
{
#if defined(RENEGADE_VITA_PORT)
	// A save can share its basename with a completed mission.
	const size_t length = ::strlen(filename);
	if (length > 4 && ::stricmp(filename + length - 4, ".sav") == 0) return 0;
#endif
	// Strip extention (so we can pass in .MIX, or .LSD
	StringClass name = filename;
	if ( name.Get_Length() > 4 ) {
		name.Erase( name.Get_Length()-4, 4 );
	}
	RegistryClass * registry = new RegistryClass( APPLICATION_SUB_KEY_NAME_MISSION_RANKS );
	WWASSERT( registry );
	int rank = 0;
	if ( registry->Is_Valid() ) {
		rank = registry->Get_Int( name,   0 );
	}
	delete registry;
#if defined(RENEGADE_VITA_PORT)
	// This value unlocks a replay and sets the number of icons to draw.
	// The original score screen awards one through five stars.
	if (rank < 1 || rank > 5) return 0;
#endif
	return rank;
}


////////////////////////////////////////////////////////////////
//
//	Set_Game_Rank
//
////////////////////////////////////////////////////////////////
bool
LoadSPGameMenuClass::Set_Game_Rank
(
	const char * filename,
	int rank
)
{
#if defined(RENEGADE_VITA_PORT)
	if (rank < 1 || rank > 5 || !filename || !*filename ||
		!RenegadeMissionRanks::Matches_Key(APPLICATION_SUB_KEY_NAME_MISSION_RANKS)) return false;
#endif
	// Strip extention
	StringClass name = filename;
	if ( name.Get_Length() > 4 ) {
		name.Erase( name.Get_Length()-4, 4 );
	}
	RegistryClass * registry = new RegistryClass( APPLICATION_SUB_KEY_NAME_MISSION_RANKS );
	WWASSERT( registry );
	if ( registry->Is_Valid() ) {
		int old_rank = registry->Get_Int( name, 0 );
#if defined(RENEGADE_VITA_PORT)
		// Let the next earned score repair an invalid stored value.
		if (old_rank < 1 || old_rank > 5) old_rank = 0;
#endif
		// Set to the max of old and rank
		if ( old_rank > rank ) {
			rank = old_rank;
		}
		registry->Set_Int( name, rank );
	}
	delete registry;
#if defined(RENEGADE_VITA_PORT)
	// The registry setter returns void. The rank store publishes a value
	// only after the file replacement commits, including on a retry.
	return RenegadeMissionRanks::Get_Status().ready && RenegadeMissionRanks::Get(name, 0) == rank;
#else
	return true;
#endif
}


////////////////////////////////////////////////////////////////
//
//	On_ListCtrl_Column_Click
//
////////////////////////////////////////////////////////////////
void
LoadSPGameMenuClass::On_ListCtrl_Column_Click
(
	ListCtrlClass *list_ctrl,
	int				ctrl_id,
	int				col_index
)
{
	if (ctrl_id == IDC_LOAD_GAME_LIST_CTRL) {

		//
		//	Determine
		//
		if (col_index == CurrSortCol) {
			IsSortAscending = !IsSortAscending;
		} else {
			CurrSortCol = col_index;
			IsSortAscending = true;
		}

		//
		//	Sort the list by the column that was clicked
		//
		list_ctrl->Sort (LoadListSortCallback, MAKELONG (CurrSortCol, IsSortAscending));

		//
		//	Update the sort marker
		//
		ListCtrlClass::SORT_TYPE type = IsSortAscending ? ListCtrlClass::SORT_ASCENDING : ListCtrlClass::SORT_DESCENDING;
		list_ctrl->Set_Sort_Designator (CurrSortCol, type);
	}

	return ;
}


////////////////////////////////////////////////////////////////
//
//	On_ListCtrl_Delete_Entry
//
////////////////////////////////////////////////////////////////
void
LoadSPGameMenuClass::On_ListCtrl_Delete_Entry
(
	ListCtrlClass *list_ctrl,
	int				ctrl_id,
	int				item_index
)
{
	if (ctrl_id == IDC_LOAD_GAME_LIST_CTRL) {
		
		//
		//	Remove the data we associated with this entry
		//
		FILETIME *file_time		= static_cast<FILETIME *>(Renegade_Ui_Take_Pointer_Token(list_ctrl->Get_Entry_Data (item_index, 0)) );
		StringClass *path			= static_cast<StringClass *>(Renegade_Ui_Take_Pointer_Token(list_ctrl->Get_Entry_Data (item_index, 1)) );
		StringClass *filename	= static_cast<StringClass *>(Renegade_Ui_Take_Pointer_Token(list_ctrl->Get_Entry_Data (item_index, 2)) );
		list_ctrl->Set_Entry_Data (item_index, 0, 0);
		list_ctrl->Set_Entry_Data (item_index, 1, 0);
		list_ctrl->Set_Entry_Data (item_index, 2, 0);
		
		//
		//	Free the data
		//
		if (file_time != NULL) {
			delete file_time;
		}
		
		if (path != NULL) {
			delete path;
		}
				
		if (filename != NULL) {
			delete filename;
		}
	}

	return ;
}


////////////////////////////////////////////////////////////////
//
//	LoadListSortCallback
//
////////////////////////////////////////////////////////////////
int CALLBACK
LoadSPGameMenuClass::LoadListSortCallback (ListCtrlClass *list_ctrl, int item_index1, int item_index2, uint32 user_param)
{
	int retval = 0;

	//
	//	Get the sorting params
	//
	int	sort_col_index = LOWORD (user_param);
	BOOL	sort_ascending	= HIWORD (user_param);

	if (sort_col_index == 0 || sort_col_index == 1) {
		
		//
		//	Sort by time
		//
		FILETIME *file_time1 = static_cast<FILETIME *>(Renegade_Ui_Pointer_From_Token(list_ctrl->Get_Entry_Data (item_index1, 0)) );
		FILETIME *file_time2 = static_cast<FILETIME *>(Renegade_Ui_Pointer_From_Token(list_ctrl->Get_Entry_Data (item_index2, 0)) );
		retval = ::CompareFileTime (file_time1, file_time2);

	} else {
		
		//
		//	Sort by name
		//
		const WCHAR *name1 = list_ctrl->Get_Entry_Text (item_index1, 2);
		const WCHAR *name2 = list_ctrl->Get_Entry_Text (item_index2, 2);
		retval = ::wcsicmp (name1, name2);
	}

	//
	//	Invert the return value if we are sorting descendingly
	//
	if (sort_ascending == false) {
		retval = -retval;
	}

	return retval;
}


////////////////////////////////////////////////////////////////
//
//	On_Command
//
////////////////////////////////////////////////////////////////
void
LoadSPGameMenuClass::On_Command (int ctrl_id, int message_id, DWORD param)
{
	switch (ctrl_id)
	{
		case IDC_LOAD_GAME_BUTTON:
		case IDOK:
			Load_Game ();
			break;

		case IDC_DELETE_GAME_BUTTON:
			Delete_Game (true);
			break;
	}

	MenuDialogClass::On_Command (ctrl_id, message_id, param);
	return ;
}


////////////////////////////////////////////////////////////////
//
//	Load_Game
//
////////////////////////////////////////////////////////////////
void
LoadSPGameMenuClass::Load_Game (void)
{
#ifndef MULTIPLAYERDEMO

	//
	//	Get a pointer to the list control
	//
	ListCtrlClass *list_ctrl = (ListCtrlClass *)Get_Dlg_Item (IDC_LOAD_GAME_LIST_CTRL);
	if (list_ctrl == NULL) {
		return ;
	}

#if 0 // MOVED BELOW AND TO DIFFICULTY SELECTION
	//
	//	End the current game before we load the new one
	//
	if (GameModeManager::Find ("Combat")->Is_Suspended ()) {
		GameInitMgrClass::End_Game();
		GameModeManager::Safely_Deactivate ();
	}
#endif
	//
	//	Get the currently selected entry
	//
	int item_index = list_ctrl->Get_Curr_Sel ();
	if (item_index != -1) {

		//
		//	Get the name of the map
		//
		StringClass *filename	= static_cast<StringClass *>(Renegade_Ui_Pointer_From_Token(list_ctrl->Get_Entry_Data (item_index, 2)) );
		if (filename == NULL) return;
		StringClass save_name(filename->Peek_Buffer(),true);
#if defined(RENEGADE_VITA_PORT)
		// A timed-out save may still replace the previous version of this
		// slot. Keep the current session and let the player select again.
		if (Renegade_File_Factory_Is_Pending_Save_Slot(save_name.Peek_Buffer())) {
			DlgMsgBox::DoDialog(L"Save in progress", L"This slot is still being written. Try again in a moment.");
			return;
		}
#if defined(RENEGADE_A4_ORIGINAL_FRONTEND) && !RENEGADE_VITA_M00_DEMO
		char saved_archive[96] = {};
#endif
		// Loading ends the current game, so a damaged save has to be found first.
		if (save_name.Get_Length() >= 4 &&
			::stricmp(save_name.Peek_Buffer() + save_name.Get_Length() - 4, ".sav") == 0) {
#if defined(RENEGADE_A4_ORIGINAL_FRONTEND) && !RENEGADE_VITA_M00_DEMO
			// Check the same prefixed path the frontend will latch. Reject it
			// before Start_Game can release the current player's inventory.
			StringClass source("save\\", true);
			source += save_name;
			if (!A4_Frontend_Is_Save_Path(source.Peek_Buffer())) {
				DlgMsgBox::DoDialog(L"Load failed", L"This saved game has an unsupported filename.");
				return;
			}
#endif
			if (!SaveGameManager::Is_Intact(save_name)) {
				DlgMsgBox::DoDialog(L"Load failed", L"This saved game is damaged and cannot be loaded.");
				return;
			}
#if defined(RENEGADE_A4_ORIGINAL_FRONTEND) && !RENEGADE_VITA_M00_DEMO
			// An intact save can still name a mission the native loader rejects.
			// Resolve it before requesting a reload or clearing the current game.
			bool from_save = false;
			if (!A4_Frontend_Resolve_Single_Player_Archive(source.Peek_Buffer(),
					saved_archive, sizeof(saved_archive), &from_save) || !from_save ||
				(::stricmp(saved_archive, "M00_Tutorial.mix") != 0 &&
					!A4_Frontend_Is_Campaign_Mission_Archive(saved_archive))) {
#if defined(__vita__)
				A30_Vita_Log("A4 load refused: unsupported save map before session change\n");
#endif
				DlgMsgBox::DoDialog(L"Load failed", L"This saved game does not name a supported campaign mission.");
				return;
			}
			if (!Renegade_Retail_Archive_Available(saved_archive)) {
#if defined(__vita__)
				A30_Vita_Log("A4 load refused: mission archive unavailable before session change\n");
#endif
				DlgMsgBox::DoDialog(L"Load failed", L"Mission data is missing or unreadable. Check the retail Data folder.");
				return;
			}
#endif
		}
#endif
#if defined(RENEGADE_VITA_FRONTEND_SINGLEPLAYER) && RENEGADE_VITA_M00_DEMO
		// Start_Game records the request. The native outer owner tears down
		// this dialog and the suspended session before loading another world.
		GameInitMgrClass::Start_Game(save_name, -1, 0);
		cGod::Reset_Inventory();
		return;
#endif

		StringClass map_name(0,true);
		int mission = 0;
#if defined(RENEGADE_VITA_PORT) && defined(RENEGADE_A4_ORIGINAL_FRONTEND) && !RENEGADE_VITA_M00_DEMO
		if (saved_archive[0] != 0) {
			mission = cGameData::Get_Mission_Number_From_Map_Name( saved_archive );
		} else
#endif
		if (SaveGameManager::Peek_Map_Name (save_name, map_name)) {
			mission = cGameData::Get_Mission_Number_From_Map_Name( map_name );
		} else {
			mission = cGameData::Get_Mission_Number_From_Map_Name( save_name );
		}
		CampaignManager::Select_Backdrop_Number( mission );		// Force default loading screen

		bool is_replay = Get_Game_Rank( save_name ) > 0;
		if ( is_replay ) {
			// if replay
			DifficultyMenuClass * dialog = new DifficultyMenuClass();
			dialog->Set_Replay( save_name );
			dialog->Start_Dialog();
			dialog->Release_Ref();
		} else {

			//
			//	End the current game before we load the new one
			//
#if !defined(RENEGADE_VITA_FRONTEND_SINGLEPLAYER)
			if (GameModeManager::Find ("Combat")->Is_Suspended ()) {
				GameInitMgrClass::End_Game();
				GameModeManager::Safely_Deactivate ();
			}

			//
			//	Load the map
			//
			GameInitMgrClass::Initialize_SP ();
#endif
			GameInitMgrClass::Start_Game (save_name, -1, 0);
#if defined(RENEGADE_VITA_FRONTEND_SINGLEPLAYER)
			// The native outer owner has now received an ordinary save request.
			// Replay resets through CampaignManager only after difficulty is
			// accepted; cancelling replay or having no selection must leave the
			// suspended campaign inventory intact.
			cGod::Reset_Inventory();
#endif
		}
	}

#if !defined(RENEGADE_VITA_FRONTEND_SINGLEPLAYER)
	cGod::Reset_Inventory();
#endif

	return ;

#endif // !MULTIPLAYERDEMO
}


////////////////////////////////////////////////////////////////
//
//	On_ListCtrl_Sel_Change
//
////////////////////////////////////////////////////////////////
void
LoadSPGameMenuClass::On_ListCtrl_Sel_Change
(
	ListCtrlClass *list_ctrl,
	int				ctrl_id,
	int				old_index,
	int				new_index
)
{
	Update_Button_State ();
	return ;
}


////////////////////////////////////////////////////////////////
//
//	Update_Button_State
//
////////////////////////////////////////////////////////////////
void
LoadSPGameMenuClass::Update_Button_State (void)
{
	bool enable = false;

	//
	//	Get a pointer to the list control
	//
	ListCtrlClass *list_ctrl = (ListCtrlClass *)Get_Dlg_Item (IDC_LOAD_GAME_LIST_CTRL);
	if (list_ctrl == NULL) {
		return ;
	}

	//
	//	Get the currently selected entry
	//
	int item_index = list_ctrl->Get_Curr_Sel ();
	if (item_index != -1) {

		//
		//	Get the filename associated with this entry
		//		
		if (list_ctrl->Get_Entry_Data (item_index, 0) != 0U) {
			StringClass filename = (static_cast<StringClass *>(Renegade_Ui_Pointer_From_Token(list_ctrl->Get_Entry_Data (item_index, 1)) ))->Peek_Buffer ();
			
			//
			//	Check to see if this is a saved game or a level file.
			//
			int len = filename.Get_Length ();
			if (len >= 4 && ::lstrcmpi ((filename.Peek_Buffer () + (len - 4)), ".mix") != 0) {
				enable = true;
			}
		}

		//
		//	Change the enable state of the button
		//
		Get_Dlg_Item (IDC_DELETE_GAME_BUTTON)->Enable (enable);	
	}

	return ;
}


////////////////////////////////////////////////////////////////
//
//	On_ListCtrl_DblClk
//
////////////////////////////////////////////////////////////////
void
LoadSPGameMenuClass::On_ListCtrl_DblClk
(
	ListCtrlClass *list_ctrl,
	int				ctrl_id,
	int				item_index
)
{
#if defined(RENEGADE_A4_ORIGINAL_FRONTEND) && !RENEGADE_VITA_M00_DEMO
	// Cross sends IDOK before the list receives Return. An ordinary save
	// queues a start without opening a dialog. Leave a real double click
	// alone until a request is pending in this menu or pause loop.
	const auto &trace = A4_Frontend_Get_Trace();
	if (trace.menu_loop_active &&
		(trace.pause_loop_active ? trace.reload_requested : trace.tutorial_start_latched)) {
#if defined(__vita__)
		A30_Vita_Log("A4 load: suppressed duplicate list activation pause=%d\n", int(trace.pause_loop_active));
#endif
		return;
	}
#endif
	Load_Game ();
	return ;
}


////////////////////////////////////////////////////////////////
//
//	Delete_Game
//
////////////////////////////////////////////////////////////////
void
LoadSPGameMenuClass::Delete_Game (bool prompt)
{
	//
	//	Get a pointer to the list control
	//
	ListCtrlClass *list_ctrl = (ListCtrlClass *)Get_Dlg_Item (IDC_LOAD_GAME_LIST_CTRL);
	if (list_ctrl == NULL) {
		return ;
	}

	//
	//	Get the currently selected entry
	//
	int item_index = list_ctrl->Get_Curr_Sel ();
	if (item_index != -1) {

		//
		//	Determine what filename this entry refers to
		//		
		if (list_ctrl->Get_Entry_Data (item_index, 0) != 0U) {
			StringClass filename = (static_cast<StringClass *>(Renegade_Ui_Pointer_From_Token(list_ctrl->Get_Entry_Data (item_index, 1)) ))->Peek_Buffer ();
#if defined(RENEGADE_VITA_PORT)
			if (Renegade_File_Factory_Is_Pending_Save_Slot(filename.Peek_Buffer())) {
				DlgMsgBox::DoDialog(L"Save in progress", L"This slot is still being written. Try again in a moment.");
				return;
			}
			if (Renegade_Save_Recovery_Blocked(filename.Peek_Buffer())) {
				DlgMsgBox::DoDialog(L"Save recovery", L"This slot may have a backup. Choose another slot or restart the game to retry recovery.");
				return;
			}
#endif

			// Never delete .MIX files
			int len = filename.Get_Length ();
			if (len >= 4 && ::lstrcmpi ((filename.Peek_Buffer () + (len - 4)), ".mix") != 0) {

				if (prompt) {

					//
					//	Build a confirmation message to display to the user
					//
					WideStringClass message;
					message.Format (TRANSLATE (IDS_MENU_DELETE_SAVE_MSG),
								list_ctrl->Get_Entry_Text (item_index, COL_NAME));

					//
					//	Display a message to the user asking if they really want to do this...
					//
					DlgMsgBox::DoDialog (TRANSLATE (IDS_MENU_DELETE_SAVE_TITLE), message, DlgMsgBox::YesNo,
									this, MBEVENT_DELETE_PROMPT);
				} else {

					//
					//	Delete the file and remove its entry from the list
					//
					if (Renegade_Delete_User_Save (filename) != 0) {
						list_ctrl->Delete_Entry (item_index);
					}
				}
			}
		}
	}

	Update_Button_State ();
	return ;
}


////////////////////////////////////////////////////////////////
//
//	HandleNotification
//
////////////////////////////////////////////////////////////////
void
LoadSPGameMenuClass::HandleNotification (DlgMsgBoxEvent &event)
{
	if (event.Get_User_Data () == MBEVENT_DELETE_PROMPT) {
		
		//
		//	The user has confirmed the delete, so delete the file
		//
		if (event.Event () == DlgMsgBoxEvent::Yes) {
			Delete_Game (false);
		}
	}

	return ;
}


////////////////////////////////////////////////////////////////
//
//	Display
//
////////////////////////////////////////////////////////////////
void
LoadSPGameMenuClass::Display (void)
{
#ifndef MULTIPLAYERDEMO

	//
	//	Create the dialog if necessary, otherwise simply bring it to the front
	//
	if (_TheInstance == NULL) {
		START_DIALOG (LoadSPGameMenuClass);
	} else {
		if (_TheInstance->Is_Active_Menu () == false) {
			DialogMgrClass::Rollback (_TheInstance);
		}
	}

	return ;

#endif // !MULTIPLAYERDEMO
}


////////////////////////////////////////////////////////////////
//
//	On_Last_Menu_Ending
//
////////////////////////////////////////////////////////////////
void
LoadSPGameMenuClass::On_Last_Menu_Ending (void)
{
#if defined(RENEGADE_A4_ORIGINAL_FRONTEND) && !RENEGADE_VITA_M00_DEMO
	// WWUI calls this before removing the final menu. The terminal pause
	// loop must see zero dialogs and release the world before reopening home.
	if (A4_Frontend_Get_Trace().terminal_dialog_active) return;
#endif
	RenegadeDialogMgrClass::Goto_Location (RenegadeDialogMgrClass::LOC_MAIN_MENU);
	return ;
}
