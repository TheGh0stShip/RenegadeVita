#pragma once

#include "render2d.h"

constexpr float kOriginalFrontendLogicalWidth = 800.0f;
constexpr float kOriginalFrontendLogicalHeight = 600.0f;

// WWUI builds the popup, its controls and their button renderers inside
// cGod's callbacks. Sentence renderers are created later by the menu pump.
// Use the same coordinates for both without switching device or viewport
// while Combat is still updating the world.
class RenegadeScopedPopupLayout
{
public:
	RenegadeScopedPopupLayout() : Previous(Render2DClass::Get_Screen_Resolution())
	{
		Render2DClass::Set_Screen_Resolution(RectClass(0, 0,
			kOriginalFrontendLogicalWidth, kOriginalFrontendLogicalHeight));
	}

	~RenegadeScopedPopupLayout()
	{
		Render2DClass::Set_Screen_Resolution(Previous);
	}

	RenegadeScopedPopupLayout(const RenegadeScopedPopupLayout &) = delete;
	RenegadeScopedPopupLayout &operator=(const RenegadeScopedPopupLayout &) = delete;

private:
	RectClass Previous;
};
