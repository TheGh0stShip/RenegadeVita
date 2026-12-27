#pragma once

#include "dialogbase.h"
#include "dialogcontrol.h"
#include "dialogresource.h"
#include "dialogtext.h"
#include "renegade_vita_network_text.h"
#include "resource.h"

// The server list uses the LAN template. Its title is short, and the row of
// the LAN nickname, which has no use here, holds one status line below the list.
inline void Renegade_Vita_Set_Up_Server_List(DialogBaseClass *dialog)
{
	DialogControlClass *const nickname = dialog->Get_Dlg_Item(IDC_NICKNAME_EDIT);
	if (nickname != NULL) {
		nickname->Enable(false);
		nickname->Show(false);
	}
	dialog->Set_Dlg_Item_Text(0xffff, RENEGADE_VITA_SERVERS_TITLE);	// IDC_STATIC in a template
	DialogControlClass *const status = dialog->Get_Dlg_Item(IDC_MP_NICKNAME_STATIC);
	DialogControlClass *const list = dialog->Get_Dlg_Item(IDC_GAME_LIST_CTRL);
	if (status == NULL || list == NULL) return;
	RectClass row = status->Get_Window_Rect();
	row.Left = list->Get_Window_Rect().Left;
	row.Right = list->Get_Window_Rect().Right;
	status->Set_Window_Rect(row);
	status->Set_Style((status->Get_Style() & ~DWORD(SS_TYPEMASK)) | SS_LEFTNOWORDWRAP);
	status->Set_Text(L"");
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
