# Dev277 | Audio mixer block peaks

## Why this change

The [dev269 session](DEV269_PHYSICAL_CAMPAIGN.md) recorded 87, 85 and 66
silent fallback blocks in M01, the M02 transition and the M02 reload.
These indicate mixer lock contention. A shorter mixer critical section
can reduce waits for the game thread. It cannot guarantee that the game
thread releases the same mutex before the next audio deadline.

The provider previously computed a clipped absolute magnitude for each
stereo component, including a lifetime peak update inside the stream
loop. Because clipping is monotonic, the most negative and most positive
values determine the peak. Keep signed 32-bit extrema, clamp before
negation and compare once per block. A zero peak means silence. The
output path still saturates every component and the separate stream
meter still measures the sum of streaming voices. No new buffers,
sample rate changes, voice limits or scheduling changes were introduced.

## Host validation

Fifty focused tests passed. The fixture checks all 119 contiguous ranges
including empty ranges starting inside a 14-value vector, both with
and without output. It covers INT32_MIN, INT32_MAX, asymmetric clipping
and writes beyond the requested range. The existing scalar reference
also checks output, counters, loop and decoder state across 1,500
sanitized and 3,000 optimized scenarios.

Two pinned ABBA comparisons of dev276 and dev277 used 1,024-frame blocks,
one stereo stream and zero, three or eleven additional stereo voices.
Each voice looped deterministic 22,050 Hz PCM at volume 101, pan 64.
Each comparison retained 24,000 blocks per version and voice count after
discarding 100 warmups per run. Output digests, peak and streaming
nonzero counts matched. Times below are host microseconds inside Mix_Locked,
excluding the lock call. The second run also sampled thread CPU time.

| Voices | Run | Dev276 median / p95 / p99 / worst | Dev277 median / p95 / p99 / worst |
| ---: | --- | --- | --- |
| 1 | First | 6.360 / 7.040 / 9.770 / 71.759 | 5.040 / 5.560 / 7.720 / 91.179 |
| 4 | First | 17.680 / 18.220 / 27.869 / 84.279 | 16.200 / 17.630 / 26.059 / 83.419 |
| 12 | First | 44.269 / 50.919 / 65.349 / 109.859 | 42.759 / 49.050 / 63.159 / 187.427 |
| 1 | Second | 6.449 / 6.540 / 8.130 / 58.460 | 5.170 / 6.000 / 7.210 / 65.289 |
| 4 | Second | 17.760 / 18.449 / 28.169 / 86.989 | 16.420 / 17.000 / 26.680 / 123.718 |
| 12 | Second | 44.589 / 52.699 / 66.989 / 167.868 | 43.089 / 49.369 / 64.769 / 129.759 |

Median improved in 71 of 72 paired runs. Worst time improved in 41 of
72. The initial unpinned comparison also showed mixed tails. Host
outliers remain unresolved. Adopt for hardware comparison on the strength
of reproducible median reductions, exact reference output and the ARM
vectorization check. Local evidence is under `build/dev277-ci/` in
`bench.log`, `pinned/repeat.log`, `clock/repeat.log`, `arm-probe.log`
and `io-tests.log`.

The original-engine M01 intro replay passed two in-process cycles with
a fixed 33 ms step. The instrumented dev258 sanitizer harness rebuilt
the provider, decoder, WWAudio, file factory and interactive entry.
Stream name, byte count and success matched dev276 on all 114 opens.
The replay reported 93 WAVE member hits and 94 stream probe hits.
See `build/dev277-ci/mix/run.log`. This replay checks the opening
sequence. The scalar mixer tests establish sample equivalence.

The canonical ARMv7 objects retained NEONv1 and the VFP register ABI.
The dev277 output thread contains 14 signed 32-bit vector min/max
instructions, compared with zero in dev276. Its symbol grew by 144 bytes.
The separate mixer symbol grew by 736 bytes. These are object code sizes.
See `build/dev277-ci/arm-check.log`.

## Hardware follow-up

Repeat the M01 and M02 saves and camera routes. Compare silent blocks per
output write, mixer lock recoveries, frame timings and memory headroom.
No Vita FPS, hardware underrun, memory high-water, audible or visual
improvement has been verified. No changes were made to the installed dev269 executable.

The canonical build completed all 697 ARM steps and 583 checks. It retained
the dev211 integrated host log. All 18 manifest and 16 diagnostic entries
verified. Vita3K installed the matching package without launch.

- VPK SHA-256 `54fae5a3c5ec5b4b289a0c95f5d2fa8c17d4568e0eddb24a43e090fce672532d`
- SELF SHA-256 `a87837eadddb30bdb7096b4e82e780d63c652b99df25343f23e30fc07732271a`
