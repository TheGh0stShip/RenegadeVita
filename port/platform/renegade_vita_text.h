#ifndef RENEGADE_VITA_TEXT_H
#define RENEGADE_VITA_TEXT_H

class WideStringClass;

// What a string of the retail database says on this device. NULL when the
// retail text applies as it is, and for every language but English. The text
// names the buttons that are assigned at the time of the call. The string
// stays valid after the assignment changes.
const WideStringClass *Renegade_Vita_Text(unsigned string_id, unsigned language);

// Puts these texts behind TranslateDBClass::Get_String. The database keeps
// its retail strings, and Get_English_String still returns them.
void Renegade_Vita_Install_Text();

// Writes a sentence that names the default buttons with the ones that are
// assigned now. For texts that are not in the string database.
void Renegade_Vita_Name_Buttons(const char *sentence, WideStringClass &text);

// The name of the device for the player.
const char *Renegade_Vita_Device_Name();

#endif
