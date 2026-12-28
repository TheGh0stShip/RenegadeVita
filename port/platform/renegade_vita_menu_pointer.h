#pragma once

#include <math.h>
#include <stdint.h>

// Right stick as the mouse of the original WWUI dialogs. The desktop
// DirectInput::ReadMouse added mouse deltas to CursorPos; DialogMgrClass,
// ScreenCursorClass and every control read only that position and the left
// button. This file turns a stick into the same position and the same button.
// It has no console or engine dependency.
namespace RenegadeVitaInput {

// The right stick aims in the world and points in a dialog. A deflection that
// was already held when the owner changed belongs to the previous owner until
// the stick is released, turned around or pushed clearly further. The last
// two let a stick that no longer rests inside its dead zone work again.
class RightStickOwner
{
public:
	enum Owner : uint8_t { OWNER_NONE, OWNER_WORLD, OWNER_MENU };

	// x and y are dead-zone filtered. True when this deflection may be used.
	bool Admit(Owner now, float x, float y)
	{
		const float magnitude = sqrtf(x * x + y * y);
		const bool deflected = magnitude > 0.0f;
		if (now != owner) {
			waiting = held_magnitude > 0.0f && deflected;
			owner = now;
		}
		if (waiting && (!deflected ||
				magnitude > held_magnitude + REGRIP_DISTANCE ||
				(magnitude > REGRIP_DISTANCE && x * held_x + y * held_y < 0.0f))) {
			waiting = false;
		}
		// Compare even the first sample from a new owner against the last
		// admitted deflection. Keep that reference fixed during a gradual push.
		if (!waiting) {
			held_x = x;
			held_y = y;
			held_magnitude = magnitude;
		}
		return !waiting;
	}

private:
	static constexpr float REGRIP_DISTANCE = 0.25f;
	Owner owner = OWNER_NONE;
	bool waiting = false;
	float held_x = 0.0f;
	float held_y = 0.0f;
	float held_magnitude = 0.0f;
};

struct MenuPointerInput
{
	float stick_x;          // dead-zone filtered, zero while not admitted
	float stick_y;
	bool confirm;           // Cross
	bool confirm_is_key;    // the focused control wants the key itself
	bool navigate;          // D-pad or Select moves the focus
	bool touch;             // a finger places the cursor
	float frame_seconds;
	float left, top, right, bottom; // logical screen
};

// The device used last decides what Cross means: a click after the stick, the
// original Enter key after D-pad, Select or touch. A press keeps the meaning
// it started with until it is released.
class MenuPointer
{
public:
	static constexpr float DISPLAY_WIDTH = 960.0f;
	static constexpr float DISPLAY_HEIGHT = 544.0f;
	static constexpr float PIXELS_PER_SECOND = 720.0f;
	static constexpr float RESPONSE_EXPONENT = 1.6f;
	static constexpr float START_GAIN = 0.35f;   // share of the speed at first touch
	static constexpr float RAMP_SECONDS = 0.30f; // time to full speed
	static constexpr float TAKEOVER = 0.15f;     // filtered tilt that ends focus navigation
	static constexpr float MAX_FRAME_SECONDS = 0.10f;
	static constexpr float EDGE = 5.0f;          // ScreenCursorClass::Render keeps the same margin

	bool Active() const { return active; }
	bool Clicking() const { return press == PRESS_CLICK; }
	// Cross must not also reach the dialog as Enter.
	bool Owns_Confirm() const { return press == PRESS_CLICK || press == PRESS_SPENT; }

	// No dialog is open. A click that closed the last one ends here.
	void Leave_Menu(bool confirm)
	{
		active = false;
		Interrupt();
		if (!confirm) press = PRESS_NONE;
		else if (press == PRESS_NONE) press = PRESS_KEY;
	}

	// Device state was flushed: end the click, keep the position and device.
	void Interrupt()
	{
		held_seconds = 0.0f;
		if (press == PRESS_CLICK) press = PRESS_SPENT;
	}

	void Sample(const MenuPointerInput &input, float &cursor_x, float &cursor_y)
	{
		const float magnitude = sqrtf(input.stick_x * input.stick_x +
			input.stick_y * input.stick_y);
		if (input.navigate || input.touch) active = false;
		else if (magnitude >= TAKEOVER) active = true;

		if (active && magnitude > 0.0f) Move(input, magnitude, cursor_x, cursor_y);
		else held_seconds = 0.0f;

		if (!input.confirm) press = PRESS_NONE;
		else if (press == PRESS_NONE)
			press = active && !input.confirm_is_key ? PRESS_CLICK : PRESS_KEY;
	}

private:
	enum Press : uint8_t { PRESS_NONE, PRESS_KEY, PRESS_CLICK, PRESS_SPENT };

	static float Bound(float value, float low, float high)
	{
		return value < low ? low : (value > high ? high : value);
	}

	// Integral of the speed ramp. Using it instead of the speed of the current
	// frame makes the travelled distance the same at every frame rate.
	static float Travel(float seconds)
	{
		const float ramp = seconds < RAMP_SECONDS ? seconds : RAMP_SECONDS;
		return START_GAIN * ramp +
			(1.0f - START_GAIN) * ramp * ramp / (2.0f * RAMP_SECONDS) +
			(seconds - ramp);
	}

	void Move(const MenuPointerInput &input, float magnitude, float &x, float &y)
	{
		const float width = input.right - input.left;
		const float height = input.bottom - input.top;
		if (!(width > EDGE) || !(height > EDGE)) return;
		const float seconds = Bound(input.frame_seconds, 0.0f, MAX_FRAME_SECONDS);
		const float pixels = PIXELS_PER_SECOND *
			powf(magnitude < 1.0f ? magnitude : 1.0f, RESPONSE_EXPONENT) *
			(Travel(held_seconds + seconds) - Travel(held_seconds));
		held_seconds = Bound(held_seconds + seconds, 0.0f, RAMP_SECONDS);
		// Dialogs use 800x600 stretched over the panel. Scale each axis so that
		// the pointer has one speed on the glass.
		x = Bound(x + input.stick_x / magnitude * pixels * width / DISPLAY_WIDTH,
			input.left, input.right - EDGE);
		y = Bound(y + input.stick_y / magnitude * pixels * height / DISPLAY_HEIGHT,
			input.top, input.bottom - EDGE);
	}

	Press press = PRESS_NONE;
	bool active = false;
	float held_seconds = 0.0f;
};

} // namespace RenegadeVitaInput

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
