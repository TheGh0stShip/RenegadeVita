# Controls

In M01 on dev265, the ladder hint displays E. Press **Triangle** near the ladder and move with the left stick.
Use this table for the source mappings. Full physical verification is pending.

| Vita input | Intended function |
| --- | --- |
| Left stick | Original movement sliders: forward/back and strafe |
| Right stick | Original camera/look sliders |
| Cross | Jump / confirm |
| Circle | Crouch (hold, or quick tap to toggle) / back in UI contexts |
| Square | Reload |
| Triangle | Action/use/interact |
| D-pad Left / Right | Previous / next weapon in gameplay; WWUI focus navigation in menus and open dialogs |
| D-pad Up / Down | Sniper zoom in / out in gameplay; WWUI focus navigation in menus and open dialogs |
| Left shoulder | Original joystick button 0 / secondary-fire path |
| Right shoulder | Original joystick button 1 / primary-fire path |
| Front touch | Move the WWUI mouse cursor and tap to left-click |
| Rear touch pad | First-person / third-person camera toggle |
| Select | Next UI focus group in menus; not a system screenshot control |
| Select + Square | Campaign quicksave |
| Select + Circle | Campaign camera toggle on Vita and PSTV |
| Start | Open EVA in campaign |

## Campaign and menus

- In a dialog, use the D-pad to move focus, Cross to confirm and Circle to back out. Close the dialog to restore gameplay input.
- On physical dev282, Circle opened the main menu Quit confirmation and Cross exited cleanly. [Startup test](../reports/DEV282_PHYSICAL_STARTUP.md)
- A physical dev265 quicksave succeeded in M02. Dev269 reloaded M02 separately. Back up `ux0:data/renegade/user/save/` before changing packages.
- The table describes Vita mappings. Touch input and controller behavior on PSTV need separate confirmation.
- Experimental remote sessions can use Start to disconnect instead of opening EVA. See [multiplayer limits](MULTIPLAYER.md).

## Practice and multiplayer

Hold Select first. These bindings apply during gameplay with dialogs closed.

| While holding Select | Original action |
| --- | --- |
| Triangle / Circle | Public / team chat |
| Square / Cross / D-pad Up | Team / battle / server information |
| L / R / both shoulders | Radio page 1 / 2 / 3 |

For radio commands, keep Select and the shoulder buttons held. Use D-pad Up, Down, Left or Right for commands 1–4. Triangle, Circle, Cross and Square select 5–8. Move the left stick up or down for 9 or 0. Release the command button before changing pages.

These are source mappings. Remote chat, radio delivery and TT server compatibility still need live verification.

[Installation](INSTALLING.md) · [Report a control issue](https://github.com/TheGh0stShip/RenegadeVita/issues/new/choose)
