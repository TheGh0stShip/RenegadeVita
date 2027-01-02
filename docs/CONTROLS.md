# Controls

## How the game picks the prompts

**[Dev541](releases/A3.5-dev541.md)** detects the console and adapts English prompts to your button assignments. [Dev419](releases/A3.5-dev419.md)
detects the PSTV for controller input. It can still show handheld labels
such as “Rear touch” on a TV, as well as the original PC instructions.
[Dev433](releases/A3.5-dev433.md) also uses the model and your current
button assignments to choose English prompts in menus and tutorials.

The same VPK runs on both devices. On the first lookup the game asks the
system for its [hardware model](../port/platform/renegade_directinput.cpp#L808-L818)
and remembers the answer until exit. A paired controller, USB capture or
external display does not select a different layout.

**Default campaign controls and labels in dev541 and dev433**

| Action | PS Vita | PlayStation TV |
| --- | --- | --- |
| Shoulders | L and R | L1 and R1 |
| Change camera | Rear touch or Select + Circle | R3 or Select + Circle |
| Crouch | Circle | Circle or hold L3 |

On PSTV the extra controller read supplies L2, R2, L3 and R3. L2 and R2
share the L1 and R1 assignments respectively. The game uses your
[current bindings](../port/platform/renegade_vita_control_labels.h) when
it builds [English prompts](../port/platform/renegade_vita_text.cpp).
Cross and Circle still confirm and go back in fixed menus.

Two short labels in dev541 can still say **L stick** after you remap
movement. These appear in Help and on the tutorial loading screen.
Check your assignments in Controls if the labels disagree.

The game looks up device-specific replacements for English strings.
Other languages can still show the original PC instructions. Help and
loading-screen overlays have their own English labels.

## Default controls

At a ladder, press **Triangle** near it and move with the left stick.
Use this table for the source mappings. Full physical verification is pending.

| Vita input | Intended function |
| --- | --- |
| Left stick | Original movement sliders: forward/back and strafe |
| Right stick | Look around. On dev433 and newer, move the cursor in menus and dialogs. |
| Cross | Jump or confirm. On dev433 and newer, click under the cursor if you used the right stick last. |
| Circle | Crouch (hold, or quick tap to toggle) / back in UI contexts |
| Square | Reload |
| Triangle | Action/use/interact, including [exiting a vehicle](../reports/campaign/M02_READINESS.md) |
| D-pad Left / Right | Previous / next weapon in gameplay; WWUI focus navigation in menus and open dialogs |
| D-pad Up / Down | Sniper zoom in / out in gameplay; WWUI focus navigation in menus and open dialogs |
| Left shoulder | Original joystick button 0 / secondary-fire path |
| Right shoulder | Original joystick button 1 / primary-fire path |
| Front touch | Move the WWUI mouse cursor and tap to left-click |
| Rear touch pad | First-person / third-person camera toggle |
| Select | Tap in campaign: next objective marker. In menus: next UI focus group. Not a system screenshot control |
| Select + Square | Campaign quicksave |
| Select + Circle | Campaign camera toggle on Vita and PSTV |
| Select + D-pad Up / Down | Campaign: EVA map / EVA objectives |
| Start | Open EVA in campaign |
| L3 / R3 | PSTV only: crouch while held / camera toggle |

## Invert vertical look

Open **Options → Controls**. The setting is on the fourth tab. On **dev433 for PSTV**, you can get there from a fresh main menu by pressing **Down 4 times**, then **✕ twice**.

- **Dev419 on Vita** — Open **Look/Mouse → Invert Mouse Look** and tap the checkbox on the touchscreen. Cross alone won’t toggle it.
- **Dev419 on PSTV** — If [Sony’s touch pointer](https://manuals.playstation.net/document/en/pstv/game/touchpointer.html) is available, hold **PS** and enable **Use Touch Pointer in Games**. Press **L3**, move the pointer with the left stick and press **L2** on the checkbox. If the pointer is unavailable, [dev541](https://github.com/TheGh0stShip/RenegadeVita/releases/tag/A3.5-dev541) supports the D-pad method below.
- **Dev433 and newer on either system** — From the first tab, tap **Right three times**, then **Up four times** to reach **Look → Invert Look**. Press **Cross (✕)** to toggle the checkbox.

Press **Circle (○)** to save and go back. With the box checked, pushing the right stick up looks down. Uncheck it to restore normal vertical look. Left and right stay the same.

On PSTV I checked that [dev433 saves the setting across restarts](../reports/DEV519_LOOK_AND_OBJECTIVES.md#right-stick-direction). I also [tested both profiles in gameplay on internal dev520](../reports/DEV520_DIALOGUE_AND_VISIBILITY.md#invert-look-in-gameplay).

[Internal dev522](../reports/DEV522_RETAIL_FONTS.md) keeps pending Look edits when you confirm a button reassignment. Dev541 includes this fix. In dev419 and dev433, save Look changes with **Circle** before reassigning a button.

## Campaign and menus

In [internal dev491](../reports/DEV491_ANALOG_CONTROLS.md), a light sideways push moves the player as readily as a light forward push. Short right-stick nudges turn the view even when you recenter between them. These changes have been tested on PSTV. They are absent from dev419 and dev433.

- In a dialog, use the D-pad to move focus, Cross to confirm and Circle to back out. Close the dialog to restore gameplay input.
- On dev433 and newer, move the cursor with the right stick and press Cross to click. Hold Cross and move the stick to drag a slider, a scroll bar or the map. The next D-pad or Select press returns Cross to the focused control.
- When a menu opens or closes, center the right stick to start moving again. Internal dev448 also accepts a clear reversal or stronger push immediately. Holding the same tilt still leaves the cursor or camera at rest.
- On internal dev448, lift all fingers from the rear panel before tapping again to change the camera. Keeping a finger down through a menu or a missed sample should produce no extra toggle. Both changes passed simulated input tests. Handheld verification is pending.
- On internal dev446 the first finger controls a drag. Lifting that finger releases the button where it was. Lift all fingers before starting another drag. This passed simulated touch tests. Handheld confirmation is pending.
- In a list, Up and Down select and Left and Right leave the list. On a slider, Left and Right change the value. Hold a direction to repeat it.
- Start opens the EVA and closes it again.
- The EVA Help button shows these controls for the device in use. The tutorial names the same buttons.
- Cross toggles a check box. On a key binding, press Cross and then the button you want.
- On physical dev282, Circle opened the main menu Quit confirmation and Cross exited cleanly. [Startup test](../reports/DEV282_PHYSICAL_STARTUP.md)
- Choose **Empty Slot** to keep a save out of the quicksave rotation. [Internal dev468](../reports/DEV468_MANUAL_QUICKSAVE.md) protects a manual overwrite of A or B from the next quicksave.
- If **Save recovery** appears, keep both files and save elsewhere. See [interrupted saves](TROUBLESHOOTING.md#a-save-disappears-after-an-interrupted-write).
- In [internal dev466](../reports/DEV466_QUICKSAVE_FEEDBACK.md), check the campaign message window after **Select + Square**. If the game is still saving, wait and try again. Once the character has died, use **Restart** or **Load Game**.
- A physical dev265 quicksave succeeded in M02. Dev269 reloaded M02 separately. Dev446 PSTV saved and reloaded M02 in a vehicle. Back up the entire `ux0:data/renegade/user/` folder to keep [slot preferences](../reports/DEV447_QUICKSAVE_ROTATION.md) with your saves.
- In internal dev467, **Select + Down** opens the objectives list at the current HUD marker. Release both buttons, then press Up or Down to read another objective. Circle returns to play.
- On [dev446 PSTV](../reports/campaign/M01_READINESS.md), remote Select + Down opened Objectives and Select + Up opened Map. Circle returned to play after each. A physical controller and the handheld touch panel still need separate checks.
- Experimental remote sessions can use Start to disconnect instead of opening EVA. See [multiplayer limits](MULTIPLAYER.md).

## Practice and multiplayer

Hold Select first. These bindings apply during gameplay with dialogs closed.

| While holding Select | Original action |
| --- | --- |
| Triangle / Circle | Public / team chat |
| Square / Cross / D-pad Up | Team / battle / server information |
| L / R / both shoulders | Radio page 1 / 2 / 3 |

For radio commands, keep Select and the shoulder buttons held. Use D-pad Up, Down, Left or Right for commands 1–4. Triangle, Circle, Cross and Square select 5–8. Move the left stick up or down for 9 or 0. Release the command button before changing pages.

### Team commands for added bots in dev556

The following commands apply to the internal development build. In Practice, choose **Left** or **Right** at team selection and confirm with **Cross**. In a LAN match the host controls the bot count. See [setting up a match](MULTIPLAYER.md#setting-up-a-match).

| Buttons held together | What teammates can do |
| --- | --- |
| Select + R + D-pad Right | **Follow Me** asks nearby teammates to escort you. |
| Select + R + Circle | **Cover Me** asks escorts to leave more space. |
| Select + L + Circle | **Stand Clear** releases your escorts. |
| Select + L + D-pad Up | **Needs Repairs** checks whether an engineer is already on the job. |
| Select + L + R + Circle | **Defend the Base** checks whether a defender is responding. |

A nearby bot can decline an order if it has another assignment. A repair or defense request can go unanswered when there is no active job. Follow and cover orders expire after two minutes, when you change teams or respawn, or when the escort loses you. The host tests cover responses from both teams. Live radio delivery and TT server compatibility still need verification.

## Prerecorded movies

In [dev488 and later](../reports/DEV488_MOVIE_FRAMING.md), press **Square** while a movie plays to switch between full-screen playback and the original 4:3 picture. The choice lasts until you close the game. Start, Cross, Circle and Triangle still skip the movie. The older dev419 and dev433 packages predate this option.

## Saved controls

On [internal dev478](../reports/DEV478_PROFILE_DELETION.md),
**Controls → Save/Load → Delete** keeps the selected profile if the
game cannot save the updated list. Once deletion succeeds, the name
field follows the highlighted row. **Empty Slot** clears the name.

[Internal dev477](../reports/DEV477_CONTROL_RECOVERY.md) keeps a secondary
binding across a restart even when its primary slot is blank. If the selected
custom profile cannot load at startup, the game uses the default Vita controls
for that session. Quitting without changing profiles leaves the list alone.

Choosing an unreadable profile in **Controls** keeps your current bindings.
Dismiss **Load failed** and choose another row. After **Save failed**, your
edits may still work in the current session. Check free space and save again
before quitting.

[Installation](INSTALLING.md) · [Report a control issue](https://github.com/TheGh0stShip/RenegadeVita/issues/new/choose)
