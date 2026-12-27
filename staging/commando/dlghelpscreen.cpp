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
 *                     $Archive:: /Commando/Code/Commando/dlghelpscreen.cpp      $*
 *                                                                                             *
 *                       Author:: Byon Garrabrant                                                *
 *                                                                                             *
 *                     $Modtime:: 12/14/01 4:07p                                              $*
 *                                                                                             *
 *                    $Revision:: 8                                                          $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "dlghelpscreen.h"
#if 0
#include "dialogresource.h"
#include "tabctrl.h"
#include "dlgevaobjectivestab.h"
#include "dlgevamaptab.h"
#include "dlgevadatatab.h"
#include "dlgevacharacterstab.h"
#include "dlgevaweaponstab.h"
#include "dlgevavehiclestab.h"
#include "dlgevabuildingstab.h"
#include "cnetwork.h"
#include "gamemode.h"
#include "wolgmode.h"
#include "dialogmgr.h"
#include "gametype.h"
#endif
#include "menubackdrop.h"
#include "gameinitmgr.h"
#include "input.h"
#if defined(RENEGADE_VITA_PORT)
#include "dialogtext.h"
#include "translatedb.h"
#include "renegade_vita_help_screen.h"
#include "renegade_vita_text.h"
#include "wwstring.h"
#endif

////////////////////////////////////////////////////////////////
//
//	HelpScreenDialogClass
//
////////////////////////////////////////////////////////////////
HelpScreenDialogClass::HelpScreenDialogClass (void)	:
	MenuDialogClass ( IDD_HELP_SCREEN )
{
	return ;
}


////////////////////////////////////////////////////////////////
//
//	~HelpScreenDialogClass
//
////////////////////////////////////////////////////////////////
HelpScreenDialogClass::~HelpScreenDialogClass (void)
{
	return ;
}


#if defined(RENEGADE_VITA_PORT)
////////////////////////////////////////////////////////////////
//
//	Show_Pad_Controls
//
//	The backdrop has a box for each key of the PC layout. The boxes are
// filled with the pad, so several of them get another caption, and what
// has no box is listed in the free space below the weapons.
//
////////////////////////////////////////////////////////////////
// A text that is not in the template; Start_Dialog creates only those.
class HelpLineClass : public DialogTextClass
{
public:
	void		Create (void)	{ On_Create (); }
};

static const int HELP_STATIC_ID = 0xFFFF;	// IDC_STATIC; the template holds 16 bits

static void
Place_Text (DialogBaseClass *dialog, DialogControlClass *control, const RenegadeVitaHelpText &text)
{
	const RectClass &screen = Render2DClass::Get_Screen_Resolution ();
	const RectClass &frame = dialog->Get_Rect ();
	const float x_scale = screen.Width () / 400.0F;
	const float y_scale = screen.Height () / 300.0F;
	RectClass rect;
	rect.Left	= int(frame.Left + text.x * x_scale);
	rect.Top		= int(frame.Top + text.y * y_scale);
	rect.Right	= int(rect.Left + text.width * x_scale);
	rect.Bottom	= int(rect.Top + text.height * y_scale);
	control->Set_Window_Rect (rect);
	return ;
}

// The table names the default buttons; the page shows the ones that are
// assigned now. A line may start with the mark of its text style, like %s.
// A name with SELECT is wider than a box: it goes on in a second line behind
// the letter that is given.
static void
Set_Pad_Text (DialogControlClass *control, const WCHAR *text, WCHAR break_behind = 0)
{
	WideStringClass shown;
	StringClass sentence;
	const bool style = text[0] == L'%' && text[1] != 0;
	WideStringClass (style ? text + 2 : text).Convert_To (sentence);
	Renegade_Vita_Name_Buttons (sentence, shown);
	bool with_select = false;
	for (int letter = 0; break_behind != 0 && letter < shown.Get_Length (); letter ++) {
		with_select = with_select || shown[letter] == L'+';
	}
	if (with_select) {
		WideStringClass broken;
		for (int letter = 0; letter < shown.Get_Length (); letter ++) {
			broken += shown[letter];
			if (shown[letter] == break_behind) broken += L' ';
		}
		shown = broken;
	}
	if (style) {
		WideStringClass marked;
		marked += text[0];
		marked += text[1];
		marked += (const WCHAR *)shown;
		shown = marked;
	}
	control->Set_Text (shown);
	return ;
}

static void
Show_Pad_Controls (DialogBaseClass *dialog)
{
	const bool pstv = Renegade_Vita_Is_PSTV ();

	for (unsigned index = 0; index < RENEGADE_VITA_HELP_KEY_COUNT; index ++) {
		const RenegadeVitaHelpKey &key = Renegade_Vita_Help_Keys[index];
		Set_Pad_Text (dialog->Get_Dlg_Item (key.control_id), pstv ? key.pstv : key.vita,
			key.box.width != 0 ? L'/' : L'+');
		if (key.box.width != 0) {
			Place_Text (dialog, dialog->Get_Dlg_Item (key.control_id), key.box);
		}
	}

	for (unsigned index = 0; index < RENEGADE_VITA_HELP_CAPTION_COUNT; index ++) {
		const RenegadeVitaHelpCaption &caption = Renegade_Vita_Help_Captions[index];
		const WideStringClass retail (TRANSLATE (caption.string_id));
		for (int control = 0; control < dialog->Get_Control_Count (); control ++) {
			DialogControlClass *text = dialog->Get_Control (control);
			if (text->Get_ID () == HELP_STATIC_ID && retail == text->Get_Text ()) {
				text->Set_Text (caption.text);
				Place_Text (dialog, text, caption.box);
				break;
			}
		}
	}

	for (unsigned index = 0; index < RENEGADE_VITA_HELP_LINE_COUNT; index ++) {
		const RenegadeVitaHelpLine &line = Renegade_Vita_Help_Lines[index];
		HelpLineClass *text = new HelpLineClass;
		Set_Pad_Text (text, pstv ? line.pstv : line.vita);
		text->Set_Style (WS_VISIBLE | SS_LEFTNOWORDWRAP);
		text->Set_ID (HELP_STATIC_ID);
		Place_Text (dialog, text, line.box);
		dialog->Add_Control (text);
		text->Create ();
	}
	return ;
}
#endif

////////////////////////////////////////////////////////////////
//
//	On_Init_Dialog
//
////////////////////////////////////////////////////////////////
void
HelpScreenDialogClass::On_Init_Dialog (void)
{
	MenuDialogClass::On_Init_Dialog ();

#if defined(RENEGADE_VITA_PORT)
	Show_Pad_Controls (this);
#else
	int	key_table[][2] = {
		{ IDC_HELP_KEY_FORWARD,		INPUT_FUNCTION_MOVE_FORWARD },
		{ IDC_HELP_KEY_BACKWARD,	INPUT_FUNCTION_MOVE_BACKWARD },
		{ IDC_HELP_KEY_LEFT,		INPUT_FUNCTION_MOVE_LEFT },
		{ IDC_HELP_KEY_RIGHT,		INPUT_FUNCTION_MOVE_RIGHT },
		{ IDC_HELP_KEY_RETURN,		INPUT_FUNCTION_MENU_TOGGLE },
		{ IDC_HELP_KEY_WALK,		INPUT_FUNCTION_WALK_MODE },
		{ IDC_HELP_KEY_CROUCH,		INPUT_FUNCTION_CROUCH },
		{ IDC_HELP_KEY_JUMP,		INPUT_FUNCTION_JUMP },
		{ IDC_HELP_KEY_OBJECTIVES,	INPUT_FUNCTION_EVA_MISSION_OBJECTIVES_TOGGLE },
		{ IDC_HELP_KEY_NEXT_WEAPON,	INPUT_FUNCTION_NEXT_WEAPON },
		{ IDC_HELP_KEY_ACTION,		INPUT_FUNCTION_ACTION },
		{ IDC_HELP_KEY_CYCLE_POGS,	INPUT_FUNCTION_CYCLE_POG },
		{ IDC_HELP_KEY_WEAPON1,	INPUT_FUNCTION_SELECT_WEAPON_1 },
		{ IDC_HELP_KEY_WEAPON2,	INPUT_FUNCTION_SELECT_WEAPON_2 },
		{ IDC_HELP_KEY_WEAPON3,	INPUT_FUNCTION_SELECT_WEAPON_3 },
		{ IDC_HELP_KEY_WEAPON4,	INPUT_FUNCTION_SELECT_WEAPON_4 },
		{ IDC_HELP_KEY_WEAPON5,	INPUT_FUNCTION_SELECT_WEAPON_5 },
	};

#define	KEY_TABLE_SIZE	(sizeof(key_table)/sizeof(key_table[0]))

	for ( int i = 0; i < KEY_TABLE_SIZE; i++ ) {
		int key = Input::Get_Primary_Key_For_Function( key_table[i][1] );
		WideStringClass wstr(0,true);
		Input::Get_Translated_Key_Name( key, wstr );
		Set_Dlg_Item_Text( key_table[i][0], wstr );
	}
#endif

	return ;
}


////////////////////////////////////////////////////////////////
//
//	On_Command
//
////////////////////////////////////////////////////////////////
void
HelpScreenDialogClass::On_Command (int ctrl_id, int message_id, DWORD param)
{
	switch (ctrl_id)
	{
		case IDOK:
		case IDCANCEL:
#if !defined(RENEGADE_VITA_PORT)
			GameInitMgrClass::Continue_Game ();
#endif
			break;
	}

	//
	//	Allow the base class to process the message (if necessary)
	//
	MenuDialogClass::On_Command (ctrl_id, message_id, param);
	return ;
}


////////////////////////////////////////////////////////////////
//
//	Display
//
////////////////////////////////////////////////////////////////
void
HelpScreenDialogClass::Display (void)
{
	START_DIALOG (HelpScreenDialogClass);
	return ;
}


////////////////////////////////////////////////////////////////
//
//	On_Menu_Activate
//
////////////////////////////////////////////////////////////////
void
HelpScreenDialogClass::On_Menu_Activate (bool onoff)
{
	if (onoff) {

		//
		//	Replace the backdrop
		//
		MenuBackDropClass *	new_backdrop = new MenuBackDropClass;
		new_backdrop->Set_Model( "IF_HELPLOAD" );
		new_backdrop->Set_Animation( "IF_HELPLOAD.IF_HELPLOAD" );
		OldBackdrop = Replace_BackDrop( new_backdrop );
	} else {

		//
		//	Restore the old backdrop
		//
		if (OldBackdrop != NULL) {
			OldBackdrop = Replace_BackDrop (OldBackdrop);
			if (OldBackdrop != NULL) {
				delete OldBackdrop;
				OldBackdrop = NULL;
			}
		}		
	}

	return ;
}


////////////////////////////////////////////////////////////////
//
//	On_Destroy
//
////////////////////////////////////////////////////////////////
void
HelpScreenDialogClass::On_Destroy (void)
{
	//
	//	Restore the old backdrop
	//
	if (OldBackdrop != NULL) {
		OldBackdrop = Replace_BackDrop (OldBackdrop);
		if (OldBackdrop != NULL) {
			delete OldBackdrop;
			OldBackdrop = NULL;
		}
	}		

	return ;
}


////////////////////////////////////////////////////////////////
//
//	On_Key_Down
//
////////////////////////////////////////////////////////////////
bool
HelpScreenDialogClass::On_Key_Down (uint32 key_id, uint32 key_data)
{
	bool retval = false;

	switch (key_id)
	{
		case VK_RETURN:
		case VK_F1:
#if !defined(RENEGADE_VITA_PORT)
			GameInitMgrClass::Continue_Game ();
#else
			retval = MenuDialogClass::On_Key_Down (key_id, key_data);
#endif
			break;

		default:
			retval = MenuDialogClass::On_Key_Down (key_id, key_data);
			break;
	}

	return retval;
}

