#!/usr/bin/env python3
"""The wording of the device behind the retail string database.

The table and the naming of buttons are compiled as they are, with small
stand-ins for the engine headers, and run over every string of the retail
database, every dialog template of the port and every loading picture, for
both devices.
"""
import functools
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools import generate_wwui_dialog_templates as templates
from tools.audit_m13_level_owners import chunks, string, u32
from tools.audit_mission_conversations import scalar_fields
from tools.renegade_cinematic_dependency_scan import MixArchive

RETAIL = Path(os.environ.get('RENEGADE_RETAIL_ROOT', ROOT / 'retail-pc')) / 'Data'
PLATFORM = ROOT / 'port/platform'
COMMANDO = ROOT / 'upstream/CnC_Renegade/Code/Commando'

# What only a PC has. "Key", "computer" and "terminal" are also things of the
# story, so a key counts where a sentence asks for one.
PC_WORDS = re.compile(
    r"(?i:\b(?:keyboards?|mouse|mousewheel|numpad|num ?lock|joysticks?|desktop|directx|direct3d|opengl|windows|"
    r"hard ?drive|disk|cd-?rom|cd|configuration utility|wwconfig|video card|sound card|"
    r"display driver|driver name|driver:|bit depth|if hardware supported|exe|strings\.tdb|space ?bar|page ?up|page ?down|"
    r"pgup|pgdn|arrow keys?|hot ?keys?|click(?:ing|ed)?|radio key|reinstall|modem|firewall|web browser)(?!\w))"
    r"|\b(?:ESC|Esc|CTRL|Ctrl|ALT|Alt|SHIFT|Shift|TAB|F1[0-2]|F[1-9])\b"
    r"|(?i:\b(?:press|hit|hold|use|using|tap)\b[^.]{0,30}\bkeys?\b)"
    r"|(?i:\b(?:action|eva|enter|fire|jump|crouch|escape|walk|forward|pivot) (?:key|button)\b)")

# Texts that keep such a word. Each reason holds as long as nothing in the
# port can show the text, or the word is one of the story; the tests below
# look for a use.
STORY = 'part of the story'
UNUSED = 'no dialog, mission or compiled source uses it'
HIDDEN = 'the dialog hides it'
HELP = 'the help page writes the button of the pad over it'
KEYS = 'name of a PC key; Get_Translated_Key_Name does not read them'
EXCEPTIONS = {
    # Windows of a house.
    4512: STORY, 8021: STORY,
    # Tutorial lines that no conversation speaks.
    **dict.fromkeys((5281, 5282, 5283, 5300, 5302, 12413), UNUSED),
    # The mode "Capture the Mobius", an old team page and an old options page.
    **dict.fromkeys((6534, 7331, 6846, 7591, 7592, 8661), UNUSED),
    # Westwood Online, its web page, connection speed and firewall.
    **dict.fromkeys((7077, 7078, 7079, 7080, 7129, 7356, 7357, 7359, 7360, 7361, 7362, 7363, 7446, 7782,
                     9829, 12659), UNUSED),
    # Setup, the configuration program and the check for the CD.
    **dict.fromkeys((7828, 7851, 7852, 7874, 7904, 7909, 7912, 7913, 7920, 7921, 7940, 7942, 7968, 7978, 7979,
                     7983, 7989, 8063, 8570, 8836, 8838), UNUSED),
    # A help text of a side bar and a dialog for vehicle tests.
    **dict.fromkeys((8758, 8857, 8858), UNUSED),
    **dict.fromkeys((7351, 8782, 8833), HIDDEN),
    **dict.fromkeys((8921, 8924), HELP),
    **dict.fromkeys((*range(12456, 12468), 12507, 12520, 12553, 12556), KEYS),
}
# The key caps and the mouse of the retail pictures at 960 x 544, measured in
# the composed textures, and the button that does the same.
PAINTED = [
    ('IF_LVL00LOAD', (58, 179, 103, 218), 'START'),
    ('IF_LVL00LOAD', (40, 228, 115, 272), 'R stick'),
    ('IF_LVL00LOAD', (466, 174, 545, 218), 'L stick'),
    ('IF_LVL90LOAD', (64, 181, 108, 218), 'START'),
    ('IF_LVL90LOAD', (465, 181, 508, 218), 'SELECT+D-pad Up'),
    ('IF_LVL01LOAD', (57, 228, 102, 265), 'START'),
    ('IF_LVL02LOAD', (61, 228, 105, 267), 'START'),
    ('IF_LVL02LOAD', (487, 176, 532, 215), 'SELECT+Square'),
    ('IF_LVL03LOAD', (55, 180, 99, 217), 'START'),
    ('IF_LVL04LOAD', (57, 180, 102, 217), 'START'),
    ('IF_LVL11LOAD', (266, 230, 312, 268), 'SELECT+Square'),
    ('IF_LVL94LOAD', (490, 180, 535, 218), 'START'),
]

STUB = r'''
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>
typedef wchar_t WCHAR;
typedef unsigned uint32;
struct WideStringClass : std::wstring {
	WideStringClass() {}
	WideStringClass(const WCHAR *text) : std::wstring(text) {}
	int Get_Length() const { return static_cast<int>(size()); }
	WideStringClass &operator=(const WCHAR *text) { assign(text); return *this; }
	void Convert_From(const char *text) { assign(text, text + strlen(text)); }
	operator const WCHAR *() const { return c_str(); }
};
@ENUMS@
struct DirectInput { @BUTTONS@ };
struct Input {
	@SLIDERS@
	static int primary[INPUT_FUNCTION_COUNT], secondary[INPUT_FUNCTION_COUNT];
	static int Get_Primary_Key_For_Function(int f) { return primary[f]; }
	static int Get_Secondary_Key_For_Function(int f) { return secondary[f]; }
	static void Set_Primary_Key_For_Function(int f, int k) { primary[f] = k; }
	static void Set_Secondary_Key_For_Function(int f, int k) { secondary[f] = k; }
};
struct TranslateDBClass { enum { LANGID_ENGLISH = 0 }; };
struct TDBObjClass {
	typedef const WideStringClass *(*DeviceTextFunction)(uint32);
	static DeviceTextFunction text;
	static void Set_Device_Text(DeviceTextFunction function) { text = function; }
};
'''

MAIN = r'''
#include "renegade_vita_text.cpp"
#include <cassert>
int Input::primary[INPUT_FUNCTION_COUNT], Input::secondary[INPUT_FUNCTION_COUNT];
TDBObjClass::DeviceTextFunction TDBObjClass::text;
bool Renegade_Vita_Is_PSTV() { return getenv("PSTV") != NULL; }
static void Defaults() {
	const DIRECTINPUT_BUTTONS joystick = DIRECTINPUT_BUTTONS(); (void)joystick;
@DEFAULTS@
}
static void Show(const char *kind, unsigned id, const std::wstring &text) {
	printf("%s\t%u\t", kind, id);
	for (wchar_t c : text) { if (c == L'\n') printf("\\n"); else putchar(int(c)); }
	putchar('\n');
}
static std::wstring Now(unsigned id) { return *Renegade_Vita_Text(id, 0); }
static std::wstring Help_Page(int control) {
	for (const RenegadeVitaHelpKey &key : Renegade_Vita_Help_Keys) if (key.control_id == control) {
		const std::wstring wide(Renegade_Vita_Is_PSTV() ? key.pstv : key.vita);
		WideStringClass text;
		Renegade_Vita_Name_Buttons(std::string(wide.begin(), wide.end()).c_str(), text);
		return text;
	}
	return L"";
}
int main() {
	Defaults();
	Renegade_Vita_Install_Text();
	assert(TDBObjClass::text != NULL);
	for (unsigned id = 0; id < 20000 + unsigned(RENEGADE_VITA_HINT_END - RENEGADE_VITA_HINT_FIRST); ++id) {
		const unsigned text_id = id < 20000 ? id : id - 20000 + RENEGADE_VITA_HINT_FIRST;
		const WideStringClass *text = TDBObjClass::text(text_id);
		assert(Renegade_Vita_Text(text_id, 1) == NULL);
		if (text == NULL) continue;
		assert(TDBObjClass::text(text_id) == text);	// written once
		Show("text", text_id, *text);
		Show("table", text_id, WideStringClass());
		printf("%s\n", "");
	}
	for (unsigned index = 0; index < RENEGADE_VITA_LOADING_CAP_COUNT; ++index) {
		WideStringClass name;
		Renegade_Vita_Name_Buttons(Renegade_Vita_Loading_Caps[index].button, name);
		Show("cap", index, name);
	}
	Show("confirm", 0, Renegade_Vita_Confirm_Label());
	Show("back", 0, Renegade_Vita_Back_Label());
	Show("device", 0, WideStringClass(L"") + std::wstring(Renegade_Vita_Device_Name(),
		Renegade_Vita_Device_Name() + strlen(Renegade_Vita_Device_Name())));

	// The texts follow the assignment of the player.
	const unsigned jump = IDS_MTUDSGN_DSGN0382I1DSGN_TXT + 2;
	const WideStringClass *old = Renegade_Vita_Text(jump, 0);
	const std::wstring before = *old;
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_JUMP, DIK_LCONTROL);
	Show("jump-on-circle", jump, Now(jump));
	assert(*old == before);		// a caller may still hold it
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_JUMP, DIK_1);
	Show("jump-on-nothing", jump, Now(jump));
	WideStringClass words;
	Renegade_Vita_Name_Buttons("Cross", words);
	Show("help-jump-on-nothing", 0, words);
	Input::Set_Secondary_Key_For_Function(INPUT_FUNCTION_JUMP, DIK_E);
	Show("jump-on-second", jump, Now(jump));
	Defaults();
	Input::Set_Secondary_Key_For_Function(INPUT_FUNCTION_JUMP, 0);
	assert(Now(jump) == before);
	Renegade_Vita_Name_Buttons("TRIANGLE FOR VEHICLES", words);
	Show("capitals", 0, words);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ACTION, DIK_SPACE);
	Renegade_Vita_Name_Buttons("TRIANGLE FOR VEHICLES", words);
	Show("capitals-on-cross", 0, words);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ACTION, DIK_1);
	Renegade_Vita_Name_Buttons("TRIANGLE FOR VEHICLES", words);
	Show("capitals-on-nothing", 0, words);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_FIRE_WEAPON_PRIMARY, DIK_R);
	Renegade_Vita_Name_Buttons("R", words);
	Show("fire-alone", 0, words);
	Defaults();
	const unsigned crouch = IDS_MTUDSGN_DSGN0382I1DSGN_TXT;
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_CROUCH, DIK_R);
	Show("crouch-on-square", crouch, Now(crouch));
	Show("help-crouch", 0, Help_Page(IDC_HELP_KEY_CROUCH));
	Show("help-weapons", 0, Help_Page(IDC_HELP_KEY_WEAPON1));
	Defaults();
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_FIRE_WEAPON_PRIMARY, DIK_R);
	Show("fire-on-square", RENEGADE_VITA_HINT_BEACON, Now(RENEGADE_VITA_HINT_BEACON));
	Show("radio", IDS_MENU_TEXT890, Now(IDS_MENU_TEXT890));
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_FIRST_PERSON_TOGGLE, DIK_UP);
	Show("view-on-up", RENEGADE_VITA_HINT_VIEW, Now(RENEGADE_VITA_HINT_VIEW));
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ZOOM_IN, DIK_LEFT);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ZOOM_OUT, DIK_RIGHT);
	Show("zoom-on-sides", RENEGADE_VITA_HINT_SCOPE, Now(RENEGADE_VITA_HINT_SCOPE));
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_MOVE_FORWARD, DIK_UP);
	WideStringClass stick;
	Renegade_Vita_Name_Buttons("Push the left stick. Select START, Rental, R.", stick);
	Show("move-on-up", 0, stick);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ZOOM_IN, DIK_M);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ZOOM_OUT, DIK_O);
	Renegade_Vita_Name_Buttons("D-pad Up/Down", stick);
	Show("pair-with-select", 0, stick);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ZOOM_IN, DIK_O);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ZOOM_OUT, DIK_T);
	Renegade_Vita_Name_Buttons("D-pad Up/Down", stick);
	Show("pair-of-two-kinds", 0, stick);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ZOOM_IN, DIK_1);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ZOOM_OUT, DIK_1);
	Renegade_Vita_Name_Buttons("Press D-pad Up/Down to zoom.", stick);
	Show("pair-on-nothing", 0, stick);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ZOOM_IN, DIK_M);
	Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ZOOM_OUT, DIK_M);
	Renegade_Vita_Name_Buttons("Press D-pad Up/Down to zoom.", stick);
	Show("pair-on-one-button", 0, stick);
}
'''


def enum_with(source, marker):
    """The enumeration of a header that holds a name."""
    at = source.index(marker)
    start = max(source.rfind('enum', 0, at), 0)
    end = source.index('}', at)
    return 'enum ' + source[source.index('{', start):end + 1] + ';'


def port_branch(source):
    """The source without the parts that the port leaves out."""
    kept, stack = [], []
    for line in source.splitlines():
        rule = re.match(r'\s*#\s*(if\w*|else|elif|endif)\b\s*(.*)', line)
        if rule and rule.group(1).startswith('if'):
            test = rule.group(2).strip()
            if re.fullmatch(r'!\s*defined\s*\(?RENEGADE_VITA_(PORT|FRONTEND_SINGLEPLAYER)\)?|0|ATI_DEMO_HACK', test):
                stack.append('out')
            elif re.fullmatch(r'defined\s*\(?RENEGADE_VITA_(PORT|FRONTEND_SINGLEPLAYER)\)?', test):
                stack.append('in')
            else:
                stack.append('both')
        elif rule and rule.group(1) == 'endif':
            stack.pop()
        elif rule and stack[-1] != 'both':
            stack[-1] = {'in': 'out', 'out': 'in'}[stack[-1]]
        elif 'out' not in stack:
            kept.append(line)
    return '\n'.join(kept)


def normal(sentence):
    """Table sentences spell the buttons as in prose; the screen spells them alike."""
    sentence = re.sub(r'Select \+ (?=[CDST])', 'SELECT+', sentence)
    sentence = re.sub(r'\b(Press|pressing) Start\b', r'\1 START', sentence)
    return re.sub(r'\btap Select\b', 'tap SELECT', sentence).replace('Start:', 'START:').replace('\n', r'\n')


def build(place, main):
    """Compiles a program around the production wording, with the default buttons for @DEFAULTS@."""
    header = (ROOT / 'staging/combat/input.h').read_text(encoding='latin-1')
    direct = (ROOT / 'staging/combat/directinput.h').read_text(encoding='latin-1')
    boundary = (PLATFORM / 'a31_gameplay_boundary.cpp').read_text(encoding='latin-1')
    start = boundary.index('A31_Interactive_Configure_Vita_Controls(')
    body = boundary[boundary.index('{', start):boundary.index('\n}', start)]
    defaults = re.findall(r'Input::Set_(?:Primary|Secondary)_Key_For_Function\(\s*INPUT_FUNCTION_\w+,\s*[^;]+;', body)
    assert len(defaults) > 40
    stub = STUB.replace('@ENUMS@', enum_with(header, 'INPUT_FUNCTION_MOVE_FORWARD') +
                        enum_with(direct, 'DIK_SHIFT')).replace(
        '@BUTTONS@', enum_with(direct, 'BUTTON_KEYBOARD_FIRST')).replace(
        '@SLIDERS@', enum_with(header, 'FIRST_SLIDER'))
    (place / 'stub.h').write_text(stub)
    for name in ('input.h', 'directinput.h', 'translatedb.h', 'widestring.h'):
        (place / name).write_text('#include "stub.h"\n')
    main = main.replace('@DEFAULTS@', '\n'.join('\t' + line for line in defaults))
    (place / 'main.cpp').write_text(main)
    exe = place / 'main'
    built = subprocess.run(['g++', '-std=c++17', '-g', '-fsanitize=address,undefined', '-I', str(place),
                            '-I', str(PLATFORM), '-idirafter', str(ROOT / 'staging/combat'),
                            '-idirafter', str(ROOT / 'staging/commando'),
                            '-idirafter', str(ROOT / 'port/compatibility/include'),
                            str(place / 'main.cpp'), '-o', str(exe)], capture_output=True, text=True)
    if built.returncode:
        raise AssertionError(built.stderr[:4000])
    return exe


class DeviceTextTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        folder = tempfile.TemporaryDirectory()
        cls.addClassCleanup(folder.cleanup)
        place = Path(folder.name)
        main = MAIN.replace('	const DIRECTINPUT_BUTTONS joystick = DIRECTINPUT_BUTTONS(); (void)joystick;\n', '')
        main = main.replace(
            '#include <cassert>', '#include "renegade_vita_loading_caps.h"\n#include "renegade_vita_help_screen.h"\n#undef NDEBUG\n#include <cassert>')
        main = main.replace('''		Show("table", text_id, WideStringClass());
		printf("%s\\n", "");
''', '''		const char *sentence = Sentence(int(text_id));
		Show("table", text_id, std::wstring(sentence, sentence + strlen(sentence)));
''')
        exe = build(place, main)
        cls.shown = {}
        for device in ('vita', 'pstv'):
            environment = {**os.environ, 'ASAN_OPTIONS': 'detect_leaks=0'}
            environment.pop('PSTV', None)
            if device == 'pstv':
                environment['PSTV'] = '1'
            run = subprocess.run([str(exe)], env=environment, capture_output=True, text=True)
            if run.returncode:
                raise AssertionError(run.stderr[-3000:])
            lines = [line.split('\t', 2) for line in run.stdout.splitlines()]
            cls.shown[device] = {(kind, int(number)): text for kind, number, text in lines}

    def texts(self, device, kind='text'):
        return {number: text for (name, number), text in self.shown[device].items() if name == kind}

    def one(self, device, kind):
        found = [text for (name, _), text in self.shown[device].items() if name == kind]
        self.assertEqual(len(found), 1, kind)
        return found[0]

    @staticmethod
    @functools.lru_cache(maxsize=None)
    def database():
        """ID to (name, English text) of the retail string database."""
        path = RETAIL / 'always.dbs'
        if not path.is_file():
            raise unittest.SkipTest('no retail data')
        texts = {}
        for manager in chunks(MixArchive(path).read_binary('strings.tdb')):
            for section in manager.children if manager.kind == 0x90000 else ():
                for factory in section.children if section.kind == 0x07141201 else ():
                    body = factory.children[1].children
                    fields = scalar_fields(next(node for node in body if node.kind == 0x06141108).data)
                    words = [node.data.decode('utf-16le')[:-1] for node in body if node.kind == 0x0614110b]
                    if 3 in fields:
                        words.insert(0, fields[3].decode('utf-16le')[:-1])
                    texts[u32(fields[1])] = (string(fields[2], 'latin1'), words[0] if words else '')
        return texts

    def test_default_buttons_read_as_the_table_writes_them(self):
        for device in self.shown:
            table = self.texts(device, 'table')
            self.assertGreater(len(table), 80)
            for number, text in self.texts(device).items():
                self.assertEqual(text, normal(table[number].replace(r'\n', '\n')), (device, number))

    def test_no_pc_wording_is_left_in_the_database(self):
        left = {}
        for device in self.shown:
            texts = self.texts(device)
            for number, (name, retail) in self.database().items():
                text = texts.get(number, retail)
                if PC_WORDS.search(text) and number not in EXCEPTIONS:
                    left[number] = (device, name, text)
            for number, text in texts.items():
                self.assertIsNone(PC_WORDS.search(text), (device, number, text))
        self.assertEqual(left, {})

    def test_every_exception_is_needed_and_has_no_use(self):
        database = self.database()
        if not (RETAIL / 'always.dat').is_file():
            self.skipTest('campaign.ini requires the retail always.dat archive')
        sources = self.used_names()
        for number, reason in EXCEPTIONS.items():
            name, retail = database[number]
            self.assertRegex(retail, PC_WORDS, (number, 'needs no exception'))
            self.assertNotIn(number, self.texts('vita'), 'has a wording already')
            if reason == UNUSED:
                self.assertNotIn(name, sources, (number, retail))
        source = (ROOT / 'staging/combat/input.cpp').read_text(encoding='latin-1')
        names = port_branch(source[source.index('Input::Get_Translated_Key_Name (int dik_id'):
                                   source.index('Input::Load_Misc_Settings (INIClass')])
        self.assertIn('Renegade_Vita_Key_Label', names)
        self.assertNotIn('DIK_KEY_NAME_ARRAY', names)
        for number in (number for number, reason in EXCEPTIONS.items() if reason == HELP):
            name = database[number][0]
            used = set(re.findall(r'"%h' + name + r'",\s*(\w+)', (COMMANDO / 'chat.rc').read_text(encoding='latin-1')))
            written = set(re.findall(r'\{\s*(IDC_HELP_KEY_\w+)', (PLATFORM / 'renegade_vita_help_screen.h').read_text()))
            self.assertTrue(used and used <= written, (name, used - written))

    @staticmethod
    @functools.lru_cache(maxsize=None)
    def used_names():
        """Names of strings in the port's templates, the loading pictures and compiled sources."""
        names = set()
        listed = set(re.findall(r'(\w+)\.cpp', (ROOT / 'CMakeLists.txt').read_text().lower()))
        for folder in ('commando', 'combat', 'scripts', 'wwui'):
            for path in (ROOT / 'staging' / folder).glob('*.cpp'):
                if folder == 'commando' and path.stem.lower() not in listed:
                    continue
                text = path.read_text(encoding='latin-1')
                text = re.sub(r'//[^\n]*|/\*.*?\*/', '', text, flags=re.S)
                names.update(re.findall(r'\bIDS_\w+', port_branch(text)))
        data = templates.parse(COMMANDO / 'chat.rc', templates.macros(
            (COMMANDO / 'resource.h', COMMANDO / 'dialogresource.h')), templates.CAMPAIGN_IDS | templates.MULTIPLAYER_IDS)
        for blob in data.values():
            for start in (0, 1):
                names.update(re.findall(r'IDS_\w+', blob[start:].decode('utf-16le', errors='replace')))
        names.update(re.findall(r'IDS_\w+', MixArchive(RETAIL / 'always.dat').read_text('campaign.ini')))
        return names

    def test_wording_replaces_a_retail_text_and_nothing_else(self):
        database = self.database()
        for device in self.shown:
            for number, text in self.texts(device).items():
                if number >= 0x56540000:
                    continue
                self.assertIn(number, database)
                self.assertNotEqual(text, database[number][1], (device, number))
        self.assertEqual(set(self.texts('vita')), set(self.texts('pstv')))

    def test_devices_have_their_own_buttons(self):
        for number, text in self.texts('pstv').items():
            self.assertNotRegex(text, r'(?i)touch|rear pad|\bVita\b|memory card|\b[LR]\b(?! stick)', number)
        for number, text in self.texts('vita').items():
            self.assertNotRegex(text, r'\b[LR][1-3]\b|\bPSTV\b|\bTV\b', number)
        self.assertEqual(self.one('vita', 'device'), 'PlayStation Vita')
        self.assertEqual(self.one('pstv', 'device'), 'PlayStation TV')

    def test_texts_follow_the_assignment(self):
        self.assertEqual(self.one('vita', 'jump-on-circle'), 'Press Circle to jump.')
        self.assertEqual(self.one('vita', 'jump-on-nothing'), 'Press (no button) to jump.')
        # A list of buttons keeps the word of the Controls menu.
        self.assertEqual(self.one('vita', 'help-jump-on-nothing'), 'Unbound')
        # A sentence in capitals stays one. A name alone is no sentence.
        self.assertEqual(self.one('vita', 'capitals'), 'TRIANGLE FOR VEHICLES')
        self.assertEqual(self.one('vita', 'capitals-on-cross'), 'CROSS FOR VEHICLES')
        self.assertEqual(self.one('vita', 'capitals-on-nothing'), '(NO BUTTON) FOR VEHICLES')
        self.assertEqual(self.one('vita', 'fire-alone'), 'Square')
        self.assertEqual(self.one('vita', 'jump-on-second'), 'Press Triangle to jump.')
        self.assertRegex(self.one('vita', 'fire-on-square'), '^Press Square, then')
        # Only a tap of Circle keeps the player down. Any other button is held.
        for device in self.shown:
            self.assertEqual(self.one(device, 'crouch-on-square'), 'Hold Square to crouch.')
            self.assertEqual(self.one(device, 'help-crouch'), 'Square')
            self.assertEqual(self.one(device, 'help-weapons'), 'D-pad Left/Right')
        self.assertEqual(self.one('vita', 'view-on-up'), 'Press D-pad Up to change the view.')
        self.assertIn('D-pad Left/Right to zoom', self.one('vita', 'zoom-on-sides'))
        self.assertEqual(self.one('vita', 'move-on-up'),
                         'Push D-pad Up/L stick down/left/right. Select START, Rental, Square.')
        self.assertEqual(self.one('vita', 'pair-with-select'), 'SELECT+D-pad Up/Down')
        self.assertEqual(self.one('vita', 'pair-of-two-kinds'), 'SELECT+D-pad Down/SELECT+Triangle')
        self.assertEqual(self.one('vita', 'pair-on-nothing'), 'Press (no button) to zoom.')
        self.assertEqual(self.one('vita', 'pair-on-one-button'), 'Press SELECT+D-pad Up to zoom.')
        # The radio pages are opened by the shoulder buttons, whatever they fire.
        self.assertEqual(self.one('vita', 'radio'), 'Hold SELECT with L, R or both, then press a button')
        self.assertEqual(self.one('pstv', 'radio'), 'Hold SELECT with L1, R1 or both, then press a button')

    def test_menu_buttons_are_the_ones_that_the_pad_sends(self):
        # Return and Escape are fixed to Cross and Circle, whatever the setting
        # of the system for its own dialogs is. No text may read that setting.
        source = (PLATFORM / 'renegade_directinput.cpp').read_text(encoding='latin-1')
        self.assertRegex(source, r'Set_Virtual_Key\(VK_RETURN, \(buttons & SCE_CTRL_CROSS\) != 0\)')
        self.assertRegex(source, r'Set_Virtual_Key\(VK_ESCAPE, \(buttons & SCE_CTRL_CIRCLE\) != 0\)')
        for name in ('renegade_vita_text.cpp', 'renegade_vita_control_labels.h', 'renegade_vita_menu_text.h',
                     'renegade_vita_tutorial_help.h', 'renegade_directinput.cpp'):
            self.assertNotIn('ENTER_BUTTON', (PLATFORM / name).read_text(encoding='latin-1'), name)
        for device in self.shown:
            self.assertEqual(self.one(device, 'confirm'), 'Cross')
            self.assertEqual(self.one(device, 'back'), 'Circle')

    def test_dialog_templates_have_no_pc_wording(self):
        ids = templates.CAMPAIGN_IDS | templates.MULTIPLAYER_IDS
        data = templates.parse(COMMANDO / 'chat.rc', templates.macros(
            (COMMANDO / 'resource.h', COMMANDO / 'dialogresource.h')), ids)
        by_name = {name.upper(): (number, text) for number, (name, text) in self.database().items()}
        seen = 0
        for dialog, blob in data.items():
            words = blob.decode('utf-16le', errors='replace') + '\0' + blob[1:].decode('utf-16le', errors='replace')
            for name in re.findall(r'IDS_\w+', words):
                if name.upper() not in by_name:
                    continue
                number, retail = by_name[name.upper()]
                seen += 1
                for device in self.shown:
                    text = self.texts(device).get(number, retail)
                    if EXCEPTIONS.get(number) in (HIDDEN, HELP):
                        continue
                    self.assertIsNone(PC_WORDS.search(text), (dialog, name, text))
        self.assertGreater(seen, 300)

    def test_loading_pictures(self):
        archive = MixArchive(RETAIL / 'always.dat') if (RETAIL / 'always.dat').is_file() else None
        if archive is None:
            self.skipTest('no retail data')
        by_name = {name.upper(): (number, text) for number, (name, text) in self.database().items()}
        columns, model = {}, None
        for line in archive.read_text('campaign.ini').splitlines():
            entry = line.split(';')[0].strip()
            if entry.startswith('['):
                model = None
            found = re.match(r'\d+=Model\s+(\w+)', entry)
            if found:
                model = found.group(1).upper()
            found = re.match(r'\d+=Text2?\s*([\d.]+),([\d.]+),(\w+)', entry)
            if found and model:
                name = found.group(3).upper()
                columns.setdefault(model, []).append((float(found.group(1)) * 1.5, float(found.group(2)) * 544 / 480, name))
                if name in by_name:
                    number, retail = by_name[name]
                    for device in self.shown if number not in EXCEPTIONS else ():
                        self.assertIsNone(PC_WORDS.search(self.texts(device).get(number, retail)), (model, name))
        source = (PLATFORM / 'renegade_vita_loading_caps.h').read_text()
        caps = re.findall(r'\{ "(\w+)", (\d+), (\d+), (\d+), (\d+), "([^"]+)" \}', source)
        self.assertEqual({(m, b) for m, *_, b in caps}, {(m, b) for m, _, b in PAINTED})
        for index, (name, left, top, right, bottom, button) in enumerate(caps):
            left, top, right, bottom = map(int, (left, top, right, bottom))
            x0, y0, x1, y1 = next(box for m, box, b in PAINTED if (m, b) == (name, button))
            self.assertTrue(left <= x0 and top <= y0 and right >= x1 and bottom >= y1, (name, button))
            for x, y, text in columns[name]:
                self.assertFalse(left - 2 < x < right + 2 and top - 14 < y < bottom, (name, button, text))
        for device in self.shown:
            names = self.texts(device, 'cap')
            self.assertEqual([names[index] for index in range(len(caps))], [cap[5] for cap in caps])


if __name__ == '__main__':
    unittest.main()
