# Dev507 engine changes after console review

**December 29, 2026 · Internal diagnostic alpha**

[Physical results](DEV507_HARDWARE.md) now cover six PSTV sessions. A separate assisted host repeat reached the end of M11 from M03. The tests below describe the earlier engineering checks.

The [dev506 console sessions](DEV506_HARDWARE.md) exposed a slower rain query, an audio setup race that the development build could mask, and repeated animation work during M03 loading. A separate M11 host run showed an active objective surviving the loss of the escort. This build keeps the original engine, scripts, data formats and frame sequence.

## Weather collision

PSTV spent 77.290 and 76.648 ms on M04 weather queries, up from 71.141 ms in dev505. The same initial content, first simulation tick, camera positions, draw counts and vertex counts make the two repeat results more useful than the earlier host improvement. The [hierarchy walk](../staging/wwphys/physaabtreecull.cpp) and [line test](../staging/ww3d2/coltest.h) now match dev505 byte for byte. Nearest-first search, tie handling and the established settled-object checks are unchanged.

The [node comparison](../tools/nearest_first_ray_test.cpp) now checks 131,072 individual box decisions directly against CollisionMath. Exact endpoints, adjacent floats, stationary rays, signed zero, negative extents and partial hit fractions are included. The [fault tests](../tools/test_nearest_first_ray.py) change both strict separation boundaries and substitute the wrong movement axis independently. Each must fail at the comparison.

## WWAudio startup

The first buffer could run after the 2D device unlocked and while the 3D list still held the provider lock. On both consoles, all 15 dev506 frame-zero snapshots from the timing attempts used the diagnostic build’s longer recovery window. The logs cannot identify the lock owner. A forced scheduling order reproduced the problem independently.

The [default WWAudio initialization](../staging/wwaudio/WWAudio.cpp) now uses one existing Miles lock through device selection, the filter lookup and callback registration. Nested API calls keep the worker waiting until the outer unlock. This affects the startup path used by the native runtime. Retry limits and the fallback during playback stay unchanged. No file reads or settings loads were added to this section.

The [threaded test](../tools/vita_audio_startup_test.cpp) runs the actual initialization body with the previous and current lock scopes. A worker scheduled during 3D enumeration previously sent one silent block. The new path holds it until it can mix the first block. Both versions use the production provider. Separate tests still force a later missed deadline and recovery. The diagnostic policy allows up to 96 µs or 128 attempts, compared with 16 µs or 32 attempts in the player build. Successful writes alone do not establish audio fidelity.

## M11 loss display

The original controller waits five seconds between Sydney’s death and ending the mission. [Her callback](../staging/scripts/Mission11.cpp) now marks Protect failed immediately if the original objective list contains that pending primary and no terminal result has been observed. The [read-only query](../port/platform/a31_gameplay_boundary.cpp) avoids queuing a change for an unissued ID. The original objective manager handles the message, visibility and HUD refresh. Sabotage, the end timer and the existing result callback retain their original owners.

A second race occurs when Sydney dies after the rescue conversation queues Protect but before the five-second add event fires. The controller now checks for the living escort at dispatch before issuing the objective, radar marker and HUD entry. Eight combinations of presence and health run against both the original and current event handlers.

The [callback test](../tools/test_m11_escort_warnings.py) covers missing and unrelated entries, completed and failed goals, a different objective type, duplicate notifications, inactive observation and terminal outcomes. A separate assisted host replay from M07 crossed four inventory handoffs before the M11 loss. At 621,258 ms the HUD dropped from two objectives to one, with exactly one failure message. Protect changed from pending to failed and Sabotage stayed pending. At 626,241 ms the original controller dispatched the loss, matching the earlier run. A late checkpoint of assisted origin still reached victory at frames 246, 120 and 80 for 16, 33 and 50 ms steps respectively.

## M03 hierarchy bounds

During the first handheld M03 view, frame 12 was the slowest frame in both attempts. The host replay copied the poses and hierarchy inputs using rounded frame-start intervals from the clean dev506 handheld retry. Three initial ticks ran behind the loading image. The first visible step was estimated at 5 ms. The spike lined up with simulation step 15.

The change is confined to [HLOD object-space bounds](../staging/ww3d2/hlod.cpp). The [hierarchy](../staging/ww3d2/htree.cpp) may reuse its previous identity-root base pose for another bounds calculation. The caller still evaluates each attached object’s box and sphere. Ordinary transforms always run. Animation, blending, captures, releases, bone control, scale changes and copies invalidate reuse. Reentrant animation callbacks and forward parents cannot publish a reusable result. Two flags occupy existing pivot padding. Size and field offset checks cover ARM and the host.

Two repeated 240-step cycles yielded 172 exact repeats among 346 bounds evaluations during the opening bursts. They avoided 3,800 child transformations. Frame batches checked the resulting transforms byte for byte and compared visibility. The [sanitized fixture](../tools/test_htree_bounds_pose.py) also rejected 13 deliberately broken variants in a private run.

| Replay batch | Original median / p95 / p99 / worst | Bounds reuse |
| --- | --- | --- |
| Two opening bursts, µs per burst | 34.074 / 34.286 / 34.304 / 34.309 | 18.095 / 18.352 / 18.374 / 18.380 |
| 448 later frames, ns per frame | 470 / 710 / 2445 / 3200 | 430 / 657 / 2335 / 3040 |

These are distributions across per-frame medians from 101 alternating warm host trials. The opening distribution has only two frame batches. The later frames included just 11 hits in 10,884 updates. Treat differences there as noise. An earlier version that checked every ordinary update increased the paired median by 50 ns on those frames and was rejected. ARM object text grew by 308 bytes across the three affected translation units, with unchanged data and BSS. No handheld timing or visual conclusion follows from this comparison.

A separate M11 trial tested an exact 2 KiB interpolation table. Across 16 and 33 ms traces all 199,601 quaternion results matched, and visible models and their detail levels agreed. It saved under 0.6% of host pre-render time. The build omits that table.

## Build and verification

The current source passed 249 focused cases in 41 modules and 1,425 cases in 189 pure modules, with overlap. The startup schedule also passed a separate ThreadSanitizer run. A separate five-test collision run checked the restored weather walk. M03 through M11 each saved after 600 frames and loaded in a fresh host process. All nine passed. The canonical build ran 606 tests with one skip and four further groups of 5, 32, 1 and 1 tests. All groups passed.

The canonical native build used the retained dev318 host log. The fresh M03–M11 reloads used the host runtime listed below. Verification covered 903 ordered patches, 1637 script factories, 18 artifact hashes and 19 identity checks. All 7 VPK members matched the title-scoped Vita3K installation byte for byte. Vita3K was not launched. The package excludes retail data, saves and recordings.

| Artifact | SHA-256 |
| --- | --- |
| VPK · 6,924,828 bytes | `2052acf495cef15e32a80247e5dc79303ce07d03f35a02b8f7ee31b9531d974f` |
| SELF | `9aed64f5e182ccfcaee1da29bc52ce1326ab3f82157043a4f18688cd255ece61` |
| ARM ELF | `26fc6c1e165b250dd09a86828e3d4c103bb7987beec6f13e2e1edd1e3c49489d` |
| Diagnostics | `44cf57d1a4c4cf6f43fa76882e97bcb13413ad02bfdd4180a42d12a679a6e588` |
| Host runtime | `9150b405708e3de845736360ecf7a64d41658b14b0e88e1bf7c3dd21cf1d99ea` |
| Patch registry | `348782d5092d71d2a5ce7b9b6de8e0649e58c7830845d5897178c7e7fede7cca` |
