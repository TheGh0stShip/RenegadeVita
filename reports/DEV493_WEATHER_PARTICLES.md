# Snowfall at the M02 dam · dev492 and dev493

December 28, 2026 · Native PlayStation TV · Internal diagnostic builds

**Keep the change in development.** At the same view of the dam,
weather work fell from 7.27 to 6.01 ms per frame (17.4%).
Total frame work fell from 41.81 to 40.71 ms (2.6%). The game
averaged 23.68 FPS before and 24.30 FPS after the change.
All 1,920 timed frames exceeded the 33.33 ms budget for 30 FPS.
Even the work outside the weather system averaged 34.71 ms on
dev493. The next test should measure a moving route across the dam
and into M03 before drawing conclusions about normal play.

## Why this scene

In the [unrecorded dev483 run](DEV483_PSTV_VIDEO.md), the first five
120-frame windows averaged 4.52 ms updating weather and 3.77 ms
drawing it. The [previous draw trial](DEV474_WEATHER_RENDER.md)
shared camera data across particles. It left the weather simulation
and point tests alone. This comparison keeps that option off.

## What changed

The original weather system follows a linked list. The drawing loop
needs the next link and the current position even when a particle
is off screen. They were 48 bytes apart on ARM. The
[staging patch](../port/patches/combat-a54-weather-particles.patch)
places the link and all three coordinates in the first 16 bytes,
groups the other fields needed during flight and asks the CPU to
fetch the next node while it works on this one. Particle size stays
at 80 bytes with four-byte alignment. The pool still grows by 256
nodes. The patch changes neither the list order nor the particle cap.

The original frustum test distinguishes points inside the view from
points touching a plane. Weather only rejects outside points. The
draw now calls the original plane test in order and stops at the
first outside result. Points on the boundary still draw. Particle
density, random draws, collision rays, motion, fading and vertex
submission stay with the original engine.

The compiler emitted a prefetch instruction in the update and in
both draw paths. Neither draw calls the general point classifier
in the revised ARM object. Both retain the engine's plane tolerance.
These changes were tested together. Their separate contributions
remain unknown.

## Test conditions

The same paired PSTV launched the installed `RNEGA3101` executable
through the device bridge. Timed controller inputs navigated
Single Player → Load Game and loaded the same M02 checkpoint.
Both builds had development diagnostics enabled and used the default
kernel mask `07`. No campaign pilot or video recorder ran.

The player and camera positions matched on all 480 timed frames
of each launch. No movement or look input occurred in that window.
The first manual screenshot came afterward. A 200 ms right-stick
input at (192, 128) preceded the second screenshot. The game
continued simulating the world in real time, so characters and
individual flakes could move differently between runs.

## Frame timing

Times are milliseconds. The engine timer covers work inside a
frame. The 479 consecutive intervals between frame ends include
additional work. The rate uses those intervals. It does not count
HDMI presentations. Percentiles use nearest rank.

| Build and run | Work | Median | p95 | p99 | Worst | Mean interval | FPS |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 492 A | 41.605 | 41.535 | 45.646 | 49.933 | 53.501 | 42.034 | 23.79 |
| 492 B | 42.014 | 41.960 | 45.806 | 48.490 | 58.078 | 42.438 | 23.56 |
| 493 A | 40.869 | 40.665 | 44.809 | 48.416 | 51.705 | 41.306 | 24.21 |
| 493 B | 40.559 | 40.221 | 44.553 | 48.532 | 53.496 | 40.987 | 24.40 |

Work is the average time inside a frame. The median, p95, p99 and
worst columns describe that same timer. The table below shows the
intervals between frame ends.

| Build and run | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| 492 A | 41.972 | 46.587 | 51.108 | 68.043 |
| 492 B | 42.380 | 46.616 | 49.835 | 68.256 |
| 493 A | 41.092 | 45.643 | 49.211 | 67.966 |
| 493 B | 40.598 | 45.784 | 49.975 | 64.771 |

## Where time went

Milliseconds per frame. The particle list and terrain rays are parts
of the update. The draw is part of rendering. GPU work overlaps
CPU work. GPU averages use only the last three full 120-frame windows
because the first can include menu samples.

| Build and run | Simulation | Render | Update | Rays | List | Weather draw | GPU busy |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 492 A | 14.509 | 27.093 | 3.652 | 1.865 | 1.739 | 3.641 | 9.956 |
| 492 B | 14.760 | 27.251 | 3.655 | 1.857 | 1.747 | 3.596 | 9.962 |
| 493 A | 14.546 | 26.320 | 3.390 | 1.848 | 1.495 | 2.662 | 10.046 |
| 493 B | 14.488 | 26.068 | 3.355 | 1.827 | 1.483 | 2.604 | 10.015 |

Weather update plus draw, in consecutive 120-frame windows.

| Build and run | 1–120 | 121–240 | 241–360 | 361–480 | Mean |
| --- | ---: | ---: | ---: | ---: | ---: |
| 492 A | 6.898 | 7.359 | 7.375 | 7.542 | 7.294 |
| 492 B | 6.835 | 7.330 | 7.382 | 7.453 | 7.250 |
| 493 A | 5.699 | 6.129 | 6.165 | 6.214 | 6.052 |
| 493 B | 5.643 | 6.008 | 6.066 | 6.121 | 5.960 |

Time spent updating the list fell from 1.743 to 1.489 ms. Draw time
fell from 3.618 to 2.633 ms. Terrain ray time changed less, from
1.861 to 1.838 ms, with no changes to ray casting. Every 120-frame
weather sample on dev493 took less time than every dev492 sample.
Other frame work averaged 34.538 and 34.708 ms respectively.

The sessions ran in table order, both baselines first. The game
advanced by elapsed time. Cumulative draw calls at frame 480 ranged
from 89,366 to 90,621. The profiler estimated its clock overhead at
0.861 to 1.015 ms per frame. Times include that overhead. Two runs
per build cannot isolate the effect on unrelated game work or
predict the worst hitch on a longer route.

## Memory and pictures

The heap column is the largest of four in-use samples. Free VitaGL
memory is the lowest logged value. Immediate and circular peaks use
complete 120-frame pool windows wholly within gameplay. These samples
do not measure every allocation. All figures are bytes.

| Build and run | Heap used | VitaGL free | Immediate peak | Circular peak |
| --- | ---: | ---: | ---: | ---: |
| 492 A | 131,632,944 | 147,594,096 | 157,732 | 4,445,568 |
| 492 B | 131,686,184 | 147,594,096 | 156,004 | 4,445,974 |
| 493 A | 131,681,712 | 147,594,096 | 159,568 | 4,445,962 |
| 493 B | 131,761,504 | 147,594,096 | 155,428 | 4,445,544 |

All timed frames closed. The logs recorded no pool overruns, missing
textures, backend errors, incomplete renders, stream open failures or
failed output writes during those frames.

The two pictures from each run came from frames 689 and 905, 685
and 882, 668 and 864, and 676 and 861 in table order. Snow remained
visible against the sky, dam and control building. The wall, HUD and
objective marker aligned in the fixed view. Comparing 492 A with
493 A and 492 B with 493 B, the fixed camera transforms matched.
Mean absolute differences across RGB channels were 1.55 and 0.85
on a scale of 0 to 255. Repeats within the same build differed by
0.34 and 1.27 respectively. The pictures are not identical.

The turn exposed the lamp on the right. The final headings differed
between builds by 1.37° and 0.49° despite matching input plans.
An aircraft crossed the roof at different times. These shots check
visibility after the turn. They cannot establish identical animation,
input response or frame times during movement.

## Checks

The [host test](../tools/test_weather_render.py) compiles the original
and staged particle definitions, spawn, step and removal logic with
the engine's memory pool. It checks the live list in order across
180 updates, including settled particles, expiration and slot reuse.
It uses the same deterministic random inputs for both versions.

- 324,289 live particle comparisons, including 78,223 settled samples.
- 360 rendering cases with 664,524 particles, 947,823 identical submitted
  vertices and 385 batches in the same order.
- Additional checks on all six planes at the exact tolerance, adjacent
  floating-point values and oblique angles.

The new staging check caught a stale lowercase header on the first
trial. The staging script now refreshes `weathermgr.h` after patching
`WeatherMgr.h`. Both names have the same hash and the host test
checks both. The dev493 build used the corrected files.

All 15 focused tests passed, including the address and undefined
behavior sanitizer comparison. The wider run passed 1,431 cases
in 190 modules. Both canonical builds ran 596 checks with one skip,
then groups of 5, 32, 1 and 1. Both reused the dev318 integrated
host validation log. Dev492 used 853 staging patches and dev493 used
854. The ARM linker still warned about mixed enum sizes and a missing
GNU stack note. Both packages passed all 19 identity checks and 18
artifact checksums. Each VPK had seven entries. The installed Vita3K
executable matched each package and the emulator stayed closed.

All four launches exited through EVA, the main menu and Quit. The
bridge confirmed input release. The original executable, two saves,
three configuration files, four diagnostic files and both first-use
history files matched their original hashes after each run. The title
was idle and the 134 original capture paths remained. The game log
retains the test sessions.

During the first dev493 cleanup the host process stopped after the
player files had been restored and the new evidence verified. Before
resuming cleanup, we checked the paired console, the idle title and
the files again. Only verified test captures were removed. The final
checks passed before the second launch. No hardware files or saves
are included here.

The [published video](DEV483_PSTV_VIDEO.md) shows a moving dev483 run.
This stationary benchmark cannot establish performance across M02,
other missions or the handheld. [Dev491](DEV491_ANALOG_CONTROLS.md)
remains the internal player build. Dev419 and prerelease dev433 remain
the downloads. [Campaign beta](campaign/BETA_READINESS.md) is open.

## SHA-256

| Item | SHA-256 |
| --- | --- |
| 492 ELF | `439da39169aa65daa7666a4264a254761792c49b8bc45ee6d3a5adb588a2371f` |
| 492 VPK | `1db8e3456f6092209562a48cc70038a1baec963b2c85ad5b611050382f283b3f` |
| 492 PSTV executable | `7d787ba6bc0538afb5803cb117d917da0d561688e57d92c2b3e591f104ef827d` |
| 493 ELF | `6fac021b67da10ecf0103f8b91fc97cedc01f7cc52fc1dd91937e86b5e2ef379` |
| 493 VPK | `94f898b73fd7d33d875692a9fe7dccb5f4ece436434104bec3f8468dafe41e95` |
| 493 PSTV executable | `388549ba89d6bb9ca70634beb00b16c80f56af784df0d46288dc155223aae092` |
| 492 A session | `40f20dea41d000c31048a28b22c5a956ee0505c174d06162d4e2a060e7fa841e` |
| 492 A flight | `683a7573e04fd824792dc3b3acb5094d0eabf088a349e50ae56c5b68d4756484` |
| 492 A receipt | `cee9bf6e3608c1af80527b0356ffef96cd6daa6aa0d770ac22a401832a1daa02` |
| 492 B session | `688fa719fa07a8dca66e008f801f47dca28b2cc43b3e92c10ce25fc18a67b7f3` |
| 492 B flight | `d7aaa3ec2271df9ca64f730c116b5cbc3c066ba33e3cfc2ed030ac8ea09d02a9` |
| 492 B receipt | `44fc57c28f1037feb298ea1fe5b6300ee8e23ed1a50a92799114e999e1234657` |
| 493 A session | `03936f9c11ebdecde5a7257b6d8d03975336afeded981f831838c32648429bbc` |
| 493 A flight | `a9a23b51b0eaace78ceb40f36594acb319ab99921e7ab80cf79a26a6086d88c8` |
| 493 A receipt | `f78fd4ab38ee2abc45d18618de5461f0b7ded178a999fc05b64603ca2e31f4ec` |
| 493 B session | `b967172af7823b07fa7d650d7742f9637b16a1b0bef46fd6a6baeb82b5477306` |
| 493 B flight | `58e2d051ff2d6f38c0d00299c507879b5fcc229b5530be47af30d79b68c415b2` |
| 493 B receipt | `8accfa375e74d60464054aa7ea3520c72f413191ceaec0b48fcd956bed709c23` |
