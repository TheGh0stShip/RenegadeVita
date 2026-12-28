# Renegade Vita controls

Source of truth: `port/platform/renegade_directinput.cpp` (Vita buttons are
converted to the original DirectInput key/axis tables; original Combat `Input`
bindings still own the action) and `port/platform/renegade_vita_tutorial_help.h`
(in-memory English tutorial captions, applied in
`port/platform/vita/a31_vita_runtime.cpp`; retail strings are not changed).
**PSTV** marks DualShock-only inputs (L3/R3, read through Ext2).

## Gameplay (campaign and multiplayer, no dialog open)

| Vita input | Original key/axis | Renegade function |
|---|---|---|
| Left stick | Joystick X/Y slider | Move/strafe; ladder climb; vehicle drive |
| Right stick | Mouse X/Y delta | Look/aim/turn (CCamera) |
| R trigger | Joystick button 1 | Fire primary / place C4 |
| L trigger | Joystick button 0 | Secondary fire: sniper scope on/off, detonate C4 |
| Cross | DIK_SPACE | Jump |
| Circle (hold) | DIK_LCONTROL | Crouch while held (original) |
| Circle (quick solo tap) | DIK_LCONTROL latched | Crouch stays on until the next Circle press, Triangle/Action, a menu/dialog, or an original-state release (vehicle, script control, cinematic, death, new player, beacon fire, locked C4/beacon animation; see below) |
| Triangle | DIK_E | Action/Use: enter vehicle, ladder, talk |
| Square | DIK_R | Reload |
| D-pad Left/Right | DIK_LEFT/RIGHT | Cycle weapons |
| D-pad Up/Down | DIK_UP/DOWN | Sniper zoom in/out |
| START | DIK_ESCAPE | Menu toggle (EVA/pause) |
| Select (tap alone) | DIK_BACK | CyclePog (cycle objectives) |
| Select + Square | DIK_F5 | Quicksave |
| Select + D-pad Up (campaign only) | DIK_M | Pause screen on its Map page |
| Select + D-pad Down (campaign only) | DIK_O | Open Objectives and focus its first visible row when available (dev467) |
| Rear touch | DIK_F | First/third-person toggle |
| Select + Circle (campaign only) | DIK_F | First/third-person toggle (PSTV substitute for rear touch) |
| **PSTV** R3 | DIK_F | First/third-person toggle |
| **PSTV** L3 | DIK_LCONTROL | Crouch |
| Front touch | Mouse cursor + left button | Original cursor/click |

## Multiplayer / Practice chords (Select held; not in campaign missions)

| Vita input | Original key | Function |
|---|---|---|
| Hold Select alone for half a second, then release | DIK_T | Public chat with the Vita keyboard. A short tap still cycles the player list. |
| Select + Triangle | DIK_T | Public chat |
| Select + Circle | DIK_Y | Team chat |
| Select + Square | DIK_F7 | Team info |
| Select + Cross | DIK_F8 | Battle info |
| Select + D-pad Up | DIK_F9 | Server info |
| Select + L (+ command) | DIK_CONTROL/RCONTROL + 1-0 | Radio page 1 |
| Select + R (+ command) | DIK_ALT/RMENU + 1-0 | Radio page 2 |
| Select + L + R (+ command) | Ctrl+Alt + 1-0 | Radio page 3 |

Radio command buttons (while a radio page is held): D-pad Up/Down/Left/Right =
1/2/3/4, Triangle/Circle/Cross/Square = 5/6/7/8, left stick up = 9, left stick
down = 0. Ordinary gameplay input is suppressed while a chord or radio page is held.

## Menus and dialogs (frontend, EVA, DialogMgr)

| Vita input | Original key | Function |
|---|---|---|
| D-pad | VK_UP/DOWN/LEFT/RIGHT (+ DIK arrows) | Focus navigation; held arrows repeat in lists, sliders and text |
| Right stick | Mouse cursor position | Moves the original cursor; hovering a menu entry focuses it |
| Cross (D-pad, Select or touch used last) | VK_RETURN (+ DIK_SPACE) | Accept/activate the focused control, toggle a check box, change a key binding |
| Cross (right stick used last) | Left mouse button | Click under the cursor; hold to drag sliders, scroll bars and the map |
| Circle | VK_ESCAPE | Back/cancel (also dismisses connecting popup) |
| Square | VK_F6 | Dialog F6 action |
| Select | VK_TAB | Tab focus |
| START | DIK_ESCAPE (frontend), VK_PAUSE | Menu toggle; pressing and releasing it on the EVA or C&C reference screen resumes play. Popups ignore it. |
| L / R triggers | VK_PRIOR/VK_NEXT (+ joystick buttons 0/1) | Page a list or text; bindable in controls dialog |
| Front touch | Mouse cursor + left click | Point and click |

The left stick has no function in dialogs.

Menu pointer (`port/platform/renegade_vita_menu_pointer.h`): 0.15 radial dead
zone, response exponent 1.6, 720 panel pixels per second at full tilt, ramped
from 35 % over 0.3 s. The ramp is integrated over the frame time, so the
distance does not depend on the frame rate, and each axis is scaled so that the
800x600 dialogs stretched over 960x544 give one speed on the glass. The cursor
stays on the screen with the margin `ScreenCursorClass::Render` uses. As in the
original, `DialogMgrClass` shows the cursor for as long as a dialog is open.
A press of Cross keeps the meaning it started with. While a key-binding row
waits for a button Cross is always the key, so it can be bound. A tilt or a
click that is still held when a dialog opens or the last one closes is ignored
until it is released (`RightStickOwner`, `MenuPointer::Leave_Menu`).

Tests: `tools/test_vita_menu_pointer.py` runs the console `DirectInput::Read`
with raw pad samples. `A31_HOST_MENU_POINTER=1` makes the host engine steer the
original main menu, message box, audio settings and key bindings at 60 and 30
frames per second before it loads the map (`a31.menu_pointer_original_dialogs`);
`tools/run_a30_host.sh` includes it.

Up and Down work lists and text, and Left and Right leave them. Left and Right
work sliders, combo boxes and tabs, and Up and Down leave them. In a row of menu
entries Left and Right walk along the row and on to the next control, and Up and
Down leave the row, so the EVA tabs are one press away from its bottom buttons.

On the EVA map, Cross steps through the player and objective markers, centres each
one and shows its description. L and R zoom. Front touch still drags the map.

In the key-binding dialog the D-pad only moves the focus. Cross (or a second tap
or click) makes the focused row show `...` and wait; the next press of Cross, Triangle,
Square, L, R or the D-pad is bound. Select leaves the row unchanged. Fresh
presses publish DIK_SPACE/LCONTROL/E/R/arrows as `LastKeyPressed`. Circle always
closes the dialog.

Look settings, the turret camera check box and bindings are stored in the control
profile under `user/config` when the Controls menu closes.

## Names of buttons in texts

Retail texts that name keys, the mouse or other parts of a PC are replaced
behind `TDBObjClass::Get_String` (`port/platform/renegade_vita_text.cpp`), so
every dialog, hint, caption and loading page gets the same wording. The
English sentences are in `renegade_vita_tutorial_help.h` (campaign) and
`renegade_vita_menu_text.h` (menus, options, network games), with a second
wording where a PSTV differs. They are written with the default buttons;
`Renegade_Vita_Name_Buttons` puts in the ones that are assigned at the time of
the lookup, and `renegade_vita_control_labels.h` holds every name. Other
languages and `Get_English_String` keep the retail text. Key caps painted in
the loading pictures and on the C&C reference page are covered by
`renegade_vita_pad_cap.h`. `tools/test_vita_device_text.py` reads the whole
database, the dialog templates and `campaign.ini` through the table and lists
the few texts that keep a PC word because nothing can show them.

## Text entry

Save names, player names and chat fields (including the in-game chat popup)
open the Vita system IME dialog (`port/platform/vita/renegade_vita_text_entry.cpp`);
game input is blocked while it is open. Confirm/cancel follow the firmware IME.

In multiplayer, incoming messages appear in the HUD without opening the keyboard.
Confirm the draft in the system keyboard, then press Square in the chat field
to send. Cross reopens the keyboard and Circle dismisses the popup.

## Campaign action coverage (2026-10-07, source audit)

Default bindings come from retail `DEFAULT_INPUT.CFG` (Always2.dat copy, a
keyboard/mouse map) with `A31_Interactive_Configure_Vita_Controls()`
(`port/platform/a31_gameplay_boundary.cpp`) applied on top whenever the
default profile is loaded. `tools/test_vita_campaign_control_coverage.py`
checks that each function below is bound to a key, slider or joystick button
that `renegade_directinput.cpp` actually produces. "Dialog" means a DialogMgr
dialog or the EVA/pause menu is open: gameplay keys, sticks and triggers are
then not gameplay input (single-player Combat is suspended), and Circle/Back
leaves the EVA. All functions are zeroed by the original `Input::Update`
during in-engine cinematics.

| Campaign action | Original function (type) | Retail PC | Vita | In vehicle |
|---|---|---|---|---|
| Move, strafe, climb ladder | MOVE_FORWARD/BACKWARD/LEFT/RIGHT (analog) | WASD | Left stick (0.15 radial dead zone) | Drive; X steers (VEHICLE_TURN copies MOVE_LEFT/RIGHT) |
| Look / aim | WEAPON_UP/DOWN/LEFT/RIGHT (mouse sliders) | Mouse | Right stick | Camera / turret |
| Poke PCT, MCT, console, switch | ACTION (hit); target under reticle within 2 m | E | Triangle | Exits vehicle |
| Enter vehicle, incl. passenger seat | ACTION via TransitionManager | E | Triangle | Triangle exits |
| Get on a ladder | ACTION in ladder zone; exits are automatic | E | Triangle, then left stick | n/a |
| Jump onto ledges | JUMP (hit) | Space | Cross | Aircraft up (not used in campaign) |
| Crouch | CROUCH (held) | C | Circle hold, or tap to latch; PSTV L3 | Latch never stays on; a held Circle still feeds the original key (ground vehicles lose ~29% throttle, see below) |
| Crouch-jump | CROUCH held + JUMP (no extra height in original) | C+Space | Tap Circle, then Cross; or Circle+Cross together | n/a |
| Fire; place timed/proximity C4 | FIRE_WEAPON_PRIMARY (held) | LMB | R trigger | Fires vehicle weapon |
| Detonate remote C4 | USE_WEAPON (hit, copied from secondary fire), remote C4 selected | RMB | L trigger tap | n/a |
| Deploy ion/nuke beacon | FIRE_WEAPON_PRIMARY, one press: arming goes on by itself (weapons.cpp Fire_Beacon, no charge time); HumanState must be UPRIGHT (not airborne/animating) | LMB | R trigger, then stand still; a latched crouch is released the moment R is pressed with a beacon equipped | n/a |
| Cancel beacon arming | Any move, jump, weapon switch, reload, use or action while arming | Move | Left stick (ammo returned) | n/a |
| Sniper scope on/off | USE_WEAPON (hit) on a snipe weapon | RMB | L trigger tap | n/a |
| Sniper zoom in/out | ZOOM_IN/ZOOM_OUT (held, only while scoped) | Wheel, T/G | D-pad Up/Down | n/a |
| Pick weapon (C4, beacon, sniper) | NEXT/PREV_WEAPON (hit) | Wheel, Enter/' | D-pad Right/Left (cycle) | Single weapon |
| Reload | RELOAD_WEAPON (hit) | R | Square | n/a |
| First/third person | FIRST_PERSON_TOGGLE (hit) | F | Rear touch; Select+Circle; PSTV R3 | Works |
| Cycle objective marker | CYCLE_POG (hit) | Backspace | Select tap | Works |
| EVA / pause (objectives, map, data, save, load, options, quit) | MENU_TOGGLE (hit) | Esc | START; tabs by touch or D-pad+Cross; Circle leaves | Works |
| EVA map / objectives directly | EVA_MAP_SCREEN / EVA_OBJECTIVES_SCREEN (hit) | M / O | Select + D-pad Up / Down; the direction does not zoom the scope then | Works |
| Quicksave | QUICKSAVE (hit) | F6 | Select+Square | Works |
| Load after death | Original death dialog | Mouse/keys | D-pad, Cross, Circle, touch | n/a |
| Skip movie | Bink owner | Esc | START, Cross, Circle or Triangle | n/a |

Not reachable from a Vita button, and not needed to finish the campaign:
SELECT_WEAPON_0-9 (number keys; cycle instead), EVA_MISSION_OBJECTIVES_TOGGLE (Tab;
deliberately unbound and test-locked, so the in-game objectives overlay is
not shown; the EVA Objectives tab under START lists the same objectives),
HELP_SCREEN (F1; EVA Help button), WALK_MODE (Shift; the stick is analog),
TURN_AROUND (X), CURSOR_TARGETING (V) and VEHICLE_TOGGLE_GUNNER (Q; only
matters with a second occupant, which is a multiplayer case). DIVE and
DROP_FLAG are unbound in retail too. The original has no flashlight or
binocular function and cannot skip in-engine cinematics.

Fixes in this audit:

- Loading the default profile from the Controls Save/Load page, or deleting
  the current custom profile, reloaded the retail keyboard map without the
  Vita bindings. The left stick, triggers, crouch, weapon cycling and zoom
  then did nothing. `commando-a37-default-input-profile-vita-mapping.patch`
  reapplies the Vita mapping in `InputConfigMgrClass::Load_Configuration`
  whenever the loaded profile is the default one, before the Controls UI
  reloads.
- Crouch is hold-only in the original, and the right thumb cannot hold
  Circle while aiming with the right stick (handheld has no L3). A quick solo
  Circle tap (under 250 ms, without Cross, Square, Select or START) now
  latches the original crouch key. Holding Circle still works as before.
  Pressing Circle again, Triangle/Action (vehicle entry, ladder, poke), or
  opening any dialog, chord or IME releases the latch. A one-shot breadcrumb
  "Circle tap latched original crouch key DIK_LCONTROL" records first use.
  A Circle that was already down when gameplay input returned (closing the
  EVA or a dialog with Circle) is a hold only and never latches, even if it
  ends inside the tap window.

Crouch latch release from original state (2026-10-07). `DirectInput::Read`
asks `A31_Interactive_Sample_Crouch_Player_Context()` (read-only, in
`port/platform/a31_gameplay_boundary.cpp`) for the star's state while
ordinary gameplay input is active, and `RenegadeVitaInput::CrouchContextGate`
(`renegade_vita_input_contract.h`) turns it into a reason mask that clears the
latch and keeps any tap under that condition from latching. A physically held
Circle (and PSTV L3) still feeds the original momentary crouch key. Values are
the previous frame's, because `Input::Update` runs before the star's `Think`.

| Condition | Observable signal (original state) | Why |
|---|---|---|
| Vehicle, any seat, incl. scripted entry | `SoldierGameObj::Get_Vehicle() != NULL` or HumanState `IN_VEHICLE` | `FollowInputActionCodeClass::Act` normalizes forward/left by the length of (forward, left, MoveUp-MoveDown) and MoveDown is the crouch key, so a held key costs ~29% throttle |
| Script took control | `!SmartGameObj::Is_Control_Enabled()` (script `Control_Enable(star, false)`) | Control must come back with the player standing |
| Cinematic | `CCameraClass::Is_In_Cinematic()` (camera hosted on a model) | `Input::Update` zeroes every function during cinematics, so the latch would otherwise re-crouch the player afterwards |
| Death | `Is_Dead()` or `Is_Destroyed()` (HumanState `DEATH`/`DESTROY`) | Corpse state must not carry a held key into the next life |
| Respawn, restart, load | star object ID or address changes; no star at all; `Post_Load_Level` and round exit already `Input::Flush()` | A new player starts standing. EVA/death dialogs also reset the latch while open |
| C4 placement, beacon arming, transitions, script animations | `Is_State_Locked()` (HumanState locked scripted/transition animation) | Both deploy paths lock the state with a scripted animation; the player stands afterwards |
| Beacon fire | current weapon hold style `WEAPON_HOLD_STYLE_BEACON` and R trigger down | Insurance that the M13 ion beacon is never deployed from a latched crouch |

Each reason that ends an active latch writes one breadcrumb
"crouch latch released by original player state mask=NNNNNNNN" (bit 0 no
player, 1 new player, 2 vehicle, 3 control disabled, 4 cinematic, 5 dead,
6 scripted animation, 7 beacon fire).

Beacon note: reading the original source, `WeaponClass::Update_State` only
requires `SoldierGameObj::Is_Upright()` (HumanState `UPRIGHT`) to charge a
beacon, and crouch is a separate `CROUCHED_FLAG`, so a crouched soldier is
still upright. The earlier "beacons will not deploy while crouched" statement
was not supported by the source; the release above is kept as cheap insurance
because the M13 finale depends on the ion beacon. Hardware has not checked
either way. `tools/test_vita_campaign_control_coverage.py` locks the signals
and these original-source facts.

Remaining risks (need hardware): the tap window and latch feel; release
decisions use the previous frame's star state (one frame late at most);
planting C4 or arming a beacon stands the player up (the locked animation
releases the latch), which a player sneaking with a latched crouch may not
expect; a held Circle in a ground vehicle still applies the original
throttle scaling (only the latch is blocked); accidental rear-touch camera
toggles; Select+Square is a stretch for one thumb (the EVA Save button is the
alternative).
