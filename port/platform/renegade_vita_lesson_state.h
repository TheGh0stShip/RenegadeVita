#ifndef RENEGADE_VITA_LESSON_STATE_H
#define RENEGADE_VITA_LESSON_STATE_H

// What the tutorial hints need to know about the player. The script commands
// have no question for it. Read only: nothing here changes the game.
struct RenegadeVitaLessonState {
	bool in_control;		// script control is on and no camera scene runs
	bool in_vehicle;
	bool climbing;
	bool crouched;
	bool first_person;
	bool hint_visible;		// another help text is still on the screen
	const char *weapon;		// preset name of the weapon in hand, or ""
};

bool Renegade_Vita_Sample_Lesson_State(RenegadeVitaLessonState &state);

// Rounds the player has for a weapon, loaded and carried: 0 when it is empty
// or not there, negative when it never runs out.
int Renegade_Vita_Player_Rounds(const char *weapon);

#endif
