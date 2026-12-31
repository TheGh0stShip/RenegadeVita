"""Glyph cells of the text provider match the ones GDI gave the original.

Runs the production provider on two small generated fonts. No retail font is
needed; the retail pair is checked as well when RENEGADE_RETAIL_ROOT has it.
"""
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RENDERER = ROOT / 'port/renderer/vita'
RETAIL = Path(os.environ.get('RENEGADE_RETAIL_ROOT', '/nonexistent'))
UNITS = 2048

FACTORY = '''
#pragma once
#include <cstdio>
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
	FileClass *Get_File(const char *name) {
		static FileClass file;
		file.name = strcmp(name, "54251___.TTF") ? strcmp(name, "ARI_____.TTF") ? "none" : small : large;
		return &file;
	}
	void Return_File(FileClass *) {}
	static const char *small, *large;
};
extern FileFactoryClass *_TheFileFactory;
'''

PROBE = r'''
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include "ffactory.h"
#include "renegade_freetype_font_provider.h"
#include "renegade_gdi_font_cell.h"
const char *FileFactoryClass::small, *FileFactoryClass::large;
static FileFactoryClass factory;
FileFactoryClass *_TheFileFactory = &factory;

// Rows with ink, counted from the top of the cell.
static void Rows(const char *family, int points, bool bold, unsigned short ch, int *first, int *last) {
	int width, height;
	assert(RenegadeVita_Font_Measure_Glyph(family, points, bold, ch, &width, &height));
	assert(height == RenegadeVita_Font_Height(family, points, bold));
	std::vector<unsigned short> pixels(width * height + 1, 0x1234);
	assert(RenegadeVita_Font_Rasterize_Glyph(family, points, bold, ch, pixels.data(), width, height));
	assert(pixels[width * height] == 0x1234);
	*first = -1;
	for (int i = 0; i < width * height; ++i) if (pixels[i]) {
		if (*first < 0) *first = i / width;
		*last = i / width;
	}
}

int main(int argc, char **argv) {
	const bool packaged = strcmp(argv[1], "package-only") == 0;
	if (packaged) _TheFileFactory = nullptr;
	FileFactoryClass::small = argv[1];
	FileFactoryClass::large = argv[2];
	const struct { const char *family; int points, height, ascent; } styles[] = {
		// Arial MT from VDMX, Regatta from the OS/2 Windows metrics.
		{"Arial MT", 8, 14, 11}, {"Arial MT", 9, 15, 12}, {"Arial MT", 10, 16, 13},
		{"Arial MT", 12, 18, 15}, {"Arial MT", 14, 22, 18}, {"Arial MT", 16, 24, 19},
		{"Regatta Condensed LET", 20, 31, 24}, {"Regatta Condensed LET", 32, 49, 38},
		{"Regatta Condensed LET", 52, 78, 61},
	};
	for (const auto &style : styles) {
		const int height = RenegadeVita_Font_Height(style.family, style.points, false);
		int first, last;
		Rows(style.family, style.points, false, '_', &first, &last);
		std::printf("%s %d height=%d bottom=%d\n", style.family, style.points, height, last);
		assert(height == style.height);
		if (argc > 3) continue;
		// '_' is a box from 431 units below the baseline to 100 above it. The
		// outermost row may be too faint for the 4-bit alpha.
		const int em = Gdi_Font_Pixels_Per_Em(style.points);
		const int below = (431 * em + 2047) / 2048;
		assert(last == style.ascent + below - 1 || last == style.ascent + below - 2);
		const int above = (100 * em + 2047) / 2048;
		assert(first == style.ascent - above || first == style.ascent - above + 1);
	}
	assert(!strcmp(RenegadeVita_Font_Source("Regatta"), packaged ? "app0:/fonts/54251___.TTF" : "54251___.TTF"));
	assert(!strcmp(RenegadeVita_Font_Source("Arial MT"), packaged ? "app0:/fonts/ARI_____.TTF" : "ARI_____.TTF"));
	RenegadeVita_Font_Shutdown();
	assert(!strcmp(RenegadeVita_Font_Source("Arial MT"), "unloaded"));

	// Damaged VDMX tables never read outside their bytes.
	const unsigned char table[] = {0,0, 0,1, 0,1, 1,1,1,1, 0,12, 0,1, 11,11, 0,11, 0,11, 0xff,0xfd};
	GdiFontCell cell = {};
	assert(Gdi_Read_VDMX(table, sizeof(table), 11, &cell) && cell.ascent == 11 && cell.descent == 3);
	assert(!Gdi_Read_VDMX(table, sizeof(table), 12, &cell));
	for (size_t size = 0; size < sizeof(table); ++size) {
		std::vector<unsigned char> part(table, table + size);
		assert(!Gdi_Read_VDMX(part.data(), size, 11, &cell));
	}
}
'''


def font(ascender, descender, gap, win_ascent, win_descent, vdmx):
    def glyph(bottom, top):
        points = ((100, bottom), (100, top), (900, top), (900, bottom))
        xs, ys, last = b'', b'', (0, 0)
        for x, y in points:
            xs += struct.pack('>h', x - last[0])
            ys += struct.pack('>h', y - last[1])
            last = (x, y)
        data = struct.pack('>hhhhhHH', 1, 100, bottom, 900, top, 3, 0) + b'\x01' * 4 + xs + ys
        return data + b'\0' * (-len(data) % 4)
    glyphs = [glyph(0, 1000), glyph(-431, 100)]
    loca = struct.pack('>3I', 0, len(glyphs[0]), len(glyphs[0]) + len(glyphs[1]))
    cmap = struct.pack('>HHHHI', 0, 1, 3, 1, 12) + struct.pack(
        '>HHHHHHH2HH2H2h2H', 4, 32, 0, 4, 4, 1, 0, ord('_'), 0xffff, 0,
        ord('_'), 0xffff, 1 - ord('_'), 1, 0, 0)
    tables = {
        b'OS/2': struct.pack('>HhHHH11h10s4I4sHHHhhhHH', 1, 900, 400, 5, 0, *[0] * 11, b'\0' * 10,
                             0, 0, 0, 0, b'TEST', 0, 95, 95, ascender, descender, gap,
                             win_ascent, win_descent) + b'\0' * 8,
        b'cmap': cmap,
        b'glyf': b''.join(glyphs),
        b'head': struct.pack('>IIIIHHQQhhhhHHhhh', 0x10000, 0, 0, 0x5F0F3CF5, 0, UNITS, 0, 0,
                             100, -431, 900, 1000, 0, 8, 2, 1, 0),
        b'hhea': struct.pack('>Ihhh12H', 0x10000, ascender, descender, gap, 1000, *[0] * 10, 2),
        b'hmtx': struct.pack('>HhHh', 1000, 100, 1000, 100),
        b'loca': loca,
        b'maxp': struct.pack('>IH13H', 0x10000, 2, 4, 1, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0),
    }
    if vdmx:
        rows = b''.join(struct.pack('>Hhh', em, top, bottom) for em, top, bottom in vdmx)
        tables[b'VDMX'] = struct.pack('>HHH4BH', 0, 1, 1, 1, 1, 1, 1, 12) + struct.pack(
            '>HBB', len(vdmx), vdmx[0][0], vdmx[-1][0]) + rows
    head, body = b'', b''
    start = 12 + 16 * len(tables)
    for name in sorted(tables):
        data = tables[name]
        head += struct.pack('>4sIII', name, 0, start + len(body), len(data))
        body += data + b'\0' * (-len(data) % 4)
    return struct.pack('>IHHHH', 0x10000, len(tables), 0, 0, 0) + head + body


class GdiFontCellTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        roots = [os.environ.get('FREETYPE_DIR'), '/usr', '/usr/local', '/opt/homebrew']
        root = next((Path(r) for r in roots if r and (Path(r) / 'include/freetype2').is_dir()), None)
        if root is None:
            raise unittest.SkipTest('FreeType development headers are not installed')
        cls.directory = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.directory.cleanup)
        cls.path = Path(cls.directory.name)
        (cls.path / 'ffactory.h').write_text('#include <cstring>\n' + FACTORY)
        (cls.path / 'wwfile.h').write_text('')
        (cls.path / 'probe.cpp').write_text(PROBE)
        cls.exe = cls.path / 'probe'
        subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-fsanitize=address,undefined',
                        f'-I{cls.path}', f'-I{RENDERER}', f'-I{root}/include/freetype2',
                        str(cls.path / 'probe.cpp'), str(RENDERER / 'renegade_freetype_font_provider.cpp'),
                        f'-L{root}/lib', f'-Wl,-rpath,{root}/lib', '-lfreetype', '-o', str(cls.exe)], check=True)

    def test_generated_fonts(self):
        small, large = self.path / 'small.ttf', self.path / 'large.ttf'
        small.write_bytes(font(1854, -434, 67, 1854, 434, [
            (11, 11, -3), (12, 12, -3), (13, 13, -3), (16, 15, -3), (19, 18, -4), (21, 19, -5)]))
        large.write_bytes(font(1448, -1024, 0, 1811, 519, None))
        subprocess.run([str(self.exe), str(small), str(large)], check=True)

    def test_package_without_loose_files_and_corrupt_fallback(self):
        # Simulate the app0 mount in a separate working directory. The first
        # pass has no FileFactory at all. The second forces both fallbacks.
        with tempfile.TemporaryDirectory() as directory:
            mount = Path(directory) / 'app0:' / 'fonts'
            mount.mkdir(parents=True)
            small, large = mount / 'ARI_____.TTF', mount / '54251___.TTF'
            small.write_bytes(font(1854, -434, 67, 1854, 434, [
                (11, 11, -3), (12, 12, -3), (13, 13, -3), (16, 15, -3), (19, 18, -4), (21, 19, -5)]))
            large.write_bytes(font(1448, -1024, 0, 1811, 519, None))
            subprocess.run([str(self.exe), 'package-only', 'none'], cwd=directory, check=True)
            first, second = Path(directory) / 'external-a', Path(directory) / 'external-r'
            small.rename(first)
            large.rename(second)
            small.write_bytes(b'not a font')
            large.write_bytes(b'')
            subprocess.run([str(self.exe), str(first), str(second)], cwd=directory, check=True)
            # A valid face without a character map still cannot render text.
            # Rename the synthetic cmap table, keeping the font container intact.
            small.write_bytes(first.read_bytes().replace(b'cmap', b'xxxx', 1))
            large.write_bytes(second.read_bytes().replace(b'cmap', b'xxxx', 1))
            subprocess.run([str(self.exe), str(first), str(second)], cwd=directory, check=True)
            if all((RETAIL / p.name).is_file() for p in (small, large)):
                for p in (small, large):
                    p.write_bytes((RETAIL / p.name).read_bytes())
                subprocess.run([str(self.exe), 'package-only', 'none', 'retail'], cwd=directory, check=True)

    def test_retail_fonts(self):
        fonts = [RETAIL / 'ARI_____.TTF', RETAIL / '54251___.TTF']
        if not all(path.is_file() for path in fonts):
            self.skipTest('no retail fonts')
        subprocess.run([str(self.exe), *map(str, fonts), 'retail'], check=True)


class SentencePageTests(unittest.TestCase):
    def test_message_window_rebuilds_across_inline_page_capacity(self):
        fixtures = ROOT / "tools/fixtures/sentence_pages"
        with tempfile.TemporaryDirectory() as directory:
            build = Path(directory)
            for path in ("ww3d2/render2dsentence.cpp", "ww3d2/render2dsentence.h",
                         "wwlib/vector.h", "wwmath/rect.h"):
                (build / Path(path).name).write_bytes((ROOT / "staging" / path).read_bytes())
            for name in ("always", "bittype", "dx8wrapper", "new", "refcount", "surfaceclass",
                         "texture", "vector2", "vector2i", "win", "wwmemlog", "wwprofile", "wwstring"):
                (build / (name + ".h")).write_text('#include "stubs.h"\n')
            exe = build / "pages"
            subprocess.run(["g++", "-std=c++17", "-g", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-DRENEGADE_VITA_PORT", f"-I{build}",
                            f"-I{fixtures}", f"-I{RENDERER}", str(fixtures / "pages.cpp"),
                            "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)


if __name__ == '__main__':
    unittest.main()
