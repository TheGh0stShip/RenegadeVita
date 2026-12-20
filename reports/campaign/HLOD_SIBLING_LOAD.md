# Campaign model loading · dev357

## What changed

The original engine resolves a child such as `C_NOD_SNIPER_L1.SNIPER_1`
by parsing the container W3D. The HLOD also requests 17 `K_` names.
The inspected container in always.dat has three mesh chunks and one
HLOD. Reopening it for those names rebuilt and discarded duplicate
prototypes. The loader correctly reported failure for those duplicates,
so the earlier success-only cache could never remove this work.

Each HLOD now remembers the last successfully parsed primary file for
dotted children during its own LOD loop. The original prototype lookup
still runs first. Only an exact filename match skips the redundant
primary parse. Parent-directory fallback, the second prototype lookup,
missing-object reporting and the original bone attachment remain.
Failed reads are retried. Aggregates, later instances and nested
constructions have independent state. The risk is suppressing a changed
file within one synchronous LOD construction. Retail files stay immutable
during construction. No names, meshes or collision objects were invented.
The missing child references still require a retail behavior comparison.

Both the host data set and Steam returned 17/17, 17/17, 0/17 and
17/17 matching collision names for the sniper's four arrays in file
order (L3, L2, L1, L0). See `build/dev357-ci/sniper-levels.txt`.
HLodDefClass reads these arrays in order. HLodClass uses LodCount−1
for ray, axis-aligned box and oriented box tests, independent of display
detail. That selects L0, which supplies all 17 names including K_HEAD.
The incomplete L1 data alone cannot establish a hit detection defect.
Verify live projectile hits and damage scaling across viewing distances.

The host interactive harness also used lite WW3D initialization. That
skipped DAZZLE.INI and produced hundreds of misleading truck and tank
light requests in M02. Matching the Vita's full initialization removed
that discrepancy. Headless rendering still skips drawing the lights
and decals. No physical vehicle lighting improvement is claimed.

## Measured results

Local managed logs under dev357-full-211747 and dev357-sibling-211951
contain the two full-initialization traces. Each mission used the host
original engine with sanitizers, CAMPAIGN_RESUME, a fresh profile and
two 600-frame cycles. Timings below include the primary sniper file
loader across both cycles. Counts reflect recorded lines.

| Route | Primary calls before → after | Total loader ms before → after |
| --- | ---: | ---: |
| M03 | 36 → 2 | 79.288 → 4.654 |
| M11 | 120 → 52 | 280.330 → 104.096 |

M03 recorded 34 missing child requests in each trace. M11 varied from
118 to 84, so its total change also reflects different encounters.
First-frame geometry counters matched in both cycles of M01–M03 and
M11. Player samples matched in M01–M03. M11 shield values varied after
reload, including between repeated baseline runs. Full gameplay parity
remains unverified.

The separate dev357-paired-212126 M11 benchmark disabled file traces,
used the same default camera and no input at a fixed 16 ms simulation
step, and alternated baseline, candidate, candidate, baseline. Each
side includes four loads and 2,396 subsequent frames. Times are host
wall milliseconds, with nearest-rank tails. One baseline frame 312
line was split by a headless decal warning. Joining its two fragments
in analysis recovered 2.787 ms through simulation and 3.787 ms total.

| Scope | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Cycle start to frame loop, baseline | 1956.269 | 2178.700 | 2178.700 | 2178.700 |
| Cycle start to frame loop, candidate | 1841.086 | 3253.585 | 3253.585 | 3253.585 |
| First frame, baseline | 975.128 | 1103.475 | 1103.475 | 1103.475 |
| First frame, candidate | 980.536 | 1086.516 | 1086.516 | 1086.516 |
| Subsequent frames, baseline | 2.647 | 9.600 | 24.825 | 77.708 |
| Subsequent frames, candidate | 2.648 | 9.351 | 21.830 | 64.172 |
| Through simulation, baseline | 1.414 | 7.819 | 18.507 | 76.038 |
| Through simulation, candidate | 1.419 | 7.347 | 15.929 | 48.573 |

Peak host process RSS was 555,600 KiB before and 554,308 KiB after.
The slowest candidate load coincided with other project activity.
Four samples cannot establish a load-time trend. Retain the scoped
change for the demonstrated duplicate work. Defer first-frame, FPS,
GPU memory and visual acceptance to matched physical measurements.
Repeat the cold-load outlier in isolation. No Vita deployment.

## Rebuilt host and ARM evidence

The fresh 669-step sanitized interactive host build ran M13 and M01–M11
against retail-pc with separate user, save, cache and mod directories.
All twelve CAMPAIGN_RESUME runs recorded a successful write, archive
admission and reload. Each completed 600 frames before and 600 after
reload. The 24 cycles total 14,400 frames. No sanitizer error was logged.
See managed logs dev357-campaign-212655 and the host and log hashes there.
Mission jumps and short reload checks leave natural progression open.

The development package used the retained dev318 validation log plus
570 primary tests (one skipped), 33 supplemental checks and 699 ARM
steps. Vita3K setup verified the installed SELF without launching.
For the ELF, SELF and VPK hashes see [build state](../BUILD_STATE.json).
