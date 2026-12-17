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
| Front touch | Original WWUI cursor plus left-click/tap |
| Rear touch | First-person / third-person camera toggle |
| Select | Next UI focus group in menus; not a system screenshot control |
| Select + Square | Original quicksave; fresh creation and original reload passed on Dev116 in Vita3K; existing-slot overwrite remains problematic |
| Start | Open original EVA pause menu; readable menu observed on Dev116; full pause/resume stability remains under test |

Notes:

- In Dev195's experimental remote session, START disconnects and returns to
  the original main menu. It does not open the campaign EVA pause menu.
  Triangle input was delivered at a terminal, but the purchase dialog did not
  appear; purchase interaction is not accepted.

- Front touch is reserved for original mouse cursor and left-click WWUI/terminal interaction.
- A full-port gameplay dialog routes D-pad, Cross and Circle to original WWUI;
  movement, jump, weapon and zoom input are suppressed until it closes. This
  source behavior is not yet verified in a packaged multiplayer run.
- D-pad gameplay input must not leak into camera turning.
- Circle or the original Back control leaves EVA through original Continue_Game. Start no longer requests immediate application exit in the original-frontend route.
- Menu availability depends on the full-port/demo profile and session. The
  tutorial demo's Exit Demo path is not the remote-session pause contract.
- Development checkpoint startup is a separate opt-in build feature; public builds default to leaving it disabled. Save files are never packaged with the demo.
- Rear touch pad remains the gameplay first-person / third-person camera toggle.
- The MP4 recorder's L+Start finalize gesture is separate from normal game input and is unsafe as a capture workaround until Start lifecycle behavior is accepted.
- Vita3K development input uses the native opt-in command sender without requiring focus. Visible capture uses `tools/capture_vita3k_visible_windows.ps1`, which requests no activation and restores window order. Its receipt records whether foreground actually changed during capture. Do not use PrintWindow on the current Qt emulator build; the isolated comparison implicated that capture path.
- Dev116 Vita3K observations confirm Left/Right weapon cycling and readable health, armor and ammo digits. The pending Dev118 source batch replaces 13 English PC-key tutorial hints with Vita wording; other languages retain original translations. Focused tests and affected ARM compilation pass; packaged visual validation remains pending.
