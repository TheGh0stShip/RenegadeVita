# Recovering an older save after an interrupted overwrite

December 28, 2026 · A3.5-dev463 · Internal alpha for PS Vita and PSTV

If both a save and its older backup survive an interruption, the
game now keeps the newer file and can put the backup in a free
manual slot. Look for its original description in **Load Game**.
The [recovery guide](../docs/TROUBLESHOOTING.md#a-save-disappears-after-an-interrupted-write)
covers what to do if the backup still cannot be read.

## The fault

A menu checks whether a file exists before it tries to read the
description. The old file factory treated an occupied slot as proof
of a completed write and deleted its `.previous` file. In a host
reproduction, the primary had a readable header and a single changed
byte in the payload. The menu probe discarded the intact backup
before the original integrity check rejected the primary. A failed
retry could also reuse the backup name.

## What changes at startup

The [native runtime](../port/platform/vita/a31_vita_runtime.cpp)
now starts recovery after installing the original file factories.
The [host game](../tools/host_a30_definitions/a31_interactive_main.cpp)
uses the same order. The [file factory](../port/filesystem/renegade_file_factory.cpp)
handles three cases.

| On disk | What the player can expect |
| --- | --- |
| Only the backup remains | The earlier save returns to the missing slot. The usual load checks still apply. |
| Both files exist and the backup passes the engine check | The newer file stays in place. The older file moves to the first free manual slot. |
| The backup is unreadable, no free slot can be established or the move fails | The pair stays in place. Overwriting it is blocked. Choose a different slot. |

Even when the primary also passes the menu check, an older save with
no checksum may still be unusable. The port preserves a readable
backup independently. The two entries can have the same description.
The check uses the original save envelope, required subsystems and
checksum when present. Full mission loading remains a separate test.

An unfinished write and an existing backup both reserve their manual
slot numbers. Probing a file cannot discard its companion. A second
startup sees an ordinary numbered save and creates no duplicate.
An explicit player deletion still deletes the selected slot and its
companions. These changes leave profile files and retail data alone.

## Original engine verification on the host

Two separate M03 startup and restart runs used copies of a real
[dev462 PSTV autosave](DEV462_NATIVE_AUTOSAVE.md) and an M02 save.

| Test slot | Before first startup | Result after both runs |
| --- | --- | --- |
| 01 | Incomplete temporary write | Unchanged |
| 02 | Existing M02 manual save | Unchanged |
| 03 | Free | Exact 765,634-byte M03 backup |
| 93 | Damaged primary and intact backup | Damaged primary unchanged, backup moved to 03 |

The first launch reported one recovery. Both runs rebound the original
player on restart. The second launch reported no further recovery.
These checks do not establish that a physical menu can load slot 03.

The [sealed-save regression](../tools/test_sealed_save.py) failed
before the fix and passed afterward. It covers payload damage, a
truncated header, a refused retry, missing slot capacity, an
unreadable backup, two valid files, and legacy saves without usable
checksums. The [replacement tests](../tools/renegade_file_factory_staging_test.cpp)
also cover storage that refuses an existing rename destination.

## Package and evidence

The final host run passed 378 focused tests and 1,430 tests across
190 additional modules. The ARM build ran current contracts and reused
the dev318 integrated host log. All 838 patches staged with zero
fuzz. The seven-file package passed 19 identity checks and all 18
manifest checksums. The Vita3K installation matched the player
executable. Vita3K was left closed. The build excludes development
checkpoints, the test driver and retail assets.

| Evidence | SHA-256 |
| --- | --- |
| VPK | `6f650974212ecc106776ddded4c628440825191e6c297d25671e04578551892b` |
| Player SELF | `43d4c412428322bd83d63f99c78c9f18df5dcc1cdc5d8655b8d07dcf3e2bf8fb` |
| ARM ELF | `8a157aa3e0279e808845b6a41666a79a0e55a58b4ddabe1443a46e0ebe63f49b` |
| Host executable | `b43a9cde6b2917d827ed5a5ad97b69c2ef9768d49d91fd8edb33b1392158b9af` |
| First startup log | `47d31c31120fcadfe7fe2b34b612b097e0e242242fe3170ade93c65dc9d59942` |
| Second startup log | `124530672c51ef15bdb1f3e686313319767c9c92331117a138dcf91e15d3af08` |

PSTV recovery and a direct load of the rescued slot are pending.
Handheld testing, a full campaign from New Game, visual checks
and extended play remain open. The [beta criteria](campaign/BETA_READINESS.md)
and public downloads are unchanged.
