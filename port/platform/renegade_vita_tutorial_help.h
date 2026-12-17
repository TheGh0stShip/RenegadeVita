#ifndef RENEGADE_VITA_TUTORIAL_HELP_H
#define RENEGADE_VITA_TUTORIAL_HELP_H

#include "string_ids.h"

// Presentation-only replacements for English campaign and loading hints.
// Unknown messages and other languages retain TranslateDB ownership.
inline const char *Renegade_Vita_Tutorial_Help(int string_id, unsigned language)
{
	if (language != 0U) return nullptr; // TranslateDBClass::LANGID_ENGLISH
	switch (string_id) {
	// Spoken tutorial captions use different IDs from the short HUD hints.
	case IDS_MTUDSGN_DSGN0011I1GCLS_TXT:
		return "Use rear touch, Select + Circle or PSTV R3 to switch views.";
	case IDS_MTUDSGN_DSGN0014I1GCLS_TXT:
	case IDS_MTUDSGN_DSGN0015I1GCLS_TXT:
		return "Use the right stick to look around.";
	case IDS_MTUDSGN_DSGN0018I1GCLS_TXT:
		return "Use the left stick to move forward, back and sideways.";
	case IDS_MTUDSGN_DSGN0019I1GCLS_TXT:
		return "Use the right stick to turn while moving with the left stick.";
	case IDS_MTUDSGN_DSGN0027I1GCLS_TXT:
		return "Press Circle to crouch.";
	case IDS_MTUDSGN_DSGN0046I1GCLS_TXT:
		return "Press Cross to jump.";
	case IDS_MTUDSGN_DSGN0048I1GCLS_TXT:
		return "To jump onto a small object, press Cross and move the left stick forward.";
	case IDS_MTUDSGN_DSGN0049I1GCLS_TXT:
		return "To climb a ladder, approach it and press Triangle.";
	case IDS_MTUDSGN_DSGN0050I1GCLS_TXT:
		return "Use the left stick to climb up or down the ladder.";
	case IDS_MTUDSGN_DSGN0060I1GCLS_TXT:
		return "Press Start to access your EVA unit.";
	case IDS_MTUDSGN_DSGN0079I1GCLS_TXT:
		return "Press Triangle to talk to a soldier.";
	case IDS_MTUDSGN_DSGN0157I1GSRS_TXT:
		return "Use D-pad Left/Right to select the Auto-Pistol, then head to the firing range.";
	case IDS_MTUDSGN_DSGN0165I1GSRS_TXT:
		return "Aim at a target and press R to fire.";
	case IDS_MTUDSGN_DSGN0170I1GSRS_TXT:
		return "Use D-pad Left/Right to select the Sniper Rifle.";
	case IDS_MTUDSGN_DSGN0172I1GSRS_TXT:
		return "Press L to activate the scope.";
	case IDS_MTUDSGN_DSGN0173I1GSRS_TXT:
		return "Use D-pad Up/Down to zoom in and out.";
	case IDS_MTUDSGN_DSGN0177I1GSRS_TXT:
		return "Press L again to deactivate the scope.";
	case IDS_MTUDSGN_DSGN0184I1GSRS_TXT:
		return "Press Square to reload.";
	case IDS_MTUDSGN_DSGN0188I1GSRS_TXT:
		return "Use D-pad Left/Right to select the Auto-Rifle.";
	case IDS_MTUDSGN_DSGN0191I1GSRS_TXT:
		return "Use D-pad Left/Right to select the Grenade Launcher.";
	case IDS_MTUDSGN_DSGN0196I1GSRS_TXT:
		return "Use D-pad Left/Right to select the Chain Gun.";
	case IDS_MTUDSGN_DSGN0199I1GSRS_TXT:
		return "Use D-pad Left/Right to select the Flamethrower.";
	case IDS_MTUDSGN_DSGN0203I1GSRS_TXT:
		return "Use D-pad Left/Right to select the Rocket Launcher.";
	case IDS_MTUDSGN_DSGN0219I1GSRS_TXT:
		return "Use D-pad Left/Right to select the Ion Cannon Beacon.";
	case IDS_MTUDSGN_DSGN0209I1GSRS_TXT:
		return "Use D-pad Left/Right to select Remote C4.";
	case IDS_MTUDSGN_DSGN0210I1GSRS_TXT:
		return "Press R to place C4.";
	case IDS_MTUDSGN_DSGN0211I1GSRS_TXT:
		return "Press L to detonate Remote C4.";
	case IDS_MTUDSGN_DSGN0253I1GSEN_TXT:
		return "Face the vehicle door and press Triangle to enter.";
	case IDS_MTUDSGN_DSGN0257I1GSEN_TXT:
		return "Aim with the right stick and drive with the left stick.";
	case IDS_MTUDSGN_DSGN0258I1GSEN_TXT:
		return "Move the left stick forward to accelerate, or back to brake and reverse.";
	case IDS_M01DSGN_DSGN0515I1DSGN_TXT:
		return "Left stick: move. Right stick: look. Start: EVA.";
	case MX0_HELPTEXT_01:
		return "Use the right stick to look around.";
	case MX0_HELPTEXT_02:
		return "Use the left stick to move.";
	case MX0_HELPTEXT_03:
		return "Press Start to open your EVA unit.";
	case MX0_HELPTEXT_04:
		return "Press R to fire your weapon.";
	case IDS_M01DSGN_DSGN0516I1DSGN_TXT:
		return "Press Start, then choose Objectives in your EVA unit.";
	case IDS_M01DSGN_DSGN0517I1DSGN_TXT:
		return "Press Start, then choose Map in your EVA unit.";
	case IDS_M01DSGN_DSGN0520I1DSGN_TXT:
		return "Use D-pad Left/Right to cycle weapons.";
	case IDS_M01DSGN_DSGN0521I1DSGN_TXT:
		return "Press L to activate or deactivate the sniper scope.";
	case IDS_M01DSGN_DSGN0522I1DSGN_TXT:
		return "Use D-pad Up/Down to zoom in and out.";
	case IDS_M01DSGN_DSGN0523I1DSGN_TXT:
		return "Press R to place C4.";
	case IDS_M01DSGN_DSGN0524I1DSGN_TXT:
		return "Press L to detonate Remote C4.";
	case IDS_MTUDSGN_DSGN0382I1DSGN_TXT:
		return "Press Circle to crouch.";
	case IDS_M01DSGN_DSGN0514I1DSGN_TXT:
	case IDS_MTUDSGN_DSGN0383I1DSGN_TXT:
		return "Press Triangle to use ladders.";
	case IDS_MTUDSGN_DSGN0384I1DSGN_TXT:
		return "Press Cross to jump.";
	case IDS_MTUDSGN_DSGN0385I1DSGN_TXT:
		return "Press Triangle to talk to the soldier.";
	case IDS_M02DSGN_DSGN0186I1DSGN_TXT:
		return "Press Triangle to enter the Humm-Vee.";
	case IDS_MP_PURCHASE_HUD:
		return "Press Triangle to use the purchase terminal.";
	case IDS_MTUDSGN_DSGN0390I1DSGN_TXT:
		return "Use D-pad Left/Right to select the Auto-Pistol.";
	case IDS_M01DSGN_DSGN0518I1DSGN_TXT:
		return "Use D-pad Left/Right to select the Sniper Rifle.";
	case IDS_MTUDSGN_DSGN0392I1DSGN_TXT:
		return "Use D-pad Left/Right to select the Auto-Rifle.";
	case IDS_MTUDSGN_DSGN0393I1DSGN_TXT:
		return "Use D-pad Left/Right to select the Rocket Launcher.";
	case IDS_M01DSGN_DSGN0519I1DSGN_TXT:
		return "Use D-pad Left/Right to select Remote C4.";
	case IDS_MTUDSGN_DSGN0394I1DSGN_TXT:
		return "Use D-pad Left/Right to select the Ion Cannon Beacon.";
	case IDS_M04DSGN_DSGN0014I1EVAG_TXT:
		return "Press Triangle at the missile racks to sabotage them.";
	case IDS_M04DSGN_DSGN0018I1EVAG_TXT:
		return "Press Triangle at the torpedo racks to sabotage them.";
	case IDS_MTUDSGN_DSGN0087I1GCLS_TXT:
		return "Press Start to open the menu and end training.";
	case IDS_MTUDSGN_DSGN0174I1GSRS_TXT:
		return "Use D-pad Up/Down to adjust the zoom.";
	case IDS_MTUDSGN_DSGN0197I1GSRS_TXT:
		return "Use D-pad Left/Right to switch between the Automatic Rifle and Chain Gun.";
	case IDS_MTUDSGN_DSGN0338A1GCLS_TXT:
		return "Press Start and choose Objectives to see your remaining training tasks.";
	case IDS_MTUDSGN_DSGN0372I1GCLS_TXT:
		return "Face the terminal and press Triangle to control the tower weaponry.";
	case IDS_Enc_Obj_Rec_M00_01:
		return "Hint: Press Triangle to enter vehicles.";
	case IDS_Enc_Obj_Rec_M00_02:
		return "2. Use D-pad Left/Right to cycle weapons.";
	case IDS_M01DSGN_DSGN0525I1DSGN_TXT:
		return "Press Select + Square to quicksave.";
	case IDS_M01DSGN_DSGN0526I1DSGN_TXT:
		return "Press Triangle to talk to the P.O.W.";
	case IDS_MTUDSGN_DSGN0397I1DSGN_TXT:
		return "Press Triangle to enter the Medium Tank.";
	case IDS_LoadScreen_Tutorial_Item_01_Title:
		return "EVA HELP";
	case IDS_LoadScreen_Tutorial_Item_01_Text:
		return "Press Start and select Help for controls and on-screen information.";
	case IDS_LoadScreen_Tutorial_Item_02_Title:
		return "PRESS START FOR OPTIONS AND DATA LINKS";
	case IDS_LoadScreen_Tutorial_Item_03_Title:
		return "EVA OBJECTIVES";
	case IDS_LoadScreen_Tutorial_Item_03_Text:
		return "Press Start and choose Objectives to review your current tasks.";
	case IDS_LoadScreen_Tutorial_Item_04_Title:
		return "EVA MAP";
	case IDS_LoadScreen_Tutorial_Item_04_Text:
		return "Press Start and choose Map to see areas you have explored.";
	case IDS_M01DSGN_DSGN0527I1DSGN_TXT:
		return "Press Triangle to hack the mainframe.";
	case IDS_M01DSGN_DSGN0528I1DSGN_TXT:
		return "Press Triangle to activate the gate switch.";
	case IDS_LoadScreen_MX0_Hint_01_Title:
		return "EVA HELP";
	case IDS_LoadScreen_MX0_Hint_01_Verbose:
		return "Press Start and select Help for controls and on-screen information.";
	case IDS_LoadScreen_MX0_Hint_02_Title:
		return "RIGHT STICK TO AIM";
	case IDS_LoadScreen_MX0_Hint_02_Verbose:
		return "Use the right stick to look around. Press R to fire.";
	case IDS_LoadScreen_MX0_Hint_03_Title:
		return "LEFT STICK TO MOVE";
	case IDS_LoadScreen_MX0_Hint_03_Verbose:
		return "Move the left stick to walk or sidestep.";
	case IDS_LoadScreen_MX0_Hint_04_Title:
		return "TRIANGLE FOR VEHICLES";
	case IDS_LoadScreen_MX0_Hint_04_Verbose:
		return "Press Triangle at the green arrows to enter or exit a vehicle.";
	default:
		return nullptr;
	}
}

#endif
