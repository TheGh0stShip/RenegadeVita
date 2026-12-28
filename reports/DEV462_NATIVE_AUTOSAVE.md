# Native campaign autosaves on PS Vita and PSTV

December 28, 2026 · A3.5-dev462 · Internal alpha

The original engine still takes the snapshot. The player build now
hands the finished buffer to the existing save writer so the next
frame can run while the card flushes and replaces the file. A failed
autosave queues a warning for visible gameplay. Public downloads are
unchanged.

## What the player gets

The [original game mode](../staging/commando/combatgmode.cpp)
waits for a living player in the running single-player session.
Quicksaves and autosaves share one writer. A second automatic request
stays queued. A quicksave during an unfinished autosave reports that
saving is still in progress. Only a completed quicksave changes the
next A/B slot.

The game thread still serializes the world. If background writing
cannot start, the [file factory](../port/filesystem/renegade_file_factory.cpp)
can finish synchronously. A successful handoff says nothing about
whether the file reached storage. The game keeps ownership through
a menu wait timeout and checks the eventual result.

The intended warning failed on PSTV. Dev462 tried to use the desktop
text display, which had no active instance. The save code recorded
the failure and queued the warning, but it never reached the player.
[Dev464](DEV464_AUTOSAVE_WARNING.md) uses the original campaign window
instead. A newer success or a mission reset cancels a pending warning.
The [text cache](../staging/commando/textdisplay.cpp) also drops
old lines after a flush or expiry.

[Dev465](DEV465_NATIVE_DISPLAY.md) addresses the underlying console
layout mismatch in the text display. It also cancels an unconsumed
level-entry request on an in-session Restart.

## Two matched PSTV transitions

The same private late M02 save was loaded on both builds. Each test
resumed normal play, used one 1.6-second movement, finished M02,
continued from the score screen and let the full M03 movie play.
Both builds retained M02 rank 2 and M13 rank 3. Neither used the
development pilot. The saved start excludes the earlier part of M02.

| One normal write per build | Dev461 | Dev462 |
| --- | ---: | ---: |
| M03 autosave bytes | 765,634 | 765,634 |
| Open and write, ms | 77.508 | 81.664 |
| Flush and close, ms | 158.823 | 156.710 |
| Replace, ms | 53.147 | 45.410 |
| Total storage operation, ms | 289.478 | 283.784 |
| First simulation step, ms | 402 | 212 |
| First full frame behind loading picture, ms | 465 | 446 |
| First three hidden frames, ms | 581 | 562 |

Dev462 returned from the autosave call at 110 ms with the write still
pending. The file reached storage before the second simulation step
reported completion. The simulation step took 190 ms less, while
the whole first frame took 19 ms less. Storage and rendering overlap.
These two observations cannot establish a visible speedup or a
distribution of frame times. A separate dev461 rank-refusal run spent
1,333.128 ms on storage, including 1,205.103 ms flushing and closing.
That run is excluded from the comparison.

Both files identify M03 with matching descriptions and no objectives
at snapshot time. They have distinct hashes. In each session the
player had control on the first normal frame. A cold launch of each
build loaded the actual file from slot 0. Moving to slot 02 and
back confirmed the selection. Both restored the original character
at the same position with full health and frame-zero control.
The saved bytes matched before and after each reload. Each test
ended with two saves and three configuration files restored and
verified. The two private receipts each cover 72 files and 86
log entries.

## Host and package checks

The final run passed 372 focused tests, 1,430 tests in 190 additional
modules and the separate cinematic save round trip. The
[writer tests](../tools/test_quick_save_writer.py) exercise the original
save owner, failure during open, direct completion, delayed completion,
a new request after restart, hidden and suspended frames, dialog
transitions and a refused temporary write. They include address,
undefined-behavior and thread sanitizer runs.

The canonical build ran current host contracts and reused the earlier
dev318 integrated host log. All 838 staging patches applied at zero
fuzz. The ARM package passed 19 identity checks and all 18 manifest
checksums. Its seven entries contain no retail data or saves.
Development checkpoints and the demo were off. The installed Vita3K
executable matched the VPK. The emulator was left closed.

| Evidence | SHA-256 |
| --- | --- |
| Player VPK | `5a81683fa0bdf070b0f4f0bedc86aae1dc20119f853c9b653d400f45b8565333` |
| Player SELF | `22405aad68d2210589bfa6042fe299c9b0ce6704207ff59c43b022af46b3fad6` |
| Symbol-bearing ARM ELF | `7874ef10f680f7206be6f6b7f6c87aae9718e1a44cd5b7f4acf32100662f2ea4` |
| Starting M02 save | `1df4742a53d98339c2b68c2252bd763500a5cbd8adda9e9617921116a571fe4d` |
| Dev461 normal PSTV receipt | `04061a4075d21ef5a26af89e96fd895d4af490fc58dd37731c597a72a4272593` |
| Dev461 M03 autosave | `90835d16a8d5a67584677e656d844188aa2d5256fed8f8282cdb9af8b80c8717` |
| Dev462 M03 autosave | `b6bea89f72e2d28e73102c2a2b443dd3f1b259b104faed4e238a718a8642fcdd` |
| Dev462 normal PSTV receipt | `dd9add4b9f4c2219166d059991b31b733e9599ebc6460386d2237834994be44b` |
| Dev462 cold launch log | `1bbec6c6c99a2ce91877bd4c8ba478c18918d754b08b48d2bdcee5ed7eab9ee7` |

## Refused write on PSTV

One separate run blocked the temporary autosave path. The writer
reported failure and the game received that result exactly once.
The previous autosave was byte-identical after exit. A manual save
to the empty slot 01 succeeded in 210.062 ms. It contained M03 and
was 804,226 bytes long. The five original files were restored.

**The player warning failed.** Both native sessions had an inactive
desktop text display. No warning submission occurred. The host
test had supplied an instance and missed that dependency. See the
[corrected delivery path](DEV464_AUTOSAVE_WARNING.md).

| Private evidence | SHA-256 |
| --- | --- |
| Refusal receipt | `34e2b919507aa5c1b852463ad1e06401a8209eae3888daceba2d725f7500f8aa` |
| Session log | `9fe59f81bd18594164d2e5b4419c5397dba5710f0a71ffc42c1f83e299620597` |
| Preserved autosave | `ae3dd1bab1b7abe22bf67a211deb53332eaabbd0c0ebf75a0181680183e651a4` |
| M03 manual save | `214acdfb150ecfb6e3488cf69205926878331082fb5d91fa4904e9afbb548b92` |

## Release boundary

The candidate remains in alpha. Check visible warning placement and
legibility, immediate restart, failure during active play and a long
session on each device. A PSTV transition cannot establish handheld
acceptance, a full campaign or retail content parity.
