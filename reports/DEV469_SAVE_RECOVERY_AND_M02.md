# Protecting interrupted saves and reducing M02 frame spikes

December 28, 2026 · A3.5-dev469 · Internal alpha

## What a player sees

If a slot still has a recovery copy, **Save Game** and **Load Game**
now refuse to delete it. Save Game also stops an overwrite before
the confirmation prompt. The **Save recovery** message suggests
choosing another slot or restarting to retry recovery. A readable
primary remains available to load. Back up both files before trying
to repair storage. See the [recovery guide](../docs/TROUBLESHOOTING.md#a-save-disappears-after-an-interrupted-write).

The [startup repair](DEV463_SAVE_RECOVERY.md) can move a readable
backup to a free numbered slot. When this fails, the menu can still
list the primary. Both delete commands used to remove that file
and then discard the backup. That could destroy the last working
copy of a mission.

The [original dialogs](../port/patches/commando-a53-save-recovery-guard.patch)
now check the selected slot on request and again on confirmation.
The [file boundary](../port/filesystem/renegade_find_files.cpp)
checks once more before deletion and never removes a recovery copy.
It still clears an abandoned regular `.pending` file after a
successful delete. An incomplete directory scan blocks the change.

## Host reproduction

The two paths below used separate disposable copies of an M03 pair.
The primary was three bytes long. Its intact backup held 765,634 bytes.
The same ASan and UBSan executable fixture was compiled against the
old and new file boundaries. The test compared each file byte for byte.

| Menu argument | Before | Dev469 |
| --- | --- | --- |
| Load Game, bare filename | Both deleted | Both preserved |
| Save Game, path under data/save | Both deleted | Both preserved |

The [writer test](../tools/test_quick_save_writer.py) exercises the
decision shared by all three commands, including a backup appearing
after the first prompt, mixed filename case and ordinary deletion.
The [manual save test](../tools/test_manual_save.py) injects errors
while reading and closing the directory. Existing checks cover an
active save and successful manual overwrite of a quicksave slot.

## Frame pacing at the M02 dam

In the first 120 frames of [dev468](DEV468_MANUAL_QUICKSAVE.md)
on PSTV, the engine had already collected visible objects. The
port then checked 3,441 static objects and 673 dynamic objects
again for a diagnostic report. That check cost 7.935 ms with
the profiler disabled. Later checks cost about 6 ms each.

The [Vita render boundary](../port/platform/a31_gameplay_boundary.cpp)
now runs the extra check only when the frame profiler is enabled.
The original visibility query, culling and draw sequence are unchanged.
The [renderer](../port/renderer/vita/ww3d_vita_renderer.cpp) also
resets its scene counter baseline on level entry. This fixes a
wrapped count in the first presentation window.

### Where the time went in dev468

The profiler ran for four full 120-frame windows with the same M02
save and no player movement before pause. All figures are milliseconds.
Scope times are inclusive. The immediate path uses sampled calls
and is part of the mesh total. The last column is the cost of one
extra check per window.

| Window | Mean frame | Worst frame | Combat render | Meshes | Immediate path | Extra check |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 40.75 | 49.11 | 19.18 | 13.16 | 7.08 | 7.86 |
| 2 | 41.20 | 52.85 | 19.51 | 13.22 | 7.30 | 6.00 |
| 3 | 39.99 | 47.39 | 20.38 | 14.06 | 7.90 | 6.15 |
| 4 | 40.61 | 52.86 | 19.86 | 13.53 | 8.63 | 6.02 |

The profiled run averaged 24.607 FPS over 480 frames. All exceeded
33.33 ms. The clock calls alone cost about 0.4 ms per frame.
The comparison below uses player builds with profiling off.
Removing a periodic check cannot close the steady frame budget gap.

## Recovery on a physical PSTV

The test used the production settings of the internal build. A
disposable, sealed M02 save occupied a previously empty slot 02
beside a three-byte unreadable backup. This reverses the damaged
file in the M03 host case so a real player can still load the slot.
The original saves and settings were backed up before the test.

| Session lines | Observation |
| --- | --- |
| 558, 645 | Load Game selected slot 02 and the engine opened M02. |
| 1,775–1,782 | Control returned with 18 objectives. |
| 2,328–2,454 | The occupied row had Save focused. One request opened the recovery warning with OK as its only action. Acknowledging it returned to the same row. |
| 2,478–2,569 | Moving left focused Delete. One request produced the same warning and returned to that row. |
| 2,619–2,742 | The player returned to EVA, confirmed leaving the mission and ended 627 gameplay frames with clean teardown. |

The hardware check compared both file hashes at each warning.
There were no save writes or destructive confirmations. The later
Yes/No prompt was for leaving the mission. The two original saves,
three settings files and installed executable were verified after
cleanup. Both temporary files were removed.

This checks the original Save Game commands and the ability to load
a protected slot. Load Game deletion was tested on the host only.
The PSTV output showed the dialog IDs and focus. Text layout, the
handheld, recovery on a full card and external files with mixed
capitalization still need separate checks.

## Before and after, profiling disabled

Both PSTV sessions used the same M02 save, including the same 18
objective records. The player was stationary at the same recorded
position in first person at frame 120. Neither run opened EVA until
after this sample. The original engine continued to simulate the
scene. Camera orientation and pixel equivalence remain unverified.

Frame and stage times are in milliseconds. The render stage includes
presentation. The swap measurement spans the adjacent 120 intervals
ending on frame 121. Heap usage is the frame 120 sample. A continuous
memory high-water measurement was unavailable for this comparison.

| Build | FPS | Median | p95 | p99 | Worst | Mean simulation | Mean render | Mean swap | Heap at 120, MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| dev468 | 25.585 | 38.467 | 42.878 | 44.600 | 47.369 | 14.003 | 25.077 | 0.227 | 121.97 |
| dev469 | 25.838 | 38.082 | 42.283 | 43.250 | 44.421 | 13.993 | 24.704 | 0.226 | 121.96 |

The extra scan was absent in dev469. The first gameplay presentation
window reported 271 scenes, including off-screen passes, instead of
the wrapped 4,294,965,887. Both windows logged zero backend errors.
Mesh submissions differed slightly, 16,666 and 16,658 respectively.

The slowest frame in the sample fell by 2.95 ms. The 0.25 FPS
difference between runs is too small to establish a sustained
improvement. Every frame in both samples exceeded 33.33 ms.
Over the first 600 frames dev469 averaged 26.15 FPS and its worst
frame reached 52.24 ms. The change leaves other hitches unresolved.

Keep the extra scan behind profiling. Measure the immediate mesh
path with matching captures before changing the renderer's texture
or material handling.

## Build and evidence

The 353 focused tests and 1,431 tests in 190 host modules passed.
The canonical build ran 592 main tests and reused the integrated
dev318 host validation log. All 843 patches applied with zero fuzz.
The ARM executable contains the pending-write and recovery checks
in Save Game overwrite and both delete commands. Demo mode and
development checkpoints were off.

All 19 identity checks and 18 artifact checksums passed. The
seven-file package excludes retail files and saves. The installed
Vita3K executable matched the package. Vita3K was left closed.

| Artifact | SHA-256 |
| --- | --- |
| VPK | `aa50dcec27fc19c1974e1069e9d66c13bc68bc3407780f716bcfe260bfe18e12` |
| SELF | `d8f38ac8760dc463fd1a59e0eabecb863943212a883f18dd73381b1d5fd0801c` |
| ARM ELF | `1d41c3c099929238271492b4a38ed287a30c12bd8e00937fbd546f84074f5b25` |
| dev468 profile receipt | `1cb9e1b75659c1575b277610997d83dfdbf0761a8ff637d15b5a1db2c7ac9ad9` |
| dev468 profile session | `afed8a13bbf00a55228df9f48c5571f1e1207162495f14c14c606eaf5665d602` |
| dev469 PSTV receipt | `e309ba4e10a7cee59cd18d64d4c075db6c2caf6b6f931347567fa78fe248f40f` |
| dev469 PSTV session | `3f79d00f16c268ca7e44a34078ecf96a1c28eca0fcba3e22a50608d2fffa946d` |
