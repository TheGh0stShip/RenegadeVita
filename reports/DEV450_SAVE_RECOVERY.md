# Dev450 save discovery · December 28, 2026

## What a player could lose

During replacement on Vita the file factory moves an occupied slot
aside before moving the new file into place. If the game stops in
between, the previous save can survive as `savegame03.sav.previous`.
The normal Load Game and Save Game dialogs search for `*.sav`. The
existing recovery on an exact-name open cannot help the user select
a file that the menu never lists. With a valid quicksave preference
there may be no timestamp lookup to discover it either.

The original host fixture listed zero slots when it should have
listed both a manual save and quicksave B. The fix runs once at
startup, before the menus or the rotation preference. It collects
candidate names from the user's save directory, closes the directory,
then checks each name through the existing case-insensitive resolver.
Only an absent slot with a regular backup is eligible. A running save
worker prevents the scan. The original engine still checks each save
before loading it. See the [file factory](../port/filesystem/renegade_file_factory.cpp)
and [troubleshooting notes](../docs/TROUBLESHOOTING.md#a-save-disappears-after-an-interrupted-write).

## PSTV player check

The dedicated PSTV started with the dev449 player. The test backed up
the executable, two original saves and three configuration files. A
previously unused slot received a full 834,332-byte copy of the
dev449 [M03 quicksave](campaign/M03_READINESS.md) as
`savegame83.sav.previous` and a seven-byte `.sav.pending` sibling.
No other backup slot was present.

The dev450 log reported one recovery at line 34, before menu activation.
The restored save matched SHA-256
`1b1bfe5662bb6a93a045fa9fccd41f3f404ede0ebdfbebeda3396b82331ed4e7`.
The partial file was unchanged and the previous filename was gone.
The original Load Game dialog selected `savegame83.sav` and opened
M03. The save contained pending primary 1000 and secondary 1001.
The game reported control and two objectives on frame zero. EVA
selected pending 1001. Quit completed after 203 gameplay frames
with no reported render or load failures. The title was left idle
on dev450. All original saves and configurations matched after cleanup.

## Desktop checks

The regression fixture restores three manual and quicksave slots
including a mixed-case extension. A second process restores zero.
A completed slot, a case variant, pending files, directories, links,
nested files and unrelated configuration data remain untouched. The
live writer test holds a real save worker while the old slot is
moved aside. Recovery waits for a later launch. Separate direct
checks preserve the backup beside a directory or dangling link.
The link cases exercise the host filesystem.

Two native [M03 saves](campaign/M03_READINESS.md) also passed the
desktop check. The first startup restored both in the same profile.
The next startup restored zero. Both complete saves and both 53-byte
partial files matched their original bytes. Quicksave B then provided
the input to a new M03 checkpoint.

The [campaign resume probe](../tools/run_campaign_resume.py) repeated
the simulated interruption across M13 and M01–M11. Each map used a
private profile, saved at frame 600 and reloaded in a new process
for 600 frames. All 13 checks per map passed, including recovery
before admission, preserved hash, unchanged partial file, state,
observer count and clean teardown. All 12 saved files and logs
matched their manifest. [Reproduction steps](../docs/DEVELOPMENT.md#reproduce-interrupted-save-recovery)
use local retail data and keep all test output private.

## Build and limits

The [build record](BUILD_STATE.json) identifies the host, ARM ELF,
SELF, VPK and private evidence. The focused suite passed 278 tests.
Another 15 exercised settings, file staging and background writes,
including AddressSanitizer, UndefinedBehaviorSanitizer and
ThreadSanitizer. Five factory tests passed again after the additional
directory and link checks. After the runner changes, 76 focused tests
and 1,431 pure cases passed. These suites overlap.

The canonical build reused the dev318 integrated host log. It ran
583 current tests plus groups of 5, 32, 1 and 1. It applied 828
zero-fuzz patches and completed 711 ARM steps. All 18 checksums
matched. The seven-entry VPK excludes retail files and development
checkpoints. Vita3K installed the matching executable without launch.

These checks simulate the state between renames. Power loss during
storage I/O, corrupted committed bytes, media removal, a full card,
handheld behavior and a full campaign remain separate checks. No
visual or audio acceptance is inferred from the logs.
