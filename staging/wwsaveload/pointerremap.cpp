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
 *                 Project Name : WWSaveLoad                                                   *
 *                                                                                             *
 *                     $Archive:: /Commando/Code/wwsaveload/pointerremap.cpp                  $*
 *                                                                                             *
 *                       Author:: Greg Hjelstrom                                               *
 *                                                                                             *
 *                     $Modtime:: 5/09/01 11:36a                                              $*
 *                                                                                             *
 *                    $Revision:: 9                                                           $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */


#include "pointerremap.h"
#include <stdint.h>
extern int A30_Vita_Log(const char *format, ...) __attribute__((weak));
#include "refcount.h"
#include "wwdebug.h"


const int POINTER_TABLES_GROWTH_STEP = 4096;


PointerRemapClass::PointerRemapClass(void)
{
	PointerPairTable.Set_Growth_Step(POINTER_TABLES_GROWTH_STEP);
	ExpectTable.Set_Growth_Step(256);
	PointerRequestTable.Set_Growth_Step(POINTER_TABLES_GROWTH_STEP);
	RefCountRequestTable.Set_Growth_Step(POINTER_TABLES_GROWTH_STEP);
}

PointerRemapClass::~PointerRemapClass(void)
{
}

void PointerRemapClass::Reset(void)
{
	// Delete_All() reallocates the old capacity, so one large .lsd load kept
	// its tables for the rest of the process. Clear() frees them; Add() grows
	// them again by the same growth step on the next load.
	PointerPairTable.Clear();
	PointerRequestTable.Clear();
	RefCountRequestTable.Clear();
	ExpectTable.Clear();
}

bool PointerRemapClass::Process(bool loaded, bool player_save)
{
	bool remapped = true;
	if ( PointerPairTable.Count() > 0 ) {
		qsort(&PointerPairTable[0], PointerPairTable.Count(), sizeof(PointerPairTable[0]), ptr_pair_compare_function);
	}
	// A save names every object once, and its pointers lead to the right class.
	for (int index = 1; player_save && index < PointerPairTable.Count(); index++) {
		if (PointerPairTable[index].OldPointer == PointerPairTable[index - 1].OldPointer &&
			PointerPairTable[index].NewPointer != PointerPairTable[index - 1].NewPointer) loaded = false;
	}
	for (int index = 0; player_save && index < ExpectTable.Count(); index++) {
		if (Is_As_Expected(ExpectTable[index])) continue;
		if (loaded && A30_Vita_Log != NULL) {
			A30_Vita_Log("A3.9 saveload: pointer leads to the wrong object old=%08X needed=%d\n",
				(unsigned)(uintptr_t)*ExpectTable[index].Pointer, ExpectTable[index].Needed ? 1 : 0);
		}
		// Also a save that is in order can hold the address of an object that is gone,
		// where another object stands by now. It counts as one that leads nowhere.
		if (ExpectTable[index].Needed) loaded = false;
		else *ExpectTable[index].Pointer = NULL;
	}
	if (!loaded) {
		// Damaged data can name an object of another class. What was loaded is
		// only cleared again now, and that needs no connections.
		for (int index = 0; index < PointerRequestTable.Count(); index++) *PointerRequestTable[index].PointerToRemap = NULL;
		for (int index = 0; index < RefCountRequestTable.Count(); index++) *RefCountRequestTable[index].PointerToRemap = NULL;
		return false;
	}

	if ( PointerRequestTable.Count() > 0 ) {
		qsort(&PointerRequestTable[0],PointerRequestTable.Count(), sizeof(PointerRequestTable[0]), ptr_request_compare_function);
		remapped = Process_Request_Table(PointerRequestTable,false) && remapped;
	}

	// remap the ref-counted pointers
	if ( RefCountRequestTable.Count() > 0 ) {
		qsort(&RefCountRequestTable[0],RefCountRequestTable.Count(), sizeof(RefCountRequestTable[0]), ptr_request_compare_function);
		remapped = Process_Request_Table(RefCountRequestTable,true) && remapped;
	}
	return remapped;
}

bool PointerRemapClass::Is_As_Expected(const PtrExpectStruct & expected) const
{
	const void *wanted = *expected.Pointer;
	int low = 0;
	for (int high = PointerPairTable.Count(); low < high; ) {
		const int middle = (low + high) / 2;
		if (PointerPairTable[middle].OldPointer < wanted) low = middle + 1; else high = middle;
	}
	// The first part of an object can have the same address as the object.
	bool found = false;
	for (; low < PointerPairTable.Count() && PointerPairTable[low].OldPointer == wanted; low++) {
		if (expected.Test(PointerPairTable[low].Kind)) return true;
		found = true;
	}
	return !found && !expected.Needed;
}

bool PointerRemapClass::Process_Request_Table(DynamicVectorClass<PtrRemapStruct> & request_table,bool refcount)
{
	bool remapped = true;
	// Remap the pointers
	int pointer_index = 0;
	int pair_index = 0;

	for (pointer_index = 0; pointer_index < request_table.Count(); pointer_index++) {

		void * pointer_to_remap = *(request_table[pointer_index].PointerToRemap);
		int pre_search_index = pair_index;

		// Find the pair which contains the pointer we are looking for as its "old" pointer
		while (	(pair_index < PointerPairTable.Count()) &&
					(PointerPairTable[pair_index].OldPointer < pointer_to_remap)  ) 
		{
			pair_index++;
		}
	
		if (pointer_to_remap == NULL) {
			// Serialized null is already resolved and needs no pair-table entry.
			*request_table[pointer_index].PointerToRemap = NULL;
		} else if ((pair_index < PointerPairTable.Count()) && (PointerPairTable[pair_index].OldPointer == pointer_to_remap)) {

			// we found the match, plug in the new pointer and add a ref if needed.
			*request_table[pointer_index].PointerToRemap = PointerPairTable[pair_index].NewPointer;

			if (refcount && *request_table[pointer_index].PointerToRemap != NULL) {
				RefCountClass * refptr = (RefCountClass *)(*request_table[pointer_index].PointerToRemap);
				refptr->Add_Ref();
			}

		} else {
			
			// Failed to re-map the pointer.
			// warn the user, set pointer to NULL, reset index to the pre_search_index.
			// If this happens, things could be going very wrong.  (find out why its happening!)
			pair_index = pre_search_index;
			*request_table[pointer_index].PointerToRemap = NULL;
			// Original release behavior: warn and continue with NULL. Retail
			// level data contains such references; failing the whole load
			// rejected every shipped mission on the Vita.
			static unsigned rv_remap_miss_logs = 0U;
			if (A30_Vita_Log != NULL && rv_remap_miss_logs < 16U) {
				++rv_remap_miss_logs;
				A30_Vita_Log("A3.9 saveload: pointer remap miss old=%08X refcount=%d (set NULL, original warn-and-continue)\n",
					(unsigned)(uintptr_t)pointer_to_remap, refcount ? 1 : 0);
			}
#ifdef WWDEBUG			
			const char * file = request_table[pointer_index].File;
			int line = request_table[pointer_index].Line;
			WWDEBUG_SAY(("Warning! Failed to re-map pointer! old_ptr = 0x%X  file = %s  line = %d\r\n",(unsigned int)pointer_to_remap,file,line));
			WWASSERT( 0 );
#endif
		}
	}
	return remapped;
}

void PointerRemapClass::Register_Pointer (void *old_pointer, void *new_pointer, uint32 kind)
{
	PointerPairTable.Add(PtrPairStruct(old_pointer,new_pointer,kind));
}

void PointerRemapClass::Expect_Pointer (void **pointer, KindTest test, bool needed)
{
	PtrExpectStruct expected;
	expected.Pointer = pointer;
	expected.Test = test;
	expected.Needed = needed;
	ExpectTable.Add(expected);
}

#ifdef WWDEBUG
void PointerRemapClass::Request_Pointer_Remap(void **pointer_to_convert,const char * file,int line)
{
	PtrRemapStruct remap;
	remap.PointerToRemap = pointer_to_convert;
	remap.File = file;
	remap.Line = line;
	PointerRequestTable.Add(remap);
}

void PointerRemapClass::Request_Ref_Counted_Pointer_Remap (RefCountClass **pointer_to_convert,const char * file, int line)
{
	PtrRemapStruct remap;
	remap.PointerToRemap = (void**)pointer_to_convert;
	remap.File = file;
	remap.Line = line;
	RefCountRequestTable.Add(remap);
}

#else

void PointerRemapClass::Request_Pointer_Remap (void **pointer_to_convert)
{
	PtrRemapStruct remap;
	remap.PointerToRemap = pointer_to_convert;
	PointerRequestTable.Add(remap);
}

void PointerRemapClass::Request_Ref_Counted_Pointer_Remap (RefCountClass **pointer_to_convert)
{
	PtrRemapStruct remap;
	remap.PointerToRemap = (void**)pointer_to_convert;
	RefCountRequestTable.Add(remap);
}

#endif

/*
** sort compare function for pointer pair structures
** sorts by the old pointer value
*/
int __cdecl PointerRemapClass::ptr_pair_compare_function(void const * ptr1, void const * ptr2)
{
	void * old1 = ((PointerRemapClass::PtrPairStruct const *)ptr1)->OldPointer;
	void * old2 = ((PointerRemapClass::PtrPairStruct const *)ptr2)->OldPointer;

	if (old1 == old2) {
		return(0);
	}
	if (old1 < old2) {
		return(-1);
	}
	return(1);
}

/*
** sort compare function for pointer remap structures
** sorts by the old pointer value
*/
int __cdecl PointerRemapClass::ptr_request_compare_function(void const * ptr1, void const * ptr2)
{
	PtrRemapStruct * remap1 = (PtrRemapStruct *)ptr1;
	PtrRemapStruct * remap2 = (PtrRemapStruct *)ptr2;
	
	void * old1 = *(remap1->PointerToRemap);
	void * old2 = *(remap2->PointerToRemap);

	if (old1 == old2) {
		return(0);
	}
	if (old1 < old2) {
		return(-1);
	}
	return(1);
}


