# Keeping the selected control profile

Internal player build A3.5-dev475 · December 28, 2026

If you have profiles A, B and C, load B and delete A, **B stays active**.
Deleting B itself restores the default controls. A normal exit can also
skip rewriting the list when you have made no changes.

## What went wrong

The original Controls dialog stores copies of the profiles and identifies
the one to delete by filename. The manager tracks the active profile by
its position in a vector. Removing an earlier entry shifts the rest of
the vector down. The previous code kept the old position, so it could
select the next profile or point past the end of the list. The manager
also deferred the list update until shutdown, which a home-screen close
can bypass. That left a deleted entry in the list on the next launch.

The [manager change](../port/patches/commando-a49-control-profile-selection.patch)
moves the index with the surviving profile, bounds the filename lookup
and saves the list after deletion. It keeps the original profile files,
chunk format, default bindings and Controls menu. The original writer
still handles replacement. A failed save can still leave a stale list
because removing a profile file and updating the list are separate
operations.

The manager records the selection after startup, including any fallback.
The list is private and the menu receives copies. Adds and updates go
through the explicit save path. A deletion also counts as an edit.
A changed selection or list edit still triggers a shutdown write.
An explicit save has no success result, so shutdown retains that retry
even if the player has switched back to the original selection.

On a failed open, the [directory check](../port/filesystem/renegade_find_files.cpp)
allows first-use creation only after a complete, successful scan finds
no primary, pending or previous list. A no-edit startup that falls back
to defaults leaves an existing primary alone. The existing file factory
can still recover or clean up a previous file on open. This change does
not repair damaged data or protect it from later explicit edits.

## Original menu tests

The [dialog test](../tools/host_a30_definitions/host_dialog_controls.cpp)
reproduced the selection error and the return of a deleted profile on
the previous code. It also detected a successful rewrite of the unchanged
list. The restart test takes a copy of the saved list before shutdown,
restores that copy after teardown and initializes the manager again.
This models a missed shutdown write.

The corrected manager passed deletion before, after and at the selected
profile, selection-only changes, a new profile followed by reselecting
the startup profile, and a restart using the pre-shutdown bytes. An
unchanged list compared byte for byte and produced zero write reports.
The control bindings, look and camera settings and unwritable-file test
also passed.

Targeted AddressSanitizer and UndefinedBehaviorSanitizer runs instrumented
the manager, profile records, dialog test and path and directory helpers.
Each completed two in-process M00 cycles with the original runtime.
One started with an empty config folder. The other started with a four-byte
truncated list. The first created the list. The second preserved those
four bytes on a no-edit shutdown. The standalone directory test passed
28 checks including mixed-case companions and a dangling link.

## PSTV player test

Both runs used the same M02 save and the same healthy, default-only
114-byte control list. Load Game selected a disposable copy in slot 02.
Dev475 returned control with 18 objectives. EVA selected objective 203
and its description matched. The game ran 168 frames, returned to the
main menu through EVA and quit cleanly.

| Where the player was leaving | [Dev473](DEV473_SAVE_ORDER.md) list write | Dev475 list write |
| --- | ---: | ---: |
| M02 | 324.531 ms | None |
| Main menu | 264.819 ms | None |

The earlier writes occupied 589.350 ms in total. Both new teardown
summaries recorded zero files and zero bytes staged, and the log had
no dictionary write. The list matched its original bytes at the main menu and
after Quit. Neither check found a pending or previous list. Shutdown
itself has no dedicated callback trace. The file readbacks, write reports
and per-session counters establish the result. Total exit time varies with
other work and storage conditions.

For context, the first 120 gameplay frames still missed the 30 FPS
budget in both runs. The change affects shutdown. This short sample
does not establish a rendering improvement.

| Build | FPS | Median ms | p95 ms | p99 ms | Worst ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| Dev473 | 26.050 | 37.815 | 43.557 | 44.869 | 49.398 |
| Dev475 | 26.322 | 37.163 | 42.977 | 44.977 | 49.658 |

The PSTV had only the protected default profile. Deletion on hardware,
a failed update after deleting a profile and handheld behavior all
remain open. No mission assistance was used. This run covered loading
and leaving M02. Campaign completion remains unverified. The paired
PSTV is idle on dev475. The two original saves and three configuration
files match their backups.

## Build and provenance

The standard build ran 592 main tests and reused the existing dev318
integrated host log. Current validation also included 411 focused tests
and 1,431 tests in 190 pure modules. These sets overlap. The changed
profile manager and menu tests ran on the current source.

All 847 staging patches passed the ordered inventory. The ARM disassembly
contains the first-use check on shutdown and the call to save the list
from deletion. Both development checkpoint and tutorial demo were off.
The seven-file VPK passed 19 identity checks and the 18 manifest entries
matched. The installed Vita3K executable matched the VPK. Vita3K was
not launched. The public download and prerelease are unchanged.

| Artifact | SHA-256 |
| --- | --- |
| VPK | `4a8f2cc8c7d46f4141ae3411bdf0d95df19e1b71333c58caf8c6a235a9fa46ef` |
| SELF | `1d8237027199154fc06d0aa1049f761705abc3f640df11e68116e91328e586b0` |
| ARM ELF | `4173982dd232000344130775a1482fcab22c64e575e520f902af004aa411d46c` |
| Patch inventory | `f11cf5f7b0961781df499391d7bde887fd058018cf01cfa215f4ada656a59924` |
| Dev473 comparison receipt | `cfafb2f24289c60d908f642472e7c1c87bdc33acba19d317f45c47b7830d7192` |
| Dev475 PSTV receipt | `c9f882f2cde1a2f4946a0ad45669f4ac9135d999da786d6bf190b705ca97f58d` |
| Dev475 PSTV session | `7b7d3762fcc4057e17327ccab201391b1bc765b662bc9419fbdb8896c8b6292c` |
