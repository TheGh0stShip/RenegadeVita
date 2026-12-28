# Quicksave feedback during gameplay

December 28, 2026 · A3.5-dev466 · Internal alpha for PS Vita and PSTV

Use **Select + Square** during a campaign. Wait for the result before
leaving the mission. A message that the card is busy means the new
request was declined. Press the shortcut again when the write finishes.

| Player action or result | Response |
| --- | --- |
| A quicksave reaches the card | The original localized confirmation appears in the campaign window. The next slot changes. |
| The write fails | The window reports the failure and suggests checking free space. The next slot stays the same. |
| An earlier write still owns the card | The window asks the player to wait and retry. |
| The player has died | The game reports “Cannot save after death.” The original death menu still offers Restart and Load Game. |
| Another game state prevents a save | The game reports that a quicksave is unavailable. |

## Why the HUD lost messages

The [earlier PSTV test](DEV454_DEATH_RECOVERY.md) showed a real gap
between death and the popup. The original save function rejected a
request in this interval without telling the player. The ordinary
[HUD](../staging/combat/hud.cpp) hides its help field while the player
is dead. During normal play a save result could also replace the one
hint used by [mission scripts](../staging/scripts/Mission01.cpp).

The [save owner](../staging/commando/combatgmode.cpp) now appends a
line to the existing [campaign window](../staging/combat/messagewindow.cpp).
It requests four seconds of display time. Other messages and opening a
dialog can shorten that interval. The game records acceptance when the
log grows and the window has data. If the window is unavailable, only a
living player with an empty help field can receive the HUD fallback.
A refused request never starts a write. The [rotation rules](DEV447_QUICKSAVE_ROTATION.md)
and the [autosave warning](DEV464_AUTOSAVE_WARNING.md) are unchanged.

## M03 on the physical PSTV

The test loaded the same private M03 save used for the
[dev465 restart](DEV465_NATIVE_DISPLAY.md). The character died at
frame 558. Before the popup opened, one 125 ms **Select + Square**
press reached the original save function.

| Log line | Observation |
| ---: | --- |
| 1,738 | One quicksave request reached the game. |
| 1,739 | The player was dead. The save function refused the request. |
| 1,740 | The text window measured its content. |
| 1,741 | The message window accepted a single line. |
| 1,762 and 1,779 | The renderer reported frame 720 and a display update at frame 721. |
| 1,788 | The original death popup opened at frame 765. |
| 2,125 | The title exited cleanly. |

Neither quicksave slot nor a rotation record appeared. The game
made no save write. Two ordinary settings writes left the file
unchanged. The device specialist verified both original saves and
three configuration files, removed the byte-matched temporary slot,
released inputs and confirmed the PSTV was idle on dev466. All 49
partial log samples matched the completed session. The receipt covers
28 files and 42 selected lines.

The log establishes message acceptance and a later frame. It cannot
show the text's size, placement or duration on screen. Inspect the
message during death and alongside mission hints on both devices.
The [campaign beta criteria](campaign/BETA_READINESS.md) remain open.

## Host and package checks

The host passed 308 focused tests and 1,431 tests in 190 additional
modules. The [sanitizer test](../tools/test_quick_save_writer.py)
uses the staged game functions with a test message window and an
existing mission line. It checks the translated confirmation, busy
card, failed write, death, missing player and unavailable window.
It checks that existing help survives and only an empty help field
on a living player can receive the fallback. The separate
[rotation test](../tools/test_vita_user_settings.py) uses the original
slot decisions with the actual registry and file replacement code.

The canonical build ran current contracts and reused the retained
dev318 integrated host log. All 840 patches staged at zero fuzz.
The ARM object calls the original message window. The ELF contains
the four new notices in UTF-16. The package passed all 19 identity
checks and 18 manifest checksums. Development checkpoints and demo
mode were off. The VPK contains seven files and excludes game data
and saves. Vita3K installed the matching SELF and stayed closed.

| Artifact | SHA-256 |
| --- | --- |
| VPK | `0bb7a5001db2039bde30d2f164d35e511742129547b53435b143830e77cdfc0f` |
| SELF | `87baa62bd049790bdb7fce5b994254a0b3f2f54f9cb57a17707fee6ffaae8696` |
| ARM ELF | `2e5af56fde250b4db318e4994190cec41da05020c74d8c8097adfa2d60e811af` |
| PSTV receipt | `5aa947967c50f5c5377e4de1e27585baf8e4bab44f35a89968895a38fa2b1b45` |
| PSTV session | `daffcbb51f5d7faeac3557f6fa9d99c7db9db8049cd1b324d65e5050dc16ead8` |
