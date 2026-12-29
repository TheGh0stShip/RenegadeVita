# Dev500 · Engine memory, scene queries and campaign guidance

**Internal alpha, December 28, 2026.** Dev500 combines the platform and
engine changes in a single candidate after dev498. There was no dev499
package. The earlier public download and physical baseline are unchanged.
See the [performance measurements](PERFORMANCE_HYPOTHESIS_LEDGER.md#dev500-memory-caches-and-scene-queries)
for timings, tail regressions, workloads and adoption decisions.

## What changed for players

- **M07 radar.** The protection and escape objectives both point to
  object 100717. When 710 completed, the old callback cleared the marker
  while 709 still needed it. The [objective manager](../staging/combat/objectives.cpp)
  now picks the highest-priority pending owner when a target changes,
  completes or is removed. A switch from a fixed position to an object
  also turns off the duplicate fixed blip. In the 33 ms run from M03,
  710 completed at 2,085.74 s and 709 at 2,319.52 s. The interval was
  233.78 simulated seconds. The host checks verify the shape and color
  calls. Visual confirmation remains open. Loading an older save that
  already lost its marker can leave it missing until the next update.
- **M05 and M07 objective events.** Conversation notifications using
  system IDs 1000000032 and 1000000033 reached the status switch as
  though their remark numbers were instructions. Dev498 recorded five
  bogus early status writes in its 33 ms chain. The same check on
  dev500 recorded zero. Both controllers still receive authored
  commands. Tests include relocation, hide, resume, completion and
  failure. The original mission failure rules still apply.
- **EVA map.** The [map control](../staging/wwui/mapctrl.cpp) stores
  offsets in texture pixels. Drag and marker centering now stop at half
  the unused extent on each axis after zoom. A map that fits stays
  centered. Zoom buttons, viewport changes and replacement textures
  refresh the bounds. The test exercises a non-square map from 0.5×
  to 1.5×, including drag past the edge and repeated zoom changes.
- **Streaming and menus.** Opening and readahead caches let independent
  read-only cursors share immutable audio bytes. A request too large
  for the budget no longer blocks smaller sounds behind it. The level
  releases the temporary sound plan after copying its requests. If the
  shared reader cannot start, the menu returns its 32 MiB allocation
  and keeps the ordinary file path. Injected failures cover unavailable
  memory, insufficient reserve, missing archives and thread creation.

## Memory accounting

The ARM ELF sheds **9,049,072 bytes (8.63 MiB) of BSS**.
Of that change, 8 MiB goes into the fixed newlib heap so demand-allocated
records have room. The two ELF load segments plus the configured heap
are 658,160 bytes smaller in total before loader alignment and runtime
allocations. The heap value below was read back from the executable.

| ARM bytes | Dev498 | Dev500 |
| --- | ---: | ---: |
| Registry table | 5,019,904 | 10,496 |
| Mesh table | 4,063,256 | 33,184 |
| All BSS, including both tables | 17,985,308 | 8,936,236 |
| Executable load segment | 9,506,804 | 9,509,108 |
| Writable load segment | 18,051,292 | 9,002,220 |
| Fixed newlib heap | 201,326,592 | 209,715,200 |
| Load segments plus heap | 228,884,688 | 228,226,528 |

The registry retains its original 64-key, 128-values-per-key API. It now
allocates eight records at a time. Deleting the last value in a page
releases the page. Tests fill and reread all 8,192 entries, cross a page
boundary with a failed allocation, retry, check read-only access and
replace binary values with numbers or text. The maximum 512-byte binary
value has space for a separate terminator. Mission rank and movie
persistence retain their original providers.

Static mesh IDs fit in two bytes and the renderer allocates records
as needed. It keeps the prior entry and GPU limits. The registry and
mesh pages together can require about 7.72 MiB before bookkeeping and
mesh compaction. Detached sound cursors can keep data alive beyond
cache eviction. Actual allocation peaks, fragmentation, graphics pool
capacity and the effect on frame pacing still need device measurements.

The host's sampled live heap in the continuous 33 ms route was mixed.
The largest reading came from M10 in both builds. M10 rose by
1,129,536 bytes. M07–M09 fell by 2.46–5.32 MB. The play traces diverge
and the final mission ended at different steps, so this comparison
cannot isolate an individual allocator change. Host allocations and
native memory pools have different layouts.

| Mission | Dev498 bytes | Dev500 bytes |
| --- | ---: | ---: |
| M03 | 187,554,768 | 187,569,584 |
| M04 | 149,317,920 | 149,342,912 |
| M05 | 182,063,952 | 182,093,296 |
| M06 | 142,576,576 | 144,595,760 |
| M07 | 198,301,856 | 195,841,520 |
| M08 | 185,448,032 | 180,128,176 |
| M09 | 144,466,848 | 139,701,744 |
| M10 | 223,866,704 | 224,996,240 |
| M11 | 163,731,168 | 157,067,696 |

## Campaign checks

The same host executable ran at fixed simulation steps with no restarts.
The assisted runs used the existing driver with health, armor, inventory
and key assistance. The tests made no changes to that driver, level
content, difficulty or mission win conditions. Step duration describes
simulation input cadence. It does not measure rendered FPS.

| Assisted start | Step | Wins | Uninterrupted handoffs | Teleports | Outcome |
| --- | ---: | --- | ---: | ---: | --- |
| M03 | 16 ms | M03–M05 | 3 | 1 | M06 failed at 13/25 |
| M03 | 33 ms | M03–M10 | 8 | 0 | M11 failed at 56/60 |
| M07 | 16 ms | None | 0 | 0 | M07 failed at 17/34 |
| M07 | 33 ms | M07–M11 | 4 | 0 | M11 complete |
| M08 | 16 ms | M08–M10 | 3 | 0 | M11 failed at 56/60 |
| M11 | 16 ms | M11 | 0 | 0 | M11 complete |
| M11 | 33 ms | M11 | 0 | 0 | M11 complete |

No assisted run skipped a goal. The 33 ms run from M03 reported
33,096 points of health and armor restored. It reached M11’s final
platform with Sydney. She died during the approach, before the wait
at step 56 finished. The separate 33 ms start in M07 reached the same
platform and won M11. Dev498 had one successful assisted chain from
M03 at 33 ms. Dev500 did not repeat that uninterrupted result.

At 16 ms from M08, Sydney also died at the final platform during
step 56. Fresh assisted starts in M11 passed at both steps. Compare
arrival timing and escort state before attributing the losses to an
engine defect. The older win alone cannot rule out a regression.

The 16 ms sequence used one assisted teleport when stuck in M05 at
step 35. Sydney died in M06 during objective 611 on the way to zone
101572. A separate start in M07 failed at step 17 while the player
still had full health. Leave the dormant M06 wait and follow branch
off. The released state machine has no entry into it and its hold state
drops destination changes. The evidence gives no basis for relaxing
escort requirements.

The same executable also started every mission separately without
assistance at both steps. Sixteen attempts ended in player death and
two in mission failure. These automated attempts do not establish
whether a person can finish a mission. The table gives the active
route step at the end of each attempt.

| Start | 16 ms | 33 ms |
| --- | --- | --- |
| M03 | 20/45 | 20/45 |
| M04 | 4/64 | 2/64 |
| M05 | 16/43 | 24/43 |
| M06 | 2/25 | 2/25 |
| M07 | 14/34 | 3/34 |
| M08 | 10/38 | 7/38 |
| M09 | 9/68 | 9/68 |
| M10 | 4/25 | 4/25 |
| M11 | 1/60 | 1/60 |

## Verification

The [build record](BUILD_STATE.json) contains artifact and host hashes.
All 869 patches staged in order with zero fuzz. The focused suite passed
174 tests across engine and campaign subsystems, with
ASan, UBSan and thread checks where applicable. The controller module
passed again after expanding M07 coverage. The pure host suite passed
1,431 tests. The canonical build retained the dev318 integrated host log
and ran current checks separately. The quick suite reported 597 cases
with one skip. The additional groups passed 5, 32, 1 and 1 tests.
All 18 artifact hashes, 19 identity checks and seven installed file
comparisons passed.

The package contains only the executable and six application metadata
or presentation files. The emulator stayed closed after the local
installation. No handheld or PSTV was contacted. Visual and audio
quality, reliable unassisted progression, physical memory margins,
suspend and resume, sustained FPS and retail-content coverage remain
open [beta gates](campaign/BETA_READINESS.md).

### Renderer test correction

The [dev500 runtime commit](https://github.com/TheGh0stShip/RenegadeVita/commit/054777e89a4c938a2b43b4ca8dd875318688a528)
also reproduced a failure seen in the earlier GitHub Python suite.
The skin cache test selected only the first platform conditional in
`MeshClass::Render`. That block handles frustum culling. A separate
conditional handles the base mesh and queued material passes.
The [corrected test](../tools/test_vita_skin_deform_cache.py) preprocesses
the whole function and requires each call exactly once in the original
order. Thirteen related tests passed locally. Four negative controls
caught a hidden draw, duplicate queue operation, reversed order and
removed translucency guard. This follow-up changes test coverage only.
The packaged runtime and hashes above are unchanged.
