# Dev279 | Rigid mesh lighting and buffer swaps

The dev269 M02 transition had a 16.54 FPS window near renderer frame
5,160. Renderer and gameplay frame numbers have separate origins.
Between renderer checkpoints 5,040 and 5,160, static cache hits increased
by 8,691, builds by 62 and rebuilds by three. The display counter advanced
434 vblanks across 120 frames. The 314 missed vblanks do not isolate GPU
cost. The same window recorded 356,790 material evaluations, 1,080
material cache hits and 528,974 submitted vertex array vertices.

## Change

Validate an existing lit mesh directly against WW3D's ambient, directional
lights and world rotation/scale. Preserve the original comparison order,
four-light limit, translation exclusion and reason for invalidation.
Building or observing a volatile entry still captures a full signature.
No changes to mesh eligibility, geometry, materials, scheduling or resolution.

The existing vblank record now reports the sum and maximum time spent
around vglSwapBuffers per 120 presents. Clear window state with renderer
statistics. Offscreen frames no longer advance the presentation window.
The swap measurement includes submission, possible queue and vblank waits
and profiler scope overhead. It cannot distinguish GPU execution from
display waits. Two clock reads per present and a fixed-size window were
added. The report accepts older records without counting them as zero-time
swaps. There is no extra log line per draw or frame.

## Host evidence

All 150,000 comparisons matched the previous capture-and-compare path,
including absent light environments, changes in ambient and directional
light, count limits, translation, rotation, signed zero and NaN. The
immediate and static mesh fixture compared 387,522 corners across 1,983
batches. All 88 focused checks passed.

The pinned ABBA benchmark replayed 192 lit checks per batch with zero
through four lights and occasional transform changes. After 200 warmups
per run, 4,000 batches per variant produced these host microsecond times.

| Variant | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Captured signature | 4.29 | 4.33 | 4.36 | 75.519 |
| Direct comparison | 1.58 | 1.60 | 1.64 | 84.279 |

Retain for physical comparison. The worst observation rose. The host
fixture models the comparison alone and cannot establish the proportion
of lit hits on hardware or predict an FPS increase.

A separate experiment removed vertex color scratch access unconditionally.
For 4,096 lit vertices in groups of 64 the median changed from 202.61
to 180.34 microseconds on one traversal but from 242.93 to 372.10 on
two traversals per group. Reject the blanket bypass. Local evidence is
in `build/dev279-ci/{final.log,timing.log,summary.log}`.

Repeat M02 with matched camera and input. Compare frame tails, swap
means and maxima, mesh rebuilds, memory headroom and visuals including
light transitions, shadows and object rotation. Hardware timing, high-water
and visual results remain pending. No changes were made to the installed dev269 executable.

The canonical build completed all 697 ARM steps and 583 checks. It retained
the dev211 integrated host log. All 18 manifest and 16 diagnostic entries
verified. Vita3K installed the matching package without launch.

- VPK SHA-256 `2b7e3b5398c0465863d4d74e8445b36b1e9f8e542bcb8bf34557c58461643795`
- SELF SHA-256 `7806419faca966fc0f09107863fea1e597f1bf154fc404e545d794309a129a46`
