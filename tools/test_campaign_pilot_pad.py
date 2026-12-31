"""The pilot's controller sample must arrive as the original key and slider states."""
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

PROGRAM = r'''
#include "directinput.h"
#include "dinput.h"
#include "render2d.h"
#include "timemgr.h"
#include "../developer/campaign_pilot.h"
#include <stdio.h>

float TimeManager::RealFrameSeconds = 0.033f;
RectClass Render2DClass::ScreenResolution(0, 0, 800, 600);
static CampaignPilotPad sample;
static bool Source(CampaignPilotPad &pad) { pad = sample; return true; }
#define CHECK(test) if (!(test)) { printf("line %d: %s\n", __LINE__, #test); return 1; }

static bool Held(char state) { return (state & DirectInput::DI_BUTTON_HELD) != 0; }
static bool Hit(char state) { return (state & DirectInput::DI_BUTTON_HIT) != 0; }

int main()
{
	DirectInput::Init();
	DirectInput::Read();
	for (int i = 0; i < 256; ++i) CHECK(DirectInput::Get_Keyboard_Button(i) == 0);

	const struct { unsigned button; int key; } keys[] = {
		{PILOT_PAD_CROSS, DIK_SPACE}, {PILOT_PAD_CIRCLE, DIK_LCONTROL},
		{PILOT_PAD_TRIANGLE, DIK_E}, {PILOT_PAD_SQUARE, DIK_R},
		{PILOT_PAD_LEFT, DIK_LEFT}, {PILOT_PAD_RIGHT, DIK_RIGHT},
		{PILOT_PAD_UP, DIK_UP}, {PILOT_PAD_DOWN, DIK_DOWN}};
	Renegade_Set_Pad_Source(Source);
	for (auto entry : keys) {
		sample = CampaignPilotPad();
		sample.buttons = entry.button;
		DirectInput::Read();
		CHECK(Held(DirectInput::Get_Keyboard_Button(entry.key)) && Hit(DirectInput::Get_Keyboard_Button(entry.key)));
		DirectInput::Read();	// still down: held, but not pressed again
		CHECK(Held(DirectInput::Get_Keyboard_Button(entry.key)) && !Hit(DirectInput::Get_Keyboard_Button(entry.key)));
		for (int i = 0; i < 256; ++i) CHECK(i == entry.key || !Held(DirectInput::Get_Keyboard_Button(i)));
		// A level load or menu flush must not turn a held button into a new Action.
		DirectInput::Flush();
		DirectInput::Flush();
		DirectInput::Read();
		CHECK(DirectInput::Get_Keyboard_Button(entry.key) == 0);
		sample.buttons = 0;
		DirectInput::Read();
		CHECK(DirectInput::Get_Keyboard_Button(entry.key) == DirectInput::DI_BUTTON_RELEASED);
		sample.buttons = entry.button;
		DirectInput::Read();
		CHECK(Held(DirectInput::Get_Keyboard_Button(entry.key)) && Hit(DirectInput::Get_Keyboard_Button(entry.key)));
	}
	sample = CampaignPilotPad();
	sample.buttons = PILOT_PAD_RTRIGGER;
	sample.ly = 0;		// full forward
	DirectInput::Read();
	CHECK(!Held(DirectInput::Get_Joystick_Button(0)) && Held(DirectInput::Get_Joystick_Button(1)));
	CHECK(DirectInput::Get_Joystick_Axis_State(DirectInput::JOYSTICK_Y_AXIS) < 0);

	// Taking the source away lets go of everything.
	Renegade_Set_Pad_Source(NULL);
	DirectInput::Read();
	CHECK(!Held(DirectInput::Get_Joystick_Button(1)));
	CHECK(DirectInput::Get_Joystick_Axis_State(DirectInput::JOYSTICK_Y_AXIS) == 0);
	return 0;
}
'''


class PadSource(unittest.TestCase):
    def test_pilot_camera_response(self):
        probe = r"""
#include "campaign_pilot_camera.h"
#include <cassert>
#include <cmath>
#include <initializer_list>
int main()
{
    using CampaignPilotCamera::Axis;
    // Raise the view uphill and keep a level view downhill across frame rates.
    // A step, a vertical ride or a long interruption cannot throw the view.
    for (float dt : {.016f, .033f, .05f}) {
        for (float sign : {-1.f, 1.f}) {
            float slope = 0;
            for (float t = 0; t < 1; t += dt)
                slope = CampaignPilotCamera::Road_Slope(slope, 6 * dt, sign * 2 * dt, dt);
            assert(std::fabs(slope - (sign > 0 ? 1.f / 3 : 0.f)) < .01f);
            for (float t = 0; t < 1; t += dt)
                slope = CampaignPilotCamera::Road_Slope(slope, 6 * dt, 0, dt);
            assert(std::fabs(slope) < .01f);
            for (int i = 0; i < 80; ++i)
                slope = CampaignPilotCamera::Road_Slope(slope, 5 * dt, sign * 4 * dt, dt);
            assert(sign > 0 ? (slope <= .45f && slope > .44f) : slope == 0);
            assert(CampaignPilotCamera::Road_Slope(slope, 0, 1, dt) == 0);
            assert(CampaignPilotCamera::Road_Slope(slope, .03f, .45f, dt) == 0);
            assert(CampaignPilotCamera::Road_Slope(slope, 1, .5f, 0) == 0);
            assert(CampaignPilotCamera::Road_Slope(slope, 1, .5f, 1) == 0);
        }
    }
    // A new target must not extend the same sidestep indefinitely.
    CampaignPilotCamera::Sidestep window;
    assert(window.Active(100.f));
    assert(window.Active(100.6f));
    assert(!window.Active(100.7f));
    assert(!window.Active(102.9f));
    assert(window.Active(103.f));
    for (float sign : {-1.f, 1.f}) {
        float last = 0;
        for (int i = 1; i <= 5; ++i) {
            last = Axis(sign, last, .016f, false);
            assert(std::fabs(last - sign * i * .2f) < 1e-5f);
        }
        assert(Axis(0, last, .016f, true) == 0);
        assert(Axis(sign, last, 0, true) == 0);
        assert(std::fabs(Axis(-sign, last, .016f, true) + .2f * sign) < 1e-5f);
        assert(Axis(sign, 0, .1f, true) == sign);
        assert(Axis(.25f * sign, last, .033f, false) == .25f * sign);
        assert(std::fabs(Axis(.25f * sign, last, .033f, true) - .27f * sign) < 1e-5f);
        assert(std::fabs(Axis(sign, 0, .05f, false) - .625f * sign) < 1e-5f);
    }
}
"""
        with tempfile.TemporaryDirectory() as folder:
            binary = Path(folder) / "camera"
            subprocess.run(["g++", "-std=c++11", "-Wall", "-Wextra", "-Werror", "-no-pie",
                            "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-x", "c++",
                            "-I", str(ROOT / "port/developer"), "-", "-o", str(binary)],
                           input=probe, text=True, check=True, timeout=30)
            subprocess.run([str(binary)], check=True, timeout=5)

    def test_original_input_states(self):
        includes = ["port/compatibility/include", "port/developer", "port/platform",
                    "port/platform/vita", "port/renderer/vita"]
        includes += [f"staging/{name}" for name in (
            "wwlib", "wwmath", "wwsaveload", "wwdebug", "combat", "commando", "wwui",
            "wwnet", "ww3d2", "wwphys", "wwaudio", "wwbitpack", "wwtranslatedb")]
        with tempfile.TemporaryDirectory() as folder:
            program = Path(folder) / "pad.cpp"
            program.write_text(PROGRAM)
            binary = Path(folder) / "pad"
            subprocess.run(
                ["g++", "-std=gnu++17", "-O1", "-w", "-fpermissive", "-fshort-wchar", "-ffunction-sections",
                 "-fdata-sections", "-Wl,--gc-sections", "-DRENEGADE_HOST_ABI_TEST=1", "-DRENEGADE_VITA_PORT=1",
                 "-D_UNIX=1", "-DNDEBUG=1", "-include", "msvc_compat.h",
                 *(f"-I{ROOT / path}" for path in includes),
                 str(program), str(ROOT / "port/platform/renegade_directinput.cpp"), "-o", str(binary)],
                check=True)
            result = subprocess.run([str(binary)], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stdout)


if __name__ == "__main__":
    unittest.main()
