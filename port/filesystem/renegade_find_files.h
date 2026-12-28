#pragma once

#include "renegade_paths.h"
#include "win32_compat.h"

// Narrow Win32 directory-enumeration replacement used by original menu code.
// Patterns are logical Renegade read paths and are resolved beneath the retail
// root; callers never receive an arbitrary host directory handle.
void Renegade_Set_Find_Roots(const RenegadePathRoots &roots);
// True only after the user config directory proves that no list or replacement exists.
bool Renegade_Control_List_Missing();
HANDLE Renegade_Find_First(const char *logical_pattern, WIN32_FIND_DATA *result);
BOOL Renegade_Find_Next(HANDLE handle, WIN32_FIND_DATA *result);
BOOL Renegade_Find_Close(HANDLE handle);
// Available bytes on the user save volume; failure must not mean enough space.
bool Renegade_Get_User_Free_Space(uint64_t &bytes);
// A canonical manual slot basename, or zero for any other list entry.
int Renegade_Manual_Save_Slot_Number(const char *name, bool include_companions = false);
// Positive slot number after a complete scan, or zero on a directory error.
int Renegade_First_Free_Manual_Save_Slot();
// A recovered copy must be separated from its slot before the player changes it.
bool Renegade_Save_Recovery_Blocked(const char *logical_path);
bool Renegade_Delete_User_Save(const char *logical_path);
