# Dev506 audio startup, weather and campaign transitions

**December 29, 2026 · Internal diagnostic alpha**

[The physical checks](DEV506_HARDWARE.md) confirmed that the M04 host improvement reversed on PSTV. The development build still relied on its longer mixer retry during initialization. The results below describe the pre-deployment tests.

The [previous console checks](DEV505_HARDWARE.md) found an 86.88 ms opening frame in M04, occasional silent mixer buffers and sustained slow rendering in M11. This build addresses three specific costs and two mission callbacks. It keeps the original simulation timing, renderer, menus and score handling. No public package changed.

## Campaign behavior

- [Sydney’s warning](../staging/scripts/Mission11.cpp) now requires a positive loss and a living escort. The [engine](../staging/combat/damageablegameobj.cpp) sends a damage callback on healing, blocked hits and the fatal update before it sends the death callback. The old script could spend a warning or start and stop a conversation in the same tick. The existing death message, five-second delay and failure event remain intact. The [callback tests](../tools/test_m11_escort_warnings.py) exercise all three warning stages, including immediate interruption, retries, failed conversation creation, healing, zero loss and death.
- The [Vita mission handler](../port/platform/a31_gameplay_boundary.cpp) now uses the first result accepted by the [completion latch](../port/platform/a31_mission_completion_latch.h) for the popup as well as continuation. A host replay that kept simulating after M11 victory received a later failure. Normal Vita play leaves the level immediately on success. No double popup was observed on hardware. The [handler test](../tools/test_mission_completion_contract.py) drives the real adapter with a counting popup, including practice exclusion, duplicate results, opposite results and a new mission.
- M11 objectives 14 and 17 remained pending at the original victory callback. A private comparison that completed them at that point emitted two extra generic messages. The original score ignores primary objectives and gameplay ends before another HUD draw. The controller still owns those statuses. The M06 escort’s observed stop about 2.9 units from her target was within the original three-unit tolerance. No route, health, mission outcome or difficulty rule changed.

The current host executable saved after 600 frames and loaded each of **M03 through M11** in a new process. All nine runs passed admission, player, state, observer, frame and teardown checks. A separate late M11 checkpoint of assisted origin reached the original victory callback with no new input. The first result was success at frames 246, 120 and 80 with 16, 33 and 50 ms steps, matching the prior run. The save does not establish ordinary escort progression. Private inputs stay outside the repository.

## Audio

The [Miles provider](../port/audio/vita/renegade_miles_provider.cpp) starts its worker during device setup. WWAudio can hold the mixer lock across that call, so a scheduled worker could lose the first 1,024-frame buffer before setup finished. The new worker waits once for the outer opening scope to finish. A reentrant file callback temporarily drops the mixer lock, so its inner unlock must leave the worker waiting. Close and shutdown signal before joining. The steady output loop keeps its nonblocking deadline behavior.

The [threaded test](../tools/vita_audio_startup_test.cpp) forces 48 early or late starts across ordinary and nested calls. Each starts with a successful mix, misses a deliberately contended later deadline, and recovers on the next one. It also checks duplicate open, failed thread creation, reopen, close and shutdown under nested locks. AddressSanitizer with UndefinedBehaviorSanitizer and a separate ThreadSanitizer run passed. The normal campaign host uses manual mixing. Listening quality and contention during gameplay require separate evidence.

## M04 weather

The [static tree](../staging/wwphys/physaabtreecull.cpp) now prepares six bounds once for each nearest-first weather ray. For nonnegative box extents, the comparison on the opposite side of the offset cannot reject a hit. The [shared box test](../staging/ww3d2/coltest.h) retains the original cross-axis and endpoint checks and falls back to the original sign test on negative extents. Ordinary rays keep the original walk. The change adds no hidden simulation step, particle limit, heap allocation or persistent collision state.

The paired host comparison used the same 666 first-update M04 segments against one loaded scene. For each step size, five warmup pairs preceded 101 timed pairs with alternating order. All 106 pairs matched result bytes, hit flags and both object references at every step. Times below cover the 666 queries and result collection, in microseconds.

| Step | Dev505 median / p95 / p99 / worst | Dev506 median / p95 / p99 / worst | Faster pairs |
| --- | --- | --- | --- |
| 16 ms | 1972.4 / 2053.2 / 2082.1 / 2147.3 | 1824.9 / 1900.8 / 1912.6 / 1913.1 | 98 of 101 |
| 33 ms | 1952.7 / 2048.6 / 2100.1 / 2137.1 | 1811.2 / 1892.3 / 1930.6 / 2010.4 | 97 of 101 |
| 50 ms | 1957.2 / 2087.0 / 2186.1 / 2290.3 | 1823.1 / 1950.6 / 1985.1 / 2024.4 | 97 of 101 |

The [box and traversal checks](../tools/nearest_first_ray_test.cpp) compare 131,072 box decisions and 24,000 complete tree walks. They caught removing the negative-extent fallback, rejecting touching boxes and taking the wrong axis. The upstream visibility functions are still byte-identical. VitaSDK stack reports show 32 bytes per ordinary recursive call and 56 per weather call in both versions. Preparation adds a single 72-byte frame per weather ray. Compiled tree code grew by 504 bytes. This host result supports a console trial. Frame-time benefit, memory high-water and weather appearance require device checks.

## Lighting

The [NEON lighting path](../port/platform/vita/renegade_vita_kernels.cpp) skips four square roots and reciprocals only when all four transformed squared lengths are exactly 1 or 1 + 2⁻²³. Both square roots round to 1 in the game’s binary32 round-to-nearest mode. The multiplies, invalid-normal fallback, colors and ordering remain unchanged. No fast-math flag was added.

The [host model](../tools/host_vita_kernels_test.cpp) matched 4,804,232 lighting values. A second comparison against the previous kernel matched 69,904 near-unit groups. Widening the condition by one more floating-point step failed both checks. The [startup comparison](../port/renderer/vita/ww3d_vita_renderer.cpp) covers these boundaries on ARM and disables the lighting kernel on a mismatch. Development profiles report actual four-lane groups tested and eligible inside each frame window. Overlapping tails count as additional groups. The startup check and draws outside the frame are excluded. The public configuration has no counter storage or reads. Eligibility alone cannot establish an FPS gain.

## Build and verification

The current source passed 242 tests in 39 focused modules and 1,425 cases in the pure suite. The final nearest-first module passed all five tests after the three deliberate faults were added. These totals overlap. The first audio run pointed to an absent default executable. The rerun used the newly linked runtime identified below. The build checks also caught the missing development definition on the kernel translation unit and the changed ray-walk fingerprint. The definition now reaches both profiling units. Only the reviewed ray walk changed in the visibility comparison.

The canonical development package used the retained dev318 host log. Current host evidence above was collected separately. The build verified 901 ordered patches, 1637 factories, 18 hash entries and 19 identity checks. All 7 VPK members matched the title installation in Vita3K byte for byte. Vita3K was not launched. No retail assets, saves or recordings are distributed.

| Artifact | SHA-256 |
| --- | --- |
| VPK · 6,925,311 bytes | `b1da7f5ec53ee2f0d6bdfc77b5516df356149dd6701715b3bde8968d8c3eee26` |
| SELF | `fb979d40b41d7cae5db66a5f73d5cd2ec070a6f3e1b948bd7eab4d3e0440cf78` |
| ARM ELF | `09ff85fcd65ecd418768038be0872fc399f9153a25d558e3a870b1ae8f471e11` |
| Diagnostics | `2ae0b3b7a891db6b93717926579025ecab1afff2bdd2904bb6d7a16f950d3a6c` |
| Host runtime | `d5a942576f17cca99c39e11b872c3e3f397b830716cf85e07e346411daaaf6c6` |
| Patch registry | `8440d953bdcfc7d5780717026ec7225c6c99cef61c708ad6e7e5a162fb09f656` |
