# Dev545 · Preparing each level before play

December 31, 2026 · Internal development build · [Public campaign alpha](../docs/releases/A3.5-dev541.md)

## Changes a player can notice

- The right stick now integrates up to the same 100 ms step as gameplay.
  The old 50 ms cap cut away about a quarter of the requested rotation
  during the busy M09 lift replay. [Input checks](../tools/test_vita_camera_input_contract.py)
  cover long frames, sensitivity, inversion and the upper limit.
- A character crossing a thin script zone moves during the previous
  physics update. The next Think sees that displacement. It now uses the
  [duration of the movement](../port/patches/combat-scriptzone-frame-time.patch)
  for the speed limit and the current clock for continuity. The test
  compared 150,012 synthetic cases with the original intersection routine.
  The old code disagreed in 44,637 cases. The new code agreed in all of
  them, including pauses, discontinuities and the clock wrapping.
- If Options cannot write to storage, it shows the failure and keeps the
  live audio and performance choices. The next close retries both tabs.
  The M11 host test blocked a write, reapplied the choices, read the old
  disk record independently, closed again and checked the saved values.
  The polygon budgets stayed at 12,345 and 6,789 throughout.
- Staging now refreshes the case variants of three headers after patching.
  This brings audio save validation, game settings layout and tutorial
  declarations into agreement. Missing or duplicate required audio
  state must fail the save check.
- The M08 script audit recognizes two receivers guarded by a return
  on unrelated message types. This corrects the audit of events 8033
  and 8037. The [remaining script questions](campaign/SCRIPT_BINDING_CLOSURE.md)
  still need independent retail evidence.

## What happens on the loading screen

The [first-use list](../port/platform/recorded_first_use.txt) adds 35
requests observed in play. These comprise 28 models, five animations and
two hierarchies. Each name was checked against its retail archive and
the W3D data. The lookup goes through the original asset manager.
The list contains names and timing data. Players supply the files.

| Mission | Added requests |
| --- | ---: |
| M04 | 1 |
| M05 | 13 |
| M06 | 3 |
| M07 | 1 |
| M08 | 3 |
| M09 | 14 |

The [level loader](../port/platform/vita/a31_vita_runtime.cpp) also
uses the scene's pre-lit flag. When it is set, the renderer already
knows that a mesh will receive white ambient light and zero directional
lights. It can build more of those vertex and index buffers while the
loading screen is up. The work starts near the player, stops at the
memory floor or the reserved share of the cache and has a three-second
time limit. The first-use list has its own two-second limit.

The [renderer](../port/renderer/vita/ww3d_vita_renderer.cpp) validates
material, light and world state at draw time. Changing the lighting or
moving the object may force a rebuild. A failed upload leaves the
original rendering path available. Ambient-only colors skip a normal
transform. When light directions matter, the builder prepares them once
per mesh. A one-time diagnostic looks up texture names only when it
will actually use them. These changes keep the selected geometry,
textures, effects and object order.

## CPU cost on fixed host replays

Simulation sampling covered 1,300 frames in the tutorial and each of
the twelve missions, plus separate M09 windows. Of 79,567 samples in the
first set, 3,839 fell in the spatial grid's leaf collection. In M11 that
routine accounted for 1,041 of 9,988 samples. In the separate lift window
it accounted for 381 of 4,644. These counts exclude rendering.

The [grid](../port/patches/wwmath-grid-list-bounds.patch) can now reject
a whole crowded list with a conservative bounds check. Moving a member
expands the bound immediately. Repacking, removing a member or reaching
the update limit causes a refresh. A touching face remains a candidate.
Invalid bounds fall back to individual checks. This adds 44 bytes per
crowded list on ARM. The [test](../tools/grid_used_cells_test.cpp) checks
the original visit order, all six faces, motion, holes and growth.

[Animation sampling](../port/compatibility/include/renegade_pose_samples.h)
shares local channel values for identical immutable raw clips, frame
bits, blend weights, pivot counts and interpolation mode. Loading a clip
gives it a new identity. A busy cache, a small tree or an unsupported
motion uses the original sampler. Each skeleton still applies its own
scale, parent transforms, visibility and controlled bones. The fixed
bank fits in 66 KiB. The [identity test](../tools/vita_raw_anim_sampler_identity_test.cpp)
compares the resulting matrices and visibility with the original across
24,000 cases. Six pivots was the lowest tested cutoff with consistent
gains in both the M09 lift and M11 in the final threshold comparison.

### Timing method

Easy difficulty, fixed 33 ms game steps, 500 frames from frame 60 in
each level and 120 frames from each of M09 frames 1,091 and 1,680. Each
pass covered 6,740 frames and matched all 141,207 scene queries byte for
byte. Fixed CPU assignments and rotating run order reduce order bias.
Times below are thread CPU microseconds per frame. Each cell gives
median / p95 / p99 / worst. The change column uses the median of the
paired totals, so it can differ from the change in the first percentile
column. Negative savings mean more CPU time.

| Work | Pairs | Before | After | Time saved |
| --- | ---: | --- | --- | ---: |
| Box queries, all | 6 | 48 / 107 / 365 / 2,065 | 48 / 97 / 334 / 2,039 | 2.60% |
| Box queries, M11 | 6 | 91 / 174 / 223 / 975 | 81 / 161 / 200 / 687 | 8.44% |
| Box queries, M09 lift | 6 | 368 / 461 / 518 / 826 | 335 / 428 / 477 / 596 | 8.87% |
| Box queries, M01 | 6 | 32 / 52 / 67 / 192 | 34 / 55 / 75 / 199 | −4.64% |
| Single and blended poses, all | 5 | 45 / 112 / 217 / 415 | 44 / 108 / 183 / 338 | 4.30% |
| Poses, M09 lift | 5 | 222 / 296 / 334 / 415 | 183 / 246 / 294 / 338 | 17.29% |
| Simulation, all | 8 | 260 / 817 / 1,425 / 6,899 | 256 / 808 / 1,427 / 7,530 | 0.94% |
| Simulation, M09 lift | 8 | 1,036 / 1,799 / 2,364 / 4,834 | 986 / 1,839 / 2,933 / 5,139 | 2.84% |
| Simulation, M11 | 8 | 432 / 1,070 / 1,815 / 6,899 | 424 / 1,081 / 1,909 / 7,530 | 1.91% |
| Simulation, M01 | 8 | 253 / 659 / 1,086 / 1,792 | 258 / 676 / 1,104 / 1,780 | −3.40% |
| Simulation, M05 | 8 | 264 / 827 / 1,431 / 4,646 | 266 / 851 / 1,420 / 4,708 | −4.63% |

The combined simulation was faster in five of eight pairs. Pooled p99
was essentially unchanged. The worst measured frame was slower, and
M01 and M05 both warrant another comparison. No host CPU result is
a measurement of the console's frame rate.

A separate replay switched just the hierarchy, grid and zone routines
back to their dev544 versions. It compared 480 frames per level from
frame 60, 300 lift frames from 1,091 and 120 later frames from 1,680.
All 6,660 frames matched across 519,951 mesh submissions and 145,692
scene queries. The mesh comparison covered world transforms, names,
vertices, face indices, triangles, shader bits and submission order.
It cannot check final pixels, input feel or mission completion.

## Source and binary review

The [link inventory](../tools/audit_sweep_link.py) found 1,490 original
translation units and 840 staged units. The map references all 637
selected units. The 651 originals without a staged candidate still
need classification by purpose. Some belong to development tools.
A map entry proves neither reachability nor correct gameplay.

- All 202 [script commands](../tools/audit_sweep_scripts.py) have
  candidate functions in the ELF. The name scan also flagged 49
  unmatched registration candidates in selected script sources.
  These counts use different rules from the
  [binding audit](campaign/SCRIPT_BINDING_CLOSURE.md). That audit
  leaves 19 of 7,663 authored bindings unresolved. Check reachability
  against the original scripts and authored events before changing them.
- [Dialog review](../tools/audit_sweep_systems.py) identified 112
  dialogs and 59 retained templates. Six of the 53 absent templates
  have possible uses in the selected sources. They cover multiplayer,
  server configuration, two development vehicle editors and two GameSpy
  menus. Check the actual menu routes before restoring any of them.
- The [platform scan](../tools/audit_sweep_port_guards.py) counted
  7,792 entries including 3,885 port functions and 74 parsing gaps.
  The [renderer scan](../tools/audit_sweep_renderer.py) counted
  3,321 entries including 311 unique state symbols and 423 parsing gaps.
  These are lists for code review. A matching name cannot establish
  that the code reproduces the effect.
- The four [excluded source probes](../tools/check_excluded_original_sources.py)
  compiled against the ARM target. Comparing object references to the
  linked program found 23 candidate missing symbols for the original
  texture loader, 14 for the DX8 renderer, one for the polygon renderer
  and zero for statistics. Strong definitions overlapped in 5, 7, 0
  and 4 cases respectively. Linking them wholesale would duplicate
  existing owners.
- The [retail inventory](../tools/audit_sweep_retail.py) examined 27
  map archives. The [performance inventory](../tools/audit_sweep_performance.py)
  reviewed 420 records. Nine kinds of work still need attribution to
  a specific frame on the console. These include synchronous loads,
  frame allocation, path solving, culling, sorting, particles, audio
  decode, lock contention and time to first frame.

### Native build

The internal package enables checkpoint launch and requires external
fonts. It contains seven files and weighs 6,954,603 bytes. All 19
identity checks passed. Vita3K verified the seven installed files
without a launch. The canonical build reused the retained dev318 host
validation log. The tests and replays described here ran separately
against the current sources.

| Artifact | SHA-256 |
| --- | --- |
| ELF | `f294b4cb636c3d2794ac45ebd3f66b9a20832345f86629556569a5cda977fa50` |
| Installed and packaged SELF | `cfbeeabd5dd2c43d42309fbc8a179bda96cd3a20d120fd632faec1ba736f8318` |
| VPK | `bc71eaa2b4f68f73fd09182f4f61f3eab81c744b4ab7cc7985a5e2cde5595447` |
| Embedded shader pack | `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903` |

In dev544 the dynamic audio table at `0x8189f81c` pointed to the
base save check at `0x81120abd`. It returned false. In dev545 the
same slot at offset 32 in the table at `0x818a0484` points to
`0x81247ed5`, which returns true. Both addresses include the Thumb
bit. The table inspection verifies the effect of the header fix on
ARM. Older player saves still need representative restore tests.

### Build and test coverage

[Dev544's failed check](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/53080785173)
caught a reclassified ray test missing from the committed host test
manifest. Regenerating the manifest fixed that failure. Both builds now
run `python3 tools/run_host_tests.py --check-manifest` before compilation.

The local serial CI run reported 2,481 tests, nine skips and no failures.
The parallel run with the retail files, host runtime, font headers and
tutorial discovery receipt passed 2,499 tests in 461 modules with zero
skips. All 13 tutorial preparation tests passed against the matching ELF.
The sanitizer runs passed 84 address and undefined behavior probes and
five thread probes. The CI-style compile covered 605 focused tests and
linked the ARM target.

The other three manifest entries are standalone drivers. Local checks
covered 24 resource cases, seven client controls, a 60-frame loopback
test and a 3,600-frame purchase scenario. These checks cover
two processes on the same host. A connection between two consoles,
public servers and multiplayer compatibility still need separate evidence.

### Changes left out of this build

| Experiment | Result and decision |
| --- | --- |
| Partitioning the dynamic box search | The best of four variants saved a median 0.08% over five paired host runs, with three wins. Keep the current search. |
| Four boxes at a time | A vector filter passed 1.8 million standalone cases on the host and in ARM instruction emulation. It saved 4.4% on box queries, but only 0.14% on the whole simulation across six pairs. The M09 lift got slower. Keep the scalar implementation. |
| Recognizing mesh and box children in advance | Five host pairs cut moving-object check time by 7.12% in M11. Across eight full simulation pairs the median saving was 0.11% and only four pairs were faster. The lift took 0.17% longer. Keep the original calls, including updates that can start animation sounds. |
| Scaled collision meshes in M08 | The original model shares a collision tree after scaling. A displaced sphere could reject hits on the old geometry. Each of the two Raveshaw model families had 68 collision meshes and 1,632 vertices across four detail levels. Every original vertex lay inside the sphere scaled by 1.5, with a minimum margin of 0.00867 world units. No change for these models. Other scales and custom assets need separate checks. |

### How the two consoles were measured

Both consoles used Wi-Fi for test control. Neither test used a USB
video feed or campaign driver.
Each pair started with the same saved state and no movement input during
measurement. The test recorded game frame timestamps, including waits.
Average FPS is the reciprocal of the mean interval. Percentiles use the
nearest rank. The detailed subsystem profiler was off. The flight
recorder, a level-start still and sampled counters were on in the
first set of comparisons. A separate run disabled the recorder.

Each run checked the paired model, installed executable and save before
launch. After exit it restored the previous executable and checked 29
tracked files on Vita or 23 on PSTV. The handheld needed two temporary
loose fonts from the owner's installation. Each run checked that both
were removed. The package contains neither font.

Frames 1–120 measure the transition into play. Later samples cover
121–480, except M08 which uses 241–720. In M08, M11 and on the handheld
in M03 the stationary player dies after the sample. Those runs stop
at the original death dialog. On the dev545 M03 handheld run the
driver withheld Start when it saw the dialog. The saved log confirms
the dialog, title stop and restoration. A controlled stop leaves the
ordinary Quit path untested.
The other completed comparisons return through EVA and Quit. Input
receipts verify released buttons. They cannot show how the controls
feel to a player. Two earlier M09 handheld runs missed a menu input
or a Quit confirmation. Both recovered. The tables use the new pair
with confirmed exits. The original dev544 PSTV M09 capture has the
session receipt and local CSV digest but lacks an independent device
digest of that CSV. The repeat with the recorder off checks both.

### Level-start captures and later play

The arrows compare dev544 with dev545 on the same device. Intervals
are median / p95 / p99 / worst in milliseconds. Late counts intervals
above 33.33 ms. Each row is one pair. The recorder adds work, so the
comparisons are useful for finding slow scenes and investigating stalls.
They cannot predict the performance of a player package.

| Map | FPS | Dev544 intervals | Dev545 intervals | Late |
| --- | ---: | ---: | ---: | ---: |
| PSTV M03 | 36.90 → 37.44 | 26.90 / 33.70 / 36.35 / 37.82 | 26.30 / 33.26 / 35.51 / 36.43 | 30 → 16 |
| PSTV M04 | 59.94 → 59.92 | 16.68 / 18.45 / 19.32 / 19.67 | 16.68 / 18.55 / 19.28 / 20.05 | 0 → 0 |
| PSTV M05 | 58.26 → 59.08 | 16.79 / 19.45 / 21.35 / 25.14 | 16.67 / 19.06 / 21.51 / 21.80 | 0 → 0 |
| PSTV M06 | 59.94 → 59.94 | 16.68 / 17.35 / 18.14 / 18.70 | 16.68 / 17.40 / 18.12 / 18.42 | 0 → 0 |
| PSTV M07 | 59.78 → 59.94 | 16.68 / 17.51 / 18.48 / 41.10 | 16.68 / 17.39 / 18.57 / 21.63 | 1 → 0 |
| PSTV M08 | 59.94 → 59.95 | 16.69 / 18.68 / 19.80 / 21.47 | 16.69 / 18.75 / 19.87 / 20.05 | 0 → 0 |
| PSTV M09 | 16.86 → 17.76 | 58.13 / 74.24 / 79.84 / 86.81 | 56.10 / 70.47 / 78.68 / 87.12 | 360 → 360 |
| PSTV M10 | 59.94 → 59.94 | 16.68 / 16.86 / 17.34 / 17.77 | 16.68 / 16.84 / 17.24 / 17.48 | 0 → 0 |
| PSTV M11 | 27.88 → 27.99 | 36.77 / 41.88 / 43.11 / 47.77 | 35.47 / 42.04 / 44.91 / 50.18 | 267 → 259 |
| Vita M03 | 37.10 → 36.69 | 26.40 / 33.41 / 35.00 / 38.41 | 27.06 / 33.42 / 35.06 / 35.89 | 25 → 35 |
| Vita M09 | 18.32 → 19.21 | 54.31 / 67.26 / 75.78 / 83.35 | 51.36 / 64.38 / 68.08 / 78.06 | 360 → 360 |
| Vita M11 | 29.02 → 29.97 | 34.71 / 40.30 / 44.27 / 50.00 | 33.24 / 38.63 / 42.50 / 46.65 | 240 → 177 |

Load runs from the start of the level load to the first frame.
The memory columns report the highest sampled heap use and lowest
reported free vitaGL memory through the end of the measured window.
The heap samples are periodic and can miss short peaks. Loading times
include uncontrolled file cache differences.

| Map | Load, s | Buffers built before play | Render, first 120 frames, ms | Heap peak, MiB | Free graphics memory, MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| PSTV M03 | 25.55 → 24.60 | 50 → 1066 | 2598 → 2324 | 112.8 → 113.3 | 145.2 → 143.0 |
| PSTV M04 | 24.69 → 23.52 | 4 → 977 | 1234 → 1242 | 94.4 → 95.0 | 143.2 → 140.6 |
| PSTV M05 | 22.85 → 21.84 | 109 → 787 | 1455 → 1432 | 103.9 → 104.2 | 148.5 → 146.6 |
| PSTV M06 | 20.63 → 20.15 | 9 → 628 | 1465 → 1474 | 92.9 → 92.9 | 150.9 → 149.0 |
| PSTV M07 | 23.61 → 22.46 | 119 → 778 | 1310 → 1303 | 98.1 → 98.5 | 147.1 → 145.0 |
| PSTV M08 | 28.86 → 29.38 | 11 → 955 | 1012 → 955 | 105.1 → 105.6 | 103.4 → 100.4 |
| PSTV M09 | 24.48 → 22.89 | 4 → 519 | 2651 → 2554 | 97.7 → 97.9 | 120.4 → 119.1 |
| PSTV M10 | 27.75 → 26.55 | 35 → 1265 | 1330 → 1343 | 111.4 → 112.1 | 143.6 → 140.0 |
| PSTV M11 | 19.97 → 19.82 | 204 → 757 | 2581 → 2569 | 102.2 → 102.4 | 148.3 → 147.3 |
| Vita M03 | 23.23 → 23.49 | 50 → 1066 | 2345 → 2475 | 111.6 → 112.2 | 156.8 → 154.6 |
| Vita M09 | 22.01 → 22.31 | 4 → 519 | 2388 → 2302 | 96.5 → 96.5 | 130.8 → 129.5 |
| Vita M11 | 19.28 → 19.54 | 204 → 757 | 2502 → 2494 | 101.4 → 101.2 | 157.9 → 156.9 |

Times below are mean milliseconds per game frame. Simulation and
rendering use the same later intervals as the first table. The device
counters cover the first three full windows after loading, starting
at slightly different frames. CPU and GPU work overlaps. Adding the
two columns would overstate the time spent on each frame.

| Map | Simulation | Render | CPU busy | GPU busy |
| --- | ---: | ---: | ---: | ---: |
| PSTV M03 | 6.01 → 6.15 | 20.95 → 20.43 | 27.32 → 26.78 | 24.31 → 23.75 |
| PSTV M04 | 6.30 → 6.13 | 10.33 → 10.51 | 13.47 → 13.17 | 8.63 → 8.92 |
| PSTV M05 | 4.49 → 4.34 | 12.57 → 12.50 | 15.91 → 15.18 | 9.29 → 9.43 |
| PSTV M06 | 4.29 → 4.26 | 12.33 → 12.35 | 13.11 → 13.12 | 10.82 → 10.77 |
| PSTV M07 | 5.33 → 5.26 | 11.34 → 11.36 | 15.44 → 15.17 | 7.52 → 7.67 |
| PSTV M08 | 6.06 → 5.95 | 10.56 → 10.67 | 9.97 → 9.92 | 12.65 → 12.67 |
| PSTV M09 | 38.95 → 36.42 | 20.26 → 19.77 | 58.35 → 55.69 | 7.84 → 7.75 |
| PSTV M10 | 3.96 → 3.90 | 12.64 → 12.70 | 13.56 → 13.40 | 10.19 → 10.38 |
| PSTV M11 | 10.77 → 10.80 | 24.92 → 24.73 | 34.44 → 34.86 | 14.79 → 14.55 |
| Vita M03 | 5.91 → 5.76 | 20.91 → 21.38 | 26.32 → 26.32 | 24.55 → 26.45 |
| Vita M09 | 36.19 → 33.98 | 18.29 → 17.97 | 53.38 → 51.28 | 8.14 → 8.14 |
| Vita M11 | 10.67 → 10.09 | 23.61 → 23.10 | 33.26 → 32.85 | 15.07 → 15.28 |

### M09 lift with the recorder off

Both PSTV runs loaded the same save, returned through Quit and passed
the restoration checks. The game still sampled frame times and device
counters. The profiler, images and video were off. Every one of the
360 later intervals exceeded 33.33 ms on both builds.

| Measurement | Dev544 | Dev545 |
| --- | ---: | ---: |
| Load to first frame, seconds | 24.47 | 24.23 |
| Deferred mesh requests in first window | 409 | 130 |
| Total render time, frames 1–120, ms | 2,657.52 | 2,528.77 |
| First 119 intervals, median / p95 / p99 / worst, ms | 60.95 / 80.52 / 84.50 / 84.97 | 56.63 / 70.45 / 79.26 / 88.61 |
| FPS, frames 121–480 | 16.91 | 18.14 |
| Later intervals, median / p95 / p99 / worst, ms | 58.86 / 73.58 / 86.90 / 89.83 | 54.74 / 68.22 / 75.95 / 79.79 |
| Mean simulation / render, ms | 38.93 / 20.12 | 35.39 / 19.65 |
| Sampled CPU busy / GPU busy, ms | 58.57 / 7.85 | 54.47 / 7.86 |
| Heap peak / minimum free graphics memory, MiB | 95.6 / 120.4 | 95.7 / 119.1 |

With the still enabled, dev545 had a 103.7 ms interval on PSTV just
after the capture. Handheld intervals reached 112.5 and 100.3 ms.
Neither PSTV run without the recorder exceeded 100 ms in the first
119 intervals. That timing suggests a capture cost. It does not
identify the cause of an individual stall.

### Interpretation and decision

- Keep the changes for development. Preparing more buffers avoids
  work in the first frames. Sustained improvement depends on the scene.
  At the lift, the CPU still takes much longer than the GPU. Mean
  simulation time alone exceeds a 30 FPS frame. The camera locations
  differed by up to 0.23 world units with captures and 0.086 without
  them. AI and physics work can differ even when the player stands
  still. These measurements cannot establish a campaign-wide gain.
- M03 rendered the first 120 frames faster on PSTV and slower on Vita.
  The handheld had ten more late intervals. M11 improved on the
  handheld, while the PSTV p99 and worst interval increased. Repeat
  both scenes without image capture before drawing conclusions.
- The M03 images show the same shoreline, HUD and nearby geometry.
  The flare and haze differ even at frame 55 on PSTV. The handheld
  images show the change in the opposite direction at frames 56 and
  57. Check the effect at a matched animation time. M07 poses, the
  M09 background and the M11 displays also vary. A still cannot
  establish equivalent lighting or animation throughout a mission.
- Both M06 logs report a missing animation named
  `L6_FALLFIRE02.L6_FALLFIRE02`. Finding the emitter does not resolve
  the animation request. Keep it on the content list.
- The comparison found no reported storage, texture or graphics
  backend failures in the measured windows. The audio counters show
  activity. They cannot verify what a player heard.

### What profiling established

The host used [Grarak's ELF reader](https://github.com/Grarak/psp2-tooling/blob/a6100cf00d63e6a4c6afe198c541786bfbe7f1ce/profile/elf32.py)
to check the matching ARM binaries, executable section, debug data and
symbol ranges. The addresses came from the game's own instrumentation.
On a separate dev544 PSTV lift run, 27,094 AI sight calls across 360
frames accounted for 17.715 ms per frame, split between 6.015 ms for
static objects and 11.700 ms for moving objects. These are inclusive
costs within the simulation. Instrumented runs add overhead. The
[device sampler](https://github.com/Grarak/psp2-tooling/blob/a6100cf00d63e6a4c6afe198c541786bfbe7f1ce/RETAIL.md)
requires separate development components. No live sample from that
profiler is claimed here.

[Beta criteria](campaign/BETA_READINESS.md) remain open. The next
comparisons need the same routes in motion, including the lift, later
combat, save and reload, mission transitions and a long session on
each console.
