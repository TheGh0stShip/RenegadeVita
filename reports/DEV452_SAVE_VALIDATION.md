# Dev452 save validation · December 28, 2026

## Save names and storage errors

The [dev451 menus](DEV451_SAVE_MENU.md) protected the original
filenames. A direct call still accepted a spelling ending in a slash.
The writer checked an empty final component and the path resolver
then stripped the separator. In the isolated reproduction this deleted
both the last good save and a half-written temporary file.

The [delete helper](../port/filesystem/renegade_find_files.cpp)
now rejects an empty name or a trailing separator before checking
the pending writer. Tests cover either slash, repeated internal
separators, mixed case, unrelated slots and a second attempt after the
worker finishes. A new directory test simulates a close failure and
a successful close which clears an earlier read error. Both failures
leave Empty Slot without a proposed name. A clean retry picks the
same free number.

## Interrupted saves with pending events

The dev452 host used 12 private profiles, one per campaign map.
At frame 600 it wrote an original save with pending script events
and a monitored sound. The test simulated the interruption between
renames, then loaded in a separate process for 600 more frames.
All 14 checks passed on each map. The 12 save and log hashes matched
the manifest. Each previous file returned to its committed name
and each partial file stayed untouched.

Across 135 listener records, the probes reported no lost events
and 20 repeats. Each map stayed within its own allowance. The sound
completed and its ID was not reused. This checks delivery and ID
ownership. Audible playback still needs separate verification.
The [reproduction instructions](../docs/DEVELOPMENT.md#reproduce-interrupted-save-recovery)
cover the combined test. The private manifest has SHA-256
`8ccedc1285e841e578e2075138b1e17e0cf5925ebcee6cdcd4f9060e555d0c7c`.

## M03 on PSTV

On the dedicated PSTV, the original Load Game menu opened the
[host checkpoint after 1002](campaign/M03_READINESS.md) in slot 01.
Control returned at frame zero. EVA reported three rows in the log
and selected pending primary 1000.
The save list reported row zero of four, no time or filename token
and an enabled Save button. One press wrote a separate 790,070-byte
slot 02. Slot 01 stayed byte-identical.

| Write phase | Milliseconds |
| --- | ---: |
| Open and write | 106.087 |
| Flush and close | 165.210 |
| Replace | 48.285 |
| Total | 319.582 |

The session quit cleanly after 229 gameplay frames.
In a fresh process the same executable loaded the exact slot 02
bytes, returned control at frame zero and showed three objective
rows in the EVA trace. The selected row was primary 1000, pending.
The two unselected statuses come from the save file. This process
quit cleanly after 168 frames without writing another save.

Both original saves and all three configuration files matched
their backups. Test files were removed after hash checks. The
dev452 player remained installed and idle. No handheld was touched.

| Private evidence | SHA-256 |
| --- | --- |
| Host slot 01 | `dde1dd5aefcdbd3022d1a503fe53561cb3b61fc01d7e40bbf16c1e04c1d65951` |
| PSTV slot 02 | `ed795ac113022bff873077a0860b1aacd1461c29ceb354e4269484a29c2cbab6` |
| First session | `498c271c2b15b754019138dbea942630ad9716e3b588100daa308351e6be131b` |
| First receipt | `574f243bfdda3187e145e6de4f2d6421d847f874d7ed3017ad6f5653a789c185` |
| Fresh session | `72b1715b1d128fc6f4db50f55978084b437ec5713148c44120497ced2f41cd72` |
| Fresh receipt | `5eda10102c80ab45ecccd8894893f765f77ea9641dac61d5fce9e412b2f3d5f9` |

## Inventory and movement

The original save and its host state match on all 21 checked
inventory values. The PSTV output differs on one. It agrees with
the earlier debugger observations after host reload. The strict
comparison still fails. The original EA loader applies this
conversion. A retail comparison remains open.

Three unassisted [host continuations](campaign/M03_READINESS.md)
from slot 02 reached marker 1100001 and passed 360-frame reloads
there. Three immediate checkpoints also restored their recorded
state. The player died on all three idle tests before 600 frames.

## What remains open

The [village checker](../tools/check_m03_village.py) verifies three
objectives and four controller variables. The optional inventory
comparison checks the same player, selection and seven rows.
The saves cannot identify which callback completed 1002. The
earlier 50 ms run from slot 01 still ended before the next marker.

The handheld, real storage faults, visible save feedback, audio,
performance, suspend and resume and a complete campaign from a fresh
profile still require verification. No public package changed.

## Build checks

The 12 writer, manual save and free-space tests, 14 M02 and M03
fixture checks, 22 finder assertions and 286 focused tests passed.
These groups overlap. One renderer test initially read its source
during staging. All 13 tests in that module passed in isolation
after staging. The full repeat passed 1,437 cases in 191 modules.
The [build record](BUILD_STATE.json) keeps the original result and
the repeat separate.

The canonical build reused the dev318 integrated host log, ran 583
current checks and groups of 5, 32, 1 and 1, staged 829 zero-fuzz
patches and finished 711 ARM steps. All 18 package checksums matched.
The player VPK contains seven entries and excludes retail data.
Vita3K received the matching executable without launch.
