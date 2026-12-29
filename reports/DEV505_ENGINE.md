# Dev505 campaign navigation and scene detail

**December 29, 2026 · Internal diagnostic alpha**

[Console results](DEV505_HARDWARE.md) cover M03 through M11, including the three revised radar targets on PSTV. The tests below describe the build before deployment. [GitHub Actions](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52501117652) passed the ARM build and both host sanitizer jobs.

This build changes how three missions guide the player and how WW3D chooses scene detail. [Dev504 console results](DEV504_HARDWARE.md) showed that M11 still spends about 23 ms rendering an opening frame. The changes below remove repeated work without reducing the requested detail. They do not establish a console speedup. Public downloads remain unchanged.

## Mission guidance

| Mission | What the player could encounter | Change to the original controller |
| --- | --- | --- |
| M04 | During extraction, the radar and HUD pointed in different directions. The final protection objective could remain pending on victory. | Use the center of the original rally zone for both displays. Complete objective 800 and clear marker 801 on the existing victory event if the briefing ran. |
| M07 | Objective 708 had a HUD position but no matching radar destination. | Use the fixed position of building 168926 for both. Objective 709 still follows its moving target. |
| M11 | The third objective had the same missing marker at a script zone. | Use the existing position of zone 100688 for the radar and HUD. |

In M04 the old radar target was (2.55, −5.29, −16.96) and the HUD pointed to (−0.401, 3.878, −8.850). Both now point to (−9.461, 0.803, −8.808) on the tested map. The original coordinates remain available if the rally zone cannot be found. The script initializes three prisoner IDs before their assignment events. The pass handler consumes the active mission flag before announcing victory. A repeated pass event initially broke the regression test and now produces no second award or announcement. A proposed change to the exit checks was left out because a prisoner crossing the boundary could become an extra escort requirement. Difficulty allowances, win prerequisites and save field numbers are unchanged.

The M07 building and M11 zone cannot be tracked as physical objects. Previously the radar call received a null tracker. The original position command now enables the pending marker. This only changes newly issued objectives. A save created by an older build with an already missing marker will keep its saved state. Two other building references in M10 need evidence of a persistent pending state before any change.

## Checks with original game data

- Both original M04 handoffs reached M05 at the same success frames before and after the change, 8,248 at a 16 ms step and 7,958 at 33 ms. The revised 50 ms run also reached M05 at frame 7,878. The observed radar and HUD coordinates agreed and victory cleared marker 801.
- The M07 check entered the authored activation zone during the existing assisted route. The M11 check used the original third-objective trigger. Temporary host instrumentation observed the fixed positions, the pending drawing flag and the absence of a physical tracker. The original save manager wrote fresh saves with the host-only observer detached. On a separate reload the checks repeated at frames 0, 59, 119, 179 and 239. Both 16 and 33 ms runs kept control and 100 health at those samples. A longer M11 trial reached zero health by frame 359 at 33 ms.
- The standard host executable also loaded the same four saves and ran 240 frames each. M07 restored 357 of 357 observers in both runs. M11 restored 534 of 534 at 16 ms and 522 of 522 at 33 ms. No checkpoint or retail data is distributed.
- [M04 regression tests](../tools/test_m04_rally_guidance.py) cover interrupted and repeated briefings, missing zone fallback, the original difficulty allowances and victory with or without the objective. [M07 and M11 tests](../tools/test_campaign_marker_targets.py) exercise the actual script branches with both present and missing targets.

### Expected marker positions on hardware

For the 33 ms saves, the host replay used the star's inverse transform and the original [HUD origin](../staging/combat/hud.cpp) and [radar projection](../staging/combat/radar.cpp). At frames 37 and 119 the expected M07 marker center was (110.5, 461.8) and M11 was (73.2, 409.9) in a 960 × 544 picture. M07's other tracked objectives clustered near (60, 495). These predictions assume the original heading, no vehicle and the same HUD layout.

The routes use assistance. These checks cover script behavior, saves and handoffs. They do not prove ordinary play, a full campaign clear or retail visual parity.

## WW3D detail selection

Across 18 fixed 120-frame windows in M03–M11, at 16 and 33 ms per simulation tick, 3,498 of 3,995 nonempty optimizer calls already had every candidate at the limit in the budget's direction. These calls contained 49,385 of the 55,902 object entries. The controller now skips building both priority queues in that case. It still releases objects in the original order. All other budgets use the existing queues. M08 supplied no nonempty calls. In M11, 239 of 240 calls qualified at each step.

Both particle buffer constructors now prepare their fixed cost terms once. A shared 1,280-byte read-only table covers integer weights 1–20, which accounted for 31,239 of 32,361 observed preparations. This adds no fields per particle buffer. The original calculation still handles uncommon weights, and external output arrays keep the original write order even when they overlap. Screen area, detail bias and limits remain live. Dividing by cost earlier changed floating-point results in testing and was rejected.

The [sanitizer tests](../tools/test_particle_lod_budget.py) compare 58,368 cases with the prior implementation, four external array layouts per case and 90 optimizer traces including level changes and releases. A separate comparison of the two full host runtimes matched all 18 windows, including object order, levels, budgets and bitwise values for costs and priorities. The runs retained 7,068 level adjustments. The same nine missions loaded twice apiece, each with 28 prepared effect pictures and no missing picture or fallback.

### Host costs

Values are **nanoseconds per sampled frame**, median / p95 / p99 / worst. The microbenchmarks alternated order in 32-repetition batches on inputs from a 33 ms replay. Queue timing covers setup and the first stopping decision. Particle timing covers cost and value calculation. Neither measures total rendering, GPU time or the physical devices. The table includes the M07 tail regression.

| Work | Samples | Dev504 | Dev505 |
| --- | ---: | --- | --- |
| M03 queue setup | 120 | 108 / 197 / 1012 / 1079 | 39 / 68 / 332 / 695 |
| M07 queue setup | 120 | 80 / 117 / 467 / 516 | 80 / 106 / 520 / 534 |
| M11 queue setup | 120 | 560 / 921 / 1102 / 1155 | 186 / 303 / 499 / 652 |
| M03 particle arrays | 118 | 358 / 922 / 3743 / 3883 | 142 / 382 / 1421 / 1481 |
| M07 particle arrays | 117 | 30 / 87 / 519 / 575 | 12 / 35 / 203 / 224 |
| M11 particle arrays | 119 | 3726 / 4678 / 5037 / 5162 | 1368 / 1748 / 2549 / 3106 |

## Build evidence

The current host run passed 174 focused cases across 33 modules and 1,425 pure cases. A separate sweep passed 109 campaign, save and visibility cases. The suites overlap.

The [dev504 CI run](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52493558350) failed a Python assertion looking for the pose guard in the former recursive body. The [updated test](../tools/test_settled_ray.py) checks the shared object helper and both callers. A [compiled test](../tools/nearest_first_ray_test.cpp) checks plain, animated and ignored objects on both sides of the stopping threshold in both traversal modes. A deliberately broken implementation that skips the animated object failed. Both ray modules passed all ten tests locally. The CI result for the earlier commit is unchanged.

The first dev505 compilation was stopped before packaging to add the duplicate victory guard. The full checks were repeated on the revised source. The canonical development build retained the historical dev318 host log for packaging. The test totals above come from the separate dev505 run. The source check found 899 ordered patches and 1,637 factories. All 18 manifest entries and 19 identity checks passed. The seven package files matched the Vita3K installation byte for byte. Vita3K was not launched.

| Artifact | SHA-256 |
| --- | --- |
| VPK · 6,924,122 bytes | `0053372ae52eede7c0310989909a872ff0ddc110964c6ede0a241c61128a0ec9` |
| SELF | `cb5c31bf8b56fe52d49efec48a1836c0476774a3f8a559c60bc3980970b1d21e` |
| ARM ELF | `8522aded505e423a1c8ffb4f8b83ed9c5c223462ee77e65a52c497ee604471e7` |
| Diagnostics | `9ce7cece6f684ce9f8739568e4aa6dbe0d48ed472a256322c4b184eb50724ab5` |
| Host runtime | `d99191071a7b85c4a9bed2ca495c6ad0c87afad9740311b4d3181f92d673f151` |
| Patch registry | `b204b964175d1afc349a4881eb0f706bbb9fb6c64d3172b8d6b99d5ddfd99b41` |
