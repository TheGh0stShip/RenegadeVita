#ifndef RENEGADE_VITA_PAD_CAP_H
#define RENEGADE_VITA_PAD_CAP_H

#include "dialogcontrol.h"
#include "render2d.h"
#include "render2dsentence.h"
#include "stylemgr.h"
#include "widestring.h"

#include <string.h>

// Some retail pictures show keys of a keyboard. A cap with the name of the
// button is drawn over them; the pictures themselves stay as they are.
// Everything is built once. Render only draws.
class RenegadeVitaPadCap
{
public:
	RenegadeVitaPadCap()
	{
		StyleMgrClass::Configure_Renderer(&Box);
		Box.Enable_Texturing(false);
		StyleMgrClass::Assign_Font(&Name, StyleMgrClass::FONT_TOOLTIPS);
	}

	// A key, light with dark letters. The area is in pixels of the screen. An
	// empty name leaves the letters to the caller.
	void Add_Key(const RectClass &area, const WCHAR *name)
	{
		Box.Set_Coordinate_Range(Render2DClass::Get_Screen_Resolution());
		Box.Add_Quad(area, 0xFF3C3632);
		RectClass face(area.Left + 1, area.Top + 1, area.Right - 2, area.Bottom - 3);
		Box.Add_Quad_VGradient(face, 0xFFC4BEB8, 0xFF968E88);
		if (name[0] != 0) Add_Name(area, name, 0xFF18120E);
	}

	// A line of text on a panel of its own.
	void Add_Panel(const RectClass &area, const WCHAR *text)
	{
		Box.Set_Coordinate_Range(Render2DClass::Get_Screen_Resolution());
		Box.Add_Quad(area, 0xFF004A00);
		Box.Add_Outline(area, 1.0F, 0xFF00C800);
		Add_Name(area, text, 0xFFFFFFFF);
	}

	void Render()
	{
		Box.Render();
		Name.Render();
	}

private:
	// A chord takes two lines when it is wider than its cap.
	void Add_Name(const RectClass &area, const WCHAR *name, unsigned long color)
	{
		const float room = area.Width() - 3.0F;
		WideStringClass first(name), second;
		int plus = 0;
		while (name[plus] != 0 && name[plus] != L'+') ++plus;
		if (name[plus] != 0 && Name.Get_Text_Extents(name).X > room) {
			first = L"";
			for (int index = 0; index <= plus; ++index) first += name[index];
			second = name + plus + 1;
		}
		const float height = Name.Get_Text_Extents(L"S").Y;
		const float lines = second.Get_Length() != 0 ? 2.0F : 1.0F;
		float top = area.Center().Y - height * lines * 0.5F - 1.0F;
		Add_Line(area, top, first, color);
		if (lines > 1.0F) Add_Line(area, top + height, second, color);
	}

	void Add_Line(const RectClass &area, float top, const WCHAR *text, unsigned long color)
	{
		const float width = Name.Get_Text_Extents(text).X;
		Name.Build_Sentence(text);
		Name.Set_Location(Vector2(int(area.Center().X - width * 0.5F), int(top)));
		Name.Draw_Sentence(color);
	}

	Render2DClass Box;
	Render2DSentenceClass Name;
};

// The same as a control of a dialog.
class RenegadeVitaPadCapCtrl : public DialogControlClass
{
public:
	RenegadeVitaPadCapCtrl(const RectClass &area, const WCHAR *name, bool panel)
	{
		Set_ID(0xFFFF);	// IDC_STATIC
		Set_Window_Rect(area);
		Set_Text(name);
		Set_Wants_Focus(false);
		if (panel) Cap.Add_Panel(area, name);
		else Cap.Add_Key(area, name);
	}
	void Render(void)
	{
		Cap.Render();
		DialogControlClass::Render();
	}

private:
	RenegadeVitaPadCap Cap;
};

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
