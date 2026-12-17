# Dev280 | WW3D mesh submission and material cache lifetime

The dev269 M02 window around renderer frame 5,160 included 528,974
vertex array vertices and 356,790 material evaluations. Dev279 recorded
the physical timing breakdown. This candidate targets CPU work inside
submission. The share of time spent waiting on the GPU remains unknown.

## Scope and correctness

WW3D MeshMatDescClass returns pass constants when no material, shader
or texture array exists (meshmatdesc.cpp, lines 512–549). For such
nonprocedural passes, resolve state once while the batch remains open.
An invalid first corner disables reuse for the rest of the pass to
preserve the original null material transition. Check all three indices
and submit valid corners in order. When the indexed batch already
deduplicates vertices, skip the redundant per-vertex color cache for
uniform passes. Keep constant colors and prepared lights. Mixed passes,
procedural overlays and immediate fallback retain color caching.

Clear constant material generations on shutdown and generation wrap.
A forced UINT32_MAX rollover test reproduced a stale opacity of 0.700
in dev279 for a material whose opacity changed to 0.125. Dev280 returned
0.125. The test exercises wrap. Shutdown was checked by source inspection.
There is no evidence tying this rare case to a particular visual report.

55 focused checks passed, including ASan/UBSan fixtures. Comparisons
covered 1,424,880 corners in 40 batch cases, 216,000 generic indexed
corners and 387,522 static and immediate corners across 1,983 batches.
Color checks covered 96,000 unique calls, 192,000 regular comparisons
and 15,360 skin alpha cases. No additional mesh buffers, LOD changes,
simulation changes or changes to authored effects.

## Host CPU measurements

Dev279 (a9fe59f) versus dev280, production submission fixture at -O2,
CPU 7, one indexed pass with 4,000 triangles. Each ABBA trial used
50 warmups then 500 samples per leg, 1,000 measured samples per version.
Mixed state changes every 37 triangles. Draw and emission totals matched.
Times in microseconds per pass, excluding GPU execution.

| Trial | State | Version | Median | p95 | p99 | Worst |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| 16 | mixed | 279 | 72.769 | 82.939 | 94.789 | 110.989 |
| 16 | mixed | 280 | 68.229 | 77.489 | 84.779 | 102.468 |
| 16 | uniform | 279 | 64.369 | 74.349 | 77.619 | 110.329 |
| 16 | uniform | 280 | 46.409 | 55.630 | 63.879 | 136.668 |
| 17 | mixed | 279 | 73.209 | 83.088 | 96.628 | 178.157 |
| 17 | mixed | 280 | 68.489 | 79.789 | 89.269 | 137.108 |
| 17 | uniform | 279 | 64.809 | 75.019 | 87.589 | 110.658 |
| 17 | uniform | 280 | 46.049 | 54.199 | 63.069 | 98.908 |

Retain for device comparison. Median cost fell 28–29% for uniform
passes and about 6% for mixed passes. Worst uniform time rose in trial
16. Reject a blanket cache bypass because it penalizes repeated vertices.

A private Steam W3D metadata survey found single-ID pass records in
3,809/4,190 M01 and 5,349/6,356 M02 passes. These covered 125,794/148,357
and 118,404/213,649 authored triangles across passes respectively.
Shared archives had 15,534/17,423 and 2,683/3,379 such records in
always.dat and Always2.dat. Runtime eligibility and visibility depend
on WW3D state. These counts cannot predict a frame rate.

## Validation

Both renderer objects report ARMv7, NEONv1 and VFP register arguments.
The renderer object's text size fell from 108,492 to 107,936 bytes.
Data and BSS stayed at 59 and 4,348,480 bytes. Local evidence is in
`build/dev280-ci/` under arm-check.log, bench16.log, bench17.log,
survey.log and final.log.

Compare the same M01 and M02 routes and cameras on hardware, recording
frame percentiles, swap windows, simulation and render costs, audio
starvation and memory high-water. Check skinned actors, overlays,
transparency, vehicle materials and particles visually. Physical FPS,
memory and visual results remain unmeasured for dev280.
No changes were made to the installed dev269 executable.

The canonical build completed all 697 ARM steps and 583 checks. It retained
the dev211 integrated host log. All 18 manifest and 16 diagnostic entries
verified. Vita3K installed the matching package without launch.

- VPK SHA-256 `19f61daef06077b3ce4b0ed1fdde5ecb200963111c98253c5587d41d8430496b`
- SELF SHA-256 `7a3d81db5b46269d779ff54d69f577f669bcd6882211516a622d13a6b368dd4c`
