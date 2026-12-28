# Dev451 save menu checks · December 28, 2026

## What failed

Two host reproductions used the original menu and the rooted filesystem.
The first held the writer halfway through a quicksave, after the menu's
five-second wait expired. The file factory refused deletion, but both
WWUI menus used a separate delete function. Confirming Delete removed
the last good file and the worker's pending file.

The second returned a read error for an existing `savegame01.sav`.
The original Empty Slot search proposed that same name without an
overwrite prompt. The reproduction stopped before writing it.

## What changed

[Load Game and Save Game](../port/patches/commando-a45-safe-save-menu.patch)
now check the pending slot before the delete prompt and again when
the player confirms. Save Game checks overwrite the same way. The
[directory helper](../port/filesystem/renegade_find_files.cpp) also
refuses to delete an active slot. It accepts only a regular `.sav`
directly inside the user save directory. Checking the slot neither
waits for the writer nor consumes its result.

Empty Slot uses a complete directory listing. A save, temporary file
or recovery copy reserves the corresponding number regardless of case.
A directory occupying the name also reserves it. An incomplete listing
leaves the menu open with the existing save-location error. The file
format, original SaveGameManager and rotation order are unchanged.

## Host checks

The held-write test preserved both files, allowed a different slot to
be deleted, completed the pending write and then allowed deletion.
It passed with AddressSanitizer, UndefinedBehaviorSanitizer,
ThreadSanitizer and a filesystem that refuses replacement by rename.
The original menu test covered read errors, a failed scan, case,
companion files, misleading names, gaps and slot 101.

The [runtime trace](../port/platform/vita/a31_vita_runtime.cpp)
records at most 24 changes per solo pause. It records dialog, button
and row numbers, presence of the two row tokens and whether the Save
button has focus and is visible and enabled. It excludes token values,
filenames and descriptions. A separate sanitizer probe exercised the
actual trace with missing, disabled, hidden and unrelated controls,
invalid rows, a modal transition and the event cap.

## PSTV player check

The dev451 player loaded the [dev450 scientist quicksave](campaign/M02_READINESS.md)
through the original menu. The save folder had neither `savegame01.sav`
nor a pending or previous copy. EVA reported focus 11021. The active
Save Game dialog had four rows. The selected row was zero and both
timestamp and filename tokens were absent. The agent waited for
the enabled Save button to have focus 1316 before confirming.

The game wrote `savegame01.sav` with the description “Manual save”
and returned to EVA. The 814,004-byte write took 228.374 ms, including
139.850 ms in flush and close. The new file preserved the same player,
keys 1 and 6, and all 23 objective IDs, types and statuses. The test
removed the temporary source after verifying its hash. A new process
loaded the manual save with control, health 65 and 23 objectives on
frame zero. EVA showed 21 visible rows and selected secondary 207
in both sessions. Both exited cleanly. The two original saves, three
configuration files and installed dev451 executable matched after
cleanup.

| Private evidence | SHA-256 |
| --- | --- |
| New manual save | `19f8f9215c6fd77adcc9718bcd06a86e1e58534acfe073911a003f4ca781b912` |
| Creation session | `784016bbecb66672d50cf672f4f1735aacbede829c811d4103badf91a5d90010` |
| Cold load session | `ac8f0b8ca9b10e8d9fc590f48addaee1531ef88a38150c2133daa2151a735b63` |

The dev451 host loaded that native file in three separate profiles.
At 16, 33 and 50 ms the pilot confirmed 205 pending and 201 complete
at time zero. Each new checkpoint passed a pilot-free 600-frame
reload with all 23 objectives, 479 observers, vitals and inventory.

## Direct helper follow-up

Neither menu appends a trailing separator to a filename. A direct
host call using `data/save/A.SAV/` did expose a remaining edge case.
The writer saw an empty basename before the resolver stripped the
trailing slash. The test lost both the previous file and the pending
write. [Dev452](DEV452_SAVE_VALIDATION.md) rejects directory spellings
before checking the slot.

## Build and release limits

The 26 focused filesystem and writer checks passed, as did 281
broader tests, 62 menu and lifecycle checks and 1,432 cases in 190
pure modules. These groups overlap. The standalone finder passed
22 checks. The canonical build retained the dev318 integrated host
log and ran 583 current checks plus groups of 5, 32, 1 and 1.
It applied 829 zero-fuzz patches and completed 711 ARM steps.
All 18 package checksums and the Vita3K installation matched.
The emulator was not launched.

The [build record](BUILD_STATE.json) lists hashes. Downloads remain
unchanged. The [M03 reload mismatch](campaign/M03_READINESS.md),
slow or failed physical writes, handheld behavior, visible feedback,
presentation, lifecycle and full campaign completion remain open.
