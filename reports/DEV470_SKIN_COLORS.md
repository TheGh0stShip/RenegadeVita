# Textured character rendering at the M02 dam

December 28, 2026 · A3.5-dev470 · Internal measurement build

The [earlier profile](DEV469_SAVE_RECOVERY_AND_M02.md) estimated
7–9 ms per frame in the immediate mesh pass. The cost includes the
CPU work to prepare positions, texture coordinates and vertex colours,
and the time spent issuing the draw. This check isolates one part of
that work.

## Which draws qualify

The [Vita renderer](../port/renderer/vita/ww3d_vita_renderer.cpp)
uses white RGB modulation for textured, deforming character meshes.
The texture supplies the visible colour. The original material still
decides opacity, including the high byte of a per-vertex colour when
the diffuse source selects one. This rule predates the experiment.

A single-material pass in model order can draw the original position,
UV and index streams. On that path the old implementation prepared
a full lighting structure for white vertices. With vertex alpha it
then abandoned the vector path and looked up the material again for
each vertex. The change fills four RGBA values at a time using the
[existing ARM byte conversion](../port/platform/vita/renegade_vita_kernels.cpp)
and finishes the last one to three vertices individually. It uses
the existing output buffer. It changes no UVs, transforms, draw order,
texture ownership, animation or source data.

The original fast-path conditions still apply. These include at
least four vertices, validated indices, one material and shader,
eligible texture stages and prepared colour data. Other draws take
the existing path. The experimental bit is 0x10 in the existing
kernel mask. Both the light and colour bits must be enabled.

## Correctness checks

The [host comparison](../tools/host_vita_kernels_test.cpp) runs the
actual pass dispatcher and ARM lane model against the scalar alpha
decoder. It checks all 256 alpha bytes, constant opacity, out-of-range
values, signed zero, nonfinite inputs, both ends of the output buffer
and lengths from zero to 260. The 4,180 cases passed, including an
ASan and UBSan run. The test caught deliberately incorrect alpha
selection and incorrect tail handling. The broader kernel suite
also checked 60,000 randomized rounds.

The Vita startup check compares odd-length streams covering every
alpha byte and a constant opacity against the original scalar code.
A difference disables the experimental path. ARM disassembly confirms
a vector high-byte shift and interleaved RGBA stores.

## Physical PSTV comparison

Use the same checkpoint executable and the original Load Game menu.
Both trials start from a disposable copy of the [M02 save](campaign/M02_READINESS.md)
in slot 02 with 18 objectives. There is no movement or assisted
route. The frame profiler measures all immediate passes for the
first four 120-frame windows. It also times mesh submission, which
includes those passes. Do not add the two durations together.
The profile and capture settings differ from a player build.


All frame and stage times are in milliseconds except the last column.
The median and nearest-rank percentiles use the 480 individual frame
records in each trial. Stage times are means. The camera and player
positions stayed fixed. Captures came after the timed windows.

| Mode | Mean timed work (ms) | Median | p95 | p99 | Worst | Simulation | Render | Immediate | µs/pass |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Original | 40.990 | 40.965 | 45.022 | 49.541 | 61.787 | 14.815 | 26.172 | 7.358 | 136.53 |
| Opt-in | 40.118 | 39.718 | 44.002 | 46.869 | 54.854 | 13.924 | 26.191 | 7.375 | 133.18 |

The original path processed 25,869 immediate passes and the opt-in
path processed 26,581. Their parent mesh submission times were
12.707 and 12.710 ms per frame. The two runs counted 763,362 and
797,331 eligible vertices with constant opacity. Neither used
per-vertex alpha on this path. Simulation ran about 0.89 ms faster
in the second run while rendering took about 0.02 ms longer.
Every measured frame exceeded 33.33 ms. Three original frames
and two opt-in frames exceeded 50 ms.

The largest of four heap samples was 131,507,960 bytes in the first
trial and 131,208,496 in the second. The immediate and circular buffer
peaks were 141,856 and 4,444,650 bytes, then 140,524 and 4,455,024.
There were no reported overruns, missing textures or backend errors.
Both trials recorded 15 MiB free in the user pool and 147,598,912
bytes free across VitaGL pools. Each window of 480 frames contained
only one system memory reading. Peak system usage is unknown.

## What the images show

Both manual 960 × 544 frames show the same dam building, snowbank,
radar, objective indicator and character targeting overlay. The
recorded camera transforms and player state match. The character
moved and the snow changed between frames 510 and 526. Across the
full image, 87,908 of 522,240 pixels differed. The mean absolute
channel difference was 1.75 on a scale of 0 to 255. These two
frames cannot establish visual equivalence for every pose or material.

## Decision

Keep the player default at 0x07. The 0x17 comparison showed no
measurable reduction in total rendering time in this pair. Different
mesh counts and simulation times rule out attributing the timing difference
to vertex colours. The additional path stays opt-in for a scene that
exercises per-vertex alpha. Before reconsidering it, repeat the
comparison in both orders and check character silhouettes during
motion on both devices. The M02 frame-time target remains open.

## Package and provenance

The canonical build ran 592 main tests and reused the integrated
dev318 host validation log. The focused group passed 385 tests.
All 1,431 pure host tests in 190 modules passed. The build used
843 pinned patches, the complete single-player frontend and
development checkpoints. All 19 identity checks and 18 artifact
checksums passed. Vita3K installed the matching executable without
launching. This checkpoint is for development only.

The PSTV trials used one executable. Both exited cleanly. Two
original saves and three settings files matched their backups
after each run. The device returned to the dev469 player executable.
Raw frames, saves and session files stay private.

| Artifact | SHA-256 |
| --- | --- |
| VPK | `804910ec0f6378455b4913dee27eb8f758c20883bf651a36078a5d401b802838` |
| SELF | `91665524bbc7687a646348c96a7bc7743ae5bfee27cff76c2a73b6bfba265d4e` |
| ELF | `69f20f05faafde43a8befb581ddd24fadeadf7f009d70b73ed13328422e8d919` |
| Original receipt | `60874c5ec295b87e0205b60090d6ed46ee3d3fb1bc388464e5fe76a032b75335` |
| Original session | `4bce4d47ea44ad46ab16dbec5a2895699f9fb7cb6388532477eb2f4cabd5234c` |
| Original frame | `689aa31bead8cab75f9a49702fa8a8ffb5b693c5c0ff3bb91ed4e61dc970271d` |
| Opt-in receipt | `010e63540e50d8c6059459a9ea39f0b2dff8aa1d90ded90565af56bff3b801c7` |
| Opt-in session | `9ec9c62fec5bd617cc2dd3c7f7592a9b7fda1dca4fd8526aeaa5258bb6a11c7f` |
| Opt-in frame | `5872b677585c17f6f75ac7675f1ae98a2332bb0f952432e1f16bdd109e2d62e4` |
