# Native text display and campaign Restart

December 28, 2026 · A3.5-dev465 · Internal alpha for PS Vita and PSTV

## Why the display stayed off

The [dev464](DEV464_AUTOSAVE_WARNING.md) PSTV log recorded a nonexclusive
console, yet neither of two campaign sessions registered a text display.
The build dependencies and both ARM executables isolate the cause.
A quoted include in [TextDisplay](../staging/commando/textdisplay.cpp)
and [MultiHUD](../staging/commando/multihud.cpp) found the desktop
declaration beside those files. The Vita runtime allocated one byte
for the [native console](../port/compatibility/include/a31_console_stub.h).
The desktop field lay 276 bytes from the beginning of that object.

| ARM function | dev464 byte offset | dev465 byte offset |
| --- | ---: | ---: |
| TextDisplay initialization | 276 | 0 |
| TextDisplay shutdown | 276 | 0 |
| MultiHUD initialization | 276 | 0 |

The [staging patch](../port/patches/commando-a49-display-console-boundary.patch)
uses the same Vita declaration as the runtime. It also sets the scroll
offset to zero before loading can render the first frame. The original
text handler receives explicit script display calls. The campaign
message window still owns autosave warnings. EVA and mission help
have their own presentation paths.

## What Restart keeps

A campaign level change can request an autosave while an earlier
write still holds the card. Restart in the same process can replace
the world before that request runs. The
[native restart branch](../port/platform/vita/a31_vita_runtime.cpp)
now discards that one unconsumed request. A write already underway
retains its own snapshot and can finish. The normal level handoff
still requests exactly one save.

The [host regression](../tools/test_quick_save_writer.py) held the
writer across both cases and checked two eligible ticks after release.
It found no replacement-world autosave after Restart. The interrupted
handoff is a source and host result. A physical restart without a
pending save cannot demonstrate that race.

## M03 on the physical PSTV

The original Load Game menu opened the same private slot used in the
[dev457 restart test](DEV457_RESTART.md). In that build the display
handler was absent. Dev465 registered the handler after font setup
and called the text renderer on the first presented gameplay frame.

| Frame | Observation |
| ---: | --- |
| 0 | The saved M03 world returned control with three objectives. |
| 441 | The player died. |
| 628 | One confirmation on Restart in dialog 196 loaded the original M03 level. The new world rendered with control and no objectives yet. |
| 1,481 | The first objective appeared during the introduction. |
| 1,773 | The second objective appeared. |
| 2,590 | After resuming from EVA, the game returned to the menu and released the display before shutting down the font catalog. |

EVA listed two rows. It opened on pending secondary objective 1001
with a label, status and description. The game records the selection
when EVA opens. This run did not identify the other row. Both worlds
reached their first render. No campaign save write occurred.

The two original saves and three configuration files matched their
backups. The device specialist verified the temporary slot against
its source before removing it, released all inputs and confirmed
that the PSTV was idle on dev465. The private receipt covers 34
files and 55 log entries.

The display call does not establish glyph visibility or placement.
Check the screen in gameplay and offline Practice, including player
names. Handheld testing and the [campaign beta gates](campaign/BETA_READINESS.md)
remain open.

## Validation

The host passed 308 focused tests and 1,431 tests across 190 additional
modules. A separate address and undefined-behavior sanitizer run exercised
both staged display owners with substitute font and renderer backends.
Two normal sessions around an exclusive-console session initialized
and released their resources correctly.

The canonical build passed the current contracts and reused the retained
dev318 integrated host log. All 839 patches staged with zero fuzz.
The ARM package passed 19 identity checks and all 18 manifest checksums.
The seven-entry VPK excludes retail data and saves. The demo and
development checkpoints were off. The installed Vita3K executable
matched the packaged SELF. Vita3K stayed closed.

| Artifact | SHA-256 |
| --- | --- |
| VPK | `0391469241d2e3c0c1e1139e60ce5d649e47e8d007b8fd368b4e407101ba5f35` |
| SELF | `7917f2aadd468d6a17f733531f3d3979a8d27393fef17392c78085ef95298865` |
| ARM ELF | `b0e3b0c4b6df77365e670822b62af173d815cad67b9cc08ea63342319f1df6da` |
| Previous ARM ELF | `74cf1cdc97cfb171da7924c099632baffdb3eb1aefb00e7436b87cf553dd4023` |
| PSTV receipt | `959f03bb9da947c9f0fddb46da11846afc92c03cb31b4d6324515b50872f23e7` |
| PSTV session | `62813a2fffcca612ce99b98fb08314aa6813ca9e38a6ccc531bd98e118bd6d57` |
