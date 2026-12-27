#ifndef RENEGADE_VITA_TUTORIAL_HELP_H
#define RENEGADE_VITA_TUTORIAL_HELP_H

#include "string_ids.h"

// Hints of the port that have no retail string. They live outside the string
// database, so they are never passed to TranslateDB.
enum RenegadeVitaHint {
	RENEGADE_VITA_HINT_FIRST = 0x56540000,
	RENEGADE_VITA_HINT_VIEW = RENEGADE_VITA_HINT_FIRST,
	RENEGADE_VITA_HINT_JUMP_ACROSS,
	RENEGADE_VITA_HINT_CYCLE_OBJECTIVES,
	RENEGADE_VITA_HINT_SCOPE,
	RENEGADE_VITA_HINT_RELOAD,
	RENEGADE_VITA_HINT_C4,
	RENEGADE_VITA_HINT_BEACON,
	RENEGADE_VITA_HINT_DRIVE,
	RENEGADE_VITA_HINT_VEHICLE_EXIT,
	RENEGADE_VITA_HINT_BACK_TO_FACTORY,
	RENEGADE_VITA_HINT_MEET_LOGAN,
	RENEGADE_VITA_HINT_AMMUNITION,
	RENEGADE_VITA_HINT_END
};

inline bool Renegade_Vita_Is_Port_Hint(int string_id)
{
	return string_id >= RENEGADE_VITA_HINT_FIRST && string_id < RENEGADE_VITA_HINT_END;
}

// The hints of the tutorial, 8372 to 8388, name a control or a task.
inline bool Renegade_Vita_Is_Tutorial_Hint(int string_id)
{
	return string_id >= IDS_MTUDSGN_DSGN0382I1DSGN_TXT &&
		string_id <= IDS_MTUDSGN_DSGN0398I1DSGN_TXT;
}

// Presentation-only replacements for English campaign and loading hints.
// Unknown messages and other languages retain TranslateDB ownership. On a
// PSTV both shoulder rows of the pad work, so its texts name the upper one,
// and nothing there may ask for touch.
inline const char *Renegade_Vita_Tutorial_Help(int string_id, unsigned language, bool pstv)
{
	if (language != 0U) return nullptr; // TranslateDBClass::LANGID_ENGLISH
	switch (string_id) {
	case RENEGADE_VITA_HINT_VIEW:
		return pstv ? "Press R3 or Select + Circle to change the view." :
			"Touch the rear pad or press Select + Circle to change the view.";
	case RENEGADE_VITA_HINT_JUMP_ACROSS:
		return "Push the left stick forward and press Cross to jump across.";
	case RENEGADE_VITA_HINT_CYCLE_OBJECTIVES:
		return "With several objectives, tap Select to go to the next one.";
	case RENEGADE_VITA_HINT_SCOPE:
		return pstv ? "Press L1 for the scope, D-pad Up/Down to zoom." :
			"Press L for the scope, D-pad Up/Down to zoom.";
	case RENEGADE_VITA_HINT_RELOAD:
		return "Press Square to reload.";
	case RENEGADE_VITA_HINT_C4:
		return pstv ? "Place C4 with R1, step back, then press L1 to detonate it." :
			"Place C4 with R, step back, then press L to detonate it.";
	case RENEGADE_VITA_HINT_BEACON:
		return pstv ? "Press R1, then stand still until the beacon is armed." :
			"Press R, then stand still until the beacon is armed.";
	case RENEGADE_VITA_HINT_DRIVE:
		return pstv ? "Drive with the left stick, aim with the right stick, fire with R1." :
			"Drive with the left stick, aim with the right stick, fire with R.";
	case RENEGADE_VITA_HINT_VEHICLE_EXIT:
		return "Press Triangle to get out of the vehicle.";
	case RENEGADE_VITA_HINT_BACK_TO_FACTORY:
		return "Return to Hotwire inside the Weapons Factory.";
	case RENEGADE_VITA_HINT_MEET_LOGAN:
		return "Stop next to Logan. Press Triangle to get out.";
	case RENEGADE_VITA_HINT_AMMUNITION:
		return "Out of ammunition? Pick up more on the firing range.";
	// Spoken tutorial captions use different IDs from the short HUD hints.
	case IDS_MTUDSGN_DSGN0011I1GCLS_TXT:
		return pstv ? "Use R3 or Select + Circle to switch views." :
			"Use rear touch or Select + Circle to switch views.";
	case IDS_MTUDSGN_DSGN0014I1GCLS_TXT:
	case IDS_MTUDSGN_DSGN0015I1GCLS_TXT:
		return "Use the right stick to look around.";
	case IDS_MTUDSGN_DSGN0018I1GCLS_TXT:
		return "Use the left stick to move forward, back and sideways.";
	case IDS_MTUDSGN_DSGN0019I1GCLS_TXT:
		return "Use the right stick to turn while moving with the left stick.";
	case IDS_MTUDSGN_DSGN0027I1GCLS_TXT:
	case IDS_MTUDSGN_DSGN0382I1DSGN_TXT:
		return pstv ? "Tap Circle to crouch and to stand up, or hold L3." :
			"Tap Circle to crouch. Tap it again to stand up.";
	case IDS_MTUDSGN_DSGN0046I1GCLS_TXT:
		return "Press Cross to jump.";
	case IDS_MTUDSGN_DSGN0048I1GCLS_TXT:
		return "To jump onto a small object, press Cross and move the left stick forward.";
	case IDS_MTUDSGN_DSGN0049I1GCLS_TXT:
		return "To climb a ladder, approach it, press Triangle, then use the left stick.";
	case IDS_MTUDSGN_DSGN0050I1GCLS_TXT:
		return "Use the left stick to climb up or down the ladder.";
	case IDS_MTUDSGN_DSGN0060I1GCLS_TXT:
		return "Press Start to access your EVA unit.";
	case IDS_MTUDSGN_DSGN0079I1GCLS_TXT:
		return "Press Triangle to talk to a soldier.";
	// Lessons that retail only speaks. The voice names a PC control, or the
	// transcript in the string database has a slip or a stage direction.
	case IDS_MTU_DSGN0001I1DSGN_TXT:
		return "All of your controls can be customized to suit your taste via the options menu.";
	case IDS_MTU_DSGN0003I1DSGN_TXT:
		return "The Datalink includes a map, mission data and a dynamically updated combat database.";
	case IDS_MTU_DSGN0004I1DSGN_TXT:
		return "You can access any Datalink screen by pressing Start.";
	case IDS_MTU_DSGN0005I1DSGN_TXT:
		return "That covers it for EVA. Just remember to refer back to your Datalinks whenever you need tactical information.";
	case IDS_MTU_DSGN0006I1DSGN_TXT:
		return "During missions, press Triangle to interact with people and equipment.";
	case IDS_MTU_DSGN0010I1DSGN_TXT:
		return "Okay, you should be clear on power-ups, so let's move on to your radar.";
	case IDS_MTU_DSGN0012I1DSGN_TXT:
		return "Press Select + D-pad Up to take a look at your overhead map.";
	case IDS_MTU_DSGN0013I1DSGN_TXT:
		return "Aim for the head to maximize the damage dealt per shot.";
	case IDS_MTU_DSGN0014I1DSGN_TXT:
		return pstv ? "Press R1 to place the C4 charge on a target, then move to a safe distance and press L1 to detonate it." :
			"Press R to place the C4 charge on a target, then move to a safe distance and press L to detonate it.";
	case IDS_MTU_DSGN0015I1DSGN_TXT:
		return pstv ? "Press R1 to arm and plant the Ion Cannon beacon." :
			"Press R to arm and plant the Ion Cannon beacon.";
	case IDS_MTU_DSGN0016I1DSGN_TXT:
		return "Arming a beacon takes a few moments. Stay put until the arming meter has completed its sequence.";
	case IDS_MTU_DSGN0020I1DSGN_TXT:
		return "When you see an empty vehicle on the battlefield, climb inside and use it to your advantage.";
	case IDS_MTU_DSGN0021I1DSGN_TXT:
		return "Take the Humm-Vee around the entire track to complete the next objective.";
	case IDS_MTU_DSGN0024I1DSGN_TXT:
		return "Follow the blue stars on your radar. Drive to each objective point before parking the vehicle.";
	case IDS_MTUDSGN_DSGN0164I1GSRS_TXT:
		return "Further information about your target is displayed near the targeting brackets.";
	case IDS_MTUDSGN_DSGN0221I1GSRS_TXT:
		return "Select the beacon with D-pad Left/Right, head out to the firing range, and place it at the objective marker on your radar.";
	case IDS_MTUDSGN_DSGN0157I1GSRS_TXT:
		return "Use D-pad Left/Right to select the Auto-Pistol, then head to the firing range.";
	case IDS_MTUDSGN_DSGN0165I1GSRS_TXT:
		return pstv ? "Aim at a target and press R1 to fire." :
			"Aim at a target and press R to fire.";
	case IDS_MTUDSGN_DSGN0170I1GSRS_TXT:
		return "Use D-pad Left/Right to select the Sniper Rifle.";
	case IDS_MTUDSGN_DSGN0172I1GSRS_TXT:
		return pstv ? "Press L1 to activate the scope." :
			"Press L to activate the scope.";
	case IDS_MTUDSGN_DSGN0173I1GSRS_TXT:
		return "Use D-pad Up/Down to zoom in and out.";
	case IDS_MTUDSGN_DSGN0177I1GSRS_TXT:
		return pstv ? "Press L1 again to deactivate the scope." :
			"Press L again to deactivate the scope.";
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
		return pstv ? "Press R1 to place C4." :
			"Press R to place C4.";
	case IDS_MTUDSGN_DSGN0211I1GSRS_TXT:
		return pstv ? "Press L1 to detonate Remote C4." :
			"Press L to detonate Remote C4.";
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
		return pstv ? "Press R1 to fire your weapon." :
			"Press R to fire your weapon.";
	case IDS_M01DSGN_DSGN0516I1DSGN_TXT:
		return "Press Select + D-pad Down for your EVA Objectives.";
	case IDS_M01DSGN_DSGN0517I1DSGN_TXT:
		return "Press Select + D-pad Up for your EVA Map.";
	case IDS_M01DSGN_DSGN0520I1DSGN_TXT:
		return "Use D-pad Left/Right to cycle weapons.";
	case IDS_M01DSGN_DSGN0521I1DSGN_TXT:
		return pstv ? "Press L1 to activate or deactivate the sniper scope." :
			"Press L to activate or deactivate the sniper scope.";
	case IDS_M01DSGN_DSGN0522I1DSGN_TXT:
		return "Use D-pad Up/Down to zoom in and out.";
	case IDS_M01DSGN_DSGN0523I1DSGN_TXT:
		return pstv ? "Press R1 to place C4." :
			"Press R to place C4.";
	case IDS_M01DSGN_DSGN0524I1DSGN_TXT:
		return pstv ? "Press L1 to detonate Remote C4." :
			"Press L to detonate Remote C4.";
	case IDS_M01DSGN_DSGN0514I1DSGN_TXT:
	case IDS_MTUDSGN_DSGN0383I1DSGN_TXT:
		return "Press Triangle at the ladder, then climb with the left stick.";
	case IDS_MTUDSGN_DSGN0384I1DSGN_TXT:
		return "Press Cross to jump.";
	case IDS_MTUDSGN_DSGN0385I1DSGN_TXT:
		return "Walk up to the soldier and press Triangle to talk to him.";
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
		return "Press Select + D-pad Down to see your remaining training tasks.";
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
		return "OPTIONS AND DATA LINKS";
	case IDS_LoadScreen_Tutorial_Item_02_Text:
		return "Press Start.  Save, Load and Options are at the bottom.";
	case IDS_LoadScreen_Tutorial_Item_03_Title:
		return "EVA OBJECTIVES";
	case IDS_LoadScreen_Tutorial_Item_03_Text:
		return "Press Select + D-pad Down to review your current tasks.";
	case IDS_LoadScreen_Tutorial_Item_04_Title:
		return "EVA MAP";
	case IDS_LoadScreen_Tutorial_Item_04_Text:
		return "Press Select + D-pad Up to see areas you have explored.";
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
		return pstv ? "Use the right stick to look around. Press R1 to fire." :
			"Use the right stick to look around. Press R to fire.";
	case IDS_LoadScreen_MX0_Hint_03_Title:
		return "LEFT STICK TO MOVE";
	case IDS_LoadScreen_MX0_Hint_03_Verbose:
		return "Move the left stick to walk or sidestep.";
	case IDS_LoadScreen_MX0_Hint_04_Title:
		return "TRIANGLE FOR VEHICLES";
	case IDS_LoadScreen_MX0_Hint_04_Verbose:
		return "Press Triangle at the green arrows to enter or exit a vehicle.";
	// Loading-screen hints for M01, M02, M03, M04 and M06 (campaign.ini).
	case IDS_Enc_ObjVerbose_Rec_M01_02:
	case IDS_Enc_ObjVerbose_Rec_M02_03:
	case IDS_Enc_ObjVerbose_Rec_M03_02:
	case IDS_Enc_ObjVerbose_Rec_M04_02:
		return "Press Start to view updates to your objectives, map and tactical information.";
	case IDS_Enc_ObjVerbose_Rec_M02_02:
		return "Press Triangle to enter/exit vehicles displaying green arrows.";
	case IDS_Enc_ObjVerbose_Rec_M02_05:
	case IDS_Enc_ObjVerbose_Rec_M03_05:
		return "Press Triangle to access the objects.";
	case IDS_Enc_ObjVerbose_Rec_M06_05:
		return "Walk (move the left stick gently) and use the pistol to minimize noise.";
	default:
		return nullptr;
	}
}

// Tutorial lines that belong to a lesson. Retail prints the few that it
// marks for display and only speaks the others. The news announcement on the
// barracks radio has its own lines and stays without a text, as in retail.
inline bool Renegade_Vita_Is_Tutorial_Lesson(int string_id)
{
	// Two lines of this range are spoken in M03 and M11 only, and never shown.
	if (string_id == IDS_MTUDSGN_DSGN0283A1GBMG_TXT ||
		string_id == IDS_MTUDSGN_DSGN0285A1GBMG_TXT) return false;
	return (string_id >= IDS_MTUDSGN_DSGN0001I1GCLS_TXT &&
			string_id <= IDS_MTUDSGN_DSGN0377A1GBMG_TXT) ||
		(string_id >= IDS_MTU_DSGN0001I1DSGN_TXT &&
			string_id <= IDS_MTU_DSGN0028I1DSGN_TXT);
}

// The printed form of a line that the string database marks as spoken only:
// without the mark, without blanks and line ends around it, and with a full
// stop. Returns false when the line has no mark or no text.
template <class Char>
bool Renegade_Vita_Spoken_Line_Text(const Char *line, Char *text, unsigned size)
{
	if (line == nullptr || size < 3U || line[0] != Char('/') || line[1] != Char('/')) return false;
	const auto blank = [](Char c) { return c == Char(' ') || c == Char('\n') || c == Char('\r') || c == Char('\t'); };
	line += 2;
	while (blank(*line)) ++line;
	unsigned length = 0U;
	while (line[length] != 0 && length < size - 2U) {
		text[length] = line[length];
		++length;
	}
	while (length != 0U && blank(text[length - 1U])) --length;
	if (length == 0U) return false;
	const Char last = text[length - 1U];
	if ((last >= Char('a') && last <= Char('z')) || (last >= Char('A') && last <= Char('Z')) ||
		(last >= Char('0') && last <= Char('9'))) text[length++] = Char('.');
	text[length] = 0;
	return true;
}

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
