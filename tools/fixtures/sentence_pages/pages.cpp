// Exercise the full sentence implementation with synthetic glyphs and a
// recording 1:1 quad renderer. Only the platform and GPU are stand-ins.
#include "render2dsentence.cpp"

int SurfaceClass::Created = 0;
int TextureClass::Live = 0;
int Render2DClass::Live = 0;
std::map<std::pair<int, int>, uint16> Render2DClass::Frame;

int RenegadeVita_Font_Height(const char *, int, bool) { return 14; }

bool RenegadeVita_Font_Measure_Glyph(const char *, int, bool, uint16_t c, int *w, int *h)
{
	*w = 4 + c % 4;
	*h = 14;
	return true;
}

bool RenegadeVita_Font_Rasterize_Glyph(const char *, int, bool, uint16_t c,
	uint16_t *p, int w, int h)
{
	for (int i = 0; i < w * h; ++i) p[i] = c == ' ' ? 0 : 0x1000 | ((c * 131 + i * 7) & 0xfff);
	return true;
}

static void Draw(int hint, int rows)
{
	FontCharsClass *font = new FontCharsClass;
	font->Initialize_GDI_Font("Arial MT", 8, false);
	Render2DSentenceClass sentence;
	sentence.Set_Font(font);
	font->Release_Ref();
	sentence.Set_Texture_Size_Hint(hint);
	for (int pass = 0; pass != 2; ++pass) {
		sentence.Reset();
		assert(!TextureClass::Live && !Render2DClass::Live);
		SurfaceClass::Created = 0;
		int y = 0;
		for (int i = 0; i < rows; ++i) {
			std::u16string line(100, char16_t('A' + i));
			sentence.Set_Wrapping_Width(724);
			sentence.Build_Sentence(line.c_str());
			sentence.Set_Location(Vector2(0, y));
			sentence.Draw_Sentence(~0u);
			y += int(sentence.Get_Draw_Extents().Height());
		}
		Render2DClass::Frame.clear();
		sentence.Render();
	}
}

int main()
{
	for (int rows : {1, 9, 20}) {
		Draw(256, rows);
		const auto reference = Render2DClass::Frame;
		assert(!reference.empty() && SurfaceClass::Created <= 16);
		Draw(0, rows);
		if (rows == 20) assert(SurfaceClass::Created > 32);
		assert(Render2DClass::Frame == reference);
		assert(!TextureClass::Live && !Render2DClass::Live);
	}
}
