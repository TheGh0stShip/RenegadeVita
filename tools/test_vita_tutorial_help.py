from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class TutorialHelpTests(unittest.TestCase):
    def test_platform_hints_and_translation_fallback(self):
        self.run_program(r'''
#include "renegade_vita_tutorial_help.h"
#include <cassert>
#include <cstring>
int main() {
    const int weapons[] = {8275, 8276, 8380, 8382, 8383, 8384};
    for (int id : weapons) {
        const char *text = Renegade_Vita_Tutorial_Help(id, 0, false);
        assert(text && std::strstr(text, "D-pad Left/Right"));
        assert(!Renegade_Vita_Tutorial_Help(id, 1, false));
    }
    assert(std::strstr(Renegade_Vita_Tutorial_Help(8372, 0, false), "Circle"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(8374, 0, false), "Cross"));
    // M01 and the tutorial have distinct IDs for the same English prompt.
    for (int id : {8271, 8373}) {
        const char *text = Renegade_Vita_Tutorial_Help(id, 0, false);
        assert(text && std::strcmp(text, "Press Triangle at the ladder, then climb with the left stick.") == 0);
        assert(!Renegade_Vita_Tutorial_Help(id, 1, false));
    }
    for (int id : {8375, 8287, 8290})
        assert(std::strstr(Renegade_Vita_Tutorial_Help(id, 0, false), "Triangle"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(8272, 0, false), "Start: EVA"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(MX0_HELPTEXT_01, 0, false), "right stick"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(MX0_HELPTEXT_02, 0, false), "left stick"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(MX0_HELPTEXT_03, 0, false), "Start"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(MX0_HELPTEXT_04, 0, false), "R to fire"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_M01DSGN_DSGN0516I1DSGN_TXT, 0, false), "Objectives"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_M01DSGN_DSGN0517I1DSGN_TXT, 0, false), "Map"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_M01DSGN_DSGN0520I1DSGN_TXT, 0, false), "D-pad Left/Right"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_M01DSGN_DSGN0521I1DSGN_TXT, 0, false), "Press L"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_M01DSGN_DSGN0522I1DSGN_TXT, 0, false), "D-pad Up/Down"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_M01DSGN_DSGN0523I1DSGN_TXT, 0, false), "Press R"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_M01DSGN_DSGN0524I1DSGN_TXT, 0, false), "Press L"));
    for (int id : {8576, 8577, 8578, 8579, 8273, 8274, 8277, 8279, 8280, 8281, 8282})
        assert(!Renegade_Vita_Tutorial_Help(id, 1, false));
    const char *ladder = Renegade_Vita_Tutorial_Help(IDS_MTUDSGN_DSGN0049I1GCLS_TXT, 0, false);
    assert(ladder && std::strstr(ladder, "climb a ladder") && std::strstr(ladder, "Triangle"));
    assert(!std::strstr(ladder, "keyboard") && !std::strstr(ladder, "Action key"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_MTUDSGN_DSGN0050I1GCLS_TXT, 0, false), "left stick"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_MTUDSGN_DSGN0060I1GCLS_TXT, 0, false), "Start"));
    assert(!Renegade_Vita_Tutorial_Help(IDS_MTUDSGN_DSGN0049I1GCLS_TXT, 1, false));
    for (int id : {4375, 4379, 5631, 7618, 8286, 8387, 8566, 8567, 9797}) {
        const char *hint = Renegade_Vita_Tutorial_Help(id, 0, false);
        assert(hint && std::strstr(hint, "Triangle"));
        assert(!Renegade_Vita_Tutorial_Help(id, 1, false));
    }
    assert(std::strstr(Renegade_Vita_Tutorial_Help(8285, 0, false), "Select + Square"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(9792, 0, false), "RIGHT STICK"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(9794, 0, false), "LEFT STICK"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_MTUDSGN_DSGN0011I1GCLS_TXT, 0, false), "rear touch"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_MTUDSGN_DSGN0011I1GCLS_TXT, 0, true), "R3"));
    // Campaign loading screens M01-M04 and M06 name ESC, E and SHIFT in retail.
    for (int id : {IDS_Enc_ObjVerbose_Rec_M01_02, IDS_Enc_ObjVerbose_Rec_M02_03,
            IDS_Enc_ObjVerbose_Rec_M03_02, IDS_Enc_ObjVerbose_Rec_M04_02}) {
        const char *hint = Renegade_Vita_Tutorial_Help(id, 0, false);
        assert(hint && std::strstr(hint, "Press Start"));
        assert(!Renegade_Vita_Tutorial_Help(id, 1, false));
    }
    for (int id : {IDS_Enc_ObjVerbose_Rec_M02_02, IDS_Enc_ObjVerbose_Rec_M02_05,
            IDS_Enc_ObjVerbose_Rec_M03_05}) {
        const char *hint = Renegade_Vita_Tutorial_Help(id, 0, false);
        assert(hint && std::strstr(hint, "Press Triangle"));
        assert(!Renegade_Vita_Tutorial_Help(id, 1, false));
    }
    const char *walk = Renegade_Vita_Tutorial_Help(IDS_Enc_ObjVerbose_Rec_M06_05, 0, false);
    assert(walk && std::strstr(walk, "left stick") && !std::strstr(walk, "SHIFT"));
    // Hints without a control name keep the retail text.
    assert(!Renegade_Vita_Tutorial_Help(IDS_Enc_ObjVerbose_Rec_M01_03, 0, false));
    for (int id : {0, -1, 8376, 8381, 999999})
        assert(!Renegade_Vita_Tutorial_Help(id, 0, false));
}
''')

    def test_devices_name_their_own_buttons(self):
        self.run_program(r'''
#include "renegade_vita_tutorial_help.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <strings.h>
static bool Touch(const char *text) { return strcasestr(text, "touch") || strcasestr(text, "rear pad"); }
// A shoulder button as a word: "R1" is not "R".
static bool Word(const char *text, const char *word) {
    for (const char *at = text; (at = std::strstr(at, word)); ++at) {
        const char before = at == text ? ' ' : at[-1], after = at[std::strlen(word)];
        const bool open = std::strchr(" (", before) != nullptr;
        if (open && (!after || std::strchr(" .,", after))) return true;
    }
    return false;
}
int main() {
    int touch = 0, shoulder = 0;
    for (int id = 0; id < 20000 + RENEGADE_VITA_HINT_END - RENEGADE_VITA_HINT_FIRST; ++id) {
        const int text_id = id < 20000 ? id : id - 20000 + RENEGADE_VITA_HINT_FIRST;
        const char *vita = Renegade_Vita_Tutorial_Help(text_id, 0, false);
        const char *pstv = Renegade_Vita_Tutorial_Help(text_id, 0, true);
        assert(!vita == !pstv);
        if (!vita) continue;
        // The PSTV has no touch, and its pad has two rows of shoulder buttons.
        if (Touch(pstv) || Word(pstv, "L") || Word(pstv, "R")) { std::puts(pstv); return 1; }
        if (Word(vita, "L1") || Word(vita, "R1") || Word(vita, "R3") || Word(vita, "L3")) { std::puts(vita); return 1; }
        touch += Touch(vita);
        shoulder += Word(vita, "L") || Word(vita, "R");
        // No PC control is left in any text.
        for (const char *word : {"keyboard", "mouse", "Action key", "EVA key", "ESC", "SHIFT", "fire button"})
            if (std::strstr(pstv, word)) { std::puts(pstv); return 1; }
    }
    assert(touch >= 2 && shoulder >= 12);
}
''')

    def test_hints_fit_one_line_of_the_screen(self):
        # The help text stands on one line of the 960 pixels, about ten a letter.
        self.run_program(r'''
#include "renegade_vita_tutorial_help.h"
#include <cassert>
#include <cstdio>
#include <cstring>
int main() {
    for (int id = RENEGADE_VITA_HINT_FIRST; id < RENEGADE_VITA_HINT_END; ++id) {
        assert(Renegade_Vita_Is_Port_Hint(id) && !Renegade_Vita_Is_Tutorial_Lesson(id));
        for (bool pstv : {false, true}) {
            const char *text = Renegade_Vita_Tutorial_Help(id, 0, pstv);
            assert(text && std::strlen(text) <= 68);
            assert(!Renegade_Vita_Tutorial_Help(id, 1, pstv));
        }
    }
    for (int id = 0; id < 20000; ++id) {
        if (!Renegade_Vita_Is_Tutorial_Hint(id)) continue;
        for (bool pstv : {false, true}) {
            const char *text = Renegade_Vita_Tutorial_Help(id, 0, pstv);
            if (text && std::strlen(text) > 68) { std::puts(text); return 1; }
        }
    }
    assert(!Renegade_Vita_Is_Port_Hint(RENEGADE_VITA_HINT_END) && !Renegade_Vita_Is_Port_Hint(8373));
}
''')

    def test_spoken_lines_become_captions(self):
        self.run_program(r'''
#include "renegade_vita_tutorial_help.h"
#include <cassert>
#include <cstring>
static bool Same(const char *line, const char *wanted, unsigned size = 64) {
    char text[64] = "?";
    const bool made = Renegade_Vita_Spoken_Line_Text(line, text, size);
    return wanted ? made && !std::strcmp(text, wanted) : !made;
}
int main() {
    assert(Same("//Looks like you've got it\n", "Looks like you've got it."));
    assert(Same("//  Ready? ", "Ready?"));
    assert(Same("//Step 2", "Step 2."));
    // A line that retail prints itself, and one without words.
    assert(Same("Hold it.", nullptr) && Same("// \n", nullptr) && Same("//", nullptr) && Same(nullptr, nullptr));
    // The text never leaves its buffer.
    assert(Same("//abcdefgh", "abcdef.", 8));
    assert(Same("//abc", nullptr, 2));
    assert(Renegade_Vita_Is_Tutorial_Lesson(IDS_MTUDSGN_DSGN0001I1GCLS_TXT));
    assert(Renegade_Vita_Is_Tutorial_Lesson(IDS_MTU_DSGN0028I1DSGN_TXT));
    assert(!Renegade_Vita_Is_Tutorial_Lesson(IDS_MTU_DSGN0028I1DSGN_TXT + 1) && !Renegade_Vita_Is_Tutorial_Lesson(0));
    // Two lines inside the range belong to M03 and M11, where retail only speaks them.
    assert(!Renegade_Vita_Is_Tutorial_Lesson(IDS_MTUDSGN_DSGN0283A1GBMG_TXT));
    assert(!Renegade_Vita_Is_Tutorial_Lesson(IDS_MTUDSGN_DSGN0285A1GBMG_TXT));
}
''')

    def test_help_text_command_picks_text_and_reading_time(self):
        """The original script command, once as the port builds it and once as retail."""
        staged = (ROOT / 'staging/combat/scriptcommands.cpp').read_text(encoding='latin-1')
        start = staged.index('void	Set_HUD_Help_Text( int string_id, const Vector3 &color )')
        command = staged[start:staged.index('\n}\n', start) + 3]
        program = r'''
#include "renegade_vita_tutorial_help.h"
#include <cassert>
#include <cstring>
#include <string>
typedef wchar_t WCHAR;
struct Vector3 { float X; };
struct Matrix3D { Matrix3D(int) {} };
#define SCRIPT_TRACE(x)
static unsigned language;
static const WCHAR *TRANSLATE(int id) { return id == 77 ? L"Objective" : id == 8388 ? L"Kill" : L"RETAIL"; }
struct TranslateDBClass { static unsigned Get_Current_Language() { return language; } };
struct WideStringClass : std::wstring {
	void Convert_From(const char *text) { assign(text, text + strlen(text)); }
	operator const WCHAR *() const { return c_str(); }
};
static bool pstv;
static const WideStringClass *Renegade_Vita_Text(unsigned id, unsigned text_language)
{
	static WideStringClass text;
	const char *sentence = Renegade_Vita_Tutorial_Help(id, text_language, pstv);
	if (sentence == NULL) return NULL;
	text.Convert_From(sentence);
	return &text;
}
struct HUDInfo {
	static std::wstring text; static float seconds; static int calls;
	static void Set_HUD_Help_Text(const WCHAR *s, const Vector3 & = Vector3(), float t = 2.0F)
	{ text = s; seconds = t; ++calls; }
};
std::wstring HUDInfo::text; float HUDInfo::seconds; int HUDInfo::calls;
struct GlobalSettingsDef { static GlobalSettingsDef *Get_Global_Settings() { static GlobalSettingsDef g; return &g; }
	int Get_HUD_Help_Text_Sound_ID() { return 5; } };
struct WWAudioClass { int sounds; static WWAudioClass *Get_Instance() { static WWAudioClass a; return &a; }
	void Create_Instant_Sound(int, const Matrix3D &) { ++sounds; } };
''' + command + r'''
static bool Shown(int id, const wchar_t *text, float seconds)
{
	const int calls = HUDInfo::calls;
	Set_HUD_Help_Text(id, Vector3());
	if (text == nullptr) return HUDInfo::calls == calls;
	return HUDInfo::calls == calls + 1 && HUDInfo::text == text && HUDInfo::seconds == seconds;
}
int main()
{
	int &sounds = WWAudioClass::Get_Instance()->sounds;
#if defined(RENEGADE_VITA_PORT)
	const int jump = IDS_MTUDSGN_DSGN0382I1DSGN_TXT + 2;
	assert(Shown(jump, L"Press Cross to jump.", 6));
	assert(Shown(RENEGADE_VITA_HINT_BEACON, L"Press R, then stand still until the beacon is armed.", 6));
	pstv = true;
	assert(Shown(RENEGADE_VITA_HINT_BEACON, L"Press R1, then stand still until the beacon is armed.", 6));
	assert(sounds == 3);
	// A tutorial task without a control in it also stays; a notice does not.
	assert(Shown(8388, L"Kill", 6) && Shown(77, L"Objective", 2));
	// Another language keeps its own texts and gets no English ones.
	language = 1;
	assert(Shown(jump, L"RETAIL", 6));
	sounds = 0;
	assert(Shown(RENEGADE_VITA_HINT_BEACON, nullptr, 0) && sounds == 0);
#else
	assert(Shown(IDS_MTUDSGN_DSGN0382I1DSGN_TXT + 2, L"RETAIL", 2) && Shown(77, L"Objective", 2) && sounds == 2);
#endif
	assert(Shown(0, L"", 2));
}
'''
        self.run_program(program)
        self.run_program(program, '-DRENEGADE_VITA_PORT')

    def run_program(self, program, *defines):
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "test.cpp"
            exe = Path(folder) / "test"
            source.write_text(program)
            built = subprocess.run(["g++", "-std=c++11", *defines, "-include", "initializer_list",
                "-I", str(ROOT / "port/platform"), "-I", str(ROOT / "staging/combat"),
                str(source), "-o", str(exe)], capture_output=True, text=True)
            self.assertEqual(built.returncode, 0, built.stderr)
            subprocess.run([str(exe)], check=True)


class ShownTextTests(unittest.TestCase):
    """What the string database shows for a text that names a control."""

    PROGRAM = r'''
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
typedef uint32_t uint32;
#define RENEGADE_VITA_PORT 1
typedef std::string WideStringClass;
struct Languages { int Count() { return 1; } };
struct TranslateDBClass {
	enum { LANGID_ENGLISH = 0 };
	static uint32 Current;
	static uint32 Get_Current_Language() { return Current; }
};
uint32 TranslateDBClass::Current = 0;
struct TDBObjClass {
	typedef const WideStringClass *(*DeviceTextFunction)(uint32);
	static DeviceTextFunction DeviceText;
	uint32 id, sound;
	WideStringClass text;
	Languages TranslatedStrings;
	uint32 Get_ID() { return id; }
	uint32 Get_Sound_ID() { return sound; }
	const WideStringClass &Get_String(uint32) { return text; }
	const WideStringClass &Get_String(void);
};
TDBObjClass::DeviceTextFunction TDBObjClass::DeviceText = nullptr;
@BODY@
static const WideStringClass Hint = "hint";
static const WideStringClass *Device(uint32 id) { return id == 8375 ? &Hint : nullptr; }
int main()
{
	TDBObjClass::DeviceText = Device;
	// No voice as the retail database stores it, no voice, spoken, not a control text.
	const uint32 entries[4][2] = { { 8375, 0xFFFFFFFFU }, { 8375, 0 }, { 8375, 4711 }, { 1, 0xFFFFFFFFU } };
	for (const auto &entry : entries) {
		TDBObjClass object;
		object.id = entry[0]; object.sound = entry[1]; object.text = "retail";
		printf("%d", object.Get_String() == "hint");
		if (object.text != "retail") return 1;
	}
	return 0;
}
'''

    def run_body(self, change=lambda text: text):
        source = (ROOT / 'staging/wwtranslatedb/translateobj.cpp').read_text(encoding='latin-1').replace('\r', '')
        body = source[source.index('TDBObjClass::Get_String (void)'):]
        body = 'const WideStringClass &\n' + body[:body.index('\n}\n') + 3]
        with tempfile.TemporaryDirectory() as folder:
            program = Path(folder) / 'shown.cpp'
            program.write_text(self.PROGRAM.replace('@BODY@', change(body)))
            subprocess.run(['g++', '-std=gnu++17', str(program), '-o', str(program.with_suffix(''))], check=True)
            return subprocess.run([str(program.with_suffix(''))], check=True, capture_output=True, text=True).stdout

    def test_a_text_is_replaced_with_and_without_a_voice(self):
        self.assertEqual(self.run_body(), '1110')

    def test_an_unsigned_comparison_would_lose_it(self):
        self.assertEqual(self.run_body(lambda text: text.replace(
            'if (text != NULL) {', 'if (text != NULL && Get_Sound_ID () == 0) {')), '0100')


if __name__ == "__main__":
    unittest.main()
