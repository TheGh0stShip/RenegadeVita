# Delivering the autosave warning in native gameplay

December 28, 2026 · A3.5-dev464 · Internal alpha for PS Vita and PSTV

If the card cannot commit a campaign autosave, the player needs to
know before leaving the mission. The intended message is “Autosave
failed. Check free space and save manually.” Use a separate manual
slot and check it in **Load Game** before quitting.

## What the device test caught

[Dev462](DEV462_NATIVE_AUTOSAVE.md) got the failure result right.
A refused temporary write preserved the old autosave and a manual
M03 save succeeded. The message was missing. The desktop text display
had no active instance on the PSTV player build. The host test had
supplied one. An entry in the save log could not show that the player
had been warned. Dev463 inherited the same display dependency.

[Dev465](DEV465_NATIVE_DISPLAY.md) traced the inactive text display
to a desktop field offset in the ARM executable. The campaign window
continues to deliver save warnings independently.

## How the player build handles it

The [save owner](../staging/commando/combatgmode.cpp) records the
failure on the game thread. The [native renderer](../port/platform/a31_gameplay_boundary.cpp)
waits for active gameplay on a presented frame with no open dialog.
Hidden loading frames cannot consume the warning.

The port appends a timed line to the original campaign
[message window](../staging/combat/messagewindow.cpp). It requests
eight seconds of display time. The window applies its normal line
limit and other messages can shorten that time. The warning leaves
the script help field alone. The game acknowledges it only when the
window log grows and there is message data to render. A missing
window or a rejected addition leaves the warning pending. A newer
successful autosave or a mission reset cancels it.

The [host regression](../tools/test_quick_save_writer.py) exercises
the staged save owner and the game's actual presentation condition.
It starts with a mission message, withholds the window, suspends
combat, opens a dialog and rejects an insertion before allowing
delivery. The next presented frame must not duplicate the warning.

## Forced failure on physical PSTV

The test repeated the same late M02 starting save and full movie
used in dev462. Only the vacant temporary path was blocked. The
installed executable matched the VPK. No development pilot ran.

| Observation | Dev462 | Dev464 |
| --- | --- | --- |
| Committed autosave | No | No |
| Old autosave preserved | Yes | Yes |
| Warning accepted after loading | No | Once |
| Manual M03 save in slot 01 | 804,226 bytes | 800,411 bytes |

The dev464 log records one failed replacement at line 3819, followed
by the terminal failure at 3824. The three frames behind the loading
picture ended at 3835. The campaign window accepted the message at
3843, followed by player control on frame zero at 3844. The original
render path, including the message window, completed at 3848.
There was no second warning before exit.

Saving manually took 207.376 ms. The saved bytes matched after exit.
Both temporary slots were checked and removed. The previous autosave,
the other original save and three configuration files were verified.
The PSTV was left idle on dev464. The receipt covers 51 files and
43 selected log entries. No handheld filesystem was accessed.

| Private evidence | SHA-256 |
| --- | --- |
| PSTV receipt | `e7afac2babf7bcfd9e4e1cb1631c507fec451a2942c5fa675ef9a70dcbcbb606` |
| Session log | `bf030dd0a01a5d743b270102caafd5bbe40144f715238876871f07ed244ceb0f` |
| Preserved autosave | `ae3dd1bab1b7abe22bf67a211deb53332eaabbd0c0ebf75a0181680183e651a4` |
| Manual M03 save | `5a36de3dbfa3860a0b0d052c2403f8a3214792899ee13a76ccde4fd08b0873f6` |

## Scope of verification

The final host run passed 378 focused tests and 1,430 tests in 190
additional modules. The canonical build ran current contracts and
reused the retained dev318 integrated host log. All 838 patches staged
at zero fuzz. The player configuration disables development
checkpoints. The seven-entry VPK contains no retail assets or saves.

A recorded message and a completed render call cannot establish
legibility or placement. Check the display on both devices, repeat
during active gameplay and verify recovery after a suspend. The
[campaign beta criteria](campaign/BETA_READINESS.md) remain open.

## Build identity

All 19 candidate identity checks and all 18 manifest checksums passed.
The Vita3K installation matched the packaged SELF. The emulator
was left closed.

| Artifact | SHA-256 |
| --- | --- |
| Player VPK | `0ae92deb2f1a49744c4371c6a15d4e9bb22a79ae65305d8033f77336c38e2dfa` |
| Player SELF | `425eb06441c250ac7d5f70391fe886369bdd84a1d552025b12f21adaa6c8f9ef` |
| ARM ELF | `74cf1cdc97cfb171da7924c099632baffdb3eb1aefb00e7436b87cf553dd4023` |
| Patch inventory | `fcf069467c07ebe79615760b563bcf7c47a1ef95fdf183b479843c9570663f15` |
