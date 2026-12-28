# Archived development review · December 27, 2026

## Decision

Keep the imported development baseline and the newer main changes.
Use the existing campaign pilot for reproducible assisted checks.
Beta acceptance remains open for a continuous campaign, player controls,
visuals, audio, recovery and lifecycle on an identified player build.

## Source inventory

The archived working checkout is based on `29d2058d`. Its later work
was imported in `7b057636`. All 645 changed CMake, port and tool paths
from that import match the archived working files by Git blob identity.
The imported commit changed 892 files, adding 83,664 lines and removing
3,975. This is a large integration whose behavior requires targeted tests.

A separate SHA-256 inventory checked 891 archived changed or untracked
working files against current main. Of those, 867 matched exactly and
24 differed. None was absent. This inventory excludes generated build
trees and covers file identity, not semantic acceptance.

The differing files cover current save failure notices and preflight,
player-build diagnostic guards, bounded logging, host test closure,
staging receipts, build guidance and newer evidence reports. Preserve
those main changes when considering older submitted patches.

The campaign pilot implementation, interface, route template, all 13 route
files, runner and survey code match the archive. The alternate M04 route
also matches the active M04 route. They are available in
`tools/run_campaign_pilot.py`, `tools/campaign_pilot/` and
`port/developer/campaign_pilot.cpp`.

## Hardware evidence audit

The archive contains 153 handheld receipts. Of those, 151 have runtime logs
that match their SHA-256 values. Two runtime logs were missing. Forty
verified logs use the dev433 executable. Preserve the private originals.

Twenty-three pilot mission-win records span M13, M01, M02, M03, M06, M07
and M11. They all used assistance. Eleven unassisted starts across five
logs have no recorded pilot win. A route can use zero teleports and still
restore health or ammunition thousands of times.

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

## Current integration checks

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
remains on dev434. Its latest attempt exposed inconsistent menu input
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
The next attempt used the lift successfully and completed M11. Correct
the pilot's missing-escort reporting. The evidence does not justify a
mission script or lift change.

The retained executable matches host binary
`6b4fdebdde348cbc14f05f2672f30c56ead04945ab9b4229ea1cb0d903670c3f`.
The complete log SHA-256 is
`9f59aed2760581df6cdb34a8d91f9d034656802e4abb48ed688dbd79b3d41421`.
The runner exited zero. This verifies assisted CPU progression. The host
supplies movie completion at the provider boundary and has no Vita display.

## Pending patch review

The submission directory contains 226 diff files covering IDs 001–213
without gaps, with 13 alternative versions. The archived board contains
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

For IDs 001–182, 25 have exact matching material postimages, 121 match
partially and 36 have no exact postimage on current main. This comparison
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

These later submissions have no matching material postimages on current
main. Each needs review and selective rebasing. In particular, the default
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

Submitted diff 184 changes a mutex benchmark handshake. It is independent
of the player runtime and remains a lower priority than campaign recovery.
Tutorial and lesson/autosave submissions need rebasing against the current
save behavior. Save submission 195 overlaps the dev434–436 changes and
requires selective integration.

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
| 183 | Split out the tutorial final-objective ordering fix. A delayed officer conversation can reopen an accomplished objective. Preserve the serialized officer count and check old mid-conversation saves. Defer broader HUD changes. |
| 185 | Keep as a visual candidate. Validate beam and particle contention plus hardware appearance before adoption. |
| 186 | Defer the combined weather, moving-surface ray and renderer rewrite. Separate correctness changes from measured performance work. |
| 187 | Adapted in dev440 work. The flush uses a monotonic budget, retains queued data and never reports failed writes or syncs as success. Live timeouts avoid direct I/O. Direct fallback remains separate and blocking. Tests cover waits, retries, recovery, terminal failure and reopen sync. |
| 189 | Defer the new tutorial save slot and writer state machine. An archived held-write test blocked shutdown, and later old checkpoints remain untested. The power-plant hint can be isolated. |
| 191 | Compare repeated M07 runs before adopting escort waits. An earlier attempt stalled beside stationary Hotwire for about 1,100 seconds, skipped two goals and later failed. The winning attempt used no teleports or skips, with restoration active. The new route requires optional-step parsing and wait-radius changes alongside it. |
| 194 | Defer enabling archive reuse in player builds until suspend and partially read members are tested on hardware. |
| 195 | Integrate the conversation cleanup guard. Review remaining writer and curve changes independently against current save fixes. |
| 199 | Defer drop prefetch until recursive additions cannot invalidate its vector iteration and hardware memory/load costs are measured. |
| 202 | Defer renderer vertex work pending separate correctness and benchmark review. It does not address save recovery. |
| 203 | Defer the proposed grounding rule for the reasons above. |
| 205 | Integrated the wrapped-complete-line guard in dev439 work. The old header fails a gated 44/56-byte split test, while the fix passes ASan/UBSan and TSan. Retained current priority rules and real timed waits. Drop offset, partial inputs and notice durability remain separate limits. |
| 207 | Defer changing the default draw ordering until depth ties and fixed hardware views are compared. |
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
