# A3.5-dev275 | Repeated VitaGL allocator walks

## Physical timing signal on dev269

The recorder timestamps the end of each frame before diagnostic work.
Subtracting work time from consecutive timestamps captures the remaining
interval, including recorder overhead and any scheduling delay. The
30-frame memory and Miles samplers share a phase across loads. An extra
cost appears in the following interval, at frame numbers congruent to
2, 26 and 22 modulo 30 on the three routes below. This matches the
25,896-frame M01 handoff and 27,244-frame M02 handoff. Exclude the
48.846-second EVA pause from the first M02 segment. The M01 rows stop
at 25,800. The reload sample ends at 22,320.

| Route | Sample phase intervals | Median / p95 / p99 / worst gap (ms) | Other median (ms) | Gaps over 5 ms on phase / total |
| --- | ---: | ---: | ---: | ---: |
| M01 quicksave A | 860 | 10.690 / 15.168 / 17.274 / 19.031 | 0.088 | 786 / 789 |
| M02 campaign transition | 908 | 9.318 / 14.689 / 16.252 / 19.250 | 0.087 | 869 / 872 |
| M02 quicksave B | 744 | 6.687 / 10.050 / 11.515 / 12.466 | 0.082 | 621 / 628 |

Recorded interval rates were 30.84, 26.38 and 34.67 FPS on those
different routes. These averages include noninteractive frames and
are unsuitable for a comparative speedup claim. The phase association
does not isolate either sampler.

## Changes

The pinned vitaGL 6e7fe40 implementation sums the four internal pools
for VGL_MEM_ALL. Its free-space function calls sceClibMspaceMallocStats
for a populated pool. A snapshot read three pools individually then
repeated them as part of the aggregate. Read each pool once and sum
the results. The static mesh reserve check stops once a fresh subtotal
is sufficient for the original aggregate threshold. No memory estimate
is retained between allocations. Unknown layouts fall back to the library
aggregate. Logging and the 30-frame sampling cadence are preserved.

The new flight sample peaks line reports separate memory and audio query
times since the last report. Compare against the same three save routes,
watching allocation failures, minimum free space, frame intervals, audio
continuity and visible geometry. Concurrent allocator changes can still
make a multi-pool snapshot approximate. No new asset or frame buffers.

## Host comparison

Eight focused checks passed. The sanitizer fixture exercised 10,002
pool states per layout including zero, full, randomized free space
and a fifth internal pool. All comparisons at, above and below the
reserve agreed. The known layout queried four pools instead of seven
and satisfied a large-enough first pool in one query.

ARM disassembly confirms the fourth vglMemFree call in Query_Backend_Memory
changed from enum 5 (ALL) to enum 3 (BUDGET). The three preceding reads
are unchanged. See the local pools-274.asm and pools-275.asm extracts.

A synthetic host ABBA fixture used 4,096 volatile reads per pool to
model a walk. With 2,000 timed snapshots per path, median/p95/p99/worst
in microseconds were 6.160/6.219/6.230/33.409 before and
3.610/3.620/3.630/23.540 after. This is a work model only. The Vita
allocator, lock time and GPU were not simulated. See
`build/dev275-ci/{focused.log,pools.py,pools.log}` and the local
`build/device-evidence/dev269-20261217-075717/*intervals.csv` files.

Retained for matched physical measurement. No new physical result.
No changes were made to the running dev269 executable.

The canonical build completed all 697 ARM steps and 583 checks. It retained
the dev211 integrated host log. All 18 manifest and 16 diagnostic entries
verified. Vita3K installed the matching package without launch.

- VPK SHA-256 `ec1dbc3a9c3ddc2e0ea7015de6a1c1a5e1b400e535fa5fa661e226d4af095b5c`
- SELF SHA-256 `f882b31c4c65a3e6b73fea51fd45de411e0addb8163c58b617d4e183035a8928`
