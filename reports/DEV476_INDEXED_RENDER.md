# Indexed triangle submission at the M02 dam

Internal comparison A3.5-dev476 · December 28, 2026

The Vita renderer spent 23% less time submitting indexed triangles
with the new path enabled. Mean timed work on PSTV fell from 41.11
to 40.68 ms. The slowest frames took longer. The current player
build remains [dev475](DEV475_CONTROL_PROFILES.md).

## What WW3D submits

The original [weather draw](../staging/combat/WeatherMgr.cpp) creates
a triangle per particle. Its index buffer counts up from zero.
A full draw of 2,048 particles has 6,144 different corners. The general
[Vita renderer](../port/renderer/vita/ww3d_vita_renderer.cpp) checks a
table for each source vertex and builds new indices in first-use order.
For this sequence every lookup misses and the new indices reproduce
the ones WW3D supplied.

The optional path checks the whole sequence after normal format, buffer
and index validation. A draw has to fit one batch, use unlit immediate
records and pass both texture coordinates through without transforms.
The [record packer](../port/renderer/vita/ww3d_vita_indexed_vertex_records.h)
selects both UV offsets once and writes groups of up to 128 vertices
using the original stride, base and colour conversion. It passes the
original index slice to vitaGL and leaves the last corner's colour,
normal and coordinates current. A refused append resumes at the first
unwritten corner through the usual individual calls. Other submissions
still use the existing path. Particle visibility, lighting, simulation,
order and authored assets are unchanged.

## Checks before hardware

The [host fixture](../tools/vita_mesh_batch_test.cpp) compared the
production paths across 234 draws and 838,812 expanded corners. Exactly
70 draws qualified. The fixture checked bytes, order, the original
index address, append counts and final attributes. It covered unaligned
36 and 44 byte layouts, nonzero bases and first indices, UV selection,
lighting, transforms, mixed indices, the 12,288 corner limit and
refusals on the first and third append. Seven local negative checks
each caught an intentional defect. None of those changes shipped.

The [timing test](../tools/test_frame_profile.py) used unequal clock
intervals to check every call in 120 frames. Both ARM configurations
compiled the changed renderer and profiler. Only the checkpoint emits
the new breakdown.

## Matched PSTV runs

The control used the default mask `07`. The trial added bit `40`
for a mask of `47`. Both runs started from the same M02 dam save
and kept the player still. Player and camera positions matched in
every timed frame. The game advanced in real time. Snow, dialogue,
characters and draw counts could vary. No mission assistance ran.

The table uses milliseconds per frame. The median and nearest-rank
percentiles come from the first 480 individual gameplay frames of
each run, rounded to the nearest microsecond. Stage times are means. Weather drawing is part of rendering.

| Mask | Mean timed work (ms) | Median | p95 | p99 | Worst | Simulation | Render | Weather draw | Over 33.33 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 07 | 41.105 | 41.182 | 44.911 | 48.166 | 52.885 | 14.753 | 26.349 | 3.331 | 480 |
| 47 | 40.684 | 40.197 | 45.022 | 48.817 | 55.739 | 14.731 | 25.949 | 2.778 | 480 |

### Where the CPU time went

Mean milliseconds per frame. The immediate pass is part of mesh
submission. Range validation, colour preparation and direct drawing
are parts of that pass. The remainder also includes setup and other
batches. Indexed draws use a separate entry point. Sequential time
is nested within indexed time and begins after the eligibility scan.

| Mask | Mesh submit | Immediate | Range | Colour | Draw | Rest of immediate | Indexed | Sequential |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 07 | 12.698 | 7.405 | 0.089 | 0.750 | 0.944 | 5.622 | 2.285 | 0.000 |
| 47 | 12.719 | 7.414 | 0.090 | 0.755 | 0.955 | 5.614 | 1.759 | 0.415 |

The following counts cover all 480 frames. Memory is in bytes. Heap
usage is the maximum of the four checkpoint samples. VitaGL free
memory is the minimum reported by the flight recorder.

| Mask | Passes | Range | Colour | Draw | Indexed | Sequential | Heap max | VitaGL min free |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 07 | 26,047 | 15,425 | 15,425 | 15,425 | 21,055 | 0 | 131,422,592 | 147,598,912 |
| 47 | 26,120 | 15,491 | 15,491 | 15,491 | 21,109 | 960 | 131,669,352 | 147,598,912 |

Each window below shows the entire indexed path in ms per frame,
including the work of determining eligibility. The last column uses
the full run and measures microseconds per indexed call.

| Mask | Frames 1–120 | 121–240 | 241–360 | 361–480 | µs/call |
| --- | ---: | ---: | ---: | ---: | ---: |
| 07 | 2.243 | 2.285 | 2.373 | 2.238 | 52.09 |
| 47 | 1.775 | 1.749 | 1.813 | 1.700 | 40.00 |

The new path handled 240 submissions in each trial window, 960 in
total. All four indexed means fell even though the trial processed
21,109 calls against 21,055 in the control. The total difference
was 252,302 µs across 480 frames, or 0.526 ms per frame (23.0%).
Weather draw time fell in every window. Its timer includes indexed
submission. Adding both savings would double count some of the work.

Average frame time improved by 0.422 ms. The 95th percentile, 99th
percentile and worst frame took longer. In the worst control frame (176), simulation took
26.228 ms and rendering 26.654 ms. In the worst trial frame (179),
the corresponding times were 29.585 and 26.151 ms. Neither frame
uploaded a texture. A single pair of real-time runs cannot establish
the cause of the longer frames.

In the control, only 15,425 of 28,418 array batches used the direct
path. The three direct stages together accounted for 1.782 ms of the
7.405 ms immediate pass. The remaining 5.622 ms includes setup for
all passes. It cannot be attributed to a single fallback.

The three complete CPU/GPU load windows inside each trial had
120 late CPU frames apiece and zero late GPU frames. Their edges
differ from the four profiling windows. The profiler reported no
overflow. Its estimated clock cost was 0.709 and 0.713 ms per frame
respectively. These measurements include diagnostic overhead.

### Visual and runtime checks

Both runs finished without missing textures, incomplete scenes,
backend errors or audio write failures in the timed frames. The
manual captures at frames 557 and 572 share a camera transform.
The building, slope, skyline, radar and objective marker align. The
nearby soldier, first-person animation and falling snow moved.
127,257 of 522,240 pixels differed. The mean absolute
channel difference was 2.120 on a scale of 0 to 255.

The game quit cleanly in both runs. After the control exited, the
host collection process ended with status 143 during final checks.
The cause is unknown. A read-only retry verified the idle console,
executable and restored data before the trial began. The trial kept the original
480 frames.

## Decision

Keep the change opt-in. All 960 frames missed 30 FPS. Measure mesh
setup and batches that still copy individual vertices. Repeat with
a moving camera and on handheld.

## Build and evidence

A fresh 592-test suite and four smaller suites passed during the build.
The build reused the earlier dev318 integrated host log. Separately,
415 focused tests and 1,431 tests in 190 pure modules passed. The
renderer and pinned vitaGL checks included ASan and UBSan. Suites
overlap. All 847 patches staged. The ARM link retained 1,637 script
factories. The seven-file package passed 19 identity checks and all
18 manifest entries matched. Vita3K installed the same executable and
stayed closed.

Both trials used the same private save through the Load Game menu. All original saves, configuration and the dev475
player executable were restored. PSTV was idle at the end. The
handheld remains untested. Saves, logs and screen captures stay
private.

| Item | SHA-256 |
| --- | --- |
| VPK | `1f1f7eb0d5bc015ef353f206a4c2d30921dedac796e1ce4651977cf01ab7ca92` |
| SELF | `9ebe0042eef5eda524b83f310ffa10cd80d526e241c11180a7a3ace43790ef3b` |
| ELF | `6697d599304ff605a41ea5c0b52c826e5b1b6a90a73a4c230577b588c9eb7500` |
| M02 save | `559a5a7a54cdbeecd1386a4ddc13f089bb45ef4524adc426ece7dc9a606a77ea` |
| 07 receipt | `5c568a0ca832d3204faadf7da2df6bfb7375d2edef3299cd690f69b2c78fb400` |
| 07 session | `8ebf3665cc7224cce427ed7061fd5b8820410d022ecc702c082ea52012f0f909` |
| 07 capture | `8d571c1b36d2407b3b92c661c5090d7bcc8527fe6bb0de04105c83c73c10b456` |
| 47 receipt | `5cf8b0e5734430a63bf2b677cf356a86a09b6cfb7d2b9b1eecc87ee714863267` |
| 47 session | `8bbfce9995f365bda21f13ef6c819325398caa3f68b819f450b6ef58376fbb7c` |
| 47 capture | `04a7780d612a623890348251bcfcbda4594444a1b9663e002557860491eadcc0` |
