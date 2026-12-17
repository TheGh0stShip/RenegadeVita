# Dev269 physical campaign session | 2026-12-17

The paired Vita ran A3.5-dev269, matching SELF SHA-256
`143aad21e736f24f3f18bb6d080ddacb561b99da5b42c2dac8b482ab6069828b`.
The hardware tester completed M01 from quicksave A, transitioned to
Armored Assault and reloaded M02 quicksave B. The tester stopped before
reaching the scientists and Möbius. The tester confirmed intentional
pause and sleep. Recording stopped on the host. No clean title exit,
M02 completion, exact final save location or physical acceptance inferred.

## Frame and audio evidence

| Segment | CSV rows | Mean interval FPS | Median / p95 / p99 / worst work (ms) | Over 100 ms | Silent blocks / output writes |
| --- | ---: | ---: | ---: | ---: | ---: |
| M01 quicksave A | 25,800 | 30.84 | 28.21 / 53.90 / 95.40 / 1143.78 | 234 | 87 / 47,324 |
| M02 from M01 | 27,244 | 26.38 | 35.08 / 55.59 / 78.66 / 2312.29 | 172 | 85 / 53,468 |
| M02 quicksave B | 31,080 | 35.68 | 25.51 / 42.41 / 57.19 / 1333.35 | 88 | 66 / 52,751 |

Rows are consecutive from frame one per segment. M01 shutdown recorded
25,896 frames. The final 96 did not survive as individual rows. The total
over 100 ms matched the shutdown count. M02 audio checkpoints were at
27,240 and 31,080. FPS uses consecutive recorder timestamps excluding
the two confirmed EVA pause intervals of 48.846 and 196.194 seconds.
This includes noninteractive frames. Route and idle time differ.
These numbers do not measure panel refresh or an improvement across builds.

Simulation took longer than rendering on 461 of the 494 frames over
100 ms. For 231 that matched a window's worst profile by process ordinal
and work duration, 182 contained audio scopes. Inclusive sampled scopes
overlap. The ending WWAudio update is inside render timing. In all three
segments the sampled write failure, stream open failure, backend error
and missing texture counters stayed at zero. Mixer lock contention still
caused silent blocks. Hardware underruns and overruns are unknown.
The player reported a missing menu logo despite successful asset loading.

The pre-deployment executable and saves were backed up. After the first
M02 run all three saves were backed up again and checked against device
hashes. The last verified quicksave B was 871,069 bytes. It predates the
later play. No title changes were made after launching dev269.

## Follow-up

Dev275 includes the menu plane comparison, retail reads, WAVE reuse, PCM
admission, low-queue recovery, stream cleanup and pool sampling changes.
Only dev269 ran on this Vita. Check the logo visually and compare the same
routes, sampler peaks, lock recoveries and first audio updates before
accepting changes. Save delays of 208–294 ms remain. See
[dev273](DEV273_PERFORMANCE.md) and [dev275](DEV275_PERFORMANCE.md).

Local-only evidence is under `build/device-evidence/dev269-20261217-075717`.
The 13-entry `dev269-session-telemetry.zip` contains the timing summary
and per-segment hitch, interval, window and audio CSVs. SHA-256
`5b21c87f56e1ffccf547c41ec97a76e08ad1f52d27bb4e8ac836f2bd3324c521`.
