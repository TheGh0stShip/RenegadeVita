# Dev540 · Texture detail, sound loading and weather

December 31, 2026 · Internal development checkpoint · [Gameplay clips](https://thegh0stship.github.io/RenegadeVita/#footage) · [Issue review](FULL_PORT_ISSUE_REVIEW.md)

## What the Vita reads

**Configuration → Performance → Expert Mode → Texture Detail** feeds the original WW3D texture reduction. The Vita stores that choice in `ux0:data/renegade/user/config/options-v1.cfg`. The game writes this file. There is no need to create a PC settings file.

| Texture Detail | Stored reduction | Eligible 256 × 256 texture starts at |
| --- | ---: | ---: |
| High, also the first-run default | 0 | 256 × 256 |
| Medium | 1 | 128 × 128 |
| Low | 2 | 64 × 64 |

The test handheld already had low geometry budgets, reduction 2 and surface effects off. The older settings record had no shadow choice, so the engine used its default request for rendered shadows and scenery projectors, subject to available memory. We left the player's file alone. Turning off surface effects can also suppress footsteps and decals. That setting is a poor default for players who want the original sound cues.

The Vita DDS path previously always uploaded the largest mip. Dev540 starts at the selected, already authored mip and uses the same offset for CPU readback and lazy reopen. It keeps fixed-level requests, interface textures, known shared names, non-power-of-two textures, alpha textures and cutouts at their original resolution. A file with fewer valid levels stops at its last suitable level. This change does not resize TGA files or change the sampler filter.

The first candidate also reduced DXT5. In M04, 13,728 of 16,384 texels on a grate passed the alpha threshold at full size. All 1,024 passed on low, closing every opening. We discarded that candidate before packaging. Only opaque DXT1 chains now qualify. A transparent selector in any mip prevents reduction. The retained regression exercises all 16 selector positions, both endpoint orders, equal endpoints, late mips and the UI aliases.

## Host texture checks

Thirteen linked host openings covered the tutorial, M13 and M01–M11. The count includes uninitialized DDS requests with more than one reference after the original level load. A file can appear in several missions. Separate effects and decal passes were excluded. The size estimate sums compressed blocks for the selected levels of this set. It excludes TGA, driver alignment, budget stops and subsequent loads.

| Opening | Eligible / pending | High, bytes | Medium, bytes | Low, bytes |
| --- | ---: | ---: | ---: | ---: |
| M04 | 185 / 235 | 7,406,312 | 3,924,712 | 3,054,312 |
| M09 | 188 / 218 | 7,021,952 | 2,942,848 | 1,923,072 |
| All 13, summed separately | 2,366 / 3,801 | 133,454,456 | 80,932,728 | 67,802,296 |

Selected mip surfaces matched the corresponding original bytes. Live changes through the WW3D setter on 267 M04 and 352 M09 texture objects, including TGA, followed 0 → 1 → 2 → 2 → 0 → 2 → 1 → 0. Returning to zero restored dimensions. The repeated setting preserved initialized textures. Truncated and incompatible lazy reopens failed safely. Replacing a file with different pixels in the same format and dimensions can still change a later lazy read. Keep the retail files unchanged during play.

## What runs on each core

The main game and draw submission run on user core 0. The mixer requests user core 1. Background readers and writers generally request user core 2. The game still owns all definitions, decoding order and publication to WWAudio. A development-only sample now records the worker role, current core, effective affinity and priority just after placement. A successful self-sample describes one instant. An untagged thread's last core is weaker evidence.

Two usable M03 windows from dev506 covered 241 frames and 5.895 seconds. The game thread consumed 95.37% of wall time. Idle fractions on user cores 0, 1 and 2 were 3.91%, 88.07% and 77.75%. Those readings motivated moving specific work off the main thread while leaving the time-sensitive mixer alone.

### Overlapping sound reads with animation preparation

The earlier M09 handheld run spent 283.240 ms preparing PCM, including 219 ms in 24 foreground reads. The regular background batch had only 1.700 ms of wait. Dev540 starts a separate small batch earlier on the existing reader path. It needs the normal 24 MiB allowance plus 2 MiB of headroom. The extra batch has a 2 MiB cap and no polling wait at handoff. Unfinished, missing or rejected members use the original lookup. A read left in flight disables further speculative PCM batches for the lifetime of the process. The diagnostic `detached` field records that latch.

Ten alternating host pairs used the M09 set of 26 references. All 24 usable files, 1,432,138 source bytes and ordered outcomes agreed. The partial case used five completed images and 19 normal reads. Cancellation and zero budget used 24 normal reads. Tests also covered a stalled third read, destruction of the temporary owner, a malformed header and failed I/O.

| Host span, ms | Baseline median | Dev540 median | Baseline worst | Dev540 worst |
| --- | ---: | ---: | ---: | ---: |
| Foreground PCM preparation | 71.598 | 2.659 | 78.195 | 3.020 |
| Combined preparation | 500.078 | 396.684 | 576.536 | 450.947 |

At ten samples the nearest-rank p95 and p99 both equal the worst value. All ten combined intervals improved, though the intervening work also varied. These are loading measurements on a host filesystem.

## Weather traversal

The original engine still owns the weather objects and particle list. An ordered pointer cache lets the CPU prefetch six entries ahead. It preserves spawn, update, deletion and draw order. The linked-list path remains available for small systems and allocation failure. The retained capacity is limited to 43,688 bytes of pointers per system on ARM. The M04 host replay needed 24,576 bytes of ARM-equivalent pointer capacity near the keycard and peaked at 30,720 bytes. A forced first allocation failure and a later growth failure both preserved the original results.

Two opposite phases switched paths every 20 frames in a single host executable. Each target used the same 200 frames per path, including transitions. The broader comparisons matched 88,584,766 ordered records over 35,118 updates and all 130 progression events.

| Weather update, µs | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| M02 original | 58.4 | 258.4 | 317.2 | 369.9 |
| M02 candidate | 37.9 | 78.1 | 247.5 | 367.7 |
| M04 original | 71.7 | 307.5 | 378.7 | 427.4 |
| M04 candidate | 40.7 | 119.2 | 154.9 | 438.8 |

Whole-simulation results changed with the test order. The M04 target simulation p99 rose from 2,710.2 to 3,106.3 µs in the crossover. The local savings alone cannot predict a gameplay FPS change.

## M09 route and escort

The evacuation catch-up check now asks the original script zone whether the player is still inside. This covers leaving the zone while Möbius is moving toward the marker. The existing five-metre catch-up can resume after departure. No new save fields were needed. A controlled 16 ms host replay included a save after stepping out, re-entry and completion. Hardware departure and reload remain open.

On the test route only, goal 11 now skips optional pickup detours between the second key and containment door. The 33 ms host run went from 181.87 to 12.58 seconds between those events. The 16 ms pair was unchanged at 11.97 seconds. The 50 ms pair went from 20.65 to 9.90 seconds but the modified run reached fewer later goals. None of these three pairs completed the mission.

## Handheld comparisons

These are single launches of each build on the same handheld, with the same saved options. M04 used reduced diagnostics in both builds. M09 used reduced diagnostics on dev539 and full timing on dev540. The full timing run includes development overhead. No comparison here establishes an improvement to total load time.

| Initial load | M04 dev534 | M04 dev540 | M09 dev539 | M09 dev540 |
| --- | ---: | ---: | ---: | ---: |
| Texture bytes at level start | 29,208,136 | 17,535,016 | 53,156,752 | 42,368,752 |
| Free graphics memory at level start, bytes | 150,420,880 | 162,094,000 | 126,469,616 | 137,257,616 |
| Heap in use, bytes | 90,023,080 | 90,024,824 | 89,806,120 | 89,808,200 |
| Foreground PCM preparation, ms | 211.174 | 21.029 | 283.240 | 30.685 |
| Level load to first frame, s | 22.719 | 22.724 | 21.934 | 21.814 |

Both M04 launches prepared 566 textures across two passes. Of 24 named uploads checked, four matched the predicted reduced mip and 20 stayed unchanged. The two passes added 26,304,888 bytes before and 14,723,928 after. Totals at level start also include other textures. The two dev540 runs used all 18 and 24 prefetched sounds respectively, retaining the same sound bytes as before. Neither worker was left reading at handoff. Level-start snapshots do not measure peak memory over an entire mission.

### M04 opening and upper deck

The physical Vita recorded stereo sound and the in-game counter. We read the counter five times a second. The first gameplay frame in the new video is at about 30.5 seconds. There was only one timing reference, so the comparisons are provisional. The same ten seconds starting one second after the second waypoint gave median readings of 35.6 and 35.2 FPS in the two dev534 attempts and 35.1 FPS here. Shifting the new window up to one second either way preserved its median. From one second after spawn through waypoint three, the medians were 40.4, 38.4 and 39.2 FPS respectively. The opening shows no clear gain.

The route repeatedly reversed at `SHP_LIFT2`, so we stopped at waypoint four. This run cannot test weather on the upper deck. The ten seconds after waypoint 50 on earlier completions gave 17.25 FPS on dev532, 20.60 on dev534 and 19.85 on dev535. Repeat that camera path with a profile before making a frame-rate claim.

### M09 CPU placement and the laboratory lift

A handheld self-sample found the mixer on core 1 with affinity mask `0x20000`. The asset reader, sound loader, sound reader and both sound batches reported core 2 with `0x40000`. The game thread reported core 0 with `0x10000`. Across 63 paired display and thread reports after the startup interval, idle time on cores 0, 1 and 2 was 5.48%, 83.58% and 79.47% respectively. This includes the suit scene and a repeated corner. One thread running on another core does not automatically shorten a frame.

Both M09 openings prepared 572 textures. Of 24 named uploads, six changed to the selected mip and 18 stayed unchanged. The earlier recording's counter read a median of 16.2 FPS over seconds 64–70 near the lift. The same seconds in the new recording gave 14.6 FPS. The routes and diagnostics differ. The slowdown occurs in both.

Around frame 1,715, a 120-frame display report counted 114 late frames on the CPU side alone. The game thread ran for 93.9% of elapsed time. Mean CPU-side time was 56.11 ms, including scheduling. The GPU notification gave an upper estimate of 7.13 ms and the display queue wait averaged 0.09 ms.

We matched the recorded ray callers to the dev540 ELF with [ray_callers.py](../tools/ray_callers.py). These are two consecutive simulation windows. Their boundaries differ from the display reports. Values are milliseconds per frame. The ray times are part of other work in the same frame.

| M09 frames | Mean simulation | Mean render | Waypoint visibility rays | Original AI visibility rays |
| --- | ---: | ---: | ---: | ---: |
| 1,561–1,680 | 31.60 | 10.41 | 10.15 | 4.61 |
| 1,681–1,800 | 32.14 | 18.08 | 4.62 | 6.89 |

The original AI made 6,917 of these queries and the waypoint driver made 5,828. The next comparison needs the same lift approach with recorded controller input and no waypoint queries. Retain the original AI visibility tests and collision results. A faster test route alone would overstate the player benefit.

The 7,559 consecutive frame intervals had a median of 21.33 ms, p95 of 35.60 ms, p99 of 59.25 ms and a worst interval of 2,018.28 ms. Frame 4,567 spent 1,989.699 ms [checking the opt-in development input file](../port/platform/renegade_vita_dev_input.h#L93-L104). Ordinary play skips that check. This explains where the test stalled, without identifying why storage took so long. The final audio checkpoint reported 9,885 writes, zero output failures and two starvations. Their cause remains open.

The route collected the first key, then repeatedly returned to the same corner before the second. It never tested the new route after that key or the evacuation fix. Both handheld tests ended in controlled stops. We verified the original executable, all 29 tracked files and an idle title after each. Neither test proves a normal exit or a mission win.

## Controls and shaders

The [control guide](../docs/CONTROLS.md#how-the-game-picks-the-prompts) explains model detection, remaps and English text limits. Dev540 reported PlayStation Vita in both tests. An archived dev522 session reported PlayStation TV. All 19 host checks for device text and loading screens passed. A separate partial-remap check reproduced a stale short movement label on both profiles.

The shader audit matched the same embedded pack in 23 USB logs from 16 builds. Twenty-two had complete startup coverage. An older dev522 log lacked that coverage. Neither new log reported a disk or compiler key to add to the 1,386 precompiled programs.

## Build verification

The focused suite ran 148 tests. One lacked its optional tutorial discovery receipt. We regenerated that receipt against this ARM build and the local retail files, then reran the complete 13-test tutorial suite without a skip. The two additional audio tests passed with address, undefined-behavior and thread sanitizers. All 84 host sanitizer probes passed.

The canonical build used the retained dev318 host validation log. Its current 611-test suite reported one skip. The ARM link checked 1,637 factories and 38 initializers. All 20 candidate identity checks passed. Vita3K received nine matching title files and stayed closed. The VPK and full recordings remain private.

| Artifact | SHA-256 |
| --- | --- |
| ELF | `f8bbbe744726d4d466246ca00a6c80ebd8bf841e8ededa339a2140a6ea4d20d6` |
| SELF | `def5ce7232f67923bad8c145340da7e37f174103d4d11015d71a686cc90ebd38` |
| VPK | `b0e56f624bac7895608b57596b8734bd38735b4920ec711e1371962bb7ee2bca` |
| 1,386-program pack | `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903` |
