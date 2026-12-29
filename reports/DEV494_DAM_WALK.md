# Crossing the dam on PlayStation TV · dev494

December 28, 2026 · Internal player build · [Campaign readiness](campaign/BETA_READINESS.md)

**Dev494 averaged 26.57 FPS on the M02 dam walk**, up from
25.52 FPS on dev491. The 95th percentile of frame intervals was
43.79 ms, down from 45.78 ms. Four intervals took more than 50 ms,
down from eight. Of 567 intervals on dev494, 475 still exceeded the
33.33 ms budget for 30 FPS. The last leg averaged 24.06 FPS.

Keep the snow change in the internal player build. This one walk
per build supports the direction of the earlier fixed-camera
comparison. It cannot establish a sustained rate across the mission,
a repeatable gain of a specific size, or handheld performance.

[Watch the earlier hardware recording](https://thegh0stship.github.io/RenegadeVita/#pstv)
to see the route. It shows **dev483**, with sound and all 522 gameplay
frames in the selected shot. It averaged 25.3 FPS. The following results
come from separate, unrecorded builds. The 15 FPS movie clock applies
to the prerecorded cinematics.

### What a browser played

We compared the published MP4 presentation times with the console
capture timestamps again. The file preserved all 522 gameplay frames
within 0.5 ms of their original timing. Whole seconds in that excerpt
contained 21 to 34 frames. A browser can still skip pictures.

We played the live site at normal speed with audio enabled in headless
Chromium, once per viewport. We sampled the browser's dropped-frame
counter during the loading card at 15.13 seconds and again at the end
of the video at 36.323 seconds. The first measurement includes the menu.
Gameplay starts at 15.691 seconds.

| Browser viewport | Drops by the loading card | Additional drops through the end |
| --- | ---: | ---: |
| 1366 × 860 | 20 | 0 |
| 390 × 844 | 15 | 2 |

Both players decoded audio and reached the end. These are browser
observations on one host. A phone-sized viewport does not measure a
physical phone or the console's output.

## Movement and frame timing

We launched each build on the same paired PSTV, selected Single Player
→ Load Game and loaded the same M02 dam checkpoint. We sent three
timed stick sequences to the game. Their bytes matched the
[recorded and unrecorded dev483 runs](DEV483_PSTV_VIDEO.md).
[Dev491](DEV491_ANALOG_CONTROLS.md) changed the stick response and
[dev487](DEV487_COMBAT_CAMERA.md) changed the view, so dev483 is a
reference for the route. We compared builds with the same controls
and field of view.

The diagnostic pair ran in the order 493, 492. The player pair ran
in the order 491, 494. In each pair the higher build contains the
[snow change](DEV493_WEATHER_PARTICLES.md). Player builds have
profiling and development checkpoints off and can defer log writes
for 30 seconds. The diagnostics sample CPU work and write immediately.
All four used kernel mask `07`. No mission pilot or media recorder ran.

Each row starts one frame before the first change in player position
over 0.001 units and ends on the last such change. The times below
are milliseconds between consecutive frame ends on the console,
including pauses between input sequences. FPS is the number of
intervals divided by elapsed time. Percentiles use nearest rank.

| Build | First–last | Intervals | Seconds | FPS | Median | p95 | p99 | Worst | Over 50 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 492 | 151–674 | 523 | 21.825 | 23.96 | 42.558 | 50.136 | 52.634 | 61.869 | 27 |
| 493 | 89–619 | 530 | 20.814 | 25.46 | 41.300 | 44.915 | 51.980 | 59.168 | 13 |
| 491 | 199–743 | 544 | 21.320 | 25.52 | 40.330 | 45.782 | 50.796 | 60.984 | 8 |
| 494 | 193–760 | 567 | 21.344 | 26.57 | 38.118 | 43.787 | 49.033 | 60.121 | 4 |

### How steady was the walk?

Dev494 delivered **23 to 35 frames per second** in the 21 whole
seconds of the walk. Only three seconds reached 30 frames. They
were consecutive, during the turn. The final two seconds each had
23 frames. The table counts completed frames in each consecutive
second after the start of movement and omits the partial second at
the end.

| Player build | Seconds 1–7 | Seconds 8–14 | Seconds 15–21 |
| --- | --- | --- | --- |
| 491 | 24, 25, 25, 26, 27, 26, 25 | 22, 24, 28, 34, 34, 30, 25 | 24, 23, 23, 22, 23, 23, 23 |
| 494 | 25, 26, 27, 27, 27, 28, 25 | 24, 25, 28, 32, 35, 34, 26 | 24, 25, 25, 25, 24, 23, 23 |

As a second check, we counted frame ends in the next second after
every frame that had a full second of the walk remaining. The ranges
were 22–34 on dev491 and 22–36 on dev494. On dev494, the first
22-frame window began at frame 702, on the last leg. These windows
overlap. The higher average did not raise the lowest one-second count.

The player builds covered nearly identical distances in almost
the same time. All three legs were faster on dev494, even though
it submitted slightly more meshes per frame. Dev493 drew fewer
meshes than dev492 and began moving 62 frames earlier. The timing
of moving characters, player turns and the gaps between commands
varied. These differences limit attribution to any single change.

### Timing without the pauses

Movement resumed after at least eight stationary intervals between
legs. We aligned the start of each leg independently. The three leg
columns and the combined moving rate exclude pauses. The last column
pools the complete intervals within the first four seconds of each
leg. All rates are FPS. The final stationary camera sweep and the
menus fall outside the measured walk.

| Build | Approach | Turn | Continue | Moving only | Pause (s) | First 4 s per leg |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 492 | 23.89 | 25.98 | 21.76 | 24.10 | 2.242 | 24.42 |
| 493 | 24.01 | 28.43 | 24.01 | 25.62 | 1.297 | 26.51 |
| 491 | 25.34 | 28.19 | 22.78 | 25.72 | 1.767 | 26.19 |
| 494 | 26.38 | 28.92 | 24.06 | 26.71 | 1.723 | 27.16 |

### Did the routes match?

Before testing, we set limits of 0.5 game units for median separation,
one unit for p95 and one for the endpoint. Every 50 ms, we linearly
interpolated logged positions at the same elapsed time from the start
of each leg through the shorter duration. The endpoint column uses
both actual final positions. A turn can change the view even when
positions match.

| Pair | Leg | Median | p95 | Max | Endpoint | Within limits |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 492 → 493 | Approach | 0.110 | 0.144 | 0.178 | 0.075 | Yes |
| 492 → 493 | Turn | 0.080 | 0.218 | 0.240 | 0.288 | Yes |
| 492 → 493 | Continue | 0.381 | 0.611 | 0.650 | 0.387 | Yes |
| 491 → 494 | Approach | 0.126 | 0.169 | 0.197 | 0.031 | Yes |
| 491 → 494 | Turn | 0.079 | 0.146 | 0.161 | 0.121 | Yes |
| 491 → 494 | Continue | 0.055 | 0.122 | 0.128 | 0.020 | Yes |

All six comparisons met the limits. The matching player routes
ended 0.02 units apart. Both diagnostic screenshots were taken after
the walk and final camera sweep, at frame 839 on dev492 and frame
787 on dev493. We inspected the original 960 × 544 captures. Both
showed snow, the dam, a lamp, the hillside, radar and the objective
marker. The final headings differed by 1.93°. The squad label appears
only in the dev493 shot. This checks visibility at the end of the
route. It does not establish pixel equality.

Player builds ignore the diagnostic screenshot flag and use Select
for objectives. The player runs had no screenshot requests. We used their
frame logs to compare positions.

### Display timing

The renderer samples the console's vertical blank counter after
[each swap](../port/renderer/vita/ww3d_vita_renderer.cpp).
Each [complete window](../port/renderer/vita/ww3d_vita_present_window.h)
contains 120 swaps after an initial reference reading. We used
only windows wholly inside each walk, so the intervals here differ
from the full walks above. Hz uses refreshes divided by elapsed
game time. Game FPS uses swaps over the same time.

| Build | Frames | Refreshes | Seconds | Hz | Game FPS | Peak swap (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 492 | 360 | 879 | 14.660 | 59.959 | 24.56 | 0.385 |
| 493 | 480 | 1121 | 18.701 | 59.944 | 25.67 | 0.378 |
| 491 | 480 | 1119 | 18.669 | 59.938 | 25.71 | 0.373 |
| 494 | 480 | 1068 | 17.814 | 59.954 | 26.95 | 0.357 |

The display counter advances about 60 times a second while the game
submits fewer new pictures. Queued buffers can shift the time when
a swap returns. This check cannot identify which individual frames
were scanned out or replace a direct HDMI capture.

## Simulation, rendering and memory

The engine's internal work timer excludes time between frames. All
durations are milliseconds. The last column counts intervals over
33.33 ms on the frame-end clock used for the first table.

| Build | Simulation | Render | Mean | Median | p95 | p99 | Worst | Late intervals |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 492 | 16.391 | 24.991 | 41.386 | 42.213 | 49.569 | 52.297 | 61.385 | 473 |
| 493 | 15.550 | 23.355 | 38.908 | 40.918 | 44.576 | 51.483 | 58.516 | 435 |
| 491 | 14.859 | 24.119 | 38.981 | 40.027 | 45.720 | 50.287 | 60.950 | 453 |
| 494 | 14.712 | 22.712 | 37.427 | 37.872 | 43.635 | 48.423 | 59.713 | 475 |

The longest interval on dev494 ended at frame 724 on the last leg.
Of its 60.121 ms, simulation took 31.515 ms and rendering took
28.195 ms. On dev491 the longest interval ended at frame 696, also
on the last leg. Simulation took 30.146 ms and rendering took
30.801 ms. Both costs rose above their means. These counters alone
cannot identify the cause of either hitch.

| Build | Distance | Meshes/frame | Triangles/frame | Peak heap | Free VitaGL |
| --- | ---: | ---: | ---: | ---: | ---: |
| 492 | 68.46 | 109.6 | 5866.5 | 133,089,912 | 147,594,096 |
| 493 | 68.13 | 105.7 | 5686.1 | 132,428,832 | 147,594,096 |
| 491 | 68.32 | 107.9 | 5798.0 | 131,235,176 | 147,594,096 |
| 494 | 68.28 | 108.8 | 5825.9 | 130,951,752 | 147,594,096 |

The heap column is the largest sample at a 120-frame checkpoint
through the final movement window. Free VitaGL memory is the minimum
during the walk. Both columns are bytes. These samples cannot capture
every allocation. Distance includes all three legs, in game units.

All 2,164 measured intervals ended with a closed render, a scene,
a camera and the player present. None recorded a missing texture,
backend error, failed stream open or failed audio write. Full
VitaGL pool windows inside the walks showed no overruns. Immediate
and circular peaks across these windows were 159,072 and 4,444,466
bytes respectively.

### What the diagnostic builds measured

The first six 120-frame windows of each diagnostic run cover frames
1 through 720, including time before and after the walk. They are
comparable in length, but the player reached different parts of the
route during the same numbered window. These are averages in ms per
frame. List time is inside update time. Fallback time is inside mesh
submission time.

| Build | Weather update | List | Weather draw | Weather total | Mesh submission | Fallback |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 492 | 4.476 | 2.326 | 4.071 | 8.547 | 11.000 | 2.791 |
| 493 | 4.234 | 2.085 | 2.979 | 7.213 | 10.662 | 2.762 |

In the sixth window on dev493 the weather system used 8.19 ms per
frame versus 5.77 ms in the first. The same window recorded 3,320
mesh fallback calls taking 358.514 ms in total, or 2.99 ms per frame.
The [fallback timer](../port/renderer/vita/ww3d_vita_renderer.cpp#L6811)
covers batches submitted outside the vertex array path. It measures
different work from the material color cache counter. These logs do
not say which [eligibility check](../port/renderer/vita/ww3d_vita_renderer.cpp#L5763)
kept each batch off the array path. Repeat the last leg with counts
by reason and measure both simulation and rendering at the hitch.

## Campaign transition

Three more launches started at the same [late M02 checkpoint](DEV490_SOUND_LOADING.md)
through Load Game. We used a different save for the earlier dam walk.
A continuous playthrough still needs to cover the gap, the lift and
the front door. All three tests used the rooftop route.

The [old horizontal slider](DEV491_ANALOG_CONTROLS.md) had extra gain.
To follow the earlier route with the revised controls, we adjusted
the stick directions sent by the host. The long diagonal on the roof
used (4, 235) for 5.6 seconds in place of (45, 225). All three tests
used the same movement inputs for the M02 scene, the rooftop and
the M03 beach, with a 46.5-second wait after entering the scene.
The game handled the objectives, score and level change. Each launch
entered M02 with 438 sounds ready and 18 failed read-ahead entries,
as on [dev490](DEV490_SOUND_LOADING.md#what-the-loader-changed).
Those failures remain open. Read-ahead and audio output use separate
counters.

### Two runs that ended at the death screen

Both launches played all 1,631 frames of the briefing, restored 20
bytes of campaign state and autosaved on the beach. After walking we
turned the camera each way and sent no further movement input. In
the first run the host waited 23 seconds after the last turn. In the
second we shortened that wait to four seconds. The player died before
we could open the menu in both cases. The second objective appeared
one frame after the player died on the second run.

| Event | First run | Second run |
| --- | ---: | ---: |
| M02 scientist scene took control | 373 | 428 |
| Player regained control | 2,153 | 2,205 |
| Objective count rose from 22 to 23 | 2,195 | 2,248 |
| M02 success | 2,712 | 2,754 |
| Rank saved | 2 | 2 |
| M03 first objective | 802 | 782 |
| M03 second objective | 1,099 | 960 |
| Player death | 1,138 | 959 |
| Death dialog | 1,284 | 1,132 |

Except for rank, these are game frame numbers within each mission.
**Neither run exited cleanly.** The host stopped the title at the
death screen. We verified the complete logs after stopping because
the live copies did not finish. We restored the PSTV after each run.

The retained frame logs cover M02 only. All 2,712 and 2,754 renders
closed. This checkpoint includes a long scripted scene and time
standing still. Its timing cannot predict the dam walk or M03.
Frame intervals are in milliseconds.

| Run | M02 frames | Seconds | FPS | Median | p95 | p99 | Worst |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 1–373 | 8.490 | 43.816 | 21.922 | 27.788 | 30.557 | 81.310 |
| 1 | 373–2153 | 39.017 | 45.621 | 20.928 | 27.451 | 29.839 | 84.727 |
| 1 | 2153–2712 | 14.647 | 38.165 | 25.655 | 30.924 | 33.153 | 52.747 |
| 1 | 1–2712 | 62.154 | 43.617 | 22.027 | 28.561 | 31.826 | 84.727 |
| 2 | 1–428 | 9.661 | 44.198 | 21.820 | 27.380 | 29.266 | 78.864 |
| 2 | 428–2205 | 39.005 | 45.558 | 20.942 | 27.437 | 29.693 | 91.043 |
| 2 | 2205–2754 | 14.558 | 37.712 | 25.881 | 32.448 | 34.824 | 52.643 |
| 2 | 1–2754 | 63.224 | 43.544 | 21.932 | 28.801 | 32.917 | 91.043 |

The [earlier stereo capture](DEV490_SOUND_LOADING.md#was-there-speech-on-the-beach)
confirmed the start of the fifth spoken line. On the first dev494 run,
the game first reported playback of `M03CON012` (text ID 4266) at
frame 804. Playback had stopped at the last sample, frame 1,098.
On the second run, the samples from 784 to 929 still showed playback.
Whether the entire line was audible needs a longer stereo recording.
The loader had 94 and 97 sounds ready on entry to M03. Through frame
600 it counted 19 and 17 late requests respectively and no failures.

### Third launch with an immediate menu exit

We opened the menu immediately after the same beach walk, without
the two camera turns or the final wait.

| M02 event | Game frame |
| --- | ---: |
| Original scene took control | 513 |
| Player regained control | 2286 |
| Objective count reached 23 | 2328 |
| Original mission success event | 2838 |

The game saved rank 2 and opened the score screen. We selected
Continue. The original campaign manager carried 20 bytes
of state into M03 and opened the next level as a new mission.
The beach autosave was 765,634 bytes and identified M03.

#### Movies

Both startup movies finished. Three Square presses selected original,
full and original framing. The briefing reached its last frame. The movie
player skipped one late picture at frame 1,014. The counters
below describe the third launch only.

| Movie | Seconds | Source frames | Uploaded | Dropped | Audio waits |
| --- | ---: | ---: | ---: | ---: | ---: |
| Studio logo | 15.350 | 230 | 230 | 0 | 0 |
| Introduction | 31.637 | 475 | 475 | 0 | 0 |
| M03 briefing | 108.729 | 1631 | 1630 | 1 | 0 |

#### M03 on the beach

The beach walk covered 25.19 game units and ended 22.07 units
from spawn. The measured interval was frames 417–551, lasting
4.22 seconds. Movement averaged **31.78 FPS**. Intervals had
a median of 30.18 ms, a p95 of 40.22 ms, a p99 of 41.89 ms
and a worst of 52.18 ms. 40 of 134 intervals exceeded 33.33 ms.
The average across all 578 frames, including time standing still,
was 36.27 FPS. All renders closed. The opening walk gives no
timing evidence for the rest of M03.

We opened EVA before the first objective appeared. The list was empty. The game
returned to the main menu through EVA and exited cleanly through Quit.
The loader had 96 sounds ready on entry. We left before the first
600-frame sound report.

## Build and restoration

The [canonical build](../tools/build.sh) used the same game sources
as dev493 with development checkpoints disabled. The ARMv7 hard-float
build applied 854 staging patches and left upstream unchanged. The
campaign link check counted 1,637 factories, 38 initializers, 40,925
dispatch slots and 5,148 overrides. The build ran 596 checks with
one skip, then groups of 5, 32, 1 and 1. It reused the dev318 integrated
host validation log. The linker retained warnings about mixed enum
sizes and the missing GNU stack note. All 19 identity checks and
18 artifact checksums passed. The VPK contained seven entries.
Vita3K installed the matching executable and stayed closed.

All seven launches used the same paired PlayStation TV. We verified
the running title and executable, released the remote inputs and
checked the console again after each run. Five launches exited
cleanly. The host stopped two after the player died. The
original executable, two saves, three settings files, four diagnostic
files and two mission caches were restored. The original capture
inventory contained 134 entries and matched after each run. The
console was idle. Logs and private receipts remain local.

The handheld was untouched. This is still an alpha. The
[public download and prerelease](../README.md) are unchanged.

## SHA-256

| Build | Executable SHA-256 | Walk receipt SHA-256 |
| --- | --- | --- |
| 492 | `7d787ba6bc0538afb5803cb117d917da0d561688e57d92c2b3e591f104ef827d` | `e580aeb07b7eb5428fd403b38c87ab21e7c7efbae8e0f1835994017890997904` |
| 493 | `388549ba89d6bb9ca70634beb00b16c80f56af784df0d46288dc155223aae092` | `db8164d7f414e7ae859053f8ef8a385bcf9344ad244dfb08931f5ba68d9ff65a` |
| 491 | `936781c9acde5a39bb893f8baf7e825b62d9428db7b5ebbedc941288995e8989` | `548118dffcf38a8074fdf64bbed5aa832650adf4c7643660a22664f1c63b6da7` |
| 494 | `0e97744cf66259f1b778f0124a8c290419622d557d9d9faa7c17cef7fdce95a3` | `7050ffe474bd69b305e5d25d97c1a99a89968ef028f349f09464bb37018268fc` |

| Dev494 artifact | SHA-256 |
| --- | --- |
| ARM ELF | `2efc6b1a81d372dbd7af5f6f410108d177bd9d53b0feac28c1f90eddb9061411` |
| VPK | `28b67a78099b3b8010475babdc9e57d41400045ddcdb88b642a7ec4590f4bd0a` |
| First transition receipt | `2e2bd515a470b03ee10ba9ac4ec3adb24b2e07d1260307dba7ac79f51f1e0e22` |
| Second transition receipt | `959c058bee83da219fcc467bed7ee910a104bbfe38fa3d360507836aa7002248` |
| Early exit receipt | `396e2a7c78808a5df5cbb415bbb682693b29fb7b6bd818f30409f3523e7f6be5` |
