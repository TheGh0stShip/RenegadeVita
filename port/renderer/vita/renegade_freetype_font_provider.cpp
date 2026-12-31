#include "renegade_freetype_font_provider.h"
#include "renegade_gdi_font_cell.h"

#include "ffactory.h"
#include "wwfile.h"

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_ADVANCES_H
#include FT_OUTLINE_H
#include FT_SYNTHESIS_H
#include FT_TRUETYPE_TABLES_H

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {

struct FontFace {
	char family[64];
	const char *source = nullptr;
	std::vector<unsigned char> data;
	FT_Face face = nullptr;
	std::vector<unsigned char> vdmx;
	GdiFontCell cell = {};
	int selected_point_size = 0;
	uint16_t loaded_character = 0;
	bool loaded_bold = false;
	bool glyph_valid = false;
};

struct FontCandidateList {
	const char *files[9];
	size_t count;
};

FT_Library g_library = nullptr;
std::vector<FontFace> g_faces;
// Canonical keys whose every candidate failed; avoids re-probing the file
// factory on each measure/rasterize call when an optional font is absent.
std::vector<const char *> g_missing_faces;
constexpr FT_Int32 kVitaFontGlyphLoadFlags =
	FT_LOAD_NO_HINTING | FT_LOAD_NO_AUTOHINT;

bool Equal_No_Case(const char *left, const char *right)
{
	if (left == nullptr || right == nullptr) return false;
	for (; *left != '\0' && *right != '\0'; ++left, ++right) {
		if (std::tolower(static_cast<unsigned char>(*left)) !=
			std::tolower(static_cast<unsigned char>(*right))) return false;
	}
	return *left == *right;
}

FontCandidateList Retail_Font_Files(const char *family)
{
	FontCandidateList result = {};
	if (Equal_No_Case(family, "Regatta Condensed LET") ||
		Equal_No_Case(family, "Regatta Condensed") ||
		Equal_No_Case(family, "Regatta") ||
		Equal_No_Case(family, "54251___")) {
		const char *files[] = {
#if !defined(RENEGADE_EXTERNAL_FONTS_ONLY)
			"app0:/fonts/54251___.TTF",
#endif
			"54251___.TTF",
			"Data\\54251___.TTF",
			"DATA\\54251___.TTF",
			"Fonts\\54251___.TTF",
			"FONTS\\54251___.TTF"
		};
		result.count = sizeof(files) / sizeof(files[0]);
		for (size_t index = 0; index < result.count; ++index) {
			result.files[index] = files[index];
		}
		return result;
	}
	if (Equal_No_Case(family, "Arial MT") ||
		Equal_No_Case(family, "Arial") ||
		Equal_No_Case(family, "ArialMT") ||
		Equal_No_Case(family, "ARI_____")) {
		const char *files[] = {
#if !defined(RENEGADE_EXTERNAL_FONTS_ONLY)
			"app0:/fonts/ARI_____.TTF",
#endif
			"ARI_____.TTF",
			"Data\\ARI_____.TTF",
			"DATA\\ARI_____.TTF",
			"Fonts\\ARI_____.TTF",
			"FONTS\\ARI_____.TTF",
			"ARIAL.TTF",
			// User-supplied font fallback: never require editing retail archives
			// or distributing proprietary font bytes in the application.
			"user\\fonts\\ARI_____.TTF",
			"user\\fonts\\arial.ttf"
		};
		result.count = sizeof(files) / sizeof(files[0]);
		for (size_t index = 0; index < result.count; ++index) {
			result.files[index] = files[index];
		}
		return result;
	}
	return result;
}

bool Read_Retail_Font(const char *filename, std::vector<unsigned char> *data)
{
	if (filename == nullptr || data == nullptr) return false;
#if !defined(RENEGADE_EXTERNAL_FONTS_ONLY)
	// These names come only from Retail_Font_Files. app0 is read-only and
	// outside the game's retail and user namespaces. Keep the face in memory
	// like the FileFactory path so no handle survives a suspend or reload.
	constexpr char prefix[] = "app0:/fonts/";
	if (std::strncmp(filename, prefix, sizeof(prefix) - 1) == 0) {
		std::FILE *stream = std::fopen(filename, "rb");
		if (stream == nullptr) return false;
		const long size = std::fseek(stream, 0, SEEK_END) == 0 ? std::ftell(stream) : -1L;
		bool read = false;
		if (size > 0 && size <= 16 * 1024 * 1024 && std::fseek(stream, 0, SEEK_SET) == 0) {
			data->resize(static_cast<size_t>(size));
			read = std::fread(data->data(), 1, data->size(), stream) == data->size();
		}
		std::fclose(stream);
		if (!read) data->clear();
		return read;
	}
#endif
	if (_TheFileFactory == nullptr) return false;
	FileClass *file = _TheFileFactory->Get_File(filename);
	if (file == nullptr) return false;
	bool read = false;
	if (file->Open(FileClass::READ)) {
		const int size = file->Size();
		if (size > 0 && size <= 16 * 1024 * 1024) {
			data->resize(static_cast<size_t>(size));
			read = file->Read(data->data(), size) == size;
		}
		file->Close();
	}
	_TheFileFactory->Return_File(file);
	if (!read) data->clear();
	return read;
}

FontFace *Find_Face(const char *family)
{
	const FontCandidateList candidates = Retail_Font_Files(family);
	if (candidates.count == 0U) return nullptr;
	// Supported aliases have identical ordered retail candidate lists. Key by
	// that canonical resource name, avoiding duplicate font bytes and FT faces.
	const char *face_key = candidates.files[0];
	for (FontFace &entry : g_faces) {
		if (Equal_No_Case(entry.family, face_key)) return &entry;
	}
	for (const char *missing : g_missing_faces) {
		if (Equal_No_Case(missing, face_key)) return nullptr;
	}
	if (g_library == nullptr && FT_Init_FreeType(&g_library) != 0) return nullptr;
	FontFace entry;
	bool loaded = false;
	for (size_t index = 0; index < candidates.count; ++index) {
		entry.data.clear();
		if (Read_Retail_Font(candidates.files[index], &entry.data) &&
			FT_New_Memory_Face(g_library, entry.data.data(),
				static_cast<FT_Long>(entry.data.size()), 0, &entry.face) == 0) {
			entry.source = candidates.files[index];
			loaded = true;
			break;
		}
		if (entry.face != nullptr) {
			FT_Done_Face(entry.face);
			entry.face = nullptr;
		}
	}
	if (!loaded) {
		g_missing_faces.push_back(face_key);
		return nullptr;
	}
	if (FT_Select_Charmap(entry.face, FT_ENCODING_UNICODE) != 0 &&
		entry.face->charmap == nullptr) {
		FT_Done_Face(entry.face);
		g_missing_faces.push_back(face_key);
		return nullptr;
	}
	FT_ULong vdmx_size = 0;
	const FT_ULong vdmx_tag = FT_MAKE_TAG('V', 'D', 'M', 'X');
	if (FT_Load_Sfnt_Table(entry.face, vdmx_tag, 0, nullptr, &vdmx_size) == 0 &&
		vdmx_size > 0 && vdmx_size <= entry.data.size()) {
		entry.vdmx.resize(vdmx_size);
		if (FT_Load_Sfnt_Table(entry.face, vdmx_tag, 0, entry.vdmx.data(), &vdmx_size) != 0) {
			entry.vdmx.clear();
		}
	}
	std::strncpy(entry.family, face_key, sizeof(entry.family) - 1);
	entry.family[sizeof(entry.family) - 1] = '\0';
	g_faces.push_back(std::move(entry));
	return &g_faces.back();
}

int Rounded_26_6(FT_Pos value)
{
	return static_cast<int>((value + 32) >> 6);
}

bool Select_Size(FontFace *font, int point_size)
{
	if (font == nullptr || font->face == nullptr || point_size <= 0) return false;
	if (font->selected_point_size == point_size) return true;
	font->selected_point_size = 0;
	font->glyph_valid = false;
	// Original GDI chose a 96-DPI logical font. Keep that point-to-pixel
	// contract, whole pixels included, independent of Vita's display density.
	const int pixels_per_em = Gdi_Font_Pixels_Per_Em(point_size);
	if (FT_Set_Pixel_Sizes(font->face, 0, static_cast<FT_UInt>(pixels_per_em)) != 0) return false;
	if (!Gdi_Read_VDMX(font->vdmx.data(), font->vdmx.size(), pixels_per_em, &font->cell)) {
		const TT_OS2 *os2 = static_cast<const TT_OS2 *>(
			FT_Get_Sfnt_Table(font->face, FT_SFNT_OS2));
		const unsigned units = font->face->units_per_EM;
		if (os2 != nullptr && os2->version != 0xFFFFU && units != 0U &&
			os2->usWinAscent + os2->usWinDescent != 0) {
			font->cell.ascent = Gdi_Scale_Metric(os2->usWinAscent, pixels_per_em, units);
			font->cell.descent = Gdi_Scale_Metric(os2->usWinDescent, pixels_per_em, units);
		} else {
			font->cell.ascent = Rounded_26_6(font->face->size->metrics.ascender);
			font->cell.descent = Rounded_26_6(-font->face->size->metrics.descender);
		}
	}
	font->selected_point_size = point_size;
	return true;
}

int Glyph_Cell_Width(FT_GlyphSlot glyph)
{
	if (glyph == nullptr) return 0;
	const int advance = Rounded_26_6(glyph->advance.x);
	const int bitmap_left = glyph->bitmap_left;
	const int bitmap_width = static_cast<int>(glyph->bitmap.width);
	const int bitmap_right = bitmap_left + bitmap_width;
	const int min_x = std::min(0, bitmap_left);
	const int max_x = std::max(advance, bitmap_right);
	return std::max(max_x - min_x, 0);
}

int Glyph_Bitmap_Target_Left(FT_GlyphSlot glyph)
{
	if (glyph == nullptr) return 0;
	return glyph->bitmap_left - std::min(0, glyph->bitmap_left);
}

bool Load_Glyph(FontFace *font, uint16_t character, bool bold)
{
	if (font == nullptr || font->face == nullptr) return false;
	if (font->glyph_valid && font->loaded_character == character &&
		font->loaded_bold == bold) return true;
	// Measure and rasterize can share the FT glyph slot. A different glyph,
	// size, style or failed load invalidates it; never embolden it twice.
	font->glyph_valid = false;
	if (FT_Load_Char(font->face, character, kVitaFontGlyphLoadFlags) != 0) return false;
	if (bold) FT_GlyphSlot_Embolden(font->face->glyph);
	if (FT_Render_Glyph(font->face->glyph, FT_RENDER_MODE_NORMAL) != 0) return false;
	font->loaded_character = character;
	font->loaded_bold = bold;
	font->glyph_valid = true;
	return true;
}

// The hints of the font put the strokes of a line on whole rows. FreeType
// leaves the widths alone while it does so.
constexpr FT_Int32 kVitaFontLineLoadFlags = FT_LOAD_NO_BITMAP | FT_LOAD_NO_AUTOHINT;

// Lines have a size in pixels. A glyph of a cell selects its own size again.
bool Select_Pixels(FontFace *font, int pixels)
{
	if (font == nullptr || font->face == nullptr || pixels <= 0) return false;
	font->selected_point_size = 0;
	font->glyph_valid = false;
	return FT_Set_Pixel_Sizes(font->face, 0, static_cast<FT_UInt>(pixels)) == 0;
}

// The way from a letter to the next in units of the font.
long Line_Step(FontFace *font, uint16_t character, uint16_t next)
{
	const FT_UInt glyph = FT_Get_Char_Index(font->face, character);
	FT_Fixed step = 0;
	if (FT_Get_Advance(font->face, glyph, FT_LOAD_NO_SCALE, &step) != 0) return 0;
	FT_Vector pair = {0, 0};
	if (character > ' ' && next > ' ' && FT_HAS_KERNING(font->face) &&
		FT_Get_Kerning(font->face, glyph, FT_Get_Char_Index(font->face, next),
			FT_KERNING_UNSCALED, &pair) == 0) step += pair.x;
	return static_cast<long>(step);
}

float Line_Width(FontFace *font, int pixels, int weight, const uint16_t *text, int length)
{
	long units = 0;
	for (int index = 0; index < length; ++index) {
		units += Line_Step(font, text[index], index + 1 < length ? text[index + 1] : 0);
	}
	return static_cast<float>(units) * pixels / font->face->units_per_EM + length * weight / 128.0f;
}

} // namespace

const char *RenegadeVita_Font_Source(const char *family)
{
	const FontCandidateList candidates = Retail_Font_Files(family);
	if (candidates.count) {
		for (const FontFace &face : g_faces)
			if (Equal_No_Case(face.family, candidates.files[0])) return face.source;
	}
	return "unloaded";
}

int RenegadeVita_Font_Height(const char *family, int point_size, bool)
{
	FontFace *font = Find_Face(family);
	if (!Select_Size(font, point_size)) return 0;
	return std::max(font->cell.ascent + font->cell.descent, 1);
}

bool RenegadeVita_Font_Measure_Glyph(const char *family, int point_size,
	bool bold, uint16_t character, int *width, int *height)
{
	if (width == nullptr || height == nullptr) return false;
	*width = 0;
	*height = 0;
	FontFace *font = Find_Face(family);
	if (!Select_Size(font, point_size) || !Load_Glyph(font, character, bold)) return false;
	*width = Glyph_Cell_Width(font->face->glyph);
	*height = std::max(font->cell.ascent + font->cell.descent, 1);
	return *height > 0;
}

bool RenegadeVita_Font_Rasterize_Glyph(const char *family, int point_size,
	bool bold, uint16_t character, uint16_t *pixels, int width, int height)
{
	if (pixels == nullptr || width < 0 || height <= 0) return false;
	FontFace *font = Find_Face(family);
	if (!Select_Size(font, point_size) || !Load_Glyph(font, character, bold)) return false;
	std::memset(pixels, 0, static_cast<size_t>(width) * static_cast<size_t>(height) * sizeof(*pixels));
	FT_GlyphSlot glyph = font->face->glyph;
	const FT_Bitmap &bitmap = glyph->bitmap;
	if (bitmap.width == 0U || bitmap.rows == 0U || bitmap.buffer == nullptr) {
		return true;
	}
	if (bitmap.pixel_mode != FT_PIXEL_MODE_GRAY) return false;
	const int baseline = font->cell.ascent;
	const int unclipped_top = baseline - glyph->bitmap_top;
	const int unclipped_left = Glyph_Bitmap_Target_Left(glyph);
	const int top = std::max(0, unclipped_top);
	const int left = std::max(0, unclipped_left);
	const unsigned int source_row_start = unclipped_top < 0 ?
		static_cast<unsigned int>(-unclipped_top) : 0U;
	const unsigned int source_column_start = unclipped_left < 0 ?
		static_cast<unsigned int>(-unclipped_left) : 0U;
	const int pitch = bitmap.pitch < 0 ? -bitmap.pitch : bitmap.pitch;
	if (pitch <= 0 && bitmap.rows > 0U) return false;
	for (unsigned int row = source_row_start;
		row < bitmap.rows && top + static_cast<int>(row - source_row_start) < height;
		++row) {
		const unsigned int physical_row =
			bitmap.pitch < 0 ? bitmap.rows - 1U - row : row;
		const unsigned char *source = bitmap.buffer +
			static_cast<size_t>(physical_row) * static_cast<size_t>(pitch);
		for (unsigned int column = source_column_start;
			column < bitmap.width &&
				left + static_cast<int>(column - source_column_start) < width;
			++column) {
			const uint16_t alpha = static_cast<uint16_t>(source[column] >> 4);
			const int target_y = top + static_cast<int>(row - source_row_start);
			const int target_x = left + static_cast<int>(column - source_column_start);
			pixels[target_y * width + target_x] =
				alpha == 0 ? 0 : static_cast<uint16_t>(0x0FFF | (alpha << 12));
		}
	}
	return true;
}

bool RenegadeVita_Font_Line_Rows(const char *family, int pixels, int *above, int *below)
{
	FontFace *font = Find_Face(family);
	if (above == nullptr || below == nullptr || !Select_Pixels(font, pixels)) return false;
	const FT_GlyphSlot glyph = font->face->glyph;
	if (FT_Load_Char(font->face, 'H', kVitaFontLineLoadFlags | FT_LOAD_RENDER) != 0) return false;
	*above = glyph->bitmap_top;
	if (FT_Load_Char(font->face, 'p', kVitaFontLineLoadFlags | FT_LOAD_RENDER) != 0) return false;
	*below = static_cast<int>(glyph->bitmap.rows) - glyph->bitmap_top;
	return true;
}

float RenegadeVita_Font_Line_Width(const char *family, int pixels, int weight,
	const uint16_t *text, int length)
{
	FontFace *font = Find_Face(family);
	if (font == nullptr || text == nullptr) return 0.0f;
	return Line_Width(font, pixels, weight, text, length);
}

bool RenegadeVita_Font_Draw_Line(const char *family, int pixels, int weight,
	const uint16_t *text, int length, float start, int baseline,
	unsigned char *cover, int width, int height)
{
	FontFace *font = Find_Face(family);
	if (text == nullptr || cover == nullptr || !Select_Pixels(font, pixels)) return false;
	bool drawn = true;
	long units = 0;	// up to the letter
	for (int index = 0; index < length; ++index) {
		const float at = start + static_cast<float>(units) * pixels / font->face->units_per_EM + index * weight / 128.0f;
		units += Line_Step(font, text[index], index + 1 < length ? text[index + 1] : 0);
		if (text[index] <= ' ') continue;
		if (FT_Load_Char(font->face, text[index], kVitaFontLineLoadFlags) != 0 ||
			font->face->glyph->format != FT_GLYPH_FORMAT_OUTLINE) {
			drawn = false;
			continue;
		}
		const int whole = static_cast<int>(std::floor(at));
		const FT_GlyphSlot glyph = font->face->glyph;
		if (weight > 0) FT_Outline_EmboldenXY(&glyph->outline, weight, 0);
		FT_Outline_Translate(&glyph->outline, static_cast<FT_Pos>((at - whole) * 64.0f) - weight / 4, 0);
		if (FT_Render_Glyph(glyph, FT_RENDER_MODE_NORMAL) != 0 ||
			glyph->bitmap.pixel_mode != FT_PIXEL_MODE_GRAY) {
			drawn = false;
			continue;
		}
		const FT_Bitmap &bitmap = glyph->bitmap;
		for (int row = 0; row < static_cast<int>(bitmap.rows); ++row) {
			const int y = baseline - glyph->bitmap_top + row;
			if (y < 0 || y >= height) continue;
			for (int column = 0; column < static_cast<int>(bitmap.width); ++column) {
				const int x = whole + glyph->bitmap_left + column;
				if (x < 0 || x >= width) continue;
				// Letters of a pair can overlap.
				unsigned char &pixel = cover[y * width + x];
				const int ink = bitmap.buffer[row * bitmap.pitch + column];
				pixel = static_cast<unsigned char>(pixel + ink - pixel * ink / 255);
			}
		}
	}
	return drawn;
}

void RenegadeVita_Font_Shutdown(void)
{
	for (FontFace &entry : g_faces) {
		if (entry.face != nullptr) FT_Done_Face(entry.face);
	}
	g_faces.clear();
	g_missing_faces.clear();
	if (g_library != nullptr) FT_Done_FreeType(g_library);
	g_library = nullptr;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
