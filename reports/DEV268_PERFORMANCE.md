# Dev268 campaign performance

## Physical starting point

The last hardware evidence is the [dev265 campaign](DEV265_PHYSICAL_CAMPAIGN.md).
FPS here is completed frame intervals divided by elapsed recorder time from
frame 60 to the last consecutive CSV row. This includes cinematics and
uncontrolled intervals. The low column is the minimum over disjoint groups of
120 intervals starting at frame 61. These are engine timings. The recorder
cannot measure how many distinct images the panel displayed.

| Mission | Last CSV frame | Mean FPS | Low 120-frame FPS | Silent blocks | Audio checkpoint |
| --- | ---: | ---: | ---: | ---: | ---: |
| M13 | 10,560 | 33.63 | 14.32 | 429 | 10,566 |
| M01 | 38,671 | 30.54 | 14.63 | 1,315 | 38,760 |
| M02 opening | 1,511 | 28.09 | 15.68 | 135 | 1,511 |

Using the same controlled-frame filters as the dev265 report gives a
different view of the slow frames. Frame work is in milliseconds.

| Mission | Samples | Median | p95 | p99 | Worst | Over 50 ms | Over 100 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M13 | 6,887 | 27.33 | 62.91 | 119.19 | 554.67 | 624 | 112 |
| M01 | 36,755 | 29.28 | 51.84 | 97.67 | 513.23 | 2,092 | 349 |
| M02 | 1,450 | 27.81 | 64.16 | 141.26 | 596.25 | 160 | 30 |

Simulation exceeded the render interval on 96, 234 and 27 of the frames
over 100 ms respectively. The render interval also includes WWAudio frame
updates and mission progress handling. Only 13 of 86 M01 render intervals
over 100 ms coincided with an increase in the texture upload counter.
Mesh buffers are separate from textures. The largest M01 render interval
was 502.19 ms with no texture upload. These observations do not isolate
a single cause.

## Audio changes

Dev267 let the output thread run during stream preparation. Dev268 also
yields the mixer while hashing and decoding idle 2D and spatial samples.
The recursive API mutex protects sample ownership. Cache lookup, publishing
a new source and clearing an invalid 3D replacement stay synchronized.
Active replacements remain atomic. A decoder-boundary test with an unrelated
playing voice reproduced 0/4 audible ticks before and 4/4 after, covering
successful and malformed WAV replacements. The active replacement tests
verify 2D failure preserves the old source and 3D failure clears it.

The default RVAU1 mask is now 3. Bit 0 reserves space for the final ADPCM
output, including validated padding. The host header check identified 264
potential regrowth cases in 8,915 ADPCM entries. Bit 1 checks the existing
PCM cache before decoding a stream and holds a reference until publication.
This uses the existing content hash and length key, eviction budget, gains
and playback arithmetic. It still reads the file. A valid local flag
overrides the default. The second-open policy and image pool stay off.

The previous write counts could miss submissions whenever the mixer was
busy after the audio call returned. Dev268 counts success and failure
independently of that lock. The test forces contention through two successful
results, one failure and a reset. Stream metadata remains best effort.
The physical silent counts measure deliberate zero blocks on lock timeout.
Neither those counts nor a successful device write establish a hardware
underrun or overrun count. No retry succeeded at the recorded checkpoints.

### Repeated WAV host fixture

Three runs of 1,140 reads after 20 warmups each, with identical 76,860-byte
WAV data and a concurrent mixer tick per measured read. Columns give the
median of the three run percentiles in microseconds, the largest observed
latency and the highest process RSS in KiB. Both builds mixed all 3,420 ticks.

| Provider | Median | p95 | p99 | Worst | RSS |
| --- | ---: | ---: | ---: | ---: | ---: |
| Dev267, mask 0 | 393.99 | 419.40 | 436.12 | 597.52 | 4,100 |
| Dev268, mask 3 | 15.40 | 15.84 | 28.82 | 152.42 | 3,844 |

The fixture reuses one image. Its speedup cannot be applied to first-use
dialogue or converted to gameplay FPS.

### Original-engine M01 replay with music

The ordinary sanitized host harness passed two M01 cycles of 1,800 frames
and two M13 cycles of 5,000 frames with a 33 ms simulation step. It omits
the Vita MPEG path. A separate instrumented host build linked mpg123,
using the production decoder and the same original M01 replay. This made
the six MPEG opens per pair of cycles testable alongside the 108 WAVs.

The reference used dev268 with mask 0. The candidate used its default
mask 3. Each run comprised two cycles. Run order was reference, candidate,
candidate, reference, then the opposite sequence. Each had the same
114 ordered file names and sizes, 19,736,068 bytes, and all opens succeeded.
Warm cache lookups avoided 376 of 432 WAV decodes across four candidate
runs. The host manual mixer cannot reproduce a hardware output deadline.

| Stream open, ms | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Reference, all 456 opens | 12.430 | 25.789 | 96.805 | 201.868 |
| Candidate, all 456 opens | 6.895 | 21.616 | 41.125 | 56.659 |
| Reference, 432 WAV | 12.401 | 25.789 | 96.805 | 201.868 |
| Candidate, 432 WAV | 6.706 | 18.383 | 41.125 | 56.659 |
| Reference, 24 MP3 | 14.836 | 21.916 | 66.740 | 66.740 |
| Candidate, 24 MP3 | 17.465 | 33.671 | 35.027 | 35.027 |

Timing covers opening after lock acquisition through source publication.
The first four runs alone had a worse combined candidate p95
(30.814 vs 25.269 ms). The second four favored the candidate
(12.256 vs 39.397 ms). Background build and disk activity varied.
MP3 median and p95 rose in the pooled comparison. MP3 uses the same
playback preparation and bypasses PCM reuse in both modes. Keep the
settings in this test candidate for the consistent reduction in redundant
work. Hardware pacing, music continuity and the effect on low FPS remain
unverified.

## Static mesh uploads

The dev265 flight recorder retained 48 distinct worst-frame profile lines
mentioning static mesh upload. One included a 326 ms inclusive estimate
in a 393 ms frame. Sampling extrapolation can overstate individual costs.
Telemetry showed up to 68 build attempts in one frame and no recorded
budget eviction. The candidate limits new cache work at the original
renderer boundary.

After 2,000 microseconds of measured upload work in a frame, a fresh miss
returns to the existing immediate draw path without creating a failed
cache entry. Previously cached geometry still validates, invalidations
still run, and loading-screen prebuilds are unaffected. The clock resets
each frame. This is a soft limit. One large upload or necessary rebuild
can exceed it. Repeated churn can prolong immediate drawing and increase
CPU cost. The renderer now logs cumulative deferred misses and the largest
per-frame upload time for each window.

With 68 distinct persistent lit instances and 500 microseconds of simulated
time per upload, the test admitted four per frame, cached all 68 by frame
17 and hit every entry on frame 18. Another test verifies fresh misses
after a single oversized time charge, hit validation and next-frame retry.
Geometry equivalence covered 387,522 corners. GPU memory and image quality
need physical comparison. No geometry, visibility, physics or game clock
changes were made.

## Build and remaining device work

All 697 ARM steps, 583 canonical checks and 74 sanitizer probes passed.
The canonical build retained the dev211 integrated log. The mission replays
above ran separately on the current sources. The first Python run overlapped
restaging and reported 33 failures and 16 errors. Once staging finished,
all 178 tests across the affected range and related modules passed, covering
1,693 tests together with the unaffected results. Local evidence lives in
`build/dev268-ci/`.

The 18 manifest entries and 16 diagnostic files verified. Vita3K installed
the matching executable without launch. No physical deployment occurred.

- VPK SHA-256 `281e6d8bd92bf634b016900825d663c14a12ec50c3780bd3b406e260b9c5278f`
- SELF SHA-256 `d2380dea7004f86e52a64a5d5b795e0a5ae1731424c333ef7ba34a633ae0d0c9`

Repeat M13 and M01 on hardware through dialogue, ambush, tank entry,
vehicle destruction, the Nod base and saves. Compare frame tails, simulation
time, upload peaks, deferred meshes, silent blocks and output failures.
Silent blocks alone cannot establish hardware underruns or overruns.
Check music against ambience, ladder prompts, waterfall and tank rendering.
Reload the M02 save and continue Armored Assault. Device gains remain unknown.
