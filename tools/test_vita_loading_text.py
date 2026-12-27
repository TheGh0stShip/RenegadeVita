#!/usr/bin/env python3
"""The texts of the loading pictures stand inside the frames of the pictures.

Layout, drawing and the font code are compiled as they are, with small
stand-ins for the engine headers, and run for every loading picture of the
retail campaign.ini: with the wording of both devices, for the default buttons
and with the longest button names that an assignment can give. The frames are
compared with the retail pictures themselves.
"""
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import unittest

import sys
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools import test_vita_device_text as wording
from tools.renegade_cinematic_dependency_scan import MixArchive

PLATFORM = ROOT / 'port/platform'
RENDERER = ROOT / 'port/renderer/vita'
RETAIL = wording.RETAIL
FONT = RETAIL.parent / 'ARI_____.TTF'
WIDTH, HEIGHT, PAGE = 960, 544, 256
SUMMARY, HINT, LABEL = range(3)

TEXTS = r'''
#include "renegade_vita_text.cpp"
#include "renegade_vita_loading_caps.h"
int Input::primary[INPUT_FUNCTION_COUNT], Input::secondary[INPUT_FUNCTION_COUNT];
TDBObjClass::DeviceTextFunction TDBObjClass::text;
bool Renegade_Vita_Is_PSTV() { return getenv("PSTV") != NULL; }
static void Show(const char *kind, unsigned id, const std::wstring &text) {
	printf("%s\t%u\t", kind, id);
	for (wchar_t c : text) { if (c == L'\n') printf("\\n"); else putchar(int(c)); }
	putchar('\n');
}
int main() {
@DEFAULTS@
	if (const char *keys = getenv("ALL_ON")) for (int f = 0; f < INPUT_FUNCTION_COUNT; ++f) {
		// One key for all functions, or several in turn.
		Input::Set_Primary_Key_For_Function(f, atoi(keys));
		Input::Set_Secondary_Key_For_Function(f, 0);
		const char *next = strchr(keys, ',');
		keys = next != NULL ? next + 1 : getenv("ALL_ON");
	}
	Renegade_Vita_Install_Text();
	for (unsigned id = 0; id < 20000; ++id) if (const WideStringClass *text = TDBObjClass::text(id)) Show("text", id, *text);
	for (unsigned index = 0; index < RENEGADE_VITA_LOADING_CAP_COUNT; ++index) {
		WideStringClass name;
		Renegade_Vita_Name_Buttons(Renegade_Vita_Loading_Caps[index].button, name);
		Show("cap", index, name);
	}
	for (int key = 0; key < 4096; ++key) if (const WCHAR *label = Renegade_Vita_Key_Label(key)) Show("label", key, label);
}
'''

STAND_INS = {
    'wwfile.h': '',
    'ffactory.h': r'''
#pragma once
#include <cstdio>
#include <cstring>
class FileClass {
public:
	enum { READ = 1 };
	std::FILE *file = nullptr;
	const char *name = nullptr;
	bool Open(int) { file = std::fopen(name, "rb"); return file != nullptr; }
	int Size() { std::fseek(file, 0, SEEK_END); int n = std::ftell(file); std::rewind(file); return n; }
	int Read(void *to, int n) { return std::fread(to, 1, n, file); }
	void Close() { std::fclose(file); }
};
class FileFactoryClass {
public:
	const char *font;
	FileClass file;
	FileClass *Get_File(const char *name) { file.name = strcmp(name, "ARI_____.TTF") ? "none" : font; return &file; }
	void Return_File(FileClass *) {}
};
extern FileFactoryClass *_TheFileFactory;
''',
    'widestring.h': r'''
#pragma once
#include <cstring>
#include <strings.h>
#include <vector>
#define stricmp strcasecmp
typedef wchar_t WCHAR;
struct WideStringClass {
	std::vector<WCHAR> letters { 0 };
	const WideStringClass &operator=(const WCHAR *text)
	{
		std::vector<WCHAR> copy;
		for (; *text != 0; ++text) copy.push_back(*text);
		copy.push_back(0);
		letters = copy;
		return *this;
	}
	const WideStringClass &operator+=(WCHAR letter) { letters.back() = letter; letters.push_back(0); return *this; }
	operator const WCHAR *() const { return letters.data(); }
	int Get_Length() const { return int(letters.size()) - 1; }
};
''',
    'surfaceclass.h': r'''
#pragma once
#include <cstdint>
#include <vector>
enum WW3DFormat { WW3D_FORMAT_A8R8G8B8 };
struct SurfaceClass {
	std::vector<uint32_t> pixels;
	unsigned width, height;
	SurfaceClass(unsigned w, unsigned h, WW3DFormat) : pixels(w * h, 0x12345678), width(w), height(h) {}
	void *Lock(int *pitch) { *pitch = int(width * 4); return pixels.data(); }
	void Unlock() {}
	void Release_Ref() { delete this; }
};
''',
    'texture.h': r'''
#pragma once
#include "surfaceclass.h"
struct TextureClass {
	enum MipCountType { MIP_LEVELS_ALL, MIP_LEVELS_1 };
	enum FilterType { FILTER_TYPE_NONE, FILTER_TYPE_FAST, FILTER_TYPE_BEST, FILTER_TYPE_DEFAULT };
	std::vector<uint32_t> pixels;
	unsigned width, height;
	int references = 1, mips;
	FilterType small = FILTER_TYPE_DEFAULT, large = FILTER_TYPE_DEFAULT;
	TextureClass(SurfaceClass *from, MipCountType count) : pixels(from->pixels), width(from->width), height(from->height), mips(count) {}
	void Set_Min_Filter(FilterType filter) { small = filter; }
	void Set_Mag_Filter(FilterType filter) { large = filter; }
	void Release_Ref() { if (--references == 0) delete this; }
};
''',
    'render2d.h': r'''
#pragma once
#include "texture.h"
struct RectClass {
	float Left, Top, Right, Bottom;
	RectClass(float a = 0, float b = 0, float c = 0, float d = 0) : Left(a), Top(b), Right(c), Bottom(d) {}
};
struct Render2DClass {
	struct Quad { RectClass screen, uv; unsigned long color; };
	TextureClass *texture;
	std::vector<Quad> quads;
	RectClass range;
	Render2DClass(TextureClass *use) : texture(use) { ++texture->references; }
	~Render2DClass() { texture->Release_Ref(); }
	void Set_Coordinate_Range(const RectClass &to) { range = to; }
	void Add_Quad(const RectClass &screen, const RectClass &uv, unsigned long color) { quads.push_back({ screen, uv, color }); }
	void Render();
};
''',
}

# Reads "M model", "T big x y wrap color text" and "C left top right bottom name".
DRAWING = r'''
#include "renegade_vita_loading_painter.h"
#include "ffactory.h"
#include <cstdio>
#include <cstdlib>
#include <string>
static FileFactoryClass factory;
FileFactoryClass *_TheFileFactory = &factory;
void Render2DClass::Render()
{
	printf("P\t%u\t%u\t%d\t%d\t%d\t%g\t%g\t%g\t%g\t", texture->width, texture->height, texture->mips, texture->small, texture->large,
		range.Left, range.Top, range.Right, range.Bottom);
	for (uint32_t pixel : texture->pixels) printf("%02x", unsigned(pixel >> 24));
	printf("\n");
	for (const Quad &quad : quads) printf("Q\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%08lx\n", quad.screen.Left, quad.screen.Top,
		quad.screen.Right, quad.screen.Bottom, quad.uv.Left * texture->width, quad.uv.Top * texture->height,
		quad.uv.Right * texture->width, quad.uv.Bottom * texture->height, quad.color & 0xFFFFFFFFUL);
}
static WideStringClass Wide(const char *text)
{
	WideStringClass wide;
	for (; *text != 0; ++text) {
		if (text[0] == '\\' && text[1] == 'n') { wide += L'\n'; ++text; }
		else if (text[0] == '\\' && text[1] == 'u') { wide += WCHAR(strtol(std::string(text + 2, 4).c_str(), NULL, 16)); text += 5; }
		else wide += WCHAR(static_cast<unsigned char>(*text));
	}
	return wide;
}
int main(int, char **argument)
{
	factory.font = argument[1];
	{
		RenegadeVitaLoadingLayout layout;
		std::string model;
		char row[4000];
		while (fgets(row, sizeof(row), stdin) != NULL) {
			row[strcspn(row, "\n")] = 0;
			float a, b, c, d;
			int big, at = 0;
			unsigned long color;
			if (row[0] == 'M') model = row + 2;
			else if (sscanf(row, "C %f %f %f %f %n", &a, &b, &c, &d, &at) == 4) layout.Add_Cap(int(a), int(b), int(c), int(d), Wide(row + at));
			else if (sscanf(row, "T %d %f %f %f %lx %n", &big, &a, &b, &c, &color, &at) == 5) layout.Add(big != 0, Wide(row + at), a, b, c, color);
		}
		layout.Settle(model.c_str());
		RenegadeVitaLoadingPainter painter;
		painter.Draw(layout);
		for (int index = 0; index < layout.Get_Count(); ++index) printf("F\t%d\n", layout.Get(index).frame);
		for (int index = 0; index < layout.Get_Line_Count(); ++index) {
			const RenegadeVitaLoadingLine &line = layout.Get_Line(index);
			printf("L\t%d\t%d\t%d\t%d\t%d\t%08lx\t", line.text, line.x, line.baseline, line.size, line.weight, line.color & 0xFFFFFFFFUL);
			for (int letter = 0; letter < line.length; ++letter) printf(line.letters[letter] > 0xFF ? "\\u%04x" : "%c", line.letters[letter]);
			putchar('\n');
		}
		painter.Render();
	}
	RenegadeVita_Font_Shutdown();
	return 0;
}
'''


# An ordinary letter of a dialog, before and after a line of a loading picture.
LETTERS = r'''
#include "ffactory.h"
#include "renegade_freetype_font_provider.h"
#include <cstdio>
static FileFactoryClass factory;
FileFactoryClass *_TheFileFactory = &factory;
static void Letter(uint16_t character)
{
	uint16_t pixels[32 * 32] = {};
	printf("%d", RenegadeVita_Font_Rasterize_Glyph("Arial MT", 8, false, character, pixels, 32, 32));
	for (uint16_t pixel : pixels) printf("%04x", pixel);
	putchar('\n');
}
int main(int count, char **argument)
{
	factory.font = argument[1];
	Letter('A');
	if (count > 2) {
		const uint16_t line[] = { 'W', 'i', 'd', 'e' };
		static unsigned char cover[200 * 40];
		int above = 0, below = 0;
		if (!RenegadeVita_Font_Line_Rows("Arial MT", 24, &above, &below) || RenegadeVita_Font_Line_Width("Arial MT", 24, 0, line, 4) <= 0.0f ||
			!RenegadeVita_Font_Draw_Line("Arial MT", 24, 0, line, 4, 4.0f, 30, cover, 200, 40)) return 1;
	}
	Letter('A');
	Letter('g');
	RenegadeVita_Font_Shutdown();
	return 0;
}
'''

# What the constructor of the loading screen uses. It sets the resolution for
# its texts; the menus behind it have another one.
SCREEN = r'''
#include <cstdio>
#include <cstdarg>
#include <string>
#include <strings.h>
#include <string.h>
#define RENEGADE_VITA_PORT
#define WWMEMLOG(category)
#define strnicmp strncasecmp
typedef wchar_t WCHAR;
enum { RENEGADE_VITA_LOADING_WIDTH = 960, RENEGADE_VITA_LOADING_HEIGHT = 544 };
struct RectClass { float Left, Top, Right, Bottom; RectClass(float a, float b, float c, float d) : Left(a), Top(b), Right(c), Bottom(d) {} };
struct Render2DClass {
	static RectClass Screen;
	static const RectClass &Get_Screen_Resolution() { return Screen; }
	static void Set_Screen_Resolution(const RectClass &to) { Screen = to; }
};
RectClass Render2DClass::Screen(0, 0, 0, 0);
struct StringClass {
	std::string text;
	StringClass(const char *from = "") : text(from) {}
	int Get_Length() const { return int(text.size()); }
	char operator[](int at) const { return text[size_t(at)]; }
	void Erase(int at, int count) { text.erase(size_t(at), size_t(count)); }
	operator const char *() const { return text.c_str(); }
	void Format(const char *format, ...) { char row[200]; va_list list; va_start(list, format); vsnprintf(row, sizeof(row), format, list); va_end(list); text = row; }
};
struct WideStringClass {
	const WCHAR *text = L"";
	WideStringClass() {}
	WideStringClass(const WCHAR *from) : text(from) {}
	void Convert_From(const char *) {}
	operator const WCHAR *() const { return text; }
};
struct TranslateDBClass { static const WCHAR *Get_String(const char *) { return L"text"; } };
struct Vector2 { Vector2(int, int) {} };
struct Vector3 { Vector3(float, float, float) {} int Convert_To_ARGB() const { return 0; } };
struct FontCharsClass {};
struct StyleMgrClass { enum { FONT_INGAME_TXT, FONT_CREDITS, FONT_INGAME_BIG_TXT }; static FontCharsClass *Peek_Font(int) { return NULL; } };
struct Sentence {
	void Set_Texture_Size_Hint(int) {} void Set_Font(FontCharsClass *) {} void Build_Sentence(const WideStringClass &) {}
	void Set_Location(const Vector2 &) {} void Draw_Sentence(int) {} void Set_Wrapping_Width(float) {}
};
struct Model { void Set_Model(const char *) {} void Set_Animation(const char *) {} void Set_Animation_Percentage(float) {} };
struct SaveLoadStatus { static void Reset_Status_Count() {} };
static const char *const Rows[] = { "Model IF_LVL01LOAD", " Text2 10,20,IDS_A ", "Wrap2 100,", "Wrap 200,", "Text 5,6,IDS_B", "Color 1,2,3", "Test 1,2,abc", "", "Other" };
struct CampaignManager { static int Get_Backdrop_Description_Count() { return 9; } static const char *Get_Backdrop_Description(int at) { return Rows[at]; } };
struct LoadingScreenClass {
	LoadingScreenClass();
	void Add_Text(bool, const WCHAR *, float, float, int) { ++texts; }
	void Add_Pad_Caps(const char *) {}
	void Draw_Texts() { drawn = Render2DClass::Screen.Right; }
	int texts = 0;
	float drawn = 0;
	Sentence backdropText, backdropText2;
	Model backdrop;
	StringClass BackdropName;
	float TextWrap[2], LoadTime, LoadPercentage, LoadPercentageDrawn, LoadPercentageRate, PresentationProgress, LoadPercentageClamp;
	int LastPresentationUs, LastLoadProgress, LastConsolePercent;
	char StatusTextBuffer[4];
};
@CONSTRUCTOR@
int main()
{
	for (float width : { 640.0f, 800.0f, 960.0f }) {
		Render2DClass::Screen = RectClass(0, 0, width, 100);
		LoadingScreenClass screen;
		printf("%d %.0f %.0f\n", screen.texts, screen.drawn, Render2DClass::Screen.Right - width);
	}
}
'''


def campaign_pictures():
    """Number to (model, [(big, x, y, wrap, color, string name)]) of the loading pictures."""
    pictures, now, wrap, color = {}, None, [0.0, 0.0], 'ffffffff'
    for line in MixArchive(RETAIL / 'always.dat').read_text('campaign.ini').splitlines():
        line = line.split(';')[0].strip()
        section = re.fullmatch(r'\[(.*)\]', line)
        if section:
            number = re.fullmatch(r'Backdrop(\d+)', section.group(1), re.I)
            now, wrap, color = int(number.group(1)) if number else None, [0.0, 0.0], 'ffffffff'
        entry = re.match(r'\d+=\s*(Model|Text2|Text|Wrap2|Wrap|Color)\s*(.*)', line)
        if now is None or not entry:
            continue
        kind, value = entry.groups()
        big = kind.endswith('2')
        if kind == 'Model':
            pictures[now] = (value.upper(), [])
        elif kind.startswith('Wrap'):
            wrap[big] = float(value.rstrip(','))
        elif kind == 'Color':
            color = 'ff' + ''.join('%02x' % int(float(part)) for part in value.split(',')[:3])
        else:
            x, y, name = value.split(',', 2)
            pictures[now][1].append((big, float(x), float(y), wrap[big], color, name.strip().upper()))
            wrap[big], color = 0.0, 'ffffffff'
    return {number: picture for number, picture in pictures.items() if picture[1]}


class Picture:
    """What the program has drawn for one loading picture."""

    def __init__(self, output, texts, caps):
        self.texts, self.caps = texts, caps
        self.lines, self.quads, self.pages, self.frames = [], [], [], []
        for row in output.splitlines():
            kind, *values = row.split('\t')
            if kind == 'F':
                self.frames.append(int(values[0]))
            elif kind == 'L':
                self.lines.append((*map(int, values[:5]), values[5], values[6]))
            elif kind == 'P':
                self.pages.append((tuple(map(float, values[:9])), bytes.fromhex(values[9])))
            else:
                self.quads.append((len(self.pages) - 1, tuple(map(float, values[:8])), values[8]))

    def ink(self):
        """Box of the pixels of each text and cap, with its shadow: {text or ('cap', n): [left, top, right, bottom]}."""
        boxes, letters = {}, {}
        for page, (x0, y0, x1, y1, u0, v0, u1, v1), color in self.quads:
            shadow = color == 'c0000000'
            line = max((line for line in self.lines
                        if line[2] - line[3] == y0 - shadow and line[1] - 1 <= x0 - shadow), key=lambda line: line[1])
            owner = line[0]
            if owner < 0:
                owner = next(('cap', index) for index, (left, top, right, bottom, _) in enumerate(self.caps)
                             if left <= line[1] < right and top <= line[2] < bottom)
            width, cover = int(self.pages[page][0][0]), self.pages[page][1]
            for row in range(int(y1 - y0)):
                at = (int(v0) + row) * width + int(u0)
                for column in range(int(x1 - x0)):
                    if cover[at + column] > 24:
                        x, y = int(x0) + column, int(y0) + row
                        box = boxes.setdefault(owner, [x, y, x, y])
                        boxes[owner] = [min(box[0], x), min(box[1], y), max(box[2], x), max(box[3], y)]
                        if not shadow:
                            letters.setdefault((x, y), set()).add(owner)
        self.shared = [place for place, owners in letters.items() if len(owners) > 1]
        return boxes


class LoadingScreenTests(unittest.TestCase):
    def constructed(self, change=lambda text: text):
        source = (ROOT / 'staging/commando/loadingscreen.cpp').read_text(encoding='latin-1')
        start = source.index('LoadingScreenClass::LoadingScreenClass()')
        program = SCREEN.replace('@CONSTRUCTOR@', change(source[start:source.index('\n}\n', start) + 3]))
        with tempfile.TemporaryDirectory() as folder:
            binary = Path(folder) / 'screen'
            subprocess.run(['g++', '-std=gnu++17', '-fshort-wchar', '-fsanitize=address,undefined', '-x', 'c++', '-', '-o', str(binary)],
                           input=program, text=True, check=True, capture_output=True)
            return subprocess.run([str(binary)], check=True, capture_output=True, text=True).stdout.splitlines()

    def test_the_resolution_is_put_back(self):
        # Two texts, drawn at the size of the display, and no difference afterwards.
        self.assertEqual(self.constructed(), ['2 960 0'] * 3)
        for old, new in (('Render2DClass::Set_Screen_Resolution( logical_screen );', ''),
                         ('const RectClass logical_screen', 'const RectClass &logical_screen')):
            wrong = self.constructed(lambda text: text.replace(old, new))
            self.assertEqual(wrong, ['2 960 320', '2 960 160', '2 960 0'], old)


class RetailPicture:
    """Colors of a loading picture at pixels of the display, from its four textures."""

    def __init__(self, archive, name):
        self.parts = [archive.read_binary(f'loadscreen_{name}_{part}.dds') for part in range(1, 5)]
        for part in self.parts:
            assert struct.unpack('<2I', part[12:20]) == (512, 512) and part[84:88] == b'DXT1'

    def at(self, x, y):
        part = (x >= 480) + 2 * (y >= 272)
        left, right = ((1.85, 480.0), (480.0, 958.15))[x >= 480]
        top, bottom = ((-6.91, 272.0), (272.0, 550.91))[y >= 272]
        u = min(511, max(0, int((0.0005 + (x + 0.5 - left) / (right - left) * 0.999) * 512)))
        v = min(511, max(0, int((0.0005 + (y + 0.5 - top) / (bottom - top) * 0.999) * 512)))
        block = 128 + (v // 4 * 128 + u // 4) * 8
        first, second, bits = struct.unpack('<HHI', self.parts[part][block:block + 8])
        colors = [((c >> 11) * 255 / 31, (c >> 5 & 63) * 255 / 63, (c & 31) * 255 / 31) for c in (first, second)]
        index = bits >> 2 * (v % 4 * 4 + u % 4) & 3
        if index < 2:
            return colors[index]
        near, far = colors if index == 2 else colors[::-1]
        if first > second:
            return tuple((2 * a + b) / 3 for a, b in zip(near, far))
        return tuple((a + b) / 2 for a, b in zip(near, far)) if index == 2 else (0, 0, 0)


class LoadingTextTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        roots = [os.environ.get('FREETYPE_DIR'), '/usr', '/usr/local', '/opt/homebrew']
        root = next((Path(r) for r in roots if r and (Path(r) / 'include/freetype2').is_dir()), None)
        if root is None:
            raise unittest.SkipTest('FreeType development headers are not installed')
        if not FONT.is_file() or not (RETAIL / 'always.dat').is_file():
            raise unittest.SkipTest('no retail data')
        folder = tempfile.TemporaryDirectory()
        cls.addClassCleanup(folder.cleanup)
        place = Path(folder.name)
        source = (PLATFORM / 'renegade_vita_loading_frames.h').read_text()
        kinds = {'LOADING_SUMMARY': SUMMARY, 'LOADING_HINT': HINT, 'LOADING_LABEL': LABEL}
        cls.frames = [(model, kinds[kind], *map(int, box.split(','))) for model, kind, box in
                      re.findall(r'\{ "(\w+)", (\w+), ([\d, ]+) \}', source)]
        cls.caps = [(model, *map(int, box.split(',')), button) for model, box, button in re.findall(
            r'\{ "(\w+)", ([\d, ]+), "([^"]+)" \}', (PLATFORM / 'renegade_vita_loading_caps.h').read_text())]
        cls.pictures = campaign_pictures()
        assert len(cls.pictures) >= 14

        (place / 'text').mkdir()
        cls.text_program = wording.build(place / 'text', TEXTS)
        cls.words = {}
        for device in ('vita', 'pstv'):
            cls.words[device, 'default'] = cls.wording(device)
        labels = cls.words['vita', 'default']['label']
        longest = max(labels, key=lambda key: len(labels[key]))
        cls.longest = labels[longest]
        for device in ('vita', 'pstv'):
            cls.words[device, 'longest'] = cls.wording(device, longest)
        # Four long names in a row, no two neighbours with a word in common.
        by_length = sorted(labels, key=lambda key: -len(labels[key]))
        pad = [key for key in by_length if labels[key].startswith('SELECT+D-pad ')][:2]
        other = [key for key in by_length if labels[key].startswith('SELECT+') and ' ' not in labels[key]][:2]
        cls.different = [labels[key] for pair in zip(pad, other) for key in pair]
        for device in ('vita', 'pstv'):
            cls.words[device, 'different'] = cls.wording(device, ','.join(str(key) for pair in zip(pad, other) for key in pair))

        for name, text in STAND_INS.items():
            (place / name).write_text(text)
        (place / 'drawing.cpp').write_text(DRAWING)
        cls.drawing_program = place / 'drawing'
        subprocess.run(['g++', '-std=gnu++17', '-g', '-O1', '-fshort-wchar', '-Wall', '-Wextra', '-Werror', '-Wno-psabi',
                        '-fsanitize=address,undefined', f'-I{place}', f'-I{PLATFORM}', f'-I{RENDERER}',
                        f'-I{root}/include/freetype2', str(place / 'drawing.cpp'),
                        str(RENDERER / 'renegade_freetype_font_provider.cpp'), f'-L{root}/lib', f'-Wl,-rpath,{root}/lib',
                        '-lfreetype', '-o', str(cls.drawing_program)], check=True)
        provider = (RENDERER / 'renegade_freetype_font_provider.cpp').read_text()
        forgets = '\tfont->selected_point_size = 0;\n\tfont->glyph_valid = false;\n\treturn FT_Set_Pixel_Sizes('
        assert provider.count(forgets) == 1
        (place / 'letters.cpp').write_text(LETTERS)
        (place / 'as_is.cpp').write_text(provider)
        (place / 'keeps_size.cpp').write_text(provider.replace(forgets, '\treturn FT_Set_Pixel_Sizes('))
        cls.letters = {}
        for name in ('as_is', 'keeps_size'):
            program = place / name
            subprocess.run(['g++', '-std=gnu++17', '-fshort-wchar', '-fsanitize=address,undefined', f'-I{place}', f'-I{RENDERER}',
                            f'-I{root}/include/freetype2', str(place / 'letters.cpp'), f'{program}.cpp', f'-L{root}/lib',
                            f'-Wl,-rpath,{root}/lib', '-lfreetype', '-o', str(program)], check=True)
            cls.letters[name] = [subprocess.run([str(program), str(FONT), *line], check=True, capture_output=True, text=True).stdout
                                 for line in ((), ('line',))]

        cls.drawn = {}
        for number in cls.pictures:
            for device, buttons in cls.words:
                cls.drawn[number, device, buttons] = cls.draw(number, device, buttons)

    @classmethod
    def wording(cls, device, key=None):
        environment = {**os.environ, 'ASAN_OPTIONS': 'detect_leaks=0'}
        for name, value in (('PSTV', '1' if device == 'pstv' else None), ('ALL_ON', None if key is None else str(key))):
            environment.pop(name, None)
            if value is not None:
                environment[name] = value
        output = subprocess.run([str(cls.text_program)], env=environment, check=True, capture_output=True, text=True).stdout
        found = {'text': {}, 'cap': {}, 'label': {}}
        for row in output.splitlines():
            kind, number, text = row.split('\t', 2)
            found[kind][int(number)] = text
        return found

    @classmethod
    def draw(cls, number, device, buttons):
        words = cls.words[device, buttons]
        by_name = {name.upper(): (identity, text) for identity, (name, text) in
                   wording.DeviceTextTests.database().items()}
        model, entries = cls.pictures[number]
        rows, texts = ['M ' + model], []
        caps = [(*cap[1:5], words['cap'][index]) for index, cap in enumerate(cls.caps) if cap[0] == model]
        rows += ['C %d %d %d %d %s' % cap for cap in caps]
        for big, x, y, wrap, color, name in entries:
            identity, retail = by_name[name]
            text = words['text'].get(identity, retail).replace('\n', r'\n').encode('latin-1', 'backslashreplace').decode('latin-1')
            texts.append(text)
            rows.append(f'T {big:d} {x} {y} {wrap} {color} {text}')
        output = subprocess.run([str(cls.drawing_program), str(FONT)], input='\n'.join(rows) + '\n', check=True,
                                capture_output=True, encoding='latin-1').stdout
        picture = Picture(output, texts, caps)
        picture.boxes = picture.ink()
        picture.model = model
        picture.entries = entries
        return picture

    def test_every_text_is_drawn_whole(self):
        for key, picture in self.drawn.items():
            self.assertEqual(len(picture.frames), len(picture.texts))
            for index, text in enumerate(picture.texts):
                rows = [line[6] for line in picture.lines if line[0] == index]
                self.assertEqual(re.sub(r'\s', '', ''.join(rows)), re.sub(r'\s|\\n', '', text), (key, text))
                words = set(re.split(r'\s|\\n', text)) - {''}
                for word in ' '.join(rows).split():     # broken between words, or after a slash
                    self.assertTrue(any(whole.startswith(word, start) and (word.endswith('/') or start + len(word) == len(whole))
                                        for whole in words for start in [0, *(slash.end() for slash in re.finditer('/', whole))]),
                                    (key, word))
            names = [line[6] for line in picture.lines if line[0] < 0]
            self.assertEqual(re.sub(' ', '', ''.join(names)), re.sub(' ', '', ''.join(cap[4] for cap in picture.caps)), key)

    def test_four_long_names_are_among_the_texts(self):
        self.assertEqual(len(set(self.different)), 4, self.different)
        self.assertTrue(any('/'.join(self.different) in text for text in self.words['vita', 'different']['text'].values()),
                        self.different)

    def test_a_text_that_fits_nowhere_is_cut_and_the_others_stay(self):
        def hints(number):
            return sum(frame >= 0 and self.frames[frame][1] == HINT for frame in self.drawn[number, 'vita', 'default'].frames)
        number = max(self.pictures, key=hints)
        self.assertGreater(hints(number), 2)
        identities = {name.upper(): identity for identity, (name, text) in wording.DeviceTextTests.database().items()}
        words = self.words['vita', 'default']
        self.addCleanup(self.words.pop, ('vita', 'cut'), None)
        for entry in self.pictures[number][1]:
            self.words['vita', 'cut'] = {**words, 'text': {**words['text'], identities[entry[5]]: 'Far too many words ' * 60}}
            picture = self.draw(number, 'vita', 'cut')
            for index, text in enumerate(picture.texts):
                rows = re.sub(r'\s', '', ''.join(line[6] for line in picture.lines if line[0] == index))
                whole = re.sub(r'\s|\\n', '', text)
                if text.startswith('Far too many'):
                    self.assertTrue(len(rows) > 10 and whole.startswith(rows), (entry, rows))
                else:
                    self.assertEqual(rows, whole, entry)

    def test_texts_stand_inside_their_frames(self):
        for key, picture in self.drawn.items():
            for index, text in enumerate(picture.texts):
                if not text.strip():
                    continue
                self.assertGreaterEqual(picture.frames[index], 0, (key, text))
                model, kind, left, top, right, bottom = self.frames[picture.frames[index]]
                self.assertEqual(model, picture.model)
                x0, y0, x1, y1 = picture.boxes[index]
                side, high = {SUMMARY: (12, 7), HINT: (5, 1), LABEL: (0, 0)}[kind]
                where = (key, text, picture.boxes[index], (left, top, right, bottom))
                self.assertTrue(left + min(side, 5) <= x0 and x1 <= right - side, where)
                # The shadow of a letter below the line may take the last row.
                self.assertTrue(top + high <= y0 and y1 <= bottom - high + 1 and y1 <= bottom, where)

    def test_no_text_is_on_another_or_on_a_cap(self):
        for key, picture in self.drawn.items():
            self.assertEqual(picture.shared, [], key)
            texts = {owner: box for owner, box in picture.boxes.items() if not isinstance(owner, tuple)}
            for index, (left, top, right, bottom, name) in enumerate(picture.caps):
                x0, y0, x1, y1 = picture.boxes['cap', index]
                self.assertTrue(left + 3 <= x0 and x1 <= right - 5 and top + 3 <= y0 and y1 <= bottom - 6,
                                (key, name, picture.boxes['cap', index]))
                for owner, (x0, y0, x1, y1) in texts.items():
                    self.assertTrue(x1 < left or x0 >= right or y1 < top or y0 >= bottom, (key, name, picture.texts[owner]))

    def test_one_texel_is_one_pixel(self):
        for key, picture in self.drawn.items():
            self.assertLessEqual(len(picture.pages), 4, key)
            for (width, height, mips, small, large, *area), _ in picture.pages:
                self.assertEqual((width, mips, small, large, area), (PAGE, 1, 0, 0, [0, 0, WIDTH, HEIGHT]), key)
                self.assertIn(height, (32, 64, 128, 256))
            used = {}
            for page, (x0, y0, x1, y1, u0, v0, u1, v1), color in picture.quads:
                self.assertTrue(all(value == int(value) for value in (x0, y0, x1, y1, u0, v0, u1, v1)), key)
                self.assertEqual((x1 - x0, y1 - y0), (u1 - u0, v1 - v0), key)
                self.assertTrue(0 <= u0 < u1 <= PAGE and 0 <= v0 < v1 <= picture.pages[page][0][1], key)
                if color != 'c0000000':
                    used.setdefault(page, []).append((u0, v0, u1, v1))
            for areas in used.values():
                for index, a in enumerate(areas):
                    for b in areas[:index]:
                        self.assertTrue(a[2] <= b[0] or b[2] <= a[0] or a[3] <= b[1] or b[3] <= a[1], (key, a, b))

    def test_a_line_leaves_the_next_ordinary_letter_alone(self):
        without, after_a_line = self.letters['as_is']
        self.assertRegex(without, r'^1(?=.*[1-9a-f])')
        self.assertEqual(after_a_line, without)
        # A font that keeps the size of the line spoils the letters after it.
        without, after_a_line = self.letters['keeps_size']
        self.assertNotEqual(after_a_line, without)

    def test_sizes(self):
        for key, picture in self.drawn.items():
            sizes = {}
            for text, _, _, size, weight, color, _ in picture.lines:
                if text < 0:
                    continue
                big, _, _, wrap, given, _ = picture.entries[text]
                self.assertEqual(color, given, key)
                sizes.setdefault((self.frames[picture.frames[text]][1], 'title' if big else 'text' if wrap else 'heading'),
                                 set()).add((size, weight))
            for (kind, part), found in sizes.items():
                if (kind, part) != (SUMMARY, 'heading'):    # the hint at the bottom is no heading
                    self.assertEqual(len(found), 1, (key, kind, part))
            self.assertEqual(len({size for size, _ in sizes[SUMMARY, 'heading']}), 1, key)
            body = max(sizes[SUMMARY, 'text'])[0]
            self.assertGreaterEqual(max(sizes[SUMMARY, 'title'])[0], body + 8, key)
            hint, heading = max(sizes[HINT, 'text']), max(sizes[HINT, 'heading'])
            # 13 and 14 have capitals of the same height, so a long heading may have 13 above a hint of 14.
            self.assertTrue(heading[0] >= min(hint[0], 13) and heading[1] > hint[1], key)
            if key[2] == 'default':
                self.assertEqual(hint[0], 14, key)
                self.assertGreaterEqual(body, 13, key)
            self.assertGreaterEqual(hint[0], 9, (key, self.longest))

    def test_frames_are_the_ones_of_the_pictures(self):
        archive = MixArchive(RETAIL / 'always.dat')
        names = {'IF_LVL00LOAD': 'lvl0', 'IF_LVL90LOAD': 'lvl00', 'IF_LVL94LOAD': 'cnc'}
        models = {frame[0] for frame in self.frames}
        self.assertEqual(models, {model for model, _ in self.pictures.values()})

        def bright(pixel, kind):
            red, green, _ = pixel
            return green > 125 and red < 90 if kind == SUMMARY else red > 185 if kind == HINT else green > 140 and red < 120

        for model in sorted(models):
            picture = RetailPicture(archive, names.get(model, model[3:8].lower()))
            for frame, kind, left, top, right, bottom in (f for f in self.frames if f[0] == model):
                where = (model, kind, left, top)
                columns = [left + (right - left) * step // 16 for step in (range(16) if kind == LABEL else range(6, 15))]
                def line(rows):
                    return max(sum(bright(picture.at(x, y), kind) for x in columns) for y in rows)
                if kind == LABEL:
                    self.assertGreaterEqual(line(range(bottom + 1, bottom + 4)), 3, where)
                    continue
                self.assertGreaterEqual(line(range(top - 4, top)), 7, where)
                self.assertGreaterEqual(line(range(bottom + 1, bottom + 5)), 7, where)
                if kind == SUMMARY:     # the lights at the right side
                    lights = [max(picture.at(x, y)[1] for y in range(35, 125, 2)) for x in range(right - 40, right + 36)]
                    self.assertLess(max(lights[:32]), 200, where)
                    self.assertGreater(max(lights[41:]), 240, where)
                if kind == HINT:
                    self.assertLessEqual(max(line([y]) for y in range(top + 1, bottom)), 3, where)
                    rows = [top + 8 + 3 * step for step in range(9)]
                    edge = max(sum(bright(picture.at(x, y), kind) for y in rows) for x in range(right + 1, right + 6))
                    self.assertGreaterEqual(edge, 7, where)


if __name__ == '__main__':
    unittest.main()

# Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
# GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
