# Keeping a manual save through the next quicksave

Internal alpha build A3.5-dev468 · December 28, 2026

If you select quicksave A in **Save Game** and confirm the overwrite,
the next **Select + Square** should write B. The reverse applies when
you overwrite B. Both slots stay in the rotation. Choose **Empty Slot**
to keep progress in a numbered manual save.

## The loss of progress

With both files present, the player could make a new save in the
slot that the game planned to use next. The menu wrote the save
successfully but left the old preference in place. Quicksaving
immediately afterwards could erase the new progress.

The [Save Game change](../port/patches/commando-a52-manual-quicksave-rotation.patch)
uses the filename already selected by the original dialog. Only the
two built-in quicksave names qualify. The dialog updates the existing
Options preference after the engine reports a successful write.
The prompt reports a built-in slot number for verification. It never
records the filename or player text.

## Host reproduction

The [rotation test](../tools/test_vita_user_settings.py) compiles the
staged Save Game and quicksave functions with the real path, file
replacement and preference code. The test provides a menu selection
and distinct four-byte payloads in place of a world serializer.
ASan and UBSan run with 16-bit wide characters. The test compares
the file contents as well as the chosen destination.

| Manual overwrite | Next quicksave | Before | Dev468 |
| --- | --- | --- | --- |
| A | Same process | A | B |
| A | Fresh process | A | B |
| B | Same process | B | A |
| B | Fresh process | B | A |

Stopping at the confirmation prompt and simulating a failed write
left the two files and the preference unchanged. Saving to slot 01
also left the preference unchanged. The original missing-slot rule
and [preference recovery](DEV447_QUICKSAVE_ROTATION.md) still apply.
The save and the preference are separate writes. Power loss between
them or failure of both preference stores can leave a stale choice
when the game restarts.

## M02 on the physical PSTV

The run used four disposable files after verifying the vacancies
and backing up the existing executable, two saves and three settings
files. The starting save in slot 02 had 203 pending. The two existing
test quicksaves had 203 completed. The initial preference selected A.

| Session line | Observed in the original game |
| ---: | --- |
| 529, 610 | The focused Load Game row identified slot 02. M02 loaded from that file. |
| 1,863 | Start opened EVA with objective 203 pending. |
| 2,075 | Save Game had the Save button enabled on an occupied row. |
| 2,135–2,138 | The game identified quicksave A and focused Yes in the confirmation dialog. |
| 2,249 | A successful manual write replaced A. B and 02 kept their original hashes. The preference changed to B. |
| 2,399 | Circle resumed gameplay. |
| 2,483 | One Select + Square request reached the game. |
| 2,522–2,524 | Quicksave committed B and the campaign window accepted the result. |

The live log did not show the completion within the first 18-second
observation period. The next read showed success. No input was
repeated. The writer reported 822 ms for B. The polling delay does
not measure the write duration.

The copy of A retrieved after the quicksave matched the manual write
byte for byte, all 1,037,968 bytes. B now contained a different
1,035,289-byte save. Both files passed the length and CRC checks.
The level, all 18 objective IDs, types, statuses and HUD priorities
matched the starting save in order, including 203 pending. Slot 02
stayed unchanged and the preference returned to A.

The title exited cleanly after 1,056 gameplay frames. All four
temporary files were removed after verification. The two original
saves and three original settings files matched their backups.

This verifies the forward overwrite in one PSTV session. Reverse
rotation and restarting the process were checked on the host.
Cold loading the two new saves on hardware, handheld operation and
low-space recovery remain open.

## M02 frame time before opening EVA

All three PSTV runs loaded the same M02 starting file. The player
was stationary at the same position in first person at frames zero
and 120. Each sample precedes the first pause. The runs used the
default pacing settings with VSync on. Each of the three windows
had 120 of 120 frames above 33.33 ms. Times below are milliseconds.

| Build | FPS | Median | p95 | p99 | Worst | Mean simulation | Mean render | Mean swap |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| dev448 | 25.631 | 38.373 | 42.694 | 44.071 | 47.703 | 13.887 | 25.124 | 0.230 |
| dev467 | 25.772 | 38.250 | 42.657 | 44.488 | 48.633 | 13.754 | 25.042 | 0.231 |
| dev468 | 25.585 | 38.467 | 42.878 | 44.600 | 47.369 | 14.003 | 25.077 | 0.227 |

The [frame timer](../port/platform/vita/a31_vita_runtime.cpp)
covers the first 120 gameplay frames. The [render stage](../port/platform/a31_gameplay_boundary.cpp)
includes scene preparation, world and HUD rendering, presentation
and scene cleanup. The [swap timer](../port/renderer/vita/ww3d_vita_renderer.cpp)
measures the call to swap buffers over the neighboring 120 intervals
ending at frame 121. That call accounts for little of the observed
frame time. Waits elsewhere in the render stage are still possible.

The first presentation window also logged a wrapped scene count.
The renderer resets frame statistics on level entry while retaining
the previous scene baseline. The table excludes that count. Its
frame timings and swap durations come from independent timers.

These observations identify a slow scene. They cannot isolate a CPU
or GPU bottleneck or establish a performance gain. Camera angles and
visual equivalence are unverified. Next, compare the original scene
preparation, world draw and overlay times with a fixed camera,
the same save and matching captures before changing the renderer.

## Build and checks

The host passed 331 focused tests and 1,431 additional checks in
190 modules. The canonical build ran 592 main tests and reused the
dev318 integrated host log. All 842 staging patches applied at zero
fuzz. The ARM save dialog calls SaveGameManager, checks the game's
write result and uses the original registry to update the preference.
The build disabled demo mode and development checkpoints.

All 19 identity checks and 18 checksums passed. The seven-file VPK
excludes retail data and saves. Vita3K installed the matching SELF
without launching.

| Artifact | SHA-256 |
| --- | --- |
| VPK | `9ad784220fc187dc211f602aecaf0a9a7a58b773f17611c41492ee98f15f7a59` |
| SELF | `ba0ae1b7c793cc1d6d8b6fcc0de0701ea4b27679effabc3a266c6d481983fcbf` |
| ARM ELF | `fcdb0cb1c98d4983370b9bdaf2d00c85ad9a7cce43b7817eec17c5676eb4f479` |
| PSTV receipt | `0334e79eed4834b27e565aa64cf6898d795ed9974a6074bc975ca8a26f8c221e` |
| PSTV session | `00183ce8f2bb0784ad5d2eba210dc30cf4ff7f60d3093e9d8133d6c735209153` |
