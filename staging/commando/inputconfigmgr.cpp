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
 *                     $Archive:: /Commando/Code/commando/inputconfigmgr.cpp       $*
 *                                                                                             *
 *                       Author:: Patrick Smith                                                *
 *                                                                                             *
 *                     $Modtime:: 1/09/02 11:40a                                              $*
 *                                                                                             *
 *                    $Revision:: 6                                                           $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "inputconfigmgr.h"
#include "dlgcontrols.h"
#include "input.h"
#if defined(RENEGADE_VITA_PORT)
#include "useroptions.h"
#include "vehicle.h"
#endif
#include "rawfile.h"
#include "ffactory.h"
#include "registry.h"
#include "chunkio.h"
#include "debug.h"
#include "translatedb.h"
#include "string_ids.h"
#include "a31_slavemaster_stub.h"
#if defined(RENEGADE_VITA_PORT)
#include "a31_interactive_runtime_policy.h"
#include "renegade_find_files.h"
#if defined(__vita__)
#include "a30_vita_runtime.h"
#endif
#endif


////////////////////////////////////////////////////////////////
//	Local constants
////////////////////////////////////////////////////////////////
#if defined(RENEGADE_VITA_PORT)
static const char *CFG_DICTIONARY_FILENAME = "user/config/CONFIG.DAT";
// The manager owns the list and returns copies. Only an explicit edit or
// a different selection needs saving after initialization.
static bool Profile_List_Edited;
static bool Check_New_Profile_List;
static int Startup_Profile = -1;
#else
static const char *CFG_DICTIONARY_FILENAME = "CONFIG.DAT";
#endif

////////////////////////////////////////////////////////////////
//	Registry key names
////////////////////////////////////////////////////////////////
//static const char *REGISTRY_SUB_KEY		= "Software\\Westwood\\Renegade\\Input";
static const char *REG_CURRENT_CONFIG	= "Current Config";

////////////////////////////////////////////////////////////////
//	Static member initialization
////////////////////////////////////////////////////////////////
DynamicVectorClass<InputConfigClass>	InputConfigMgrClass::ConfigList;
int												InputConfigMgrClass::CurrentConfigIndex = -1;


////////////////////////////////////////////////////////////////
//	Save/load constants
////////////////////////////////////////////////////////////////
enum
{
	CHUNKID_CONFIG_LIST			= 0x07181105,
	CHUNKID_VARIABLES,
	CHUNKID_CONFIG_OBJ,
};

enum
{
	VARID_CURRENT_CONFIG			= 1,
};


////////////////////////////////////////////////////////////////
//
//	Initialize
//
////////////////////////////////////////////////////////////////
void
InputConfigMgrClass::Initialize (void)
{
	//
	//	Build the configuration list and load the current configuration
	//
#if defined(RENEGADE_VITA_PORT)
	Check_New_Profile_List = false;
	Profile_List_Edited = false;
#endif
	Load ();
	Load_Current_Configuration ();
#if defined(RENEGADE_VITA_PORT)
	// A fallback after a bad read is not a request to replace the list.
	Startup_Profile = CurrentConfigIndex;
#endif
	return ;
}


////////////////////////////////////////////////////////////////
//
//	Shutdown
//
////////////////////////////////////////////////////////////////
void
InputConfigMgrClass::Shutdown (void)
{
	//
	//	Save our current configuration list
	//
#if defined(RENEGADE_VITA_PORT)
	// Retry the list on shutdown after an edit or a selection change.
	if (Profile_List_Edited || Startup_Profile != CurrentConfigIndex ||
		(Check_New_Profile_List && Renegade_Control_List_Missing ())) {
		Save ();
	}
	Profile_List_Edited = false;
	Check_New_Profile_List = false;
	Startup_Profile = -1;
#else
	if (!SlaveMaster.Am_I_Slave()) {
		Save ();
	}
#endif

	//
	//	Reset our data
	//
	ConfigList.Delete_All ();
	CurrentConfigIndex = -1;
	return ;
}


////////////////////////////////////////////////////////////////
//
//	Get_Current_Configuration
//
////////////////////////////////////////////////////////////////
bool
InputConfigMgrClass::Get_Current_Configuration (InputConfigClass &config)
{
	if (CurrentConfigIndex < 0 || CurrentConfigIndex >= ConfigList.Count ()) {
		return false;
	}

	//
	//	Simply index into the config list and return the object to the caller
	//
	config = ConfigList[CurrentConfigIndex];
	return true;
}

bool InputConfigMgrClass::Current_Configuration_Is_Custom (void)
{
	return CurrentConfigIndex >= 0 && CurrentConfigIndex < ConfigList.Count() &&
		ConfigList[CurrentConfigIndex].Is_Custom();
}


////////////////////////////////////////////////////////////////
//
//	Load_Current_Configuration
//
////////////////////////////////////////////////////////////////
void
InputConfigMgrClass::Load_Current_Configuration (void)
{
	if (CurrentConfigIndex < 0 || CurrentConfigIndex >= ConfigList.Count ()) {

		//
		//	The current configuration is invalid, so load the
		//	default configuration
		//
		Load_Default_Configuration ();
	} else {

		//
		//	Load this configuration
		//
		if (!Load_Configuration (ConfigList[CurrentConfigIndex])) {
#if defined(__vita__)
			A30_Vita_Log ("A4 controls: selected profile unavailable index=%d fallback=default\n",
				CurrentConfigIndex);
#endif
			CurrentConfigIndex = -1;
			Load_Default_Configuration ();
		}
#if defined(__vita__)
		else if (Current_Configuration_Is_Custom ()) {
			A30_Vita_Log ("A4 controls: loaded custom profile index=%d\n", CurrentConfigIndex);
		}
#endif
	}

	return ;
}


////////////////////////////////////////////////////////////////
//
//	Save_Current_Configuration
//
////////////////////////////////////////////////////////////////
bool
InputConfigMgrClass::Save_Current_Configuration (void)
{
	if (CurrentConfigIndex < 0 || CurrentConfigIndex >= ConfigList.Count ()) return false;
	return Save_Configuration (ConfigList[CurrentConfigIndex]);
}


////////////////////////////////////////////////////////////////
//
//	Add_Configuration
//
////////////////////////////////////////////////////////////////
int
InputConfigMgrClass::Add_Configuration (const WCHAR *display_name)
{
	// Do not publish the new row until its user file has been saved.
	InputConfigClass config;
	config.Set_Display_Name (display_name);
	config.Set_Is_Custom (true);
	return Store_Custom_Profile (config, -1) ? CurrentConfigIndex : -1;
}


////////////////////////////////////////////////////////////////
//
//	Delete_Configuration
//
////////////////////////////////////////////////////////////////
static void Retire_Profile_File (const char *name);

bool
InputConfigMgrClass::Delete_Configuration (int index)
{
	if (index < 0 || index >= ConfigList.Count () ||
			!ConfigList[index].Is_Custom () || ConfigList[index].Is_Default ()) return false;
	const StringClass name = ConfigList[index].Get_Filename ();
	if (name.Is_Empty () || !::stricmp (name, DEFAULT_INPUT_FILENAME)) return false;

	// The dialog holds copies and identifies the selected row by filename.
	// A duplicate leaves no safe way to tell which profile to remove.
	int next = CurrentConfigIndex;
	const bool active = index == CurrentConfigIndex;
	if (active) next = -1;
	for (int row = 0; row < ConfigList.Count (); ++row) {
		if (row == index) continue;
		if (!::stricmp (name, ConfigList[row].Get_Filename ())) return false;
		if (active && ConfigList[row].Is_Default ()) {
			if (next != -1 || ConfigList[row].Is_Custom ()) return false;
			next = row;
		}
	}
	if (active && next == -1) return false;
	// The selector is a filename. A duplicate would select the first match
	// on restart, even if a different row was active before the edit.
	if (next >= 0 && next < ConfigList.Count ()) {
		for (int row = 0; row < ConfigList.Count (); ++row) {
			if (row != next && !::stricmp (ConfigList[next].Get_Filename (),
					ConfigList[row].Get_Filename ())) return false;
		}
	}

	// Serialize the proposed list using the original indices. On a refused
	// write the live selection, bindings, list and file remain untouched.
	if (!Write_Profile_List (index, next)) return false;
	ConfigList.Delete (index);
	CurrentConfigIndex = next > index ? next - 1 : next;
#if defined(RENEGADE_VITA_PORT)
	Profile_List_Edited = true;
#endif
	if (active) Load_Default_Configuration ();
	// A close here can leave a spare binding file, never a dangling row.
	Retire_Profile_File (name);
	return true;
}


bool
InputConfigMgrClass::Delete_Configuration (const char *filename)
{
	return filename != NULL && Delete_Configuration (Find_Configuration (filename));
}


////////////////////////////////////////////////////////////////
//
//	Find_Configuration
//
////////////////////////////////////////////////////////////////
int
InputConfigMgrClass::Find_Configuration (const char *filename)
{
	int retval = -1;

	for (int index = 0; index < ConfigList.Count (); index ++) {

		//
		//	Is this the entry we're looking for?
		//
		if (::lstrcmpi (ConfigList[index].Get_Filename (), filename) == 0) {
			retval = index;
			break;
		}
	}

	return retval;
}


////////////////////////////////////////////////////////////////
//
//	Load_Default_Configuration
//
////////////////////////////////////////////////////////////////
void
InputConfigMgrClass::Load_Default_Configuration (void)
{
	for (int index = 0; index < ConfigList.Count (); index ++) {

		//
		//	Is this the default configuration?
		//
		if (ConfigList[index].Is_Default ()) {
			Load_Configuration (ConfigList[index]);
			break;
		}
	}

	return ;
}


////////////////////////////////////////////////////////////////
//
//	Load_Configuration
//
////////////////////////////////////////////////////////////////
bool
InputConfigMgrClass::Load_Configuration (const InputConfigClass &config)
{
	const int selected = Find_Configuration (config.Get_Filename ());
	if (selected < 0) return false;
	const bool loaded = Input::Load_Configuration (config.Get_Filename (), config.Is_Custom ());
	if (!loaded && !config.Is_Default ()) return false;
	CurrentConfigIndex = selected;
#if defined(RENEGADE_VITA_PORT)
	//
	//	The retail default profile is a keyboard/mouse map (W/A/S/D, mouse
	// buttons, C crouch, Enter/' weapon cycle, T/G zoom). Every route that
	// selects it -- startup, Defaults, the Save/Load page, or deleting the
	// current custom profile -- must reapply the Vita controller bindings;
	// otherwise stick movement, triggers, crouch, weapon cycling and zoom
	// are unbound.
	//
	if (config.Is_Default ()) {
		A31_Interactive_Configure_Vita_Controls ();
	}
	//	The Controls menu and the campaign read this one through the user options
	cUserOptions::CameraLockedToTurret.Set (VehicleGameObj::Get_Camera_Locked_To_Turret ());
#endif

	//
	//	Reload the UI (if necessary)
	//
	if (ControlsMenuClass::Get_Instance () != NULL) {
		ControlsMenuClass::Get_Instance ()->Reload ();
	}

	return true;
}


////////////////////////////////////////////////////////////////
//
//	Save_Configuration
//
////////////////////////////////////////////////////////////////
bool
InputConfigMgrClass::Save_Configuration (const InputConfigClass &config)
{
	if (!config.Is_Custom ()) {
		WideStringClass new_name = TRANSLATE (IDS_MENU_CUSTOM);
		new_name += config.Get_Display_Name ();
		return Add_Configuration (new_name) >= 0;
	}

	const int selected = Find_Configuration (config.Get_Filename ());
	if (selected < 0 || !ConfigList[selected].Is_Custom ()) return false;
#if defined(RENEGADE_VITA_PORT)
	// An unchanged list needs only the provider's single-file replacement.
	if (!Profile_List_Edited && Startup_Profile == selected && CurrentConfigIndex == selected &&
		::rv_utf16_compare (ConfigList[selected].Get_Display_Name (), config.Get_Display_Name ()) == 0) {
		return Input::Save_Configuration (config.Get_Filename ());
	}
#endif
	return Store_Custom_Profile (config, selected);
}


// Only retire files named by Get_Unique_Config_Filename. Never remove
// another settings file on the strength of a damaged dictionary entry.
static void Retire_Profile_File (const char *name)
{
	if (::strnicmp (name, "input", 5) != 0) return;
	const char *end = name + 5;
	while (*end >= '0' && *end <= '9') ++end;
	if (end - name < 7 || ::stricmp (end, ".cfg") != 0) return;
	StringClass path;
	path.Format ("user/config/%s", name);
	FileClass *file = _TheWritingFileFactory->Get_File (path);
	if (file != NULL) {
		file->Delete ();
		_TheWritingFileFactory->Return_File (file);
	}
}

bool
InputConfigMgrClass::Store_Custom_Profile (const InputConfigClass &config, int selected)
{
	// Switching profiles or renaming one touches two files. Publish a fresh
	// binding file first. Until the dictionary commits, the old row and its
	// complete bindings remain usable even across a home-screen close.
	StringClass filename;
	Get_Unique_Config_Filename (filename);
	if (!Input::Save_Configuration (filename)) return false;
	InputConfigClass updated = config;
	updated.Set_Filename (filename);
	const bool adding = selected < 0;
	const int previous = CurrentConfigIndex;
	InputConfigClass original;
	if (adding) {
		if (!ConfigList.Add (updated)) {
			Retire_Profile_File (filename);
			return false;
		}
		selected = ConfigList.Count () - 1;
	} else {
		original = ConfigList[selected];
		ConfigList[selected] = updated;
	}
	CurrentConfigIndex = selected;
	if (!Save ()) {
		CurrentConfigIndex = previous;
		if (adding) ConfigList.Delete (selected);
		else ConfigList[selected] = original;
		Retire_Profile_File (filename);
		return false;
	}
#if defined(RENEGADE_VITA_PORT)
	Profile_List_Edited = true;
#endif
	if (!adding && Find_Configuration (original.Get_Filename ()) < 0)
		Retire_Profile_File (original.Get_Filename ());
	return true;
}

////////////////////////////////////////////////////////////////
//
//	Get_Unique_Config_Filename
//
////////////////////////////////////////////////////////////////
void
InputConfigMgrClass::Get_Unique_Config_Filename (StringClass &filename)
{
	//
	//	Get the local path of the configuration files
	//
	StringClass config_path;
#if !defined(RENEGADE_VITA_PORT)
	Get_Config_Path (config_path);
#endif

	int slot	= 1;

	StringClass full_path;
	do
	{
		//
		//	Build this filename
		//
		filename.Format ("input%.2d.cfg", slot ++);

		//
		//	Check to see if this file exists
		//
#if defined(RENEGADE_VITA_PORT)
		full_path.Format("user/config/%s", (const char *)filename);
		FileClass *probe = _TheWritingFileFactory->Get_File(full_path);
		const bool exists = probe != NULL && probe->Is_Available();
		if (probe != NULL) _TheWritingFileFactory->Return_File(probe);
		// A missing file can still belong to a recoverable profile in CONFIG.DAT.
		if (!exists && Find_Configuration (filename) < 0) break;
#else
		full_path.Format ("%s\\%s", (const char *)config_path, filename);
		if (::GetFileAttributes (full_path) == 0xFFFFFFFF) break;
#endif
	} while (true);

	return ;
}


////////////////////////////////////////////////////////////////
//
//	Save
//
////////////////////////////////////////////////////////////////
bool
InputConfigMgrClass::Save (void)
{
	return Write_Profile_List (-1, CurrentConfigIndex);
}

bool
InputConfigMgrClass::Write_Profile_List (int omit, int selected)
{
#if defined(RENEGADE_VITA_PORT)
	if (_TheWritingFileFactory == NULL) return false;
	FileClass *file = _TheWritingFileFactory->Get_File (CFG_DICTIONARY_FILENAME);
#else
	FileClass *file = _TheFileFactory->Get_File (CFG_DICTIONARY_FILENAME);
#endif
	if (file == NULL) {
		return false;
	}

	//
	//	Open the file for writing
	//
#if defined(RENEGADE_VITA_PORT)
	// The Controls menu saves too. A card that takes no file must not end the game.
	if (file->Open (FileClass::WRITE) == 0) {
		_TheWritingFileFactory->Return_File (file);
		return false;
	}
#else
	file->Open (FileClass::WRITE);
#endif
	ChunkSaveClass csave(file);

	//
	//	Save the config list to its own chunk
	//
	csave.Begin_Chunk (CHUNKID_CONFIG_LIST);
		Save_Config_List (csave, omit);
	csave.End_Chunk ();

	//
	//	Save the
	//
	csave.Begin_Chunk (CHUNKID_VARIABLES);
		Save_Variables (csave, selected);
	csave.End_Chunk ();

	//
	//	Close the file
	//
	file->Close ();
	bool saved = true;
#if defined(RENEGADE_VITA_PORT)
	saved = !file->Has_Write_Failed ();
	_TheWritingFileFactory->Return_File (file);
#else
	_TheFileFactory->Return_File (file);
#endif
	return saved;
}


////////////////////////////////////////////////////////////////
//
//	Load
//
////////////////////////////////////////////////////////////////
void
InputConfigMgrClass::Load (void)
{
#if defined(RENEGADE_VITA_PORT)
	FileClass *file = _TheWritingFileFactory->Get_File (CFG_DICTIONARY_FILENAME);
#else
	FileClass *file = _TheFileFactory->Get_File (CFG_DICTIONARY_FILENAME);
#endif
	WWASSERT (file != NULL);
	if (file == NULL) {
		return ;
	}

	//
	//	Open the file for reading
	//
	const bool opened = file->Open (FileClass::READ) != 0;
#if defined(RENEGADE_VITA_PORT)
	Check_New_Profile_List = !opened;
#endif
	ChunkLoadClass cload(file);

	//
	//	Read all the chunks stored in this file
	//
	while (opened && cload.Open_Chunk ()) {
		switch(cload.Cur_Chunk_ID ()) {

			case CHUNKID_CONFIG_LIST:
				Load_Config_List (cload);
				break;

			case CHUNKID_VARIABLES:
				Load_Variables (cload);
				break;

			default:
				Debug_Say (("Unrecognized InputConfigMgrClass Chunk ID\n"));
				break;
		}

		cload.Close_Chunk ();
	}

	//
	//	If the configuration list is empty, then add the default
	// configuration file to the list
	//
	if (ConfigList.Count () == 0) {
		InputConfigClass config;
		config.Set_Display_Name (TRANSLATE (IDS_MENU_DEFAULT_SETTINGS));
		config.Set_Filename (DEFAULT_INPUT_FILENAME);
		config.Set_Is_Custom (false);
		config.Set_Is_Default (true);
		ConfigList.Add (config);
		CurrentConfigIndex = 0;
	}

	//
	//	Close the file
	//
	file->Close ();
#if defined(RENEGADE_VITA_PORT)
	_TheWritingFileFactory->Return_File (file);
#else
	_TheFileFactory->Return_File (file);
#endif
	return ;
}


////////////////////////////////////////////////////////////////
//
//	Save_Config_List
//
////////////////////////////////////////////////////////////////
void
InputConfigMgrClass::Save_Config_List (ChunkSaveClass &csave, int omit)
{
	for (int index = 0; index < ConfigList.Count (); index ++) {
		if (index == omit) continue;

		//
		//	Save this configuration object to its own chunk
		//
		csave.Begin_Chunk (CHUNKID_CONFIG_OBJ);
			ConfigList[index].Save (csave);
		csave.End_Chunk ();
	}

	return ;
}


////////////////////////////////////////////////////////////////
//
//	Load_Config_List
//
////////////////////////////////////////////////////////////////
void
InputConfigMgrClass::Load_Config_List (ChunkLoadClass &cload)
{
	//
	//	Read all the sub-chunks
	//
	while (cload.Open_Chunk ()) {
		switch (cload.Cur_Chunk_ID ()) {

			case CHUNKID_CONFIG_OBJ:
			{
				//
				//	Load this configuration object
				//
				InputConfigClass config;
				config.Load (cload);

				//
				//	Add the object to our list
				//
#if defined(RENEGADE_VITA_PORT)
				// Load_Variables clears a damaged or non-leaf filename; such a
				// record has no file to load, save or delete under user/config.
				if (config.Get_Filename ()[0] == 0) {
					break;
				}
#endif
				ConfigList.Add (config);
				break;
			}

			default:
				Debug_Say (("Unrecognized InputConfigMgrClass::Load_Config_List Chunk ID\n"));
				break;
		}

		cload.Close_Chunk ();
	}

	return ;
}


////////////////////////////////////////////////////////////////
//
//	Save_Variables
//
////////////////////////////////////////////////////////////////
void
InputConfigMgrClass::Save_Variables (ChunkSaveClass &csave, int selected)
{
	//
	//	Determine what the filename of the current configuration is
	//
	StringClass filename;
	if (selected >= 0 && selected < ConfigList.Count ()) {
		filename = ConfigList[selected].Get_Filename ();
	} else {
		filename = DEFAULT_INPUT_FILENAME;
	}

	WRITE_MICRO_CHUNK_WWSTRING (csave, VARID_CURRENT_CONFIG, filename);
	return ;
}


////////////////////////////////////////////////////////////////
//
//	Load_Variables
//
////////////////////////////////////////////////////////////////
void
InputConfigMgrClass::Load_Variables (ChunkLoadClass &cload)
{
	StringClass filename;

	//
	//	Read all the microchunks
	//
	while (cload.Open_Micro_Chunk ()) {
		switch(cload.Cur_Micro_Chunk_ID ()) {
			READ_MICRO_CHUNK_WWSTRING (cload, VARID_CURRENT_CONFIG, filename);
		}

		cload.Close_Micro_Chunk ();
	}


	//
	//	Store the index of this configuration
	//
	CurrentConfigIndex = Find_Configuration (filename);
	return ;
}


////////////////////////////////////////////////////////////////
//
//	Get_Config_Path
//
////////////////////////////////////////////////////////////////
void
InputConfigMgrClass::Get_Config_Path (StringClass &full_path)
{
	//
	//	Lookup the path of the executable
	//
	char path[MAX_PATH] = { 0 };
	::GetModuleFileName (NULL, path, sizeof (path));

	//
	//	Strip off the filename
	//
	char *filename_portion = ::strrchr (path, '\\');
	if (filename_portion != NULL) {
		filename_portion[0] = 0;
	}

	//
	//	Build the full path from the EXE's directory
	//
	full_path.Format ("%s\\data\\config", path);
	return ;
}