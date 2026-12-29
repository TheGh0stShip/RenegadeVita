#!/usr/bin/env python3
"""Right stick as the menu pointer, through the console's DirectInput::Read().

The shipped renegade_directinput.cpp is compiled unchanged for the console
branch against small stand-ins for the firmware pad/touch calls and the few
engine queries it makes. Each case feeds raw pad samples and checks what the
original WWUI input class and Combat read back: cursor, left button, virtual
keys and mouse axes.
"""
from __future__ import annotations

import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PLATFORM = ROOT / 'port/platform'
SOURCE = Path(os.environ.get('RENEGADE_DIRECTINPUT_SOURCE',
                             PLATFORM / 'renegade_directinput.cpp'))
REAL_HEADERS = (
    'renegade_vita_device.h', 'renegade_vita_button_state_contract.h', 'renegade_vita_input_contract.h',
    'renegade_vita_input_route.h', 'renegade_vita_input_telemetry.h',
    'renegade_vita_menu_pointer.h', 'renegade_vita_physical_input.h',
)

STUBS = {
    'always.h': '''#pragma once
#include <stdint.h>
#include <string.h>
#define WWINLINE inline
''',
    'vector2.h': '''#pragma once
struct Vector2 { float X, Y; Vector2(float x, float y) : X(x), Y(y) {} };
''',
    'vector3.h': '''#pragma once
struct Vector3 { float X, Y, Z; Vector3(float x=0, float y=0, float z=0) : X(x), Y(y), Z(z) {} };
''',
    'dinput.h': '',  # filled from the compatibility header's DIK values below
    'timemgr.h': '''#pragma once
extern float g_dt;
struct TimeManager { static float Get_Frame_Real_Seconds() { return g_dt; } };
''',
    'dialogcontrol.h': '''#pragma once
struct InputCtrlClass { bool waiting; bool Is_Waiting_For_Key() const { return waiting; } };
struct DialogControlClass { InputCtrlClass *row; InputCtrlClass *As_InputCtrlClass() { return row; } };
''',
    'inputctrl.h': '#pragma once\n#include "dialogcontrol.h"\n',
    'dialogmgr.h': '''#pragma once
struct DialogControlClass;
extern int g_dialogs; extern DialogControlClass *g_focus;
struct DialogMgrClass {
    static int Get_Dialog_Count() { return g_dialogs; }
    static DialogControlClass *Get_Focus() { return g_focus; }
};
''',
    'gamedata.h': '#pragma once\nextern void *g_game; inline void *The_Game() { return g_game; }\n',
    'gametype.h': '#pragma once\n#define IS_MISSION true\n',
    'render2d.h': '''#pragma once
struct RectClass { float Left, Top, Right, Bottom;
    float Width() const { return Right-Left; } float Height() const { return Bottom-Top; } };
extern RectClass g_screen;
struct Render2DClass { static const RectClass &Get_Screen_Resolution() { return g_screen; } };
''',
    'a4_frontend_lifecycle_boundary.h': '''#pragma once
extern bool g_menu_loop; inline bool A4_Frontend_Is_Menu_Loop_Active() { return g_menu_loop; }
''',
    'renegade_vita_bench_hooks.h': '''#pragma once
struct Hooks { bool input_suppressed; }; inline Hooks g_renegade_vita_bench_hooks = {};
''',
    'renegade_vita_frame_profile.h': '''#pragma once
extern bool g_renegade_frame_profile_active;
#define RENEGADE_FRAME_PROFILE(name) do {} while (0)
''',
    'renegade_vita_text_entry.h': '''#pragma once
extern bool g_keyboard_open;
namespace RenegadeVitaTextEntry { inline bool Block_Input(bool) { return g_keyboard_open; } inline void Shutdown() {} }
''',
    'vita_runtime_log.h': '#pragma once\nint Vita_Append_A22_Runtime_Breadcrumb(const char *, const char *, ...);\n',
    'renegade_vita_dev_input.h': '''#pragma once
namespace RenegadeVitaDevInput { inline void Initialize(bool) {} inline void Shutdown() {} inline void Apply(SceCtrlData &) {} }
''',
    'ww3d_vita_renderer.h': '''#pragma once
namespace RenegadeVitaRenderer {
enum { DISPLAY_WIDTH = 960, DISPLAY_HEIGHT = 544 };
inline bool Map_Native_Pixel_To_Logical(float x, float y, float w, float h, float &lx, float &ly)
{ lx = x*w/960; ly = y*h/544; return true; }
}
''',
    'psp2/ctrl.h': '''#pragma once
#include <stdint.h>
struct SceCtrlData { uint64_t timeStamp; unsigned int buttons; unsigned char lx, ly, rx, ry; };
enum { SCE_CTRL_SELECT=1, SCE_CTRL_L3=2, SCE_CTRL_R3=4, SCE_CTRL_START=8, SCE_CTRL_UP=0x10,
 SCE_CTRL_RIGHT=0x20, SCE_CTRL_DOWN=0x40, SCE_CTRL_LEFT=0x80, SCE_CTRL_LTRIGGER=0x100,
 SCE_CTRL_L2=0x100, SCE_CTRL_RTRIGGER=0x200, SCE_CTRL_R2=0x200, SCE_CTRL_TRIANGLE=0x1000,
 SCE_CTRL_CIRCLE=0x2000, SCE_CTRL_CROSS=0x4000, SCE_CTRL_SQUARE=0x8000 };
extern SceCtrlData g_pad;
int Peek(int source);
inline int sceCtrlPeekBufferPositive(int, SceCtrlData *out, int) { *out = g_pad; return Peek(0); }
inline int sceCtrlPeekBufferPositiveExt2(int, SceCtrlData *, int) { return 0; }
''',
    'psp2/touch.h': '''#pragma once
enum { SCE_TOUCH_PORT_FRONT, SCE_TOUCH_PORT_BACK, SCE_TOUCH_SAMPLING_STATE_START, SCE_TOUCH_MAX_REPORT = 8 };
struct SceTouchData { unsigned reportNum; struct { unsigned char id; short x, y; } report[8]; };
extern SceTouchData g_touch, g_rear;
inline int sceTouchSetSamplingState(int, int) { return 0; }
inline int sceTouchPeek(int port, SceTouchData *out, int)
{ *out = port == SCE_TOUCH_PORT_FRONT ? g_touch : g_rear; return Peek(1 + port); }
''',
    'psp2/io/fcntl.h': '''#pragma once
typedef int SceUID; typedef long long SceOff;
enum { SCE_O_RDONLY, SCE_O_WRONLY, SCE_O_CREAT = 0, SCE_O_TRUNC = 0 };
inline SceUID sceIoOpen(const char *, int, int) { return -1; }
inline int sceIoClose(SceUID) { return 0; }
inline int sceIoRead(SceUID, void *, unsigned long) { return -1; }
inline int sceIoWrite(SceUID, const void *, unsigned long) { return -1; }
inline int sceIoSyncByFd(SceUID, int) { return -1; }
inline int sceIoRemove(const char *) { return -1; }
inline int sceIoRename(const char *, const char *) { return -1; }
''',
    'psp2/io/stat.h': '''#pragma once
struct SceIoStat { int st_mode; SceOff st_size; };
#define SCE_S_ISREG(mode) false
inline int sceIoGetstat(const char *, SceIoStat *) { return -1; }
''',
    'psp2/kernel/sysmem.h': '#pragma once\nenum { SCE_KERNEL_MODEL_VITATV = 1 };\ninline int sceKernelGetModel() { return 0; }\n',
    'psp2/kernel/processmgr.h': '''#pragma once
inline unsigned sceKernelGetProcessTimeLow() { return 0; }
uint64_t sceKernelGetProcessTimeWide();
''',
}

def slider_probe():
    """Exercise Combat's slider math, binding choice and vehicle turn inheritance."""
    combat = ROOT / 'staging/combat'
    source = (combat / 'input.cpp').read_text(encoding='latin-1')
    header = (combat / 'input.h').read_text(encoding='latin-1')
    def section(text, first, end):
        begin = text.index(first)
        return text[begin:text.index(end, begin)]
    sliders = section(header, 'FIRST_SLIDER\t', '\n\t};')
    update = section(source, 'void\tInput::Update_Sliders', '\n}') + '\n}'
    lookup = section(source, 'float\tInput::Get_Value', '\n\t} else {')
    bind = section(source, 'for (int index = 0; index < INPUT_FUNCTION_COUNT;', '_StatsHelpScreen +=')
    turn = section(source, 'FunctionValue[INPUT_FUNCTION_VEHICLE_TURN_LEFT]', '//\n\t\t// Apply accelerated keys')
    return r'''
#include "timemgr.h"
#include <algorithm>
#include <cassert>
using std::max;
#define MAX(a,b) std::max(a,b)
#define WWASSERT(x) assert(x)
namespace WWMath {
inline bool Is_Valid_Float(float v) { return isfinite(v); }
inline float Fabs(float v) { return fabsf(v); }
inline float Sign(float v) { return v < 0 ? -1.0f : 1.0f; }
}
enum { INPUT_FUNCTION_MOVE_LEFT, INPUT_FUNCTION_MOVE_RIGHT, INPUT_FUNCTION_TURN_LEFT,
       INPUT_FUNCTION_TURN_RIGHT, INPUT_FUNCTION_VEHICLE_TURN_LEFT, INPUT_FUNCTION_VEHICLE_TURN_RIGHT,
       Forward, Backward, LookLeft, LookRight, LookUp, LookDown, INPUT_FUNCTION_COUNT };
static float MouseScale = .0025f;
static bool MouseInvert = true;
static bool UsingDirectInput = true;
static float FunctionValue[INPUT_FUNCTION_COUNT];
struct Input {
    enum { ''' + sliders + r''' };
    inline static float Sliders[NUM_SLIDERS];
    static void Update_Sliders();
    static float Get_Value(int, int, float);
};
''' + update + '\n' + lookup + r'''
    }
    return 0; // no keyboard buttons in these samples
}
static void Actions(bool secondary = false) {
    using I = Input;
    int axes[INPUT_FUNCTION_COUNT] = {I::SLIDER_JOYSTICK_LEFT, I::SLIDER_JOYSTICK_RIGHT, 0, 0, 0, 0,
        I::SLIDER_JOYSTICK_UP, I::SLIDER_JOYSTICK_DOWN, I::SLIDER_MOUSE_LEFT, I::SLIDER_MOUSE_RIGHT,
        I::SLIDER_MOUSE_UP, I::SLIDER_MOUSE_DOWN};
    int empty[INPUT_FUNCTION_COUNT] = {};
    const int *FunctionPrimaryKeys = secondary ? empty : axes;
    const int *FunctionSecondaryKeys = secondary ? axes : empty;
    auto Get_Value = Input::Get_Value;
    Input::Update_Sliders();
''' + bind + turn + r'''
}
'''


HARNESS = r'''
#include "directinput.h"
#include "dinput.h"
#include "dialogcontrol.h"
#include "dialogmgr.h"
#include "render2d.h"
#include "renegade_vita_input_contract.h"
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

float g_dt = 1.0f / 60.0f;
int g_dialogs = 0;
DialogControlClass *g_focus = 0;
bool g_menu_loop = false, g_keyboard_open = false;
void *g_game = NULL;
RectClass g_screen = {0, 0, 800, 600};
SceCtrlData g_pad = {0, 0, 128, 128, 128, 128};
SceTouchData g_touch = {}, g_rear = {};
bool g_renegade_frame_profile_active = false;
static uint64_t now_us = 0;
static unsigned clocks, peeks, rows, rear_toggles;
static int delays[] = {3, 5, 7}, returns[] = {1, 1, 1};
static char last_row[256];
uint64_t sceKernelGetProcessTimeWide() { ++clocks; return now_us; }
int Peek(int source)
{
	if (source != int(peeks % 3)) abort();
	++peeks;
	now_us += delays[source];
	return returns[source];
}
int Vita_Append_A22_Runtime_Breadcrumb(const char *, const char *format, ...)
{
	if (strstr(format, "rear touch delivered")) ++rear_toggles;
	if (!strstr(format, "frontend-peek ")) return 0;
	++rows;
	va_list args;
	va_start(args, format);
	vsnprintf(last_row, sizeof(last_row), format, args);
	va_end(args);
	return 0;
}
bool A31_Interactive_Sample_Crouch_Player_Context(RenegadeVitaInput::CrouchPlayerContext &context)
{ context = {}; return false; }

#define CHECK(x) do { if (!(x)) { printf("line %d: %s cursor=%.2f,%.2f\n", __LINE__, #x, \
	Cursor().X, Cursor().Y); exit(1); } } while (0)
static Vector3 Cursor() { Vector3 p; DirectInput::Get_Cursor_Pos(&p); return p; }
static void Place(float x, float y) { DirectInput::Reset_Cursor_Pos(Vector2(x, y)); }
static void Poll(int rx = 128, int ry = 128, unsigned buttons = 0, int count = 1)
{
	g_pad.rx = rx; g_pad.ry = ry; g_pad.buttons = buttons;
	for (int i = 0; i < count; ++i) DirectInput::Read();
}
static bool Mouse() { return DirectInput::Get_Mouse_Button(0) & DirectInput::DI_BUTTON_HELD; }
static bool Key(int key) { return RenegadeVitaWWUIKeyState[key] != 0; }
static bool Aim() { return DirectInput::Get_Mouse_Axis(DirectInput::MOUSE_X_AXIS) != 0 ||
	DirectInput::Get_Mouse_Axis(DirectInput::MOUSE_Y_AXIS) != 0; }
static void Menu(bool open) { g_menu_loop = open; }
static void Finger(bool down, int x = 0, int y = 0)
{ g_touch.reportNum = down; g_touch.report[0].id = 1; g_touch.report[0].x = x; g_touch.report[0].y = y; }

// INSERT_SLIDER_PROBE
int main(int argc, char **argv)
{
	if (argc != 2) return 2;
	const char *test = argv[1];
	DirectInput::Init();
	Poll();
	if (!strcmp(test, "movement_axes")) {
		g_game = &g_game;
		for (const int x : {0, 96, 108, 127, 128, 129, 146, 160, 218, 255}) {
			for (const int y : {0, 38, 96, 128, 160, 255}) {
				g_pad.lx = x; g_pad.ly = y; Poll();
				const auto stick = RenegadeVitaInput::Sample_Device_Stick(x, y);
				for (bool secondary : {false, true}) {
					Actions(secondary);
					const float side = FunctionValue[INPUT_FUNCTION_MOVE_RIGHT] - FunctionValue[INPUT_FUNCTION_MOVE_LEFT];
					const float down = FunctionValue[Backward] - FunctionValue[Forward];
					CHECK(fabsf(side - stick.x.normalized) <= 0.000501f);
					CHECK(fabsf(down - stick.y.normalized) <= 0.000501f);
					CHECK(FunctionValue[INPUT_FUNCTION_VEHICLE_TURN_LEFT] == FunctionValue[INPUT_FUNCTION_MOVE_LEFT]);
					CHECK(FunctionValue[INPUT_FUNCTION_VEHICLE_TURN_RIGHT] == FunctionValue[INPUT_FUNCTION_MOVE_RIGHT]);
				}
			}
		}
	} else if (!strcmp(test, "camera_axes")) {
		g_game = &g_game;
		for (float dt : {0.016f, 0.026f, 0.033f, 0.049f, 0.017f, 0.2f, 0.0f}) {
			g_dt = dt;
			for (const int x : {152, 128, 104, 150, 106, 255, 0, 128}) {
				Poll(x, 128); Actions();
				const float speed = RenegadeVitaInput::Apply_Camera_Response(
					RenegadeVitaInput::Sample_Device_Stick(x, 128).x.normalized) * 800.0f;
				const float scale = dt > 0 ? std::min(dt, RenegadeVitaInput::MAX_INPUT_FRAME_SECONDS) / dt : 0.0f;
				CHECK(fabsf(FunctionValue[LookRight] - FunctionValue[LookLeft] - MouseScale * speed * scale) < 0.00001f);
				Poll(128, x); Actions(true);
				CHECK(fabsf(FunctionValue[LookUp] - FunctionValue[LookDown] - 0.85f * MouseScale * speed * scale) < 0.00001f);
				Poll(); Actions();
				CHECK(!Aim() && !FunctionValue[LookUp] && !FunctionValue[LookDown]);
			}
		}
	} else if (!strcmp(test, "peek_timing")) {
		Menu(true); Poll();
		CHECK(clocks == 0 && rows == 0 && peeks == 6);
		g_renegade_frame_profile_active = true;
		Menu(false); Poll();
		CHECK(clocks == 0 && rows == 0 && peeks == 9);
		Menu(true);
		now_us = 5000000000ULL;
		Poll();
		CHECK(rows == 1 && clocks == 6 && peeks == 12);
		CHECK(!strcmp(last_row, "frontend-peek version=1 poll=1 start_us=5000000000 "
			"ctrl/front/rear_us=3/5/7 samples=1/1/1 start_down=0"));
		delays[0] = 49999; Poll(); CHECK(rows == 1);
		delays[0] = 650000; Poll(128, 128, SCE_CTRL_START);
		CHECK(rows == 2 && strstr(last_row, "650000/5/7 samples=1/1/1 start_down=1") && Key(VK_PAUSE));
		delays[0] = 3; delays[1] = 650000; Finger(true, 960, 544); Poll();
		CHECK(rows == 3 && strstr(last_row, "3/650000/7 samples=1/1/1 start_down=0") && Mouse());
		Finger(false); delays[1] = 5; delays[2] = 650000; returns[2] = -9; Poll();
		CHECK(rows == 4 && strstr(last_row, "3/5/650000 samples=1/1/-9") && !Mouse());
		delays[2] = 50000; Poll(); CHECK(rows == 5);
		Poll(); CHECK(rows == 5 && peeks == 30 && clocks == 42);
		delays[2] = 7; returns[2] = 1;
		Poll(128, 128, 0, 3600 - 7);
		CHECK(rows == 8 && strstr(last_row, "poll=3600 ") && clocks == 6 * 3600);
		Poll(); CHECK(rows == 8 && clocks == 6 * 3600 && peeks == 3 * 3604);
	} else if (!strcmp(test, "peek_lost")) {
		Menu(true); g_renegade_frame_profile_active = true;
		Poll(); returns[0] = 0; delays[0] = 650000; Poll();
		CHECK(rows == 2 && strstr(last_row, "650000/0/0 samples=0/0/0 start_down=0"));
		CHECK(peeks == 7 && clocks == 8);
	} else if (!strcmp(test, "moves")) {
		// Frontend and pause loops, and a dialog opened over the running world.
		for (int popup = 0; popup < 2; ++popup) {
			Menu(!popup); g_dialogs = popup;
			Poll(); Place(400, 300);
			Poll(255, 128, 0, 10); CHECK(Cursor().X > 410 && Cursor().Y == 300 && !Aim());
			Poll(); Place(400, 300);
			Poll(128, 0, 0, 10); CHECK(Cursor().Y < 290 && Cursor().X == 400);
			Poll(); Menu(false); g_dialogs = 0; Poll();
		}
	} else if (!strcmp(test, "frame_rate")) {
		Menu(true);
		float x[3], y[3]; const int rates[3] = {60, 30, 20};
		for (int i = 0; i < 3; ++i) {
			g_dt = 1.0f / rates[i];
			Poll(); Place(100, 100);
			Poll(230, 200, 0, rates[i] / 2); Poll();
			x[i] = Cursor().X; y[i] = Cursor().Y;
			CHECK(fabsf(x[i] - x[0]) < 0.1f && fabsf(y[i] - y[0]) < 0.1f);
		}
		CHECK(x[0] > 150);
		// Same speed on the glass in both axes although 800x600 is stretched.
		Poll(); Place(100, 100); Poll(255, 128, 0, 10); const float right = (Cursor().X - 100) * 960 / 800;
		Poll(); Place(100, 100); Poll(128, 255, 0, 10); const float down = (Cursor().Y - 100) * 544 / 600;
		CHECK(fabsf(right - down) < 0.1f);
		// It starts slowly and speeds up; a stall does not throw the pointer.
		g_dt = 1.0f / 60; Poll(); Place(0, 100); Poll(255, 128); const float first = Cursor().X;
		Poll(255, 128, 0, 30); const float before = Cursor().X; Poll(255, 128);
		CHECK(first > 1 && (Cursor().X - before) > 2 * first);
		g_dt = 5.0f; Poll(); Place(100, 100); Poll(255, 128); CHECK(Cursor().X < 170);
	} else if (!strcmp(test, "noise")) {
		Menu(true); Poll(); Place(400, 300);
		for (int i = 0; i < 600; ++i) Poll(128 + (i * 7919) % 25 - 12, 128 + (i * 104729) % 25 - 12);
		CHECK(Cursor().X == 400 && Cursor().Y == 300);
		// Noise never takes Cross away from the focused control.
		Poll(134, 121, SCE_CTRL_CROSS); CHECK(Key(VK_RETURN) && !Mouse());
	} else if (!strcmp(test, "clamp")) {
		Menu(true); Poll(); Place(400, 300);
		Poll(255, 255, 0, 300); CHECK(Cursor().X == 795 && Cursor().Y == 595);
		Poll(0, 0, 0, 300); CHECK(Cursor().X == 0 && Cursor().Y == 0);
	} else if (!strcmp(test, "confirm")) {
		Menu(true); Poll(); Place(400, 300);
		Poll(128, 128, SCE_CTRL_CROSS); CHECK(Key(VK_RETURN) && !Mouse());
		Poll(255, 128, SCE_CTRL_CROSS, 5); CHECK(Key(VK_RETURN) && !Mouse()); // keeps its meaning
		Poll(); CHECK(!Key(VK_RETURN));
		Poll(255, 128, 0, 5); Poll();
		Poll(128, 128, SCE_CTRL_CROSS); CHECK(Mouse() && !Key(VK_RETURN));
		CHECK(DirectInput::Get_Mouse_Button(0) & DirectInput::DI_BUTTON_HIT);
		const float x = Cursor().X;
		Poll(0, 128, SCE_CTRL_CROSS, 5); CHECK(Mouse() && Cursor().X < x); // drag
		Poll(); CHECK(!Mouse() && (DirectInput::Get_Mouse_Button(0) & DirectInput::DI_BUTTON_RELEASED));
		// D-pad and Select take Cross back, the pointer stays where it is.
		const unsigned navigation[] = {SCE_CTRL_UP, SCE_CTRL_DOWN, SCE_CTRL_LEFT, SCE_CTRL_RIGHT, SCE_CTRL_SELECT};
		for (unsigned button : navigation) {
			Poll(255, 128, 0, 3); Poll(); Poll(128, 128, button); Poll();
			const float rest = Cursor().X;
			Poll(128, 128, SCE_CTRL_CROSS); CHECK(Key(VK_RETURN) && !Mouse() && Cursor().X == rest);
			Poll();
		}
		// Only a key-binding row that waits for a button receives Cross as a key.
		InputCtrlClass row = {false}; DialogControlClass control = {&row};
		Poll(255, 128, 0, 3); Poll(); g_focus = &control; DirectInput::Set_Last_Key_Pressed(0);
		Poll(128, 128, SCE_CTRL_CROSS); CHECK(Mouse() && !Key(VK_RETURN) && DirectInput::Get_Last_Key_Pressed() == 0);
		Poll(); row.waiting = true;
		Poll(128, 128, SCE_CTRL_CROSS);
		CHECK(Key(VK_RETURN) && !Mouse() && DirectInput::Get_Last_Key_Pressed() == DIK_SPACE);
	} else if (!strcmp(test, "touch")) {
		Menu(true); Poll(); Poll(255, 128, 0, 5);
		Finger(true, 960, 544); Poll(255, 128, 0, 3);
		CHECK(Mouse() && fabsf(Cursor().X - 400) < 1 && fabsf(Cursor().Y - 300) < 1);
		Finger(false); Poll(); CHECK(!Mouse());
		Poll(128, 128, SCE_CTRL_CROSS); CHECK(Key(VK_RETURN) && !Mouse());
	} else if (!strcmp(test, "multi_touch")) {
		Menu(true); Poll();
		Finger(true, 480, 544); Poll();
		CHECK(Mouse() && (DirectInput::Get_Mouse_Button(0) & DirectInput::DI_BUTTON_HIT));
		// A moves while B arrives as report zero. A still owns this drag.
		g_touch.reportNum = 2;
		g_touch.report[0] = {255, 1680, 960};
		g_touch.report[1] = {1, 960, 544};
		Poll();
		const auto held = Cursor();
		CHECK(Mouse() && !(DirectInput::Get_Mouse_Button(0) & DirectInput::DI_BUTTON_HIT));
		CHECK(fabsf(held.X - 400) < 1 && fabsf(held.Y - 300) < 1);
		// A lifts. Release at A's last position even with the stick deflected.
		g_touch.reportNum = 1; Poll(255);
		CHECK(!Mouse() && (DirectInput::Get_Mouse_Button(0) & DirectInput::DI_BUTTON_RELEASED));
		CHECK(Cursor().X == held.X && Cursor().Y == held.Y);
		Poll(255, 128, 0, 4);
		CHECK(!DirectInput::Get_Mouse_Button(0) && Cursor().X == held.X && Cursor().Y == held.Y);
		// A missed peek and a recycled ID are not evidence of a lifted panel.
		returns[1] = -9; Poll(); returns[1] = 1;
		g_touch.report[0].id = 1; Poll();
		CHECK(!Mouse() && Cursor().X == held.X && Cursor().Y == held.Y);
		Finger(false); Poll();
		g_touch.reportNum = 1; g_touch.report[0] = {255, 1680, 960}; Poll();
		CHECK(Mouse() && (DirectInput::Get_Mouse_Button(0) & DirectInput::DI_BUTTON_HIT));
		CHECK(Cursor().X > 690 && Cursor().Y > 520);
	} else if (!strcmp(test, "touch_gap")) {
		Menu(true); Poll(); Finger(true, 480, 544); Poll(); CHECK(Mouse());
		const auto held = Cursor();
		returns[1] = 0; Poll(255); CHECK(!Mouse() && Cursor().X == held.X); returns[1] = 1;
		Poll(); CHECK(!Mouse());
		Finger(false); Poll(); Finger(true, 480, 544); Poll(); CHECK(Mouse());
		g_keyboard_open = true; Poll(); g_keyboard_open = false;
		Poll(); CHECK(!Mouse());
		Finger(false); Poll(); Finger(true, 480, 544); Poll(); CHECK(Mouse());
	} else if (!strcmp(test, "rear_toggle")) {
		g_game = &g_game;
		const auto hit = []() { return DirectInput::Get_Button_Value(DIK_F) & DirectInput::DI_BUTTON_HIT; };
		Poll(128, 128, SCE_CTRL_R3); CHECK(hit() && rear_toggles == 0); Poll();
		Poll(128, 128, SCE_CTRL_SELECT | SCE_CTRL_CIRCLE); CHECK(hit() && rear_toggles == 0); Poll();
		g_rear.reportNum = 2; Poll(); CHECK(hit() && rear_toggles == 1);
		g_rear.reportNum = 1; g_rear.report[0].id = 2; Poll();
		CHECK(!hit() && rear_toggles == 1);
		CHECK(DirectInput::Get_Button_Value(DIK_F) == DirectInput::DI_BUTTON_HELD);
	} else if (!strcmp(test, "rear_gap")) {
		g_game = &g_game;
		const auto hit = []() { return DirectInput::Get_Button_Value(DIK_F) & DirectInput::DI_BUTTON_HIT; };
		const int errors[] = {0, -9};
		for (int missing : errors) {
			g_rear.reportNum = 1; Poll(); CHECK(hit());
			returns[2] = missing; Poll(); CHECK(!hit());
			returns[2] = 1; Poll(); CHECK(!hit());
			// Suppression affects only rear touch, including across another gap.
			returns[2] = missing; Poll(128, 128, SCE_CTRL_R3); CHECK(hit());
			returns[2] = 1; Poll(); CHECK(!hit());
			Poll(128, 128, SCE_CTRL_SELECT | SCE_CTRL_CIRCLE); CHECK(hit());
			Poll(); CHECK(!hit());
			g_rear.reportNum = 0; Poll();
		}
		g_rear.reportNum = 1; Poll(); CHECK(hit());
	} else if (!strcmp(test, "rear_focus")) {
		g_game = &g_game;
		const auto hit = []() { return DirectInput::Get_Button_Value(DIK_F) & DirectInput::DI_BUTTON_HIT; };
		Menu(true); g_rear.reportNum = 1; Poll(); CHECK(!hit());
		Menu(false); Poll(); CHECK(!hit());
		g_rear.reportNum = 0; Poll(); g_rear.reportNum = 1; Poll(); CHECK(hit());
		DirectInput::Flush(); returns[2] = 0; Poll(); returns[2] = 1; Poll(); CHECK(!hit());
		g_rear.reportNum = 0; Poll(); g_rear.reportNum = 1; Poll(); CHECK(hit());
	} else if (!strcmp(test, "handover_reverse")) {
		Poll(255); CHECK(Aim()); Place(400, 300); Menu(true);
		Poll(0); CHECK(Cursor().X < 400 && !Aim());
		Menu(false); Poll(255); CHECK(Aim());
	} else if (!strcmp(test, "handover_push")) {
		Poll(154); Place(400, 300); Menu(true);
		Poll(255); CHECK(Cursor().X > 400 && !Aim());
		Poll(154); Menu(false); Poll(255); CHECK(Aim());
	} else if (!strcmp(test, "handover_ramp")) {
		Poll(154); Place(400, 300); Menu(true);
		Poll(154); Poll(162); Poll(170); CHECK(Cursor().X == 400);
		Poll(195); CHECK(Cursor().X > 400 && !Aim());
	} else if (!strcmp(test, "handover")) {
		// Aiming while the menu opens moves nothing until the stick is released.
		Poll(255, 128, 0, 5); CHECK(Aim());
		Place(400, 300); Menu(true);
		Poll(255, 128, 0, 20); CHECK(Cursor().X == 400 && !Aim());
		Poll(180, 128); Poll(); Poll(255, 128, 0, 5); CHECK(Cursor().X > 400);
		// The same in the other direction, for the stick and for a held click.
		Poll(255, 128, SCE_CTRL_CROSS); CHECK(Mouse());
		Menu(false);
		for (int i = 0; i < 20; ++i) { Poll(255, 128, SCE_CTRL_CROSS);
			CHECK(!Aim() && !Mouse() && !(DirectInput::Get_Button_Value(DIK_SPACE) & DirectInput::DI_BUTTON_HIT)); }
		Poll(170, 128); CHECK(!Aim()); // springs back through the middle
		Poll(); Poll(255, 128, 0, 3); CHECK(Aim());
		// Closed and opened again with Cross still down: no click on the new dialog.
		Poll(); Menu(true); Poll(); Poll(255, 128, 0, 5); Poll(128, 128, SCE_CTRL_CROSS); CHECK(Mouse());
		Menu(false); Poll(128, 128, SCE_CTRL_CROSS); Menu(true);
		Poll(128, 128, SCE_CTRL_CROSS, 3); CHECK(!Mouse() && !Key(VK_RETURN));
		// The system keyboard flushes input; its confirm press is not a click.
		Poll(); Poll(255, 128, 0, 5); Poll(128, 128, SCE_CTRL_CROSS); CHECK(Mouse());
		g_keyboard_open = true; Poll(128, 128, SCE_CTRL_CROSS); g_keyboard_open = false;
		Poll(128, 128, SCE_CTRL_CROSS); CHECK(!Mouse());
	} else if (!strcmp(test, "worn_stick")) {
		// A stick that rests outside the dead zone is not locked out forever.
		Poll(154, 128, 0, 5); Menu(true); Place(400, 300);
		Poll(154, 128, 0, 60); CHECK(Cursor().X == 400);
		Poll(255, 128, 0, 5); CHECK(Cursor().X > 400);
		Poll(154, 128, 0, 5); Menu(false);
		Poll(154, 128, 0, 5); CHECK(!Aim());
		Poll(0, 128, 0, 3); CHECK(Aim());
	} else if (!strcmp(test, "eva_pages")) {
		// Select and the D-pad open the map and the objectives in play only.
		const auto hit = [](int key) { return (DirectInput::Get_Button_Value(key) & DirectInput::DI_BUTTON_HIT) != 0; };
		Poll(); Poll(128, 128, SCE_CTRL_SELECT | SCE_CTRL_UP); CHECK(!hit(DIK_M) && !hit(DIK_O));
		g_game = &g_game;
		Poll(); Poll(128, 128, SCE_CTRL_UP); CHECK(!hit(DIK_M) && !hit(DIK_O));
		Poll(); Poll(128, 128, SCE_CTRL_SELECT); CHECK(!hit(DIK_M) && !hit(DIK_O));
		Poll(128, 128, SCE_CTRL_SELECT | SCE_CTRL_UP); CHECK(hit(DIK_M) && !hit(DIK_O));
		Poll(128, 128, SCE_CTRL_SELECT | SCE_CTRL_UP); CHECK(!hit(DIK_M));
		Poll(); Poll(128, 128, SCE_CTRL_SELECT);
		Poll(128, 128, SCE_CTRL_SELECT | SCE_CTRL_DOWN); CHECK(hit(DIK_O) && !hit(DIK_M));
		Poll(); Menu(true); Poll(128, 128, SCE_CTRL_SELECT);
		Poll(128, 128, SCE_CTRL_SELECT | SCE_CTRL_UP); CHECK(!hit(DIK_M) && !hit(DIK_O));
	} else return 2;
	return 0;
}
'''

CASES = ('moves', 'frame_rate', 'noise', 'clamp', 'confirm', 'touch', 'handover', 'worn_stick',
         'eva_pages', 'peek_timing', 'peek_lost', 'multi_touch', 'touch_gap', 'rear_toggle',
         'rear_gap', 'rear_focus', 'handover_reverse', 'handover_push', 'handover_ramp',
         'movement_axes', 'camera_axes')


class VitaMenuPointerTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temporary = tempfile.TemporaryDirectory(prefix='renegade-menu-pointer-')
        folder = Path(cls.temporary.name) / 'platform'
        developer = Path(cls.temporary.name) / 'developer'
        folder.mkdir()
        developer.mkdir()
        shutil.copy(ROOT / 'port/developer/campaign_pilot.h', developer)
        for name, text in STUBS.items():
            path = folder / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)
        for name in REAL_HEADERS:
            shutil.copy(PLATFORM / name, folder / name)
        shutil.copy(ROOT / 'staging/combat/directinput.h', folder / 'directinput.h')
        shutil.copy(SOURCE, folder / 'renegade_directinput.cpp')
        dik = (ROOT / 'port/compatibility/include/dinput.h').read_text()
        keys = [line for line in dik.splitlines() if line.startswith('#define DIK_')]
        win32 = (ROOT / 'port/compatibility/include/win32_compat.h').read_text()
        keys += [line for line in win32.splitlines() if line.startswith('#define VK_')]
        (folder / 'dinput.h').write_text('#pragma once\ntypedef unsigned char BYTE;\n'
            'extern BYTE RenegadeVitaWWUIKeyState[256];\n' + '\n'.join(keys) + '\n')
        (folder / 'harness.cpp').write_text(HARNESS.replace('// INSERT_SLIDER_PROBE', slider_probe()))
        cls.binary = folder / 'pointer'
        subprocess.run(['g++', '-std=gnu++17', '-g', '-fsanitize=address,undefined', '-D__vita__',
            '-DRENEGADE_VITA_PORT=1', '-DRENEGADE_A4_ORIGINAL_FRONTEND=1', '-DRENEGADE_VITA_M00_DEMO=0',
            '-DRENEGADE_VITA_FRONTEND_SINGLEPLAYER=1', '-DRENEGADE_VITA_FRAME_PROFILE=1',
            '-I', str(folder), str(folder / 'harness.cpp'), str(folder / 'renegade_directinput.cpp'),
            '-o', str(cls.binary)], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.temporary.cleanup()

    def test_menu_pointer(self):
        for case in CASES:
            with self.subTest(case=case):
                result = subprocess.run([str(self.binary), case], capture_output=True, text=True)
                self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


if __name__ == '__main__':
    unittest.main()
