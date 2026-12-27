#pragma once

#include "input.h"
#include "directinput.h"
// Renegade_Vita_Key_Label names DIK_* scan codes; keep this header
// self-contained so include order in input.cpp/dlghelpscreen.cpp is irrelevant.
#include <dinput.h>
#include "renegade_vita_device.h"

// The name of a button that has no function, and of a function without one.
inline const WCHAR *Renegade_Vita_Unbound_Label() { return L"Unbound"; }

// The pad of a PSTV has two shoulder rows, and the upper one is named. NULL
// for a key that no button sends: its PC name means nothing to the player.
inline const WCHAR *Renegade_Vita_Key_Label(int key)
{
	const bool pstv = Renegade_Vita_Is_PSTV();
	switch (key) {
	case Input::SLIDER_JOYSTICK_UP: return L"L stick up";
	case Input::SLIDER_JOYSTICK_DOWN: return L"L stick down";
	case Input::SLIDER_JOYSTICK_LEFT: return L"L stick left";
	case Input::SLIDER_JOYSTICK_RIGHT: return L"L stick right";
	case Input::SLIDER_MOUSE_UP: return L"R stick up";
	case Input::SLIDER_MOUSE_DOWN: return L"R stick down";
	case Input::SLIDER_MOUSE_LEFT: return L"R stick left";
	case Input::SLIDER_MOUSE_RIGHT: return L"R stick right";
	case DirectInput::BUTTON_JOYSTICK_A: return pstv ? L"L1" : L"L";
	case DirectInput::BUTTON_JOYSTICK_B: return pstv ? L"R1" : L"R";
	case DirectInput::BUTTON_MOUSE_LEFT: return pstv ? NULL : L"Front touch";
	case DIK_SPACE: return L"Cross";
	case DIK_LCONTROL: return L"Circle";
	case DIK_E: return L"Triangle";
	case DIK_R: return L"Square";
	case DIK_UP: return L"D-pad Up";
	case DIK_DOWN: return L"D-pad Down";
	case DIK_LEFT: return L"D-pad Left";
	case DIK_RIGHT: return L"D-pad Right";
	case DIK_BACK: return L"SELECT";
	case DIK_ESCAPE: return L"START";
	case DIK_F: return pstv ? L"R3" : L"Rear touch";
	case DIK_M: return L"SELECT+D-pad Up";
	case DIK_O: return L"SELECT+D-pad Down";
	case DIK_F5: return L"SELECT+Square";
	// Practice and network games.
	case DIK_F7: return L"SELECT+Square";
	case DIK_F8: return L"SELECT+Cross";
	case DIK_F9: return L"SELECT+D-pad Up";
	case DIK_T: return L"SELECT+Triangle";
	case DIK_Y: return L"SELECT+Circle";
	default: return NULL;
	}
}

// The button that works a function now: the first of its two keys that a
// button sends.
inline const WCHAR *Renegade_Vita_Function_Label(int function)
{
	const WCHAR *label = Renegade_Vita_Key_Label(Input::Get_Primary_Key_For_Function(function));
	if (label == NULL) label = Renegade_Vita_Key_Label(Input::Get_Secondary_Key_For_Function(function));
	return label != NULL ? label : Renegade_Vita_Unbound_Label();
}

// DirectInput::Read gives Return to Cross and Escape to Circle whatever the
// system setting is. Only the keyboard of the system follows that setting.
inline const WCHAR *Renegade_Vita_Confirm_Label() { return L"Cross"; }
inline const WCHAR *Renegade_Vita_Back_Label() { return L"Circle"; }

// The ten commands of a radio page, in the order of radio_buttons and the
// left stick in DirectInput::Read. The shoulder buttons that open the page
// are held while its list is on the screen.
inline const WCHAR *Renegade_Vita_Radio_Command_Label(int index)
{
	static const WCHAR *const labels[10] = {
		L"D-pad Up", L"D-pad Down", L"D-pad Left", L"D-pad Right",
		L"Triangle", L"Circle", L"Cross", L"Square", L"L stick up", L"L stick down"
	};
	return index >= 0 && index < 10 ? labels[index] : L"";
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
