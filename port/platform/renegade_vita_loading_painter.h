#ifndef RENEGADE_VITA_LOADING_PAINTER_H
#define RENEGADE_VITA_LOADING_PAINTER_H

#include "render2d.h"
#include "renegade_vita_loading_layout.h"
#include "surfaceclass.h"
#include "texture.h"

#include <string.h>

// Draws the lines of a loading picture once into pages, at the size at which
// they appear, and shows each page with one draw call: one texel is one pixel
// of the display, on whole pixels and without a filter. A shadow of one pixel
// to the right and below keeps the letters apart from the bright picture. The
// pages go with the loading picture.
class RenegadeVitaLoadingPainter
{
public:
	enum { PAGE_SIZE = 256, MAXIMUM_PAGES = 8 };

	RenegadeVitaLoadingPainter() : PageCount(0), Cover(NULL), RowTop(0), RowHeight(0), RowEnd(0), PieceCount(0) {}
	~RenegadeVitaLoadingPainter()
	{
		for (int page = 0; page < PageCount; ++page) delete Pages[page];
		delete [] Cover;
	}

	int Get_Page_Count() const { return PageCount; }

	void Draw(const RenegadeVitaLoadingLayout &layout)
	{
		for (int index = 0; index < layout.Get_Line_Count(); ++index) Draw_Line(layout.Get_Line(index));
		Finish_Page();
		delete [] Cover;
		Cover = NULL;
	}

	void Render()
	{
		for (int page = 0; page < PageCount; ++page) Pages[page]->Render();
	}

private:
	enum { MAXIMUM_PIECES = 128 };
	struct Piece { int x, y, u, v, width, height; bool shadow; unsigned long color; };

	RenegadeVitaLoadingPainter(const RenegadeVitaLoadingPainter &);
	RenegadeVitaLoadingPainter &operator=(const RenegadeVitaLoadingPainter &);

	// A line wider than a page is cut between two words.
	void Draw_Line(const RenegadeVitaLoadingLine &line)
	{
		const uint16_t *text = reinterpret_cast<const uint16_t *>(line.letters);
		const char *font = RenegadeVitaLoadingLayout::Font();
		// Room for the accents above a capital and for the longest descender.
		const int above = line.size, height = above + line.size / 4 + 2;
		int first = 0;
		while (first < line.length) {
			const float start = RenegadeVita_Font_Line_Width(font, line.size, line.weight, text, first);
			int end = line.length, width = 0;
			for (;; --end) {
				if (end < line.length && end > first + 1 && text[end] != ' ' && Has_Space(text, first, end)) continue;
				width = int(RenegadeVita_Font_Line_Width(font, line.size, line.weight, text + first, end - first)) + 5;
				if (width <= PAGE_SIZE || end == first + 1) break;
			}
			const int whole = int(start);
			int u, v;
			if (width <= PAGE_SIZE && Find_Room(width, height, &u, &v)) {
				RenegadeVita_Font_Draw_Line(font, line.size, line.weight, text + first, end - first,
					u + 1 + start - whole, v + above, Cover, PAGE_SIZE, PAGE_SIZE);
				Piece &piece = Pieces[PieceCount++];
				piece.x = line.x + whole - 1;
				piece.y = line.baseline - above;
				piece.u = u;
				piece.v = v;
				piece.width = width;
				piece.height = height;
				piece.shadow = line.shadow;
				piece.color = line.color;
			}
			first = end;
			while (first < line.length && text[first] == ' ') ++first;
		}
	}

	static bool Has_Space(const uint16_t *text, int first, int end)
	{
		for (; first < end; ++first) if (text[first] == ' ') return true;
		return false;
	}

	bool Find_Room(int width, int height, int *u, int *v)
	{
		if (Cover != NULL && RowEnd + width > PAGE_SIZE) {
			RowTop += RowHeight;
			RowEnd = RowHeight = 0;
		}
		if (Cover != NULL && (RowTop + height > PAGE_SIZE || PieceCount == MAXIMUM_PIECES)) Finish_Page();
		if (PieceCount == 0) {
			if (PageCount == MAXIMUM_PAGES) return false;
			if (Cover == NULL) Cover = new unsigned char [PAGE_SIZE * PAGE_SIZE];
			::memset(Cover, 0, PAGE_SIZE * PAGE_SIZE);
			RowTop = RowEnd = RowHeight = 0;
		}
		*u = RowEnd;
		*v = RowTop;
		RowEnd += width;
		if (height > RowHeight) RowHeight = height;
		return true;
	}

	void Finish_Page()
	{
		if (PieceCount == 0) return;
		int page_height = 32;
		while (page_height < RowTop + RowHeight) page_height *= 2;
		SurfaceClass *surface = new SurfaceClass(PAGE_SIZE, page_height, WW3D_FORMAT_A8R8G8B8);
		int pitch = 0;
		unsigned char *rows = static_cast<unsigned char *>(surface->Lock(&pitch));
		if (rows != NULL) {
			for (int y = 0; y < page_height; ++y) {
				uint32_t *pixels = reinterpret_cast<uint32_t *>(rows + y * pitch);
				for (int x = 0; x < PAGE_SIZE; ++x) pixels[x] = 0x00FFFFFFU | uint32_t(Cover[y * PAGE_SIZE + x]) << 24;
			}
			surface->Unlock();
		}
		TextureClass *texture = new TextureClass(surface, TextureClass::MIP_LEVELS_1);
		surface->Release_Ref();
		texture->Set_Min_Filter(TextureClass::FILTER_TYPE_NONE);
		texture->Set_Mag_Filter(TextureClass::FILTER_TYPE_NONE);
		Render2DClass *page = new Render2DClass(texture);
		texture->Release_Ref();
		page->Set_Coordinate_Range(RectClass(0, 0, RENEGADE_VITA_LOADING_WIDTH, RENEGADE_VITA_LOADING_HEIGHT));
		for (int layer = 0; layer < 2; ++layer) {
			for (int index = 0; index < PieceCount; ++index) {
				const Piece &piece = Pieces[index];
				const int below = layer == 0 ? 1 : 0;
				if (below != 0 && !piece.shadow) continue;
				const float across = 1.0F / PAGE_SIZE, down = 1.0F / page_height;
				page->Add_Quad(RectClass(piece.x + below, piece.y + below,
					piece.x + below + piece.width, piece.y + below + piece.height),
					RectClass(piece.u * across, piece.v * down,
						(piece.u + piece.width) * across, (piece.v + piece.height) * down),
					below != 0 ? 0xC0000000UL : piece.color);
			}
		}
		Pages[PageCount++] = page;
		PieceCount = 0;
	}

	Render2DClass *Pages[MAXIMUM_PAGES];
	int PageCount;
	unsigned char *Cover;	// of the page that is being filled
	int RowTop, RowHeight, RowEnd;
	Piece Pieces[MAXIMUM_PIECES];
	int PieceCount;
};

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
