// The wording of the device behind the retail string database.
//
// Two tables hold English sentences written with the default buttons, for the
// PS Vita and where it differs for the PSTV. A sentence gets the names of the
// buttons that are assigned at the moment when it is looked up, and is kept
// until the assignment changes. Retail files and database stay untouched.

#include "renegade_vita_text.h"

#include "renegade_vita_control_labels.h"
#include "renegade_vita_menu_text.h"
#include "renegade_vita_tutorial_help.h"
#include "translatedb.h"
#include "widestring.h"

#include <string.h>

namespace {

enum TokenKind {
	TOKEN_FUNCTION,	// one button
	TOKEN_PAIR,		// two buttons for the two directions of a thing
	TOKEN_MOVE,		// the stick that moves
	TOKEN_VIEW,		// touch or R3, or the chord that does the same
	TOKEN_CROUCH_HOLD,	// L3 sends the default crouch key only
	TOKEN_CROUCH_TAP,	// only a tap of Circle keeps the default crouch key down
	TOKEN_NAME		// one name for a button that cannot be assigned
};

struct ButtonToken {
	const char *text;	// as the tables write it
	unsigned keep;		// letters at the start that are not part of the name
	TokenKind kind;
	int function, other;
	const char *name;	// how the default reads
};

// A longer token stands before the shorter ones that it contains.
const ButtonToken kTokens[] = {
	{ "Touch the rear pad or press Select + Circle", 0, TOKEN_VIEW, INPUT_FUNCTION_FIRST_PERSON_TOGGLE, 0,
		"Touch the rear pad or press SELECT+Circle" },
	{ "Use rear touch or Select + Circle", 0, TOKEN_VIEW, INPUT_FUNCTION_FIRST_PERSON_TOGGLE, 0,
		"Use rear touch or SELECT+Circle" },
	{ "Rear touch or SELECT+Circle", 0, TOKEN_VIEW, INPUT_FUNCTION_FIRST_PERSON_TOGGLE, 0,
		"Rear touch or SELECT+Circle" },
	{ "Press R3 or Select + Circle", 0, TOKEN_VIEW, INPUT_FUNCTION_FIRST_PERSON_TOGGLE, 0,
		"Press R3 or SELECT+Circle" },
	{ "Use R3 or Select + Circle", 0, TOKEN_VIEW, INPUT_FUNCTION_FIRST_PERSON_TOGGLE, 0,
		"Use R3 or SELECT+Circle" },
	{ "R3 or SELECT+Circle", 0, TOKEN_VIEW, INPUT_FUNCTION_FIRST_PERSON_TOGGLE, 0, "R3 or SELECT+Circle" },
	{ "Tap Circle to crouch. Tap it again to stand up.", 0, TOKEN_CROUCH_TAP, INPUT_FUNCTION_CROUCH, 0,
		"Tap Circle to crouch. Tap it again to stand up." },
	{ "Tap Circle to crouch and to stand up, or hold L3.", 0, TOKEN_CROUCH_TAP, INPUT_FUNCTION_CROUCH, 0,
		"Tap Circle to crouch and to stand up, or hold L3." },
	{ "Circle, L3", 0, TOKEN_CROUCH_HOLD, INPUT_FUNCTION_CROUCH, 0, "Circle, L3" },
	{ "Select + D-pad Up", 0, TOKEN_FUNCTION, INPUT_FUNCTION_EVA_MAP_SCREEN, 0, NULL },
	{ "SELECT+D-pad Up", 0, TOKEN_FUNCTION, INPUT_FUNCTION_EVA_MAP_SCREEN, 0, NULL },
	{ "Select + D-pad Down", 0, TOKEN_FUNCTION, INPUT_FUNCTION_EVA_OBJECTIVES_SCREEN, 0, NULL },
	{ "SELECT+D-pad Down", 0, TOKEN_FUNCTION, INPUT_FUNCTION_EVA_OBJECTIVES_SCREEN, 0, NULL },
	{ "Select + Square", 0, TOKEN_FUNCTION, INPUT_FUNCTION_QUICKSAVE, 0, NULL },
	{ "SELECT+Square", 0, TOKEN_FUNCTION, INPUT_FUNCTION_QUICKSAVE, 0, NULL },
	{ "D-pad Left/Right", 0, TOKEN_PAIR, INPUT_FUNCTION_PREV_WEAPON, INPUT_FUNCTION_NEXT_WEAPON, NULL },
	{ "D-pad Left / Right", 0, TOKEN_PAIR, INPUT_FUNCTION_PREV_WEAPON, INPUT_FUNCTION_NEXT_WEAPON, NULL },
	{ "D-pad Up/Down", 0, TOKEN_PAIR, INPUT_FUNCTION_ZOOM_IN, INPUT_FUNCTION_ZOOM_OUT, NULL },
	{ "D-pad Right", 0, TOKEN_FUNCTION, INPUT_FUNCTION_NEXT_WEAPON, 0, NULL },
	{ "the left stick", 0, TOKEN_MOVE, 0, 0, "the left stick" },
	{ "The left stick", 0, TOKEN_MOVE, 0, 0, "The left stick" },
	{ "Left stick", 0, TOKEN_MOVE, 0, 0, "Left stick" },
	{ "LEFT STICK", 0, TOKEN_MOVE, 0, 0, "LEFT STICK" },
	{ "Triangle", 0, TOKEN_FUNCTION, INPUT_FUNCTION_ACTION, 0, NULL },
	{ "TRIANGLE", 0, TOKEN_FUNCTION, INPUT_FUNCTION_ACTION, 0, "TRIANGLE" },
	{ "Cross", 0, TOKEN_FUNCTION, INPUT_FUNCTION_JUMP, 0, NULL },
	{ "Circle", 0, TOKEN_FUNCTION, INPUT_FUNCTION_CROUCH, 0, NULL },
	{ "Square", 0, TOKEN_FUNCTION, INPUT_FUNCTION_RELOAD_WEAPON, 0, NULL },
	{ "L1", 0, TOKEN_FUNCTION, INPUT_FUNCTION_FIRE_WEAPON_SECONDARY, 0, NULL },
	{ "R1", 0, TOKEN_FUNCTION, INPUT_FUNCTION_FIRE_WEAPON_PRIMARY, 0, NULL },
	{ "L stick", 0, TOKEN_NAME, 0, 0, "L stick" },
	{ "R stick", 0, TOKEN_NAME, 0, 0, "R stick" },
	{ "L", 0, TOKEN_FUNCTION, INPUT_FUNCTION_FIRE_WEAPON_SECONDARY, 0, NULL },
	{ "R", 0, TOKEN_FUNCTION, INPUT_FUNCTION_FIRE_WEAPON_PRIMARY, 0, NULL },
	// Start and Select are also words of a sentence.
	{ "Press Start", 6, TOKEN_NAME, 0, 0, "START" },
	{ "PRESS START", 6, TOKEN_NAME, 0, 0, "START" },
	{ "pressing Start", 9, TOKEN_NAME, 0, 0, "START" },
	{ "Start:", 0, TOKEN_NAME, 0, 0, "START:" },
	{ "tap Select", 4, TOKEN_FUNCTION, INPUT_FUNCTION_CYCLE_POG, 0, NULL },
	{ "SELECT", 0, TOKEN_FUNCTION, INPUT_FUNCTION_CYCLE_POG, 0, NULL }
};

const int kFunctions[] = {
	INPUT_FUNCTION_FIRST_PERSON_TOGGLE, INPUT_FUNCTION_CROUCH, INPUT_FUNCTION_EVA_MAP_SCREEN,
	INPUT_FUNCTION_EVA_OBJECTIVES_SCREEN, INPUT_FUNCTION_QUICKSAVE, INPUT_FUNCTION_PREV_WEAPON,
	INPUT_FUNCTION_NEXT_WEAPON, INPUT_FUNCTION_ZOOM_IN, INPUT_FUNCTION_ZOOM_OUT, INPUT_FUNCTION_ACTION,
	INPUT_FUNCTION_JUMP, INPUT_FUNCTION_RELOAD_WEAPON, INPUT_FUNCTION_FIRE_WEAPON_PRIMARY,
	INPUT_FUNCTION_FIRE_WEAPON_SECONDARY, INPUT_FUNCTION_CYCLE_POG, INPUT_FUNCTION_MOVE_FORWARD,
	INPUT_FUNCTION_MOVE_BACKWARD, INPUT_FUNCTION_MOVE_LEFT, INPUT_FUNCTION_MOVE_RIGHT
};
const unsigned kFunctionCount = sizeof(kFunctions) / sizeof(kFunctions[0]);

struct Assignment {
	int keys[kFunctionCount * 2];
	void Read()
	{
		for (unsigned index = 0; index < kFunctionCount; ++index) {
			keys[index * 2] = Input::Get_Primary_Key_For_Function(kFunctions[index]);
			keys[index * 2 + 1] = Input::Get_Secondary_Key_For_Function(kFunctions[index]);
		}
	}
	bool operator==(const Assignment &other) const { return memcmp(keys, other.keys, sizeof(keys)) == 0; }
};

bool Is_Word(char letter)
{
	return (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z') ||
		(letter >= '0' && letter <= '9') || letter == '\'';
}

const ButtonToken *Token_At(const char *sentence, const char *at)
{
	for (const ButtonToken &token : kTokens) {
		const size_t length = strlen(token.text);
		if (strncmp(at, token.text, length) != 0) continue;
		if (at != sentence && Is_Word(at[0]) && Is_Word(at[-1])) continue;
		if (Is_Word(at[length - 1]) && Is_Word(at[length])) continue;
		return &token;
	}
	return NULL;
}

bool Works(int function, int key)
{
	return Input::Get_Primary_Key_For_Function(function) == key ||
		Input::Get_Secondary_Key_For_Function(function) == key;
}

void Add_Text(WideStringClass &text, const char *part, unsigned length)
{
	for (; length != 0U && *part != '\0'; --length) text += static_cast<WCHAR>(static_cast<unsigned char>(*part++));
}

enum Wording {
	WORDING_NAMES,		// only names of buttons, as on the help page
	WORDING_SENTENCE,
	WORDING_CAPITALS	// a sentence written in capitals
};

Wording Wording_Of(const char *sentence)
{
	Wording wording = WORDING_NAMES;
	for (const char *at = sentence; *at != '\0';) {
		const ButtonToken *token = Token_At(sentence, at);
		if (token != NULL) {
			at += strlen(token->text);
			continue;
		}
		if (*at >= 'a' && *at <= 'z') return WORDING_SENTENCE;
		if (*at >= 'A' && *at <= 'Z') wording = WORDING_CAPITALS;
		++at;
	}
	return wording;
}

// "Unbound" is the word of the pages that list buttons. No sentence reads
// well with it.
const WCHAR *Button(int function, Wording wording)
{
	const WCHAR *label = Renegade_Vita_Function_Label(function);
	return wording != WORDING_NAMES && label == Renegade_Vita_Unbound_Label() ? L"(no button)" : label;
}

// The next name of a row of buttons: "SELECT+D-pad Up/Down", without the words
// that it shares with the name before it. The same name is there already.
void Add_Next_Button(WideStringClass &text, int before, int function, Wording wording)
{
	const WCHAR *const last = Button(before, wording);
	const WCHAR *const label = Button(function, wording);
	int shared = 0, letter = 0;
	for (; last[letter] != 0 && last[letter] == label[letter]; ++letter)
		if (label[letter] == L' ') shared = letter + 1;
	if (last[letter] == label[letter]) return;
	text += L"/";
	text += label + shared;
}

void Add_Token(WideStringClass &text, const ButtonToken &token, Wording wording)
{
	Add_Text(text, token.text, token.keep);
	const char *name = NULL;
	switch (token.kind) {
	case TOKEN_NAME:
		name = token.name;
		break;
	case TOKEN_FUNCTION:
		if (token.name != NULL && Works(token.function, DIK_E)) name = token.name;
		break;
	case TOKEN_PAIR:
		if (Works(token.function, DIK_LEFT) && Works(token.other, DIK_RIGHT)) name = "D-pad Left/Right";
		else if (Works(token.function, DIK_UP) && Works(token.other, DIK_DOWN)) name = "D-pad Up/Down";
		else {
			text += Button(token.function, wording);
			Add_Next_Button(text, token.function, token.other, wording);
			return;
		}
		break;
	case TOKEN_MOVE:
		if (Works(INPUT_FUNCTION_MOVE_FORWARD, Input::SLIDER_JOYSTICK_UP) &&
			Works(INPUT_FUNCTION_MOVE_BACKWARD, Input::SLIDER_JOYSTICK_DOWN) &&
			Works(INPUT_FUNCTION_MOVE_LEFT, Input::SLIDER_JOYSTICK_LEFT) &&
			Works(INPUT_FUNCTION_MOVE_RIGHT, Input::SLIDER_JOYSTICK_RIGHT)) {
			name = token.name;
			break;
		}
		// A heading has no room for four names. The text below it has them.
		if (strcmp(token.text, "LEFT STICK") == 0) {
			name = "BUTTONS";
			break;
		}
		text += Button(INPUT_FUNCTION_MOVE_FORWARD, wording);
		Add_Next_Button(text, INPUT_FUNCTION_MOVE_FORWARD, INPUT_FUNCTION_MOVE_BACKWARD, wording);
		Add_Next_Button(text, INPUT_FUNCTION_MOVE_BACKWARD, INPUT_FUNCTION_MOVE_LEFT, wording);
		Add_Next_Button(text, INPUT_FUNCTION_MOVE_LEFT, INPUT_FUNCTION_MOVE_RIGHT, wording);
		return;
	case TOKEN_VIEW:
		if (Works(token.function, DIK_F)) name = token.name;
		else if (token.text[0] == 'U') Add_Text(text, "Use ", 4);
		else if (token.text[0] == 'T' || token.text[0] == 'P') Add_Text(text, "Press ", 6);
		break;
	case TOKEN_CROUCH_HOLD:
		if (Works(token.function, DIK_LCONTROL)) name = token.name;
		break;
	case TOKEN_CROUCH_TAP:
		// Any other button works like the key of the original: held down.
		if (Works(token.function, DIK_LCONTROL)) name = token.name;
		else {
			Add_Text(text, "Hold ", 5);
			text += Button(token.function, wording);
			Add_Text(text, " to crouch.", 11);
			return;
		}
		break;
	}
	if (name != NULL) Add_Text(text, name, static_cast<unsigned>(strlen(name)));
	else text += Button(token.function, wording);
}

const char *Sentence(int string_id)
{
	const bool pstv = Renegade_Vita_Is_PSTV();
	const char *text = Renegade_Vita_Tutorial_Help(string_id, 0U, pstv);
	return text != NULL ? text : Renegade_Vita_Menu_Text(string_id, pstv);
}

struct Entry {
	unsigned id;
	const char *sentence;
	bool names_buttons;
	const WideStringClass *text;
	Assignment written_for;
};

// The strings of the retail database and the hints of the port that have none.
const unsigned kFirstString = 1000U, kStringEnd = 13000U;
const unsigned kMaximumEntries = 256U;
Entry g_entries[kMaximumEntries];
unsigned g_entry_count = 0U;
unsigned char g_known[(kStringEnd - kFirstString + 7U) / 8U];
bool g_built = false;

void Add_Entry(unsigned id)
{
	const char *sentence = Sentence(static_cast<int>(id));
	if (sentence == NULL || g_entry_count == kMaximumEntries) return;
	Entry &entry = g_entries[g_entry_count++];
	entry.id = id;
	entry.sentence = sentence;
	entry.names_buttons = false;
	const bool fixed = Renegade_Vita_Is_Fixed_Text(static_cast<int>(id));
	for (const char *at = sentence; *at != '\0' && !fixed && !entry.names_buttons; ++at)
		entry.names_buttons = Token_At(sentence, at) != NULL;
	entry.text = NULL;
	if (id < kStringEnd) g_known[(id - kFirstString) / 8U] |= 1U << ((id - kFirstString) & 7U);
}

void Build_Entries()
{
	g_built = true;
	for (unsigned id = kFirstString; id < kStringEnd; ++id) Add_Entry(id);
	for (unsigned id = RENEGADE_VITA_HINT_FIRST; id < static_cast<unsigned>(RENEGADE_VITA_HINT_END); ++id) Add_Entry(id);
}

Entry *Find_Entry(unsigned id)
{
	unsigned low = 0U, high = g_entry_count;
	while (low < high) {
		const unsigned middle = (low + high) / 2U;
		if (g_entries[middle].id < id) low = middle + 1U;
		else high = middle;
	}
	return low < g_entry_count && g_entries[low].id == id ? &g_entries[low] : NULL;
}

const WideStringClass *English_Text(uint32 string_id)
{
	return Renegade_Vita_Text(string_id, TranslateDBClass::LANGID_ENGLISH);
}

} // namespace

const char *Renegade_Vita_Device_Name()
{
	return Renegade_Vita_Is_PSTV() ? "PlayStation TV" : "PlayStation Vita";
}

void Renegade_Vita_Name_Buttons(const char *sentence, WideStringClass &text)
{
	text = L"";
	const Wording wording = Wording_Of(sentence);
	for (const char *at = sentence; *at != '\0';) {
		const ButtonToken *token = Token_At(sentence, at);
		if (token == NULL) {
			Add_Text(text, at++, 1U);
		} else {
			WideStringClass name;
			Add_Token(name, *token, wording);
			for (int letter = 0; wording == WORDING_CAPITALS && letter < name.Get_Length(); ++letter)
				if (name[letter] >= L'a' && name[letter] <= L'z') name[letter] -= L'a' - L'A';
			text += name;
			at += strlen(token->text);
		}
	}
}

const WideStringClass *Renegade_Vita_Text(unsigned string_id, unsigned language)
{
	if (language != TranslateDBClass::LANGID_ENGLISH) return NULL;
	if (!g_built) Build_Entries();
	if (string_id < kStringEnd) {
		if (string_id < kFirstString) return NULL;
		const unsigned bit = string_id - kFirstString;
		if ((g_known[bit / 8U] & (1U << (bit & 7U))) == 0U) return NULL;
	}
	Entry *entry = Find_Entry(string_id);
	if (entry == NULL) return NULL;
	Assignment now;
	if (entry->names_buttons) {
		now.Read();
		if (entry->text != NULL && entry->written_for == now) return entry->text;
	} else if (entry->text != NULL) {
		return entry->text;
	}
	// A caller may still hold the text before this one, so it is not freed.
	// That is one short string for each change that a player makes.
	WideStringClass *text = new WideStringClass;
	if (entry->names_buttons) Renegade_Vita_Name_Buttons(entry->sentence, *text);
	else text->Convert_From(entry->sentence);
	if (entry->names_buttons) entry->written_for = now;
	if (entry->text != NULL && wcscmp(*entry->text, *text) == 0) {
		delete text;
	} else {
		entry->text = text;
	}
	return entry->text;
}

void Renegade_Vita_Install_Text()
{
	TDBObjClass::Set_Device_Text(English_Text);
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
