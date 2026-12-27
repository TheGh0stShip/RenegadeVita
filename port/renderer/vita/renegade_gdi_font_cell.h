#ifndef RENEGADE_GDI_FONT_CELL_H
#define RENEGADE_GDI_FONT_CELL_H

#include <stddef.h>

// The character cell GDI gives a TrueType font. FontCharsClass takes its line
// height from TEXTMETRIC::tmHeight, and TextOut puts the baseline tmAscent
// below the top of the cell. GDI reads both from the font's VDMX table or, if
// that has no entry, from the OS/2 Windows metrics. The hhea metrics FreeType
// reports are different numbers and leave no room for some descenders.
struct GdiFontCell {
	int ascent;
	int descent;
};

// The positive pixels-per-em of CreateFont(-MulDiv(points, 96, 72)).
inline int Gdi_Font_Pixels_Per_Em(int point_size)
{
	return (point_size * 96 + 36) / 72;
}

inline int Gdi_Scale_Metric(unsigned metric, int pixels_per_em, unsigned units_per_em)
{
	return static_cast<int>((static_cast<unsigned long long>(metric) * pixels_per_em +
		units_per_em / 2U) / units_per_em);
}

// Finds the VDMX entry for a square-pixel device.
inline bool Gdi_Read_VDMX(const unsigned char *table, size_t size, int pixels_per_em,
	GdiFontCell *cell)
{
	const auto word = [table](size_t at) { return table[at] << 8 | table[at + 1]; };
	const auto signed_word = [&word](size_t at) { return static_cast<short>(word(at)); };
	if (table == NULL || size < 6U) return false;
	const size_t ratios = word(4);
	if (size < 6U + ratios * 6U) return false;
	for (size_t i = 0; i < ratios; ++i) {
		const unsigned char *ratio = table + 6U + i * 4U; // charset, x, y start, y end
		const bool any = ratio[1] == 0 && ratio[2] == 0 && ratio[3] == 0;
		if (!any && (ratio[1] == 0 || ratio[2] > ratio[1] || ratio[3] < ratio[1])) continue;
		const size_t group = word(6U + ratios * 4U + i * 2U);
		if (size < 4U || group > size - 4U) return false;
		const size_t records = word(group);
		if (records * 6U > size - group - 4U) return false;
		for (size_t record = 0; record < records; ++record) {
			const size_t at = group + 4U + record * 6U;
			if (word(at) != pixels_per_em) continue;
			cell->ascent = signed_word(at + 2U);
			cell->descent = -signed_word(at + 4U);
			return cell->ascent + cell->descent > 0;
		}
		return false;
	}
	return false;
}

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
