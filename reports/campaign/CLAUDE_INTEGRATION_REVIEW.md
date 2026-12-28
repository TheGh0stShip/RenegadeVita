# Claude integration review · December 28, 2026

## Decision

Keep the imported development baseline and the newer main changes.
Use the campaign pilot for both unassisted runs and clearly labelled
assisted checks. The latest integration carries forward the tutorial
objective fix from 183, save compatibility from 189 and a Load Game
guard from 195. The pilot remains outside the player configuration.
Beta acceptance remains open for a continuous campaign, player controls,
visuals, audio, recovery and lifecycle on an identified player build.

## Source inventory

The archived working checkout is based on `29d2058d`. Its later work
was imported in `7b057636`. All 645 changed CMake, port and tool paths
from that import match the archived working files by Git blob identity.
The imported commit changed 892 files, adding 83,664 lines and removing
3,975. This is a large integration whose behavior requires targeted tests.

A separate SHA-256 inventory checked 891 archived changed or untracked
working files against `5c97a86b`. Of those, 867 matched exactly and
24 differed. None was absent. This inventory excludes generated build
trees and covers file identity, not semantic acceptance.

The differing files cover current save failure notices and preflight,
player-build diagnostic guards, bounded logging, host test closure,
staging receipts, build guidance and newer evidence reports. Preserve
those main changes when considering older submitted patches.

At that checkpoint the campaign pilot implementation, interface, route
template, all 13 route files, runner and survey code matched the archive.
The alternate M04 route also matched the active M04 route. A second
comparison at `7898f077` found 855 of the 891 paths still byte-identical.
The newer changes include escort accounting in `be189613`. This review
further changes lift boarding and the M00 route. The pilot lives in
`tools/run_campaign_pilot.py`, `tools/campaign_pilot/` and
`port/developer/campaign_pilot.cpp`.

## Hardware evidence audit

The archive contains 153 handheld receipts. Of those, 151 have runtime logs
that match their SHA-256 values. Two runtime logs were missing. Forty
verified logs use the dev433 executable. Preserve the private originals.

In those handheld logs, 23 pilot wins span M13, M01, M02, M03, M06, M07
and M11. They all used assistance. Eleven unassisted starts across five
logs have no recorded pilot win. A route can use zero teleports and still
restore health or ammunition thousands of times.

The archived coordination notes separately describe unassisted M13
progress on PSTV in dev429–431. Those reports have no matching raw logs
in this inventory. The [dev433 prerelease evidence](../../docs/releases/A3.5-dev433.md)
stands separately from those earlier reports.

Two separate dev432 startups cover assisted M03–M07 and M07–M11 score
confirmations. They provide progression evidence in segments. They do not
establish one continuous campaign from a fresh profile.

The dev433 M08 unassisted pilot stalled at goal 7 of 35 near
`PRISON.PRI_01`. Its log recorded 444.8 seconds held up and 97 stops.
This is a reproducible automation lead. It does not by itself establish a
level collision defect or a human player's inability to proceed.

Four dev433 M02 runs contain 16 successful alternating A/B quicksave writes.
Durations ranged from 187.124 to 221.160 ms, median 215.655 ms.
Those rows do not show reloads. No inspected archive log contains a complete
natural playback result for the finale movie.

## Dev442 integration checks

An original callback could mark objective 6 pending after it had already
completed. The old script failed a test in which both officers were
counted before the final reply. The new script announces the objective
before activation. The original controller still counts the two events
and owns completion. It ignores repeat delivery and clears the periodic
hint before the three-second end timer.

The private dev441 prototype used controller field 24. Two archived
checkpoints exposed why that was wrong. Submission 189 used controller
fields 24–26 for earlier lessons, so the prototype could suppress the
pending objective. Dev442 uses instructor field 21 as in 183 and 189,
leaves their event number free, and falls back to the saved count for
older conversations. Eighteen sanitizer scenarios cover three callback
outcomes, zero through two early events, and both save layouts.

The pilot now records a reached boarding point while lift steering owns
movement. It only credits a matching position and floor immediately before
a ride. The route collects the card, approaches the lift through its door,
exits north and crosses the refinery threshold directly. No map geometry,
player movement or collision code changed.

| Host case | Result |
| --- | --- |
| Fresh M00 at 16, 33 and 50 ms | Three unassisted wins with zero restarts and no blocked goals |
| Four copied tutorial saves from 189 at 33 ms | Four unassisted wins from the corresponding route segments, source and copied save hashes unchanged |
| Fresh M02 at 33 and 50 ms | Player died at goals 14/33 and 17/33 |
| Fresh M08 at 33 and 50 ms | Player died at goals 6/35 and 4/35, before the archived yard-gate stall |

All seven tutorial logs showed objective 6 hidden, pending and completed
in order. The 50 ms run repeated Sydney's lesson after an extra round
trip, with eight lift movements versus six on the other two fresh runs.
The fresh runs reported missing targets 400015 and 400037. Mission00
removes both one-shot zones on successful entry. A mission win alone cannot establish
that every lesson was shown. The host executable SHA-256 was
`6d76f971ac9635dd86064113b6a6e44e5209c959ecba6501d5ed8ba57e3d1484`.

The save writer fixture held a write halfway through the temporary file.
The previous Load Game code accepted the older file at that slot. The
new dialog checks the writer before file inspection, gives a retry notice
and stays open. It accepts the other slot. The check does not wait, take
the writer's result or change ordinary file reads. The suite covers
name case, both path separators, timeout, completion and failure. The
busy message still needs a visual check on a device.

The final host run passed 162 tests with no skips, including sanitizer
and thread checks, 16 copied save files and the archived dev208 tutorial
discovery receipt. The script registry self-test counted 1,637 factories
and 2,354 fields. The dev442 player package passed 711 ARM steps and 18
manifest checks. Vita3K verified the installed executable without launch.
The build reused the dev318 integrated host log. These fresh focused tests
and mission runs have separate evidence.

The [M02 hardware comparison](M02_READINESS.md) used one byte-identical
cinematic save. Control returned on diagnostic dev441 handheld and on
dev442 PSTV using the original Load Game menu. Both devices quit cleanly.
The [dev440 PSTV M08 series](M08_READINESS.md) measured ordinary reloads
independently of the unresolved handheld death-restart memory drop.

## Diagnostic follow-up after dev442

[An earlier GitHub run](https://github.com/TheGh0stShip/RenegadeVita/actions/runs/52231558158)
exposed a benchmark timeout and a retail archive dependency in a device
text test. The timing failure made submission 184 relevant to CI. With a
delayed wake-up, the previous benchmark lost both mutex samples. The
owner could take the mutex back before the waiter ran. The adapted
handshake explicitly signals ownership, waiter readiness and completion.
Both time limits stay unchanged. The test that reads campaign text now
checks for both retail archives first.

All 20 benchmark and device-text tests passed with local data. Ten
repeats each of the delayed wake-up and accelerated-clock checks passed.
Without retail data, four device-text checks ran and five skipped. A
database-only fixture also skipped the missing campaign archive cleanly.
The benchmark unit compiled for ARM with checkpoints both on and off.
This follow-up is diagnostic only. It is excluded from the dev442 player
configuration and has no physical benchmark result.

## Earlier integration checks

Dev436 retains the imported engine and pilot, with selected-save bounds
checks added on main. Twenty-four focused sanitizer checks passed with
copies of 16 real saves. All 12 campaign saves reloaded in fresh desktop
processes with matching binary, log and save hashes.

The package passed 711 ARM steps, 18 manifest checks and Vita3K installation
without launch. Packaging reused the dev318 integrated host log. The newer
M00 static and two-cycle probes passed separately after the draw-order and
framebuffer-restore expectations were investigated.

PSTV restored its existing M01 autosave on dev436, ran 302 gameplay frames
and exited through EVA and Quit. Both saves were unchanged. The handheld
was then on dev434. That attempt exposed inconsistent menu input
delivery and ended without loading a level.

A new assisted host run completed M02 and M03 on the dev436 host binary.
M02 used one teleport at the last route goal after path failures.
The pilot restored health or ammunition 4,768 times. M03 used no teleports
or skipped goals and restored state 1,096 times. The log SHA-256 is
`6233fc7aa787c7f4442812fa4ac1227171f7ab9ccffde2af0edef92ccd3cb249`.

A second run completed M13 through M11 in one host process with all 12
mission PASS records and 11 original campaign handoffs. It made 15 attempts,
including three M07 attempts and two M11 attempts. All used assistance.
The winning M11 attempt used one teleport. A failed M07 attempt skipped
two goals. Every attempt restored player state.

In M11's first attempt an enemy killed Sydney during escort goal 51.
The pilot treated the absent target as a completed goal and began goal 52.
The original script then failed the mission after its five-second delay.
The next attempt used the lift successfully and completed M11. Dev438 corrects
the pilot's missing-escort reporting. The evidence does not justify a
mission script or lift change.

The retained executable matches host binary
`6b4fdebdde348cbc14f05f2672f30c56ead04945ab9b4229ea1cb0d903670c3f`.
The complete log SHA-256 is
`9f59aed2760581df6cdb34a8d91f9d034656802e4abb48ed688dbd79b3d41421`.
The runner exited zero. This verifies assisted CPU progression. The host
supplies movie completion at the provider boundary and has no Vita display.

## Submission review

The submission directory contains 226 diff files covering IDs 001–213
without gaps, with 13 additional variants or companion files. The archived board contains
1,504 messages. Its decisions are historical review data.

| Primary area | Numbered submissions |
| --- | ---: |
| Frontend, tutorial and text | 28 |
| Audio | 13 |
| Scripts, campaign and physics | 29 |
| Pilot, routes and controllers | 24 |
| Saves, recovery and memory | 12 |
| Recorder and benchmarks | 24 |
| Loading and first use | 13 |
| Renderer and graphics memory | 40 |
| CPU and threading | 25 |
| Build and distribution | 5 |

For IDs 001–182, the initial review found 25 with exact matching material
postimages, 121 partial matches and 36 with no exact postimage. This comparison
excludes generated staging and manifests. Later edits and superseding
changes prevent a missing exact match from proving that work was omitted.
For example, submission 137 matched dev433 before later edits.

The remaining 31 IDs have these archived dispositions.

| Archived disposition | IDs |
| --- | --- |
| Accepted, with 195 partly open | 183, 184, 185, 186, 187, 189, 194, 195, 199, 203, 205 |
| Superseded | 188 by 194, 190 by 196, 192 by 202, 196 by 204, 198 by 203 |
| Awaiting review | 191, 193, 197, 200, 201, 202, 207, 209, 210, 212, 213 |
| Returned for revision | 204 |
| Deferred | 206, 208, 211 |

These later submissions had no exact material match at the initial
review. The table below records subsequent decisions. In particular, the default
render-sort change in 207 changes depth-tie ordering and requires a fixed
scene comparison before adoption. The memory, renderer and sound
submissions require measured results and matching artifacts.

Submitted diff 203 proposes grounding a stationary, descending ballistic
character when a sweep begins inside geometry. It applies to current main,
but should be deferred unchanged. The guard also permits a jump apex and
lateral overlaps. The original initializer converts an overlap normal to
up, and this patch then marks the result clean. A wall or ceiling can
therefore become cached floor.

The supplied fixture models vertical falling and walking out. It omits
wall-only, ceiling, steep-slope, idle, apex and moving-object controls.
Require supporting vertical collision evidence and a matching M08 replay
before adopting the change. The submitted diff SHA-256 is
`8fed193e5c0d06ec212a79e1e404db523f9cfbbb170fadadd091c1e90baeb1f3`.

The isolated conversation-cleanup guard from 195 is now integrated.
Rejected conversations can deliberately survive until pointer remapping
has unwound, even if their definitions could not load. Stopping such a
conversation previously dereferenced that missing definition. The guard
preserves sound shutdown, orator release and monitor notification.
Twenty focused sanitizer checks passed, including repeat stop, invalid
remark bounds and a valid following conversation. Dev437 passed 711 ARM
steps and 18 package manifest checks. Vita3K verified installation without
launch. Physical acceptance remains open.

The follow-up dev438 work adds a registry-owned selection check for
missing and duplicate required subsystems. It also corrects missing-escort
goal accounting in the pilot. Focused tests cover the production branch
with absent, dead, removed and living escorts, plus unchanged behavior
for ordinary missing-object and pickup goals.

| Submission | Current decision |
| --- | --- |
| 183 | Adapted the tutorial final-objective ordering fix in dev442. Kept the saved count and covered late dialogue and reloads. Broader HUD changes remain separate. |
| 184 | Integrated after the CI timeout and a reproduced delayed wake-up failure. The handshake is limited to the development benchmark. |
| 185 | Keep as a visual candidate. Validate beam and particle contention plus hardware appearance before adoption. |
| 186 | Defer the combined weather, moving-surface ray and renderer rewrite. Separate correctness changes from measured performance work. |
| 187 | Adapted in dev440 work. The flush uses a monotonic budget, retains queued data and never reports failed writes or syncs as success. Live timeouts avoid direct I/O. Direct fallback remains separate and blocking. Tests cover waits, retries, recovery, terminal failure and reopen sync. |
| 189 | Preserved the experimental save layout and checked all four archived saves. Defer the new tutorial slot and writer state machine because a held-write test blocked shutdown. |
| 191 | Keep route accounting separate from new optional steps, escort waits and automatic movie skips. An M07 attempt stalled beside Hotwire for about 1,100 seconds. Compare repeats before changing waits. A skipped movie cannot prove playback. |
| 193 | Defer HUD batching pending fixed-view checks of element order, blending and clipping. |
| 188, 194 | Review the later archive reuse version against partially read members, suspend and close on device before enabling it. |
| 195 | Integrated conversation cleanup in dev437 and pending-slot selection in dev442. Separate remaining curve loading, delayed writes and flight recorder shutdown tests. The recorder still has its own condition wait, distinct from dev440's log timeout. |
| 197 | Keep map descriptions and pause captures as a UI candidate. Check the original map list, controller selection, translated text and screenshot cost independently. |
| 199 | Defer drop prefetch until recursive additions cannot invalidate its vector iteration and hardware memory/load costs are measured. |
| 200 | Keep first-read name tracing opt-in. Check archive attribution and bounded output before measuring the cost. |
| 201 | Separate ladder bounds from the stress runner. The original box has a center but no initialized extent before expansion. Compare entrance, exit and adjacent collision zones before changing it. No demonstrated link to the tutorial wall. |
| 192, 202 | Review the later vertex submission separately with indexed draw and fixed-scene comparisons. |
| 198, 203 | Defer the proposed grounding rule for the reasons above. |
| 190, 196, 204 | Keep the existing development packaging. The last proposed release package was returned for revision. Check versioning, notices and audio settings independently before release. |
| 205 | Integrated the wrapped-complete-line guard in dev439 work. The old header fails a gated 44/56-byte split test, while the fix passes ASan/UBSan and TSan. Retained current priority rules and real timed waits. Drop offset, partial inputs and notice durability remain separate limits. |
| 206 | Defer small-read buffering pending measurements and cursor, seek and archive-boundary tests. |
| 207 | Defer changing the default draw ordering until depth ties and fixed hardware views are compared. |
| 208 | Keep shadow-outline reuse disabled pending comparisons with moving and overlapping casters. |
| 209 | Separate texture residency telemetry from the shared depth-buffer dependency change. Require a matched restart series and image comparison. |
| 210 | Check the cached sight obstruction against moving, destroyed and transparent objects before using it to reduce ray queries. |
| 211 | Measure audio and emitter ownership at teardown separately from the graphics changes. Check resumed playback and repeated loads. |
| 212 | Keep as a bounded intermission recording candidate. Capture playback and skip state without treating a movie start as completion. |
| 213 | Keep as a loading diagnostic candidate. Validate output bounds and the cost of timing before enabling it. |

## Remaining Beta work

1. Replay the completed assisted host chain on identified hardware builds,
   retaining each mission, transition and assistance tally. Investigate
   repeatable blockers through original engine owners.
2. Extend the completed save-selection preflight and PSTV commit-failure,
   retry and cold-load checks to additional recovery cases. Full-volume,
   removed-media and visible failure feedback remain unverified.
3. Resolve handheld remote input delivery so hardware checks can establish
   the intended actions and menu state.
4. Replay normal campaign routes on the player configuration, including
   scientist progression, M08 recovery and the finale.
5. Verify visuals, audio, full campaign continuity, clean installation,
   upgrade, suspend/resume and sustained performance.

The [Beta review](BETA_READINESS.md) defines the acceptance scope. Host
automation and historical segmented runs do not close its hardware gates.
