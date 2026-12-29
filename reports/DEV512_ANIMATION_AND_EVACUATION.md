# Campaign evacuation, animation and mixer cleanup

**December 29, 2026 · A3.5-dev512 · Internal alpha player build**

The M05 Town Square sequence now animates Gunner’s face. The M07 evacuation no longer counts Hotwire’s removal as an arrival. An assisted host run finished M03 through M11 at a 33 ms step. Both other runs on the final host lost in M07. A full campaign with ordinary player controls and unassisted progression remains open.

## M05 Town Square

The authored scene asks for a head missing from Gunner’s preset. [The original animation command](../staging/combat/scriptcommands.cpp) still tries the requested part first. If that fails, only the named Gunner clip, expected head and actor model can select the alternate part. Its skeleton must be `S_A_HEAD`. A mismatched candidate releases its reference. The [focused tests](../tools/test_campaign_presentation.py) exercise the original part, unrelated clips and actors, absent or incompatible trees and reference balance.

Two private host probes logged the engine’s binding and changes of face frame. Direct dispatch at 33 ms produced 144 positive advances, previously zero. The more useful check was the [Town Square interaction](campaign/M05_READINESS.md). It used the original contact and mission callbacks with assisted positioning, interaction and combat at a 16 ms step. It did not dispatch the cinematic directly.

| Observation | Earlier host | Integrated host |
| --- | ---: | ---: |
| Gunner face advances | 0 | 321 |
| Havoc facial start frame | 0.320 | 0.320 |
| Town Square complete by frame | 4,950 | 4,950 |
| Player control off at frame | 5,550 | 5,550 |
| Objective 501 complete by frame | 5,850 | 5,850 |
| Player control back by frame | 5,880 | 5,880 |
| Inventory carried into M06 | Yes | Yes |

All 67 Town Square records matched, including player location, health, shield and control. Gunner’s animation advanced from 0.400 to 154.480. Both runs ended with normal shutdown. To repeat, use `M05.mix CAMPAIGN_HANDOFF` with `A31_HOST_M05_CATHEDRAL=town`, `A31_HOST_REPLAY_FRAME_MS=16` and `A31_HOST_RESUME_DAMAGE=1`. Counting face frames needs the observation probe. Check facial motion and voice together on hardware.

## M07 evacuation

[The inn controller](../staging/scripts/Mission07.cpp) received five real reports and a sixth one when the engineer was removed. The extra report used 1 in place of an actor ID. In a failed run with only four arrivals, it started the departure conversation during level teardown.

The first ARM package check rejected a removed callback before publication. The corrected removal handler closes pending retries without sending an arrival. Hotwire reports through the arrival handler only. The controller checks sender identity, health, count and the IDs already accepted. It reserves a place before calling back into the script engine. The fourth arrival requests Hotwire and the fifth starts the conversation. The five IDs use a new 20-byte saved field. A prior save retains its count. It cannot reconstruct individual IDs absent from the file.

Three route variants from saved M07 checkpoints ran with health assistance at 16, 33 and 50 ms per step. All 44 real arrivals matched on actor ID and time. Nine false arrivals disappeared, including the one at teardown. Both versions won six runs and lost three. Later timing diverged.

- On the early 16 ms checkpoint route the game offered secondary objective 706 in both runs. Four qualifying callbacks reached the original controller on the first run and none on the new run. Secondary credit changed from one of five to zero of five. The fourth callback still awards credit in the [controlled test](../tools/test_campaign_marker_targets.py).
- Two later failure messages for 702 were absent on replays. The baseline already ignored those messages because 701 had succeeded. The test checks failure before 701 and protection after 701.
- [Arrival tests](../tools/test_campaign_presentation.py) exercise missing, dead, duplicate and mismatched senders, reentrant callbacks, invalid counts, restored IDs and older count-only data. Physical evacuation, genuine losses and retry remain open.

We also loaded three existing assisted checkpoints without driving the player. Each save ran for 67 simulated seconds at each of the three steps. All nine recordings show five climbs and one departure. The two earlier saves reached the 703 assignment, 701 completion and 709 completion at all steps without a terminal result. All runs from the third save latched a mission loss. The host continues to simulate after that event. Any subsequent objective updates do not reverse the loss.

## M08 assets and input

Both authored troop drops request a clip whose named hierarchy is absent. [WW3D](../staging/ww3d2/hrawanim.cpp) first asks for the original hierarchy. The existing transport fallback now admits the corresponding GDI clip after validating its paired names, format, frame count, rate, pivot count and animated pivot layout. The retail channel headers matched the earlier transport clip. Neither retail file changed.

In both directly invoked sequences the animation now advances from 9.890 to 19.790 between ticks 20 and 30, with a changing rotor transform. Both ended with normal shutdown. The map controller has different observers. A normal campaign trigger has yet to be demonstrated.

Using the [same 13-map request lists](campaign/DEV502_ASSET_CORPUS.md), both executables processed 40,943 file requests and 293,760 typed checks. Missing lookups fell from 156 to 143 and distinct missing names from 14 to 13. The only change on each map was the newly available GDI transport clip. Both scans still report missing entries. No other name was aliased to make the inventory pass.

The earlier [M08 clock experiment](campaign/CINEMATIC_LOW_FPS.md) injected a timing gap while the camera was active. A separate input probe rejected all three menu actions on every one of the 1,965 camera-controlled ticks. It accepted them on all three outside checks. Keep the original timing. Check playback during ordinary viewing and an actual suspend.

## Host campaign evidence

These three trials used the final host executable after restoring the M07 removal callback.

| Step from M03 | Wins | Handoffs | Restored health and armor | Teleports / skipped route goals | Outcome |
| --- | ---: | ---: | ---: | ---: | --- |
| 16 ms | 4 | 4 | 8,430 | 1 / 0 | M07 loss at point 17 |
| 33 ms | 9 | 8 | 32,264 | 2 / 0 | Campaign finished |
| 50 ms | 4 | 4 | 7,568 | 0 / 0 | M07 loss at point 4 |

The runner granted keys and teleported in M09 and M10. Its [skip counter](../port/developer/campaign_pilot.cpp#L1710) tracks bypassed route goals. It cannot establish completion of every objective. In the 50 ms trial Sydney died before the inn evacuation. A separate earlier host iteration without the removal callback also finished at 33 ms, with 35,010 points restored, no teleports and no skips. Its 50 ms run stopped in M06 at point 14 after three handoffs, with 6,165 points restored and no teleports or skips. Its 16 ms attempt matched the final loss at point 17.

The earlier M06 log records Sydney’s death while 611 was pending. The [original failure callback](../staging/scripts/Mission06.cpp) ends the mission in that case. This run also included a pickup detour. It cannot establish a physics regression. In M07, the warning at 2,535.60 seconds schedules a one-second failure check. Departure dialogue started 0.08 seconds later. The log shows failure before 701 completed, with the player alive. The corresponding 33 ms run completed evacuation. These events agree with the original scripts.

The [existing runner](../tools/run_campaign_pilot.py) used `M03 --missions 9 --assist --restarts 0` with each step and a fresh directory. It confirmed all eight inventory transfers on the clear, including M08’s authored reset. The sample cannot establish an unassisted success rate. In separate fresh-process checks, each M03–M11 level passed 600 frames, a save and a further 600 frames after reload. A late assisted M11 checkpoint reached victory with the player alive at 16, 20, 25, 33, 40 and 50 ms.

## Engine measurements

Times are host microseconds, reported as median / p95 / p99 / worst. Each test used the same input on both paths. Percentiles use linear interpolation.

| Work | Original | Candidate |
| --- | ---: | ---: |
| M03 bounds over two adjacent simulation frames | 164.439 / 176.642 / 187.380 / 218.127 | 141.088 / 153.067 / 181.676 / 285.305 |
| M08 longest mixer hold per pause, all 192 | 1.220 / 1.988 / 251.577 / 354.895 | 0.610 / 0.925 / 2.138 / 13.479 |
| M08 longest hold on each of six first pauses | 249.052 / 332.505 / 350.417 / 354.895 | 0.720 / 0.858 / 0.868 / 0.870 |

**M03 character bounds.** The [hierarchy walk](../staging/ww3d2/hlod.cpp) used to scan the child list a second time for every bone, even for a uniquely held child. The walk uses the node’s bone when only the node and temporary reference own the object. Shared objects still search for the first match across all detail levels. The replay used the dev494 transition save and dev511 opening steps. Across two cycles, 346 bounds evaluations and 8,738 child visits, all 34,946 timed comparisons matched sphere and box bytes. The new path was faster in 197 of 202 paired two-frame samples. The worst sample rose by 67.178 µs. The [sanitizer test](../tools/test_hlod_bounds.py) also compared reference changes, traversal order, duplicates and membership changes across 2,048 cases. The change adds no persistent cache.

**M08 stream closure.** A decoder could free its file image while holding the mixer mutex. [The audio provider](../port/audio/vita/renegade_miles_provider.cpp) detaches the decoder under the lock, finishes sample and registry cleanup, then releases the mixer lock during private destruction. The client API remains serialized. The [test](../tools/vita_audio_deferred_position_test.cpp) confirms audible unrelated playback, handle ownership and lock restoration for two ownership modes at three lock depths. It fails against the prior provider. Six M08 processes per version ran 32 audio page changes each. The worst warm-only hold rose from 2.450 to 13.479 µs. The earlier PSTV silence during exit has no established cause. No retry limit changed.

**Deferred work.** A different ray-culling test preserved 81,268 decisions but increased the median for the same host batch from 145.19 to 177.15 µs. A proposed normal remap reduced lighting time in an M11 host model. It requires additional persistent storage, and the first six mesh patterns seen on the device can differ from the model. Neither change entered this package.

## Validation

The [dev511 workflow](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52554330465) passed ARM and ThreadSanitizer. Its ASan/UBSan build stopped at the loading-screen executable. A local reproduction found the same twelve unresolved WW3D buffer symbols. The [host target](../tools/host_a30_definitions/CMakeLists.txt) now links the original vertex format, vertex buffer and index buffer implementations. All 19 backdrop checks passed using the retail loading mesh under ASan/UBSan. The full sanitized host build and all 84 retail-free probes then passed locally. The separately sanitized Town Square run completed the M06 handoff with leak detection enabled.

The focused selection ran 479 cases across 79 modules with one skip. General tests ran 1,423 cases across 188 modules with 17 skips. Twenty modules overlap. Eight deliberate faults in temporary campaign fixtures failed their assertions. The audio concurrency fixture passed optimized, ASan/UBSan and separate ThreadSanitizer runs. These tests cover host behavior.

The canonical package consumed the retained dev318 host integration log. It ran 606 cases with one skip, then passing groups of 5, 32, 1 and 1. The host checks above were fresh. The build verified 914 ordered patches, 1,637 script factories, all 40,925 dispatch slots, 18 hashes and 19 identity checks. Development checkpoints were disabled. All seven files in the 6,777,017-byte VPK matched the installed Vita3K title. Vita3K stayed closed. The public downloads are unchanged.

| Artifact | SHA-256 |
| --- | --- |
| VPK | `e44f71dd374655a42b91acf48d782415cdd17f9b183510ce8b696808e28970a7` |
| ARM ELF | `31c8efd72e65c1454aa503e5e7e834b3c12f4467b082b1670faf67f5c48d629a` |
| SELF | `13c31937f5b80835432d638904d1ca74fc5b40fbd26c0ad3e137a49f79be1679` |
| Diagnostics | `69339a4a6163c1b1e0ac77f821ba9d14ef31ae883fe50f43a4c3ee3be88fc695` |
| Host runtime | `6964896b70472b4871a80343c58fa86eee966b2e3526679e3797296ba6bb89ac` |
| Patch registry | `164c2dbfab6ac1274bd817791ca2b4b219592a997f193e3159bacb7e129757a6` |

## M07 on PlayStation TV

**December 29, after the [10:15 a.m. report](2026-12-29_1015_CST_STATUS.md).** The ordinary dev512 player build played the opening movies and loaded a temporary slot through Single Player → Load Game. The save came from the 33 ms assisted host route and was already partway through M07. The player stayed still for the 74-second observation.

- At frame 2,052 the log recorded `M07_CON017` with action 300703. The [inn script](../staging/scripts/Mission07.cpp#L6160) starts that action on the fifth accepted arrival. The log shows all five remarks and the last active sample at frame 3,295. Frame 3,296 had five objective records, up from four, and no active conversation. EVA selected pending objective 703 with matching description text.
- This establishes the transition to the next objective on the console. The log does not identify all five actors, confirm 701 or 709 completion, or show the player reaching this point from the start. The script accepts both ended and interrupted conversation callbacks. Normal recruitment, losses and retry remain open.
- The game logged 4,631 frames. The recorder retained frames 536–4,631. Its 4,095 intervals had a median of 16.683 ms, p95 of 16.839, p99 of 17.532 and worst of 18.647. No interval exceeded 33.333 ms. The stationary average was 59.94 FPS. This is a different checkpoint from the dev511 opening.
- The mixer reported 8,618 writes and no failed writes. It recorded no silence through frame 4,560, then two silent blocks by exit. The last decision came 9.529 seconds after the final gameplay frame and 1.022 seconds before the pre-exit record. The first decision time is unknown. The two intro movies dropped no frames. Sound and picture still need direct review.

The game exited through the original menu. The original executable and all 23 backed-up files matched after restoration. The PSTV was idle. The verified private session log has SHA-256 `48b50ea2615c41220b48c2eb37abad8b5ac75280bf48c96a0232dca3a0fdcdec`.

## Matched PSTV openings

The three ordinary player runs below followed the M07 test. The paired [dev511 runs](DEV511_WEATHER_AND_RENDERING.md#pstv-player-sessions) used the same save bytes and load path. Player and camera positions were fixed and matched across all 120 opening frames. M03 used the earlier PSTV transition save. M11 and M08 used host checkpoints. M07 used a different save and is excluded.

The table uses 119 differences between consecutive frame timestamps per opening, including work outside the frame timer. Entries are median / p95 / p99 / worst in ms with linear interpolation. Late means over 33.333 ms. Hidden steps ran behind the loading picture.

| Save | Dev511 | Dev512 | Late intervals | Hidden steps |
| --- | --- | --- | ---: | ---: |
| M03 | 27.512 / 40.759 / 48.649 / 49.741 | 21.398 / 39.832 / 47.186 / 50.197 | 25 → 11 | 3 → 3 |
| M11 | 29.536 / 34.195 / 34.960 / 38.776 | 29.897 / 34.766 / 38.005 / 40.556 | 9 → 13 | 2 → 2 |
| M08 | 16.712 / 21.234 / 24.203 / 28.031 | 16.735 / 21.346 / 26.538 / 38.907 | 0 → 1 | 2 → 2 |

**M03.** The 11 late intervals in frames 2–30 persisted. Total time beyond the threshold in those frames fell from 98.447 to 95.631 ms. In frames 31–120, late intervals fell from 14 to zero and mean render time fell from 20.292 to 16.277 ms. The worst opening interval still rose slightly. The first 120 frames submitted 19,474 draws on dev511 and 19,784 on dev512. The runs differed in scene work and cannot isolate the character bounds change. The live checkpoint did not confirm health and control in time to start walking. The trace verifies a stationary comparison only.

**M11.** The opening had four more late intervals. The first 120 frames recorded 27,274 draws on dev511 and 27,111 on dev512. Each trial then applied the same 830 ms input sequence including release. The moving portion averaged 30.87 and 31.84 FPS respectively. The following rows include every consecutive interval in which the logged player position changed. The walk is too short to estimate sustained performance.

| Build | Moving frames | Distance along path | Median / p95 / p99 / worst, ms | Late |
| --- | ---: | ---: | --- | ---: |
| Dev511 | 184–204 | 4.134 | 31.600 / 36.910 / 38.357 / 38.719 | 8 of 21 |
| Dev512 | 200–221 | 4.194 | 30.930 / 34.487 / 35.069 / 35.223 | 5 of 22 |

**M08.** Frame 19 accounted for the one late interval. It took 38.907 ms between timestamps, with 20.068 ms of simulation and 18.769 ms of rendering. It included two texture requests and two uploads, with no decode recorded. The earlier run had none on this frame and submitted 25 draws against 31 on dev512. The trace does not identify the cause of the extra work. The silent block seen on dev511 exit did not recur here. This run covered the opening only. It did not trigger either troop drop or test synchronization after suspension.

All four dev512 sessions used the ordinary menu and exited cleanly through EVA and Quit. Each session restored the previous executable, verified all 23 backed-up files, released inputs and left the PSTV idle. The handheld was untouched. There were 5,406 gameplay frames and 4,871 retained rows. All retained rows matched the executable and mission. None reported an incomplete render, missing texture, renderer error or audio write failure. No visual or listening assessment was made.

| Save | Frames | Session FPS | Audio writes / silent blocks | Intro drops | Verified log SHA-256 |
| --- | ---: | ---: | ---: | ---: | --- |
| M03 | 283 | 41.12 | 5,404 / 0 | 0 | `52f47304f162ef09dc1e7037706b082cd19268b88ea2f4649d8d96f30cd705e4` |
| M11 | 239 | 32.51 | 5,192 / 0 | 0 | `429854ac6def8cf13ec74c4b836d20a8be771e3884a0c7c3601fff85a833f1b8` |
| M08 | 253 | 58.76 | 5,409 / 0 | 0 | `f9adae3137904bee6c7578a39ec910f4b1494661651be349611c009a36becbb6` |

The [GitHub workflow for the dev512 code](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52561665794) was still running at the end of the four sessions. ThreadSanitizer had passed. The ARM and ASan/UBSan jobs were pending at that time.
