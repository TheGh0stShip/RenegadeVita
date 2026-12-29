# Player build, spatial audio and M11 lighting

**December 29, 2026 · A3.5-dev508 · Internal alpha**

This build uses the ordinary frontend, the player’s audio retry limits and the original campaign loader. Development checkpoints are off. [Dev507](DEV507_HARDWARE.md) used a diagnostic build with a longer recovery window. The new code addresses two spatial mixing defects and tests a way to reduce the cost of lighting moving meshes. Public downloads are unchanged.

## PSTV player sessions

The PSTV completed 6 sessions and 1,502 gameplay frames. Each run played both opening movies, selected Single Player → Load Game, loaded a temporary slot through the normal menu and returned through EVA and Quit. The M03 autosave came from the dev494 PSTV transition. The other saves came from early host checkpoints. Every run restored the original executable and all 23 backed-up files, released the inputs and left the console idle. No handheld run was made with this package.

The first 120 frames of each run held the player and camera still. The table uses the game’s frame timer. Late means over 33,333 µs. Render and simulation are means in ms. Load ends at the first gameplay frame. Hidden ticks ran behind the loading picture.

| PSTV | Mean / median / p95 / p99 / worst, ms | Late | Render | Sim | Draws | Load, s | Hidden ticks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M03 | 25.773 / 22.788 / 40.633 / 43.602 / 50.593 | 12 | 17.768 | 8.003 | 19,816 | 24.639 | 3 |
| M04 | 16.407 / 16.646 / 17.436 / 18.394 / 18.457 | 0 | 10.562 | 5.84 | 7,200 | 23.999 | 3 |
| M06 | 16.795 / 16.620 / 19.295 / 21.094 / 23.018 | 0 | 12.453 | 4.34 | 10,179 | 21.167 | 2 |
| M09 | 17.474 / 16.655 / 19.827 / 33.483 / 34.453 | 3 | 12.181 | 5.291 | 10,279 | 23.813 | 2 |
| M11 | 30.575 / 30.070 / 34.266 / 36.206 / 40.346 | 15 | 21.14 | 9.432 | 27,361 | 20.012 | 2 |
| M11 #2 | 31.018 / 30.535 / 34.925 / 38.004 / 38.783 | 17 | 21.362 | 9.653 | 27,512 | 20.246 | 2 |

### What the frame timer misses

The [game timer](../port/platform/vita/a31_vita_runtime.cpp) stops before the sound planner, telemetry and other work between frames. The next table measures the 119 intervals between consecutive frame completions in each opening. The final column subtracts frame 17’s timed work from the 16 → 17 interval. The timestamps do not measure physical display scanout.

| PSTV | Median / p95 / p99 / worst interval, ms | Late | 16 → 17, ms | Outside timer, ms |
| --- | ---: | ---: | ---: | ---: |
| M03 | 22.765 / 37.657 / 49.459 / 54.620 | 13 | 54.62 | 12.472 |
| M04 | 16.680 / 17.775 / 18.467 / 60.431 | 1 | 60.431 | 46.163 |
| M06 | 16.682 / 19.383 / 21.169 / 23.058 | 0 | 17.312 | 0.277 |
| M09 | 16.690 / 22.018 / 34.599 / 35.757 | 5 | 35.757 | 16.669 |
| M11 | 30.278 / 34.630 / 39.836 / 90.681 | 16 | 90.681 | 56.966 |
| M11 #2 | 30.638 / 35.174 / 38.684 / 96.112 | 19 | 96.112 | 58.276 |

M04 had no late frames by the game timer. Its longest completion interval was 60.431 ms. On the first M11 run, the 90.681 ms interval included 56.966 ms outside the timer. A [nearby dialogue check](../port/platform/a35_sound_foresight.h) runs every 16 frames. In this build, it repeats the conversation search done during loading. The timing pattern warrants a comparison with that duplicate search removed.

Dev507 enabled frame profiling and a longer mixer retry budget. M04 also ran a different number of hidden ticks. No earlier ordinary player build matched these openings closely enough to isolate a renderer speed change. Each native startup matched all 4,096 scale inputs and recorded zero lighting or skin color differences.

### Whole sessions

FPS uses elapsed time between the first and last recorded frame completions. Travel sums the distances between recorded positions in game units. Memory shows the highest sampled heap use and the lowest sampled free graphics pool. The graphics sample repeats during these short runs. Neither column measures a continuous peak.

| PSTV | Frames | FPS | Travel | Heap, MiB | Free graphics, MiB | Recoveries | Written / failed / starved |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| M03 | 393 | 38.87 | 25.255 | 110.78 | 146.53 | 0 | 5498/0/0 |
| M04 | 205 | 59.56 | 0 | 92.84 | 144.53 | 1 | 5180/0/0 |
| M06 | 264 | 59.59 | 3.295 | 91.39 | 151.68 | 1 | 5071/0/1 |
| M09 | 233 | 58.18 | 0 | 92.37 | 121.04 | 0 | 5189/0/0 |
| M11 | 214 | 31.8 | 4.123 | 98.67 | 149.08 | 0 | 5075/0/1 |
| M11 #2 | 193 | 30.62 | 0 | 98.53 | 149.08 | 1 | 5180/0/0 |

All recorded frames closed with the player, camera and scene present. There were no missing textures, backend errors or failed audio writes in those samples. The first movie uploaded all 230 frames on every run. The second uploaded 474 of 475 on M09 with one drop. It uploaded all 475 on the other five runs. The frame profiler was off throughout.

The 12 mixer snapshots taken at startup and on return to the menu showed zero recoveries and zero silent blocks. Across 31,193 writes at the final gameplay readings, the [provider](../port/audio/vita/renegade_miles_provider.cpp) counted 3 successful retries and 2 silent blocks. M06 recorded one between the frame 120 and 240 readings, before EVA opened. M11 recorded one after frame 120 on the first run. That window includes movement and the pause menu. The second M11 run recovered a lock and recorded no silent block. At frame 120 that run reported WOUNDED with 100 health, so movement was withheld. It repeats the stationary opening only. The first M11 and the M03 and M06 runs included a walk. M04 and M09 were stationary.

Each missed lock substitutes 1,024 zero frames, or 21.33 ms at 48 kHz. The player’s low-queue limits remain 16 µs or 32 attempts. The counters do not identify the lock owner, queue depth at a miss or what a listener heard.

### Private session receipts

| PSTV | Session log SHA-256 |
| --- | --- |
| M03 | `719542aa78216b3e7f08a032b4381c634b3619d6c8ec3ed5d1a3cf7eb059062d` |
| M04 | `84ab06dbed1e23d4cafff22c777e42bfa6f6f11376c095d64635b9cea86dafb2` |
| M06 | `76c85aafd17cf79fc741b029999a42657e238b7d91ea908cafe765c6b0b01139` |
| M09 | `57a4498d7620dd24bb19f0c8f891a7a48df971d90fb827a97dadb05abf11f7bf` |
| M11 | `f746e413f77c2608cb599889fa6c46b72cda7fe09df7d7e5f3595496bd558cb4` |
| M11 #2 | `d3432798d3724679b04a586bfbc41c9a6f3d2fa037502aad322f2ae8f99a7fd3` |

## Sound direction

[Sound3D](../staging/wwaudio/Sound3D.cpp) first moves a source into the listener’s coordinate system. The [Vita provider](../port/audio/vita/renegade_miles_provider.cpp) used to divide the lateral offset by the sound’s maximum range. A nearby source on the right could sound nearly centered. The provider now uses the bearing of the source, following the direction convention in [WWAudio’s pseudo-3D path](../staging/wwaudio/SoundPseudo3D.cpp). The radius and minimum distance still control the inverse-distance gain. The existing deferred queue preserves the order of position updates and explicit pan changes.

Horizontal distances up to 0.0001 game units use center 64. A tilted listener’s transform can leave a small residual for sources directly above and below. Above that threshold, even a small lateral offset can pan sharply. A comparison of 199,692 synthetic positions stayed within one pan step of the engine reference. The pseudo-3D path truncates while the native mixer rounds. This comparison does not establish how the original commercial 3D driver sounded.

## Returning from the edge of hearing

The [original scene](../staging/wwaudio/SoundScene.cpp) admits sounds using a sphere. The old volume ramp used an approximate distance and only changed the gain while the listener was in the outer 15 percent. That let the reduced volume persist when the listener walked back. An effects slider change could also overwrite the sound’s target with the temporary level. Reading the device volume could feed the already scaled and rounded value back into the mixer.

[WWAudio](../port/patches/wwaudio-beta-listener-gain.patch) now keeps the target through category changes and reads. Near the edge, it uses the same distance as the scene and the original 85–100 percent ramp. The inner region needs only a squared-distance comparison. The first block after allocating a handle gets the current gain before playback starts. Timed fades retain control until they finish. They do not combine with the edge ramp. A fade-out near the edge can initially increase the level. The campaign call sites reviewed use timed fades for background streams. Pseudo-3D keeps its own ramp.

For a source at (17, 6, 4) with radius 20, the old estimate was 20.0625. Its actual distance is 18.47. The louder channel now matches that of an axial source at the same distance. The [host fixture](../tools/host_a30_definitions/audio_release_probe.h) uses a constant mono sample of 4,096 and a target level of 0.8. Each row shows left and right samples from the original scene and the native mixer.

| Step in the same test | Previous | Current |
| --- | ---: | ---: |
| One unit to the right | 3,102 / 3,257 | 0 / 3,257 |
| One unit to the left | 3,257 / 3,053 | 3,257 / 0 |
| 18.5 units ahead | 174 / 174 | 174 / 174 |
| Back within one unit | 1,612 / 1,612 | 3,257 / 3,257 |
| Return with effects at half | 806 / 806 | 1,612 / 1,612 |
| Volume read and effects restored | 806 / 806 | 3,257 / 3,257 |

A saved 3D voice now keeps its target in the existing four-byte volume field unless a timed fade is active. [Three resident and two streaming cases](../tools/host_a30_definitions/audio_restore_probe.h) checked saved fields, fresh restoration and end callbacks. Resident 3D gain and streamed playback were tested separately. An older file can supply only the level it contains. The data cannot recover a previous target that was never written or restart a partially completed timed fade.

## Lighting moving meshes

In M11, [dev507 on PSTV](DEV507_HARDWARE.md) spent 186.864 ms across 7,025 direct color passes in the first 120 frames. The old shortcut applied to only 7,996 of 83,735 groups of four normals. Each remaining group used four square roots and four divisions for normalization.

For squared lengths within a small interval around one, the [ARM kernel](../port/platform/vita/renegade_vita_kernels.cpp) now computes the same two rounded results using integer vector arithmetic. A single lane outside the interval takes the whole group through the original instructions. There is no new lookup table. In the diagnostic ARM object, kernel text grew by 464 bytes with data and BSS unchanged.

The [host checks](../tools/test_vita_kernels.py) prove both rounding steps with integer midpoint inequalities for every one of the 4,096 accepted binary32 inputs. The tests also put each value in every lane and force mixed groups through the fallback. A deliberately wrong shift changed a final color by one bit and failed the test. At startup the [renderer](../port/renderer/vita/ww3d_vita_renderer.cpp) compares all 4,096 results against the original square roots and divisions in the console’s floating-point mode. A disagreement disables accelerated lighting. Diagnostic reports now identify the wider interval as `normal groups v2`.

## Fixed host comparisons

Times give median / p95 / p99 / worst. The audio comparison isolates position updates across two 180-frame cycles per mission from M03 through M11 at 33 ms. Of 3,240 frames, 822 contained a true-3D position update. Of 1,576 calls, 1,403 changed by more than one pan step. Distance gain in the provider matched in every case. This part measures the new pan formula alone. It excludes lock waits, audio mixing and the separate WWAudio edge correction.

| Host work per active frame | Previous | Current |
| --- | --- | --- |
| Direct updates, ns | 14.47 / 29.34 / 36.67 / 107.35 | 16.70 / 34.18 / 43.02 / 124.99 |
| Queued updates and one drain, ns | 21.13 / 33.98 / 40.24 / 104.27 | 24.02 / 38.59 / 45.44 / 118.24 |

The audio trial used 31 alternating pairs after five warmups and took the median batch cost per frame. A separate M11 replay compared scale results byte for byte on an x86 vector implementation of the two algorithms. These are averages per frame over 120-frame traces, with 101 alternating pairs after seven warmups. Uniform lit draws without texture mappers include work that a console cache may skip.

| M11 scale calculation, µs | Earlier / current eligible groups | Previous | Current |
| --- | ---: | --- | --- |
| 16 ms step | 31,206 / 176,312 of 176,676 | 2.164 / 2.298 / 2.449 / 2.472 | 0.949 / 1.055 / 1.169 / 1.253 |
| 33 ms step | 25,817 / 151,942 of 152,098 | 1.900 / 2.021 / 2.104 / 2.195 | 0.806 / 1.024 / 1.078 / 1.141 |
| 50 ms step | 23,683 / 142,569 of 142,647 | 1.771 / 1.869 / 1.884 / 2.003 | 0.747 / 0.837 / 0.887 / 0.964 |
| Forced misses, 33 ms | Neither | 2.235 / 2.330 / 2.387 / 2.442 | 2.231 / 2.349 / 2.458 / 2.462 |
| All exactly one, 33 ms | Both | 0.530 / 0.588 / 0.628 / 0.628 | 0.796 / 0.891 / 0.957 / 0.997 |

The old shortcut is faster when every input is exactly one. The portable test model of the ARM intrinsics was also slower on x86, where the compiler can vectorize the original square roots. Neither host implementation measures Vita frame time. The broader shortcut remains a performance trial.

## Verification and limits

The staged source passed 253 tests across 42 focused modules and 1,425 tests across 189 pure modules. The groups overlap. The canonical build ran 606 tests with one skip, followed by passing groups of 5, 32, 1 and 1 tests. Separate ThreadSanitizer runs passed driver startup and the 200,000-operation deferred-position test.

A negative control corrupted volume readback. The next simulation update repaired it before the original check. An added check now samples the mixer immediately after the slider change. All 22 [spatial checks](../tools/test_audio_sound_ends.py) pass. Seven deliberately broken variants fail on initial gain, return gain, diagonal distance, readback, saving, reloading or direction. The added check changes only the host test executable. The last three targeted tests passed again. A separate address and undefined behavior sanitizer relink covered the host driver, WWAudio, the scene, three sound classes, provider and wave decoder.

M03–M11 each ran for 600 frames, saved and reloaded in a fresh process for another 600 frames. A second run with the final host driver enabled the in-memory storage plan and the existing [signal probe](../tools/run_campaign_resume.py). Across 94 listener registrations it recorded zero lost signals and 16 allowed repeats, with no excess. All nine end callbacks arrived on frame 84 and all nine replacement sound IDs were distinct from the saved ones. The final host SHA-256 is `e103be1a5b9a17cde39fdae6a2a55dc7855e4f61dc0eb338eaac60226354a1ef`.

A separate instrumented host run counted 44,465 live 3D gain updates across those nine missions. Of 4,053 updates inside the edge fade, 1,325 still had positive gain even though the old distance estimate exceeded the radius. M09 accounted for 1,200. Eight updates returned to target volume after attenuation, in M03, M05, M06 and M11. On 20 of 173 handle initializations the recalculated starting level was lower than the cached value. The counts measure updates. They cannot establish how many sources could be heard.

### Unassisted routes

Nine separate automated starts used a 33 ms simulation step, no assistance, no restarts and no skipped route goals. The routes completed 72 steps in total. All ended at zero health, with M07 reporting mission failure and the others reporting player death. No run timed out. These outcomes describe the automated routes. They do not establish a port defect or show that a player can finish each mission. From a separate late M11 save reached with assistance, three runs at 16, 33 and 50 ms reached victory at frames 246, 120 and 80 respectively. The [earlier assisted campaign clear](DEV507_HARDWARE.md) remains separate.

| Mission | M03 | M04 | M05 | M06 | M07 | M08 | M09 | M10 | M11 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Last step attempted | 20/45 | 2/64 | 24/43 | 9/25 | 6/34 | 6/38 | 9/68 | 4/25 | 1/60 |

### Package

The native build used the retained dev318 host validation log. The current tests and fresh-process runs above are separate. The package passed 18 checksum and 19 identity checks, including the ARM ELF and packaged SELF. All 7 VPK entries matched the title-scoped Vita3K installation. Vita3K was not launched. The 904 ordered patches left the upstream checkout unchanged and the link inventory recorded 1637 script factories.

| Artifact | SHA-256 |
| --- | --- |
| VPK · 6,775,414 bytes | `aa04829aae02366982bb51ff41e41251e706159456961820df5d7bdd9738326b` |
| SELF | `4934eba13e4c543703718000345025b99f213002a739034bdf176ea44647f458` |
| ARM ELF | `2637d43417fb13fb1e0d0c8e7c216d8b3154df4cd68e5b63ad0beb70b417ca90` |
| Diagnostic bundle | `413e6559bc48ffca20a08d33fe1b4fbca1ced15d4e22948333a1e1c1799690f4` |
| Host runtime for the nine reloads | `ae46ec2f6fbdf15acee7da37194a9937dfceb9d93356a409709b773e9e5ecce7` |
| Patch registry | `3cde0305668ea64c15d1c10ffadc76920ea50e83f9d8fd0cd8c9888f251b60ff` |

Console saves, recordings, original game files and logs remain private. Normal campaign completion, player-visible content parity, physical listening and visual checks, suspend and long-session stability remain open. These checks do not establish beta readiness.
