# Repeated campaign sound creation · dev361

WWAudio checked file availability before consulting its 2D sound cache.
Across five host traces including menus and test activity (M03, M04,
M07, M09, M13), 221 of 415 clean records were hits. Of those, 63 were
resident and 158 streamed. The remaining 194 were cold.

## Change and risk

Only reuse a bare filename when the same opted-in factory opened it
and the original buffer is still cached. Keep the mount stable until
cache flush. Otherwise the old availability result could become stale.
Keep checking caller files, memory aliases, paths and unknown factories.
A stream still reads its data during playback. The change costs one
pointer per cache slot (four bytes on Vita) and a flag on WWAudio.

## Host comparison

With A31_HOST_REPEAT_2D=1 on the sanitized M03 reload route, alternate
256 pairs per sound per cycle on the same primed buffer. Check buffer
identity, filename and duration. Times measure creation in microseconds
before → after, excluding release. Other builds and replays ran concurrently.

| Cycle | Sound | Median | p95 | p99 | Worst |
| --- | --- | ---: | ---: | ---: | ---: |
| 1 | 00-n000e.wav | 17.439 → 0.510 | 57.359 → 2.349 | 73.379 → 5.230 | 77.739 → 6.130 |
| 1 | interface_rollover.wav | 17.429 → 0.540 | 63.179 → 3.780 | 88.209 → 6.700 | 117.578 → 34.710 |
| 1 | menu.mp3 | 18.074 → 0.550 | 67.699 → 2.510 | 110.948 → 5.420 | 171.598 → 35.720 |
| 2 | 00-n000e.wav | 7.800 → 0.590 | 13.990 → 1.180 | 21.650 → 12.440 | 54.599 → 31.200 |
| 2 | interface_rollover.wav | 8.005 → 0.530 | 16.730 → 2.820 | 49.929 → 5.410 | 54.087 → 61.779 |
| 2 | menu.mp3 | 7.890 → 0.490 | 28.960 → 2.410 | 52.199 → 7.150 | 84.889 → 30.659 |

Adopt for the reduction from 1,536 redundant file requests to zero.
All six medians and p95 and p99 values improved. The second rollover
maximum increased by 7.692 µs. Peak host RSS was 544,740 KiB for the
normal run and 540,876 KiB for the paired run containing both paths.
This comparison cannot isolate memory savings. Vita frame time, sound
continuity, memory and visuals remain unverified.

## Campaign regression evidence

Sanitized executable SHA-256
`ea7ea0e2710a676aa4c1224eb1586be1febd7619e8dfb21fc9a095871220ef88`
ran M13 and M01–M11 for 600 frames fresh and 600 after save restoration
each. All 24 cycles mixed nonzero sound and reported zero decode failures.
M07 after reload mixed nonzero audio in 530 of 600 frames, compared
with 531 on dev360 and 544 on dev359. The other 23 cycles each had
600 nonzero frames. Silence alone does not establish an underrun.
The two M03 radio branches passed after reload. Six M13 voices matched
decoded frame counts over 24 opens. Both M03 resident samples matched
source bytes in both orders. Those last two comparisons exercise existing
prewarming, independently of the new filename optimization.

A separate instrumented build counted 168 verified hits in 284 logged
2D calls across M02, M03, M11 and M13. M03 still made 269 resident 3D
loads over two cycles, including 72 movement loads across 51 names.
Only 18 distinct movement files fit the individual 20,000-byte limit,
and together they need 276,894 bytes, exceeding the 256 KiB budget.
Measure first-use stalls on the combat route before choosing any subset.
Do not change the shared 2D streaming threshold. Loading and first-frame
work can share a simulation timestamp, so summed loader time cannot
establish a live frame hitch.

Private SHA-256 manifests verified under the builder logs directory for
dev361-trace-222457, dev361-benchmark-223124, dev361-campaign-223043,
dev361-radio-223228, dev361-voices-223112, dev361-wave-223200 and
dev361-profile-223247. The trace and profile use diagnostic overlays.
