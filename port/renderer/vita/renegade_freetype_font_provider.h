#pragma once

#include <stdint.h>

// Native replacement for the Win32 GDI rasterization hidden beneath the
// original FontCharsClass.  The caller retains FontCharsClass' original glyph
// cache, layout and alpha-4444 storage; this boundary only obtains glyph
// coverage from the packaged retail pair or the original FileFactory sources.
// Reports the selected face without opening a file or populating the cache.
const char *RenegadeVita_Font_Source(const char *family);
bool RenegadeVita_Font_Measure_Glyph(const char *family, int point_size,
	bool bold, uint16_t character, int *width, int *height);
bool RenegadeVita_Font_Rasterize_Glyph(const char *family, int point_size,
	bool bold, uint16_t character, uint16_t *pixels, int width, int height);
int RenegadeVita_Font_Height(const char *family, int point_size, bool bold);

// Whole lines of text, for texts that are drawn once and stand still. The size
// is in pixels of the display. Letters keep the widths of the font and their
// strokes lie on whole rows; weight adds to the strokes, in 1/64 pixel.
// These calls leave the glyphs of the functions above as they are.

// Rows of a capital above the baseline, and of a descender below it.
bool RenegadeVita_Font_Line_Rows(const char *family, int pixels, int *above, int *below);
float RenegadeVita_Font_Line_Width(const char *family, int pixels, int weight,
	const uint16_t *text, int length);
// Adds the coverage of a line to a picture of 8 bits a pixel. The line begins
// at start, and row number baseline is the first one below the letters.
bool RenegadeVita_Font_Draw_Line(const char *family, int pixels, int weight,
	const uint16_t *text, int length, float start, int baseline,
	unsigned char *cover, int width, int height);
void RenegadeVita_Font_Shutdown(void);
