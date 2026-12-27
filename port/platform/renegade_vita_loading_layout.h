#ifndef RENEGADE_VITA_LOADING_LAYOUT_H
#define RENEGADE_VITA_LOADING_LAYOUT_H

#include "renegade_freetype_font_provider.h"
#include "renegade_vita_loading_frames.h"
#include "widestring.h"

#include <string.h>

// The original draws the texts of a loading picture for 640 x 480 and leaves
// it to the display to stretch them. Here they are set for the 960 x 544
// pixels of the display: each text goes into the frame that the picture has
// for it, lines are broken for the width of the frame, and the size is the
// largest one at which all texts of the same kind fit with a margin. Letters
// are never squeezed and words never cut. This is done once for a picture.
enum { RENEGADE_VITA_LOADING_WIDTH = 960, RENEGADE_VITA_LOADING_HEIGHT = 544 };

// A text as campaign.ini gives it, with its place in pixels of the display.
struct RenegadeVitaLoadingText {
	WideStringClass text;
	bool big;
	unsigned long color;
	float x, y, wrap;	// a wrap of 0 is one line
	int frame;		// in Renegade_Vita_Loading_Frames, or -1
};

// A line as it is drawn. The baseline is the first row below the letters.
struct RenegadeVitaLoadingLine {
	int text;		// of the layout, or -1 for the name on a pad cap
	const WCHAR *letters;
	int length;
	int x, baseline;
	int size, weight;	// pixels, and 1/64 pixel that the strokes gain
	bool shadow;
	unsigned long color;
};

class RenegadeVitaLoadingLayout
{
public:
	enum {
		MAXIMUM = 48, MAXIMUM_LINES = 128, MAXIMUM_ROWS = 8,
		BODY_WEIGHT = 14, HEADING_WEIGHT = 32, TITLE_WEIGHT = 10,
		SMALLEST = 10
	};

	RenegadeVitaLoadingLayout() : Count(0), LineCount(0), CapCount(0) {}

	static const char *Font() { return "Arial MT"; }

	int Get_Count() const { return Count; }
	const RenegadeVitaLoadingText &Get(int index) const { return Texts[index]; }
	int Get_Line_Count() const { return LineCount; }
	const RenegadeVitaLoadingLine &Get_Line(int index) const { return Lines[index]; }

	// Position and wrap as campaign.ini gives them, for a screen of 640 x 480.
	void Add(bool big, const WCHAR *text, float x, float y, float wrap, unsigned long color)
	{
		if (Count == MAXIMUM || text == NULL) return;
		RenegadeVitaLoadingText &entry = Texts[Count++];
		Tidy(text, entry.text);
		entry.big = big;
		entry.color = color;
		entry.x = x * RENEGADE_VITA_LOADING_WIDTH / 640.0F;
		entry.y = y * RENEGADE_VITA_LOADING_HEIGHT / 480.0F;
		entry.wrap = wrap * RENEGADE_VITA_LOADING_WIDTH / 640.0F;
		entry.frame = -1;
	}

	// Finds the frames of the picture and sets all texts.
	void Settle(const char *model)
	{
		bool hints = false, labels = false;
		for (int index = 0; index < Count; ++index) {
			Texts[index].frame = Find_Frame(model, Texts[index]);
			if (Texts[index].frame < 0) continue;
			hints = hints || Frame(index).kind == LOADING_HINT;
			labels = labels || Frame(index).kind == LOADING_LABEL;
		}
		Set_Summary();
		if (hints) Set_Hints();
		if (labels) Set_Labels();
		for (int index = 0; index < Count; ++index) if (Texts[index].frame < 0) Set_Free(index);
	}

	// The name of a button in the middle of a key. A chord takes two lines.
	void Add_Cap(int left, int top, int right, int bottom, const WCHAR *name)
	{
		if (CapCount == MAXIMUM_CAPS) return;
		WideStringClass &text = Caps[CapCount++];
		text = name;
		const WCHAR *letters = text;
		const int length = Length(letters);
		Span rows[2] = { { 0, length }, { 0, 0 } };
		int count = 1, above = 0, below = 0;
		for (int size = 13; size >= 8; --size) {
			const float room = right - left - 8.0F;
			count = 1;
			rows[0].length = length;
			if (Width(size, CAP_WEIGHT, letters, length) > room) {
				// After a plus or at a space, where the longer half is shortest.
				float best = 0.0F;
				for (int at = 1; at < length; ++at) {
					if (letters[at - 1] != L'+' && letters[at] != L' ') continue;
					const int second = letters[at] == L' ' ? at + 1 : at;
					const float first = Width(size, CAP_WEIGHT, letters, at);
					const float other = Width(size, CAP_WEIGHT, letters + second, length - second);
					const float widest = first > other ? first : other;
					if (count == 2 && widest >= best) continue;
					best = widest;
					count = 2;
					rows[0].length = at;
					rows[1].first = second;
					rows[1].length = length - second;
				}
				if ((count == 1 || best > room) && size > 8) continue;
			}
			RenegadeVita_Font_Line_Rows(Font(), size, &above, &below);
			const int pitch = above + below + 2;
			// The key has a line of light at the top and a shadow at the bottom.
			const int middle = (top + bottom) / 2 - 1;
			const int baseline = middle + (above + 1) / 2 - (count - 1) * pitch / 2;
			for (int row = 0; row < count; ++row) {
				const float width = Width(size, CAP_WEIGHT, letters + rows[row].first, rows[row].length);
				Add_Line(-1, letters, rows[row], int((left + right - width) * 0.5F), baseline + row * pitch,
					size, CAP_WEIGHT, false, 0xFF18120E);
			}
			return;
		}
	}

private:
	enum { MAXIMUM_CAPS = 4, CAP_WEIGHT = 16 };
	struct Span { int first, length; };

	const RenegadeVitaLoadingFrame &Frame(int text) const { return Renegade_Vita_Loading_Frames[Texts[text].frame]; }

	static int Length(const WCHAR *text)
	{
		int length = 0;
		while (text[length] != 0) ++length;
		return length;
	}

	static float Width(int size, int weight, const WCHAR *text, int length)
	{
		static_assert(sizeof(WCHAR) == sizeof(uint16_t), "letters of 16 bits");
		return RenegadeVita_Font_Line_Width(Font(), size, weight, reinterpret_cast<const uint16_t *>(text), length);
	}

	// Single spaces, and no empty rows at the end.
	static void Tidy(const WCHAR *from, WideStringClass &text)
	{
		text = L"";
		bool space = false, letters = false;
		for (; *from != 0; ++from) {
			if (*from == L'\n') {
				const WCHAR *rest = from;
				while (*rest != 0 && *rest <= L' ') ++rest;
				if (*rest == 0) break;
				text += L'\n';
				space = letters = false;
			} else if (*from <= L' ') {
				space = letters;
			} else {
				if (space) text += L' ';
				text += *from;
				space = false;
				letters = true;
			}
		}
	}

	static int Find_Frame(const char *model, const RenegadeVitaLoadingText &text)
	{
		int nearest = -1;
		float best = 24.0F;
		for (unsigned index = 0; index < RENEGADE_VITA_LOADING_FRAME_COUNT; ++index) {
			const RenegadeVitaLoadingFrame &frame = Renegade_Vita_Loading_Frames[index];
			if (::stricmp(frame.model, model) != 0) continue;
			const float across = text.x < frame.left ? frame.left - text.x : text.x > frame.right ? text.x - frame.right : 0.0F;
			const float down = text.y < frame.top ? frame.top - text.y : text.y > frame.bottom ? text.y - frame.bottom : 0.0F;
			if (across + down >= best) continue;
			best = across + down;
			nearest = int(index);
		}
		return nearest;
	}

	// Breaks a text at spaces, and after a slash between names. Returns the
	// rows it takes, or 0 when a word is wider than the room or rows run out.
	static int Break_Greedy(const WCHAR *text, float room, int size, int weight, Span *rows, int maximum, float *widest, bool force = false)
	{
		int count = 0, first = 0;
		*widest = 0.0F;
		while (text[first] != 0) {
			if (count == maximum) return force ? count : 0;
			int end = first, next = first;
			float width = 0.0F;
			for (int at = first;; ++at) {
				const bool stop = text[at] == 0 || text[at] == L'\n' || text[at] == L' ';
				if (!stop && !(at > first && text[at - 1] == L'/')) continue;
				const float longer = Width(size, weight, text + first, at - first);
				if (longer > room) break;
				width = longer;
				end = at;
				next = at + (stop && text[at] != 0 ? 1 : 0);
				if (text[at] == 0 || text[at] == L'\n') break;
			}
			if (end == first) {
				if (text[first] != L'\n') {
					if (!force) return 0;
					// As many letters of the word as there is room for.
					for (end = first + 1; text[end] > L' ' && Width(size, weight, text + first, end + 1 - first) <= room;) ++end;
				}
				next = end > first ? end : first + 1;
			}
			rows[count].first = first;
			rows[count++].length = end - first;
			if (width > *widest) *widest = width;
			first = next;
		}
		return count;
	}

	// Leaves no short word alone in the last row when the rows above can give
	// it company.
	static int Break(const WCHAR *text, float room, int size, int weight, Span *rows, int maximum, bool force = false)
	{
		float widest = 0.0F;
		int count = Break_Greedy(text, room, size, weight, rows, maximum, &widest);
		if (count == 0 && force) return Break_Greedy(text, room, size, weight, rows, maximum, &widest, true);
		for (float narrow = widest - 1.0F; count > 1 && narrow > room * 0.6F; narrow -= 3.0F) {
			const Span &last = rows[count - 1];
			if (Width(size, weight, text + last.first, last.length) >= widest * 0.4F) break;
			Span closer[MAXIMUM_ROWS];
			const int other = Break_Greedy(text, narrow, size, weight, closer, maximum, &widest);
			if (other != count) break;
			for (int row = 0; row < count; ++row) rows[row] = closer[row];
		}
		return count;
	}

	void Add_Line(int text, const WCHAR *letters, const Span &row, int x, int baseline, int size, int weight,
		bool shadow, unsigned long color)
	{
		if (LineCount == MAXIMUM_LINES || row.length == 0) return;
		RenegadeVitaLoadingLine &line = Lines[LineCount++];
		line.text = text;
		line.letters = letters + row.first;
		line.length = row.length;
		line.x = x;
		line.baseline = baseline;
		line.size = size;
		line.weight = weight;
		line.shadow = shadow;
		line.color = color;
	}

	void Add_Rows(int index, const Span *rows, int count, int x, int baseline, int pitch, int size, int weight)
	{
		for (int row = 0; row < count; ++row)
			Add_Line(index, Texts[index].text, rows[row], x, baseline + row * pitch, size, weight, true, Texts[index].color);
	}

	// Beside the picture in the frame, where campaign.ini has it.
	int Left(int index) const
	{
		const int nearest = Frame(index).left + 7;
		return Texts[index].x > nearest ? int(Texts[index].x) : nearest;
	}

	// The green frame: title, mission, summary and, at the bottom, a hint.
	void Set_Summary()
	{
		int items[MAXIMUM];
		int count = 0;
		for (int index = 0; index < Count; ++index) {
			if (Texts[index].frame < 0 || Frame(index).kind != LOADING_SUMMARY || Texts[index].text.Get_Length() == 0) continue;
			int at = count++;
			for (; at > 0 && Texts[items[at - 1]].y > Texts[index].y; --at) items[at] = items[at - 1];
			items[at] = index;
		}
		if (count == 0) return;
		const RenegadeVitaLoadingFrame &frame = Frame(items[0]);
		// The lights at both sides shine a little into the frame.
		const int margin = 8, side = 18;
		for (int size = 18; size >= SMALLEST; --size) {
			int above, below, title_above = 0, title_below;
			const int title = 23 + (size - 12) / 2;
			if (!RenegadeVita_Font_Line_Rows(Font(), size, &above, &below) ||
				!RenegadeVita_Font_Line_Rows(Font(), title, &title_above, &title_below)) return;
			const int pitch = size + (size + 1) / 4;
			Span rows[MAXIMUM][MAXIMUM_ROWS];
			int row_count[MAXIMUM];
			bool fits = true;
			int height = 0;
			for (int item = 0; item < count; ++item) {
				const RenegadeVitaLoadingText &text = Texts[items[item]];
				const float room = frame.right - side + 1.0F - Left(items[item]);
				row_count[item] = Break(text.text, room, text.big ? title : size, Weight(item, count, text), rows[item],
					text.wrap > 0.0F ? int(MAXIMUM_ROWS) : 1, size == SMALLEST);
				fits = fits && row_count[item] != 0;
				height += (text.big ? title_above : above) + (row_count[item] - 1) * pitch;
			}
			const int room = frame.bottom - frame.top + 1 - 2 * margin - below;
			// Large letters only where the texts still stand well apart.
			const int apart = size > 14 ? 11 : 9;
			const int least = count > 1 ? apart * (count - 1) + (Has_Hint(items, count) ? below : 0) : 0;
			if ((!fits || height + least > room) && size > SMALLEST) continue;
			// What is left over goes between the texts first, then above the hint.
			int gap = count > 1 ? (room - height - least) / (count + 1) : 0;
			if (gap < 0) gap = 0;
			if (gap > 4) gap = 4;
			int baseline = frame.top + margin + (gap > 2 ? 2 : gap);
			for (int item = 0; item < count; ++item) {
				const RenegadeVitaLoadingText &text = Texts[items[item]];
				baseline += text.big ? title_above : above;
				if (item == count - 1 && Has_Hint(items, count)) {
					const int bottom = frame.bottom + 1 - margin - below;
					if (bottom > baseline) baseline = bottom;
				}
				Add_Rows(items[item], rows[item], row_count[item], Left(items[item]), baseline, pitch,
					text.big ? title : size, Weight(item, count, text));
				baseline += (row_count[item] - 1) * pitch + apart + gap;
			}
			return;
		}
	}

	// The last text is a hint of its own when the summary stands before it.
	bool Has_Hint(const int *items, int count) const
	{
		return count > 2 && Texts[items[count - 1]].wrap == 0.0F && Texts[items[count - 2]].wrap > 0.0F;
	}

	static int Weight(int item, int count, const RenegadeVitaLoadingText &text)
	{
		return text.big ? TITLE_WEIGHT : text.wrap == 0.0F && item + 1 < count ? HEADING_WEIGHT : BODY_WEIGHT;
	}

	// Breaks all headings or all texts of the red frames. Returns the most rows
	// that one of them takes, or 0 when one does not fit.
	int Break_Hints(bool body, int size, int most, Span (*rows)[MAXIMUM_ROWS], int *row_count) const
	{
		const int margin = 7;
		int highest = 1;
		for (int index = 0; index < Count; ++index) {
			const RenegadeVitaLoadingText &text = Texts[index];
			if (text.frame < 0 || Frame(index).kind != LOADING_HINT || (text.wrap > 0.0F) != body) continue;
			row_count[index] = Break(text.text, float(Frame(index).right - margin + 1 - Left(index)), size,
				body ? BODY_WEIGHT : HEADING_WEIGHT, rows[index], most, size == 8);
			if (row_count[index] == 0 && text.text.Get_Length() != 0) return 0;
			if (row_count[index] > highest) highest = row_count[index];
		}
		return highest;
	}

	// The red frames: a heading and two rows. All of a picture have the same
	// sizes. Only the longest names of buttons need small letters and a third row.
	void Set_Hints()
	{
		static const struct { short size, most; } steps[] = {
			{ 14, 2 }, { 13, 2 }, { 12, 2 }, { 11, 2 }, { 10, 3 }, { 9, 3 }, { 8, 3 }
		};
		Span rows[MAXIMUM][MAXIMUM_ROWS];
		int row_count[MAXIMUM] = {};
		int size = 0, highest = 0;
		for (unsigned step = 0; step < sizeof(steps) / sizeof(steps[0]) && highest == 0; ++step) {
			size = steps[step].size;
			highest = Break_Hints(true, size, steps[step].most, rows, row_count);
		}
		if (highest < 2) highest = 2;
		// 13 and 14 have capitals of the same height, 14 the wider letters.
		int heading = highest > 2 ? size : size == 14 ? 15 : size + 2;
		while (Break_Hints(false, heading, 1, rows, row_count) == 0 && heading > 8) --heading;
		int above, below, heading_above, heading_below;
		if (!RenegadeVita_Font_Line_Rows(Font(), size, &above, &below) ||
			!RenegadeVita_Font_Line_Rows(Font(), heading, &heading_above, &heading_below)) return;
		const int pitch = above + below + 1, gap = heading_above > above ? above + 3 : pitch;
		for (int index = 0; index < Count; ++index) {
			const RenegadeVitaLoadingText &text = Texts[index];
			if (text.frame < 0 || Frame(index).kind != LOADING_HINT) continue;
			const RenegadeVitaLoadingFrame &frame = Frame(index);
			// The heading stands at the same height whether one row follows or
			// two. Few letters go below the last row, so that one may be nearer.
			const int full = heading_above + gap + (highest - 1) * pitch + below;
			const int top = frame.top + (frame.bottom - frame.top + 2 - full) / 2 + heading_above;
			const bool body = text.wrap > 0.0F;
			Add_Rows(index, rows[index], row_count[index], Left(index), body ? top + gap : top, pitch,
				body ? size : heading, body ? BODY_WEIGHT : HEADING_WEIGHT);
		}
	}

	// Names of the parts of the display, each on its pointer line.
	void Set_Labels()
	{
		for (int size = 17; size >= SMALLEST; --size) {
			int above, below;
			if (!RenegadeVita_Font_Line_Rows(Font(), size, &above, &below)) return;
			bool fits = true;
			for (int index = 0; index < Count; ++index) {
				if (Texts[index].frame < 0 || Frame(index).kind != LOADING_LABEL) continue;
				fits = fits && Texts[index].x + Width(size, BODY_WEIGHT, Texts[index].text, Texts[index].text.Get_Length()) <
					Frame(index).right;
			}
			if (!fits && size > SMALLEST) continue;
			for (int index = 0; index < Count; ++index) {
				if (Texts[index].frame < 0 || Frame(index).kind != LOADING_LABEL) continue;
				const Span row = { 0, Texts[index].text.Get_Length() };
				Add_Rows(index, &row, 1, int(Texts[index].x), Frame(index).bottom - below, 0, size, BODY_WEIGHT);
			}
			return;
		}
	}

	// A picture without measured frames: at the place that campaign.ini names.
	void Set_Free(int index)
	{
		const RenegadeVitaLoadingText &text = Texts[index];
		const int size = text.big ? 24 : 14;
		int above, below;
		if (!RenegadeVita_Font_Line_Rows(Font(), size, &above, &below)) return;
		float room = RENEGADE_VITA_LOADING_WIDTH - 8.0F - text.x;
		if (text.wrap > 0.0F && text.wrap < room) room = text.wrap;
		Span rows[MAXIMUM_ROWS];
		const int count = Break(text.text, room, size, BODY_WEIGHT, rows, MAXIMUM_ROWS, true);
		Add_Rows(index, rows, count, int(text.x), int(text.y) + 3 + above, size + 3, size, BODY_WEIGHT);
	}

	RenegadeVitaLoadingText Texts[MAXIMUM];
	RenegadeVitaLoadingLine Lines[MAXIMUM_LINES];
	WideStringClass Caps[MAXIMUM_CAPS];
	int Count, LineCount, CapCount;
};

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
