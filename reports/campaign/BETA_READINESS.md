# Campaign beta readiness · 2026-12-20

**Decision — remain in alpha.** A campaign beta should let a player install
the game, start a new profile, finish the campaign through normal play,
recover from failure and return to the menu with progress intact. Reserve
the whole-game beta label for a build that also supports the advertised
Practice and multiplayer experience. This is a proposed milestone within
the [program roadmap](../MILESTONE_ROADMAP.md). It leaves the
[retail parity contract](../RETAIL_CONTENT_PARITY_CONTRACT.md) in force.

## What would change the decision

| Priority | Evidence still needed | Acceptance decision |
| --- | --- | --- |
| 1. Content | Reconcile data versions, trace the script groups below and account for 206 unresolved resource pairs. Compare reachable behavior with retail, including failures. | Close the content hold only when every discrepancy has an explanation or a verified fix. |
| 2. Progress | Check M02 scientists through M03 control, then complete a continuous fresh-profile run on the same release configuration. Repeat from saves across process restarts. | Reject forced progression, corrupted saves, lost objectives, broken transitions or repeatable crashes. |
| 3. Playability | Replay fixed combat routes on Vita, including M13 input, M02 surfaces and M03 first-use audio. Match results to the tested binary. | Apply the frame and audio targets below. Check visual fidelity and player control directly. |
| 4. Distribution | Test clean install and upgrade, preserve saves, check long sessions, sleep, resume and exit. | Require a reproducible package without retail data, development shortcuts disabled and documented support scope. |

### Dev397 desktop save and reload

With the interactive host binary built and retail-pc/Data mounted, run
`python3 -B tools/run_campaign_resume.py build/dev397-ci/final-resume`
using a fresh output directory each time. The runner creates private
save, cache and mod directories per mission and strips inherited host
scenario overrides. Its manifest records binary, log and save hashes.

M13 and M01–M11 passed both 600-frame cycles. The engine admitted and
reloaded each new save. Vitals, inventory, mission and observer counts
matched, and both player outcomes passed the engine checks. The first
manual attempt failed to write because the host lacked user/save.
The runner creates it as the device does. This covers early in-process
restoration only. Cross-process saves, full event history, mission endings
and device restoration still require independent tests.

### Dev392 evidence update

The current Steam scan found 19 unresolved attachments among 7663
authored bindings in 15 scopes. All 12 campaign movies were located.
The resource scan still lists 206 distinct unresolved name/category
pairs. Neither lookup model resolved those pairs. Presence in an archive
does not establish playback. These scans used the local Steam installation
after TT installation, so keep original retail behavior comparisons separate.

The soldier and power-up factories share local chunk numbers. Scoping the
audit to their actual factories restored the references to male idle clips
in M13 and both male and female collections in M01. All 12 missions and the
tutorial reach the 19-entry male collection. This identifies candidates for
loading tests. It does not establish which entries a particular NPC played.
The corrected private receipts are in `build/dev392-ci/owner-corrected`.

Both PSTV sequences reached player control. Dev392 retrieved two post-HUD
frames per mission in M13 and M01. Camera transforms were checked against
position and orthogonality. Earlier interactive captures through dev391
cannot establish orientation from the zero-filled matrix field. No normal
mission completion or uninterrupted playthrough was tested in this series.

### Resource review after dev364

The corrected Steam scan supersedes the earlier 469 count. The native
reader in ww3d2/agg_def.cpp reads a 32-byte model and a four-byte count
before the first child. The Python audit read the count and each child
four bytes late. Correcting the audit removed 270 entries and exposed
seven names. It changes no game code or graphics.

Across twelve maps, 625 mission-level misses reduce to **206 distinct
name/category pairs**. Both lookup models missed all 206. There were
zero reported parse errors. This is a list for investigation, not a
count of player-visible defects.

| Area | Pairs | First comparison |
| --- | ---: | --- |
| Preload dependencies | 71 | Check actual requests, including placeholders and alternate providers. |
| Cinematic animations, models and audio | 49 + 13 + 4 | Separate reachable scenes from unused controls such as the [M02 Mammoth delivery](M02_READINESS.md). |
| Model children | 52 | Check the shared explosion and SAM effects first, then M03 lava, M05 civilian and M06 emitter models. |
| Textures | 14 | Trace 13 shared interface and loading names separately from M03 X3_Ocean. Keep M01 waterfall and M02 transparency checks independent. |
| Preset sounds | 3 | Verify whether Visceroid attack, death and idle use the qualified path or a basename fallback in M01, M03 and M11. |

The seven newly identified child names are p_19_nsphere1, p_exsphere1,
ag_lavaball, w_rocktl, e_d-devil, e-dust and e_smolder3. Compare the
active prototype, attachment bone and resulting effect before assigning
a cause to the reported vehicle explosions.

Reproduce with the [asset audit command](ASSET_CLOSURE.md) using the
current Steam Data directory and fresh local outputs. Preserve the
older scan as historical evidence. The corrected local report at
`build/dev364-ci/assets/assets.json` has SHA-256
`eb41276f3e9de06155984cf6da00b838b15811fa01a600b6a2e759c32d42f9cc`.

### Current script work by scope

The dev360 Steam scan supersedes the older counts below. Its local
`build/dev360-ci/scripts.json` SHA-256 is
`0ba8f2a1c1207a53405b3fad31c9d151d2f494f719e63f762a03ec0c82a7d4aa`.
Several references can belong to the same encounter.

| Scope | Bindings | How to resolve |
| --- | ---: | --- |
| M01 evacuation | 3 | Follow the cinematic's helicopter, rope and waypath on the escort branch. |
| M11 spawners | 3 | Check wall and roof reinforcements on alternate routes and after reload. |
| Shared cinematics | 6 | Trace the M05 cache tank, four inn attachments and M07 window troops through the winning archive. |
| Shared presets | 7 | Check mine zone, M01 outro, M08 alarm, failure object and three aircraft presets for actual creation and intended behavior in each applicable mode. |

Two further calls in M04 and M09 sit outside this table. Check the
mess hall reinforcement orders and entrance fight separately. Record
the triggering state, original owner, retail outcome and matching port
result. Keep unobserved branches open.

## Dev367 M06 interrupted encounter

[Mendoza arrival](M06_READINESS.md) now survives a host save before
listener delivery. Three assisted checkpoint routes and two assisted M07
handoffs passed. The real-time encounter and retail comparison remain open.

## Dev366 M02 area objectives

[Five area checks](M02_READINESS.md) now repeat an interrupted defender
query on reload. All 40 stationary host cases passed. Check the warning,
reinforcements and objective state while moving away and returning in
normal play. A long-distance teleport changed the result in nine cases.

## Dev365 M02 cinematic recovery

[M02 fresh-process reloads](M02_READINESS.md) reproduced a lost camera
zoom that same-process tests missed. Three new saves restored the original
zoom and one old save used the default. All four reached M03 with inventory
and vitals preserved. The assisted route still needs a continuous physical
playthrough with the correct scope, dialogue and control handoff.

## Dev364 M07 resistance rescue

The old script lost one or both recruits after all three immediate
host reloads. The [fixed rescue](M07_READINESS.md) passed nine assisted
cases, including delayed saves and no interaction. Validate the full
objective and the subsequent encounter on hardware.

## Dev363 M01 save recovery

[Detention gate testing](M01_READINESS.md) reproduced a mission stall
when a save interrupted delivery of a logical sound to the prisoners.
The corrected controller passed 21 assisted host cases. Keep a physical
save immediately after gate activation on the campaign checklist.
The unrelated Hand of Nod escort control file remains unresolved.

## Dev362 first-use vehicle sounds

Three [M02 to M03 transitions](M03_VEHICLE_AUDIO.md) preserved inventory
and vitals on the host. The M03 sound adapter moved three vehicle reads
into loading on each route. Verify load time, free memory and the first
controllable frame on hardware. Natural campaign progression remains open.

## Dev361 audio and campaign reloads

The [repeated sound test](REPEATED_SOUND_LOOKUP.md) eliminated 1,536
duplicate file requests on the host. All 12 short save and reload routes
passed. Keep the M02 to M03 handoff and first-use combat audio on the
hardware checklist. These runs do not establish sustained frame rate.

## Dev360 spawner and progression evidence

The [M04 mess hall](M04_READINESS.md) activates its spawner through
guard deaths. Missing actor definitions now return before placement.
The reinforcement's unregistered orders still require retail review.
The [M07 window troop](M07_READINESS.md) and [M09 entrance](M09_READINESS.md)
investigations found no direct trigger on the installed maps. Preserve
the outstanding findings until indirect use and retail behavior are known.

The sanitized host executable with SHA-256
`ac53a7c9e9e2a00db60faeabf21b07fb31bbfb65273059c40cfee7af65481d76`
passed all 12 short campaign reloads (dev360-campaign-221647),
both M05 reinforcement timings (dev360-m05-222050) and assisted M04,
M07 and M09 checkpoint routes to victory (dev360-extended-221824).
The preserved M09 archive also passed. No natural campaign or hardware
acceptance follows from these results.

## Shared archive correction after dev359

The [M05 host replay](M05_READINESS.md) identified two displaced
references to M05_Park_Unit. The shared DAT audit now selects the
Always2.dat control first and retains all four displaced attachments
in the evidence. The current Steam scan counts **19 unresolved bindings
out of 7,663**, including tutorial and shared scopes. These represent
16 distinct names. The two additional source calls in M04 and M09
remain open. This revision reconciles the denominator. It adds no
replacement scripts or changes to the shipping game.

## Dev359 evidence update

All twelve campaign maps completed 600 host frames, a manual save and
another 600 frames after reload under sanitizers. This checks early
state restoration. The route through the M02 scientists and the later
mission transitions still require normal play.

The [model loader](HLOD_SIBLING_LOAD.md) eliminated repeated parses in
the M03 sniper case. The [placed power plant panels](M02_PLACED_PANELS.md)
supersede the standalone door sample for M02 and M10. Both changes
need physical frame timings and visual checks. Include both sides of
the rotating door, the open lift while moving and the Obelisk walkway
in the M02 route. Record the exact build, save and camera position.

## Dev356 review against TT-patched Steam data

The next campaign milestone is an ordinary M02 exit into M03 with the
scientists rescued, control restored, progress saved and the next mission
playable after a cold reload. Resolve the content hold before scheduling
hardware play. Keep archived saves for reproduction and a separate fresh
profile for the eventual full run.

The host audits used the current Steam Data directory and dev356 staging.
Keep the earlier reports intact until the hardware data set is reconciled.

| Evidence | Finding | Action before beta |
| --- | --- | --- |
| [Script audit](SCRIPT_BINDING_CLOSURE.md) repeated on Steam | 21 unresolved bindings out of 7,667 and two additional source calls. M09 has 521 persisted bindings versus 531 previously. | Match the installed MIX versions. Trace M01 evacuation, M05 reinforcements, M07 window troops, M11 spawners and shared presets. Compare the [M04 mess hall](M04_READINESS.md) and [M09 entrance fight](M09_READINESS.md) with retail. |
| [Asset audit](ASSET_CLOSURE.md) repeated on Steam | Both lookup models failed on the same 469 distinct name/category pairs across 12 missions. All 12 movies were located. | Trace reachable references, duplicate providers and actual playback. Inspect geometry and material state even when a texture resolves. |
| [Frame analysis](INPUT_AND_AUDIO.md) | 14 of 15 dev326 frames lasting at least half a second were first frames. | Measure time to first controllable frame separately from live combat. Compare the M13 input stall with and without diagnostic activity. |

These static counts cannot predict how many visible failures a player
will encounter. The original-engine checks must cover each affected
sequence in the [parity contract](../RETAIL_CONTENT_PARITY_CONTRACT.md)
through both build paths. Keep the release blocked while coverage is unknown.

Local outputs under `build/dev356-ci/beta/` from
`python3 -m tools.audit_campaign_script_closure` and
`python3 tools/audit_campaign_asset_closure.py` with the Steam Data path
and default mission lists have these SHA-256 digests.

- `script.json` — `1b23c43e62c5537c7853404069508e9808bf49dbd3cd79bbadb307bafae821af`
- `assets.json` — `ef0283be101cf2174d80b397eb56346c29ef73d76fab2301af9875f29d07c6b6`

## What we can substantiate

- [Dev269 on Vita](../DEV269_PHYSICAL_CAMPAIGN.md) finished M01 from a
  quicksave, entered M02 and reloaded there. The tester stopped before the
  scientists. [Dev326 on Vita](../DEV326_PHYSICAL_CYCLE.md) reached player
  control at 13 replay entries and three saves. Its median load was 27.564 s.
  Those jumps skip the prior mission's completion conditions.
- Dev351 on the host reloaded 12 fresh manual saves, 11 autosaves and two
  older checkpoints. Ten assisted handoffs and the M11 finale retained
  all eleven mission ranks. Movie completion at a provider boundary cannot
  verify a movie on the display. Dev352 passed host death and restart
  checks on all twelve maps. Vita3K installation verifies packaging.
- Dev354 corrected the [gunboat radio branch](M03_READINESS.md) and
  [prisoner rally](M04_READINESS.md). Both shore SAM variants passed
  after host reload. The scripted M04 run reached M05 with assisted
  combat. Enemy fire killed the player in three of four checkpoint runs
  without return fire. Track survival separately from save restoration.
- The decisive missing evidence is a complete natural campaign on one
  identified candidate. A percentage based on map loads would overstate
  readiness. Keep results for each executed sequence and build separately.

## First engineering priorities

1. Protect the first incomplete route. Three archived M02 saves now
   transition to M03 in assisted host runs with matching inventories.
   Verify unassisted travel, combat, the scientist sequence and control
   after cutscenes on hardware. Verify the M03
   gunboat's early-destruction branch against authored movement before
   changing its destination. Resolve M11 spawner reachability in parallel
   with the source audit.
2. Remove reproducible stalls and lost audio. Dev326 window 33 measured
   1,310,513 µs in input on a 1,329,062 µs frame during M13. Repeat with
   ordinary controls and no bridge input or live file transfers, then
   compare with diagnostics enabled. The development input path checks
   for command changes every 100 ms and its marker once per second when
   enabled. Ordinary runs skip both. [Dev356](INPUT_AND_AUDIO.md) splits
   controller, touch, development storage and key transition timings.
   The specific blocking call remains unknown. Separate input polling, storage,
   game logic, GPU work and audio creation. M03 recorded 90,644 µs in
   sound creation on a 148,523 µs frame. Check M03, M02, M11 and M13 for
   starvation after startup. Profile the same locations before and after.
3. Audit every unresolved retail binding and missing resource behind a
   visible sequence. Reconcile Steam with TT installed against the actual
   Vita MIX hashes first. Use the original script, asset, render and audio
   owners. Preserve working collision while investigating invisible surfaces.

## Mission evidence to collect

Use a continuous profile. At each handoff verify that the correct movie,
objectives, difficulty, inventory rules, rank and next mission survive a
cold restart. Use copies for alternate paths. The named checks below
supplement the full retail sequence audit for each map.

| Route | Critical player-visible checks |
| --- | --- |
| Tutorial | Vita and PSTV prompts, targets, ladders, terminal and exit |
| [M13](M13_READINESS.md) | Opening speech, ambush, rappel, scripted tank combat, vehicle destruction and transition to M01 |
| [M01](M01_READINESS.md) | Waterfall from both sides, ladder prompt, tank barrel shading, EVA, score and M02 load |
| [M02](M02_READINESS.md) | Glass from both directions, lift floor, Obelisk walkways, dam, keycard, scientists, Möbius and exit to M03 |
| [M03](M03_READINESS.md) | Compare early and late cannon destruction, withdrawal and objective completion on foot |
| [M04](M04_READINESS.md) | Prisoners, medlab conversation, rescue, loss, retry and exit |
| [M05](M05_READINESS.md) | Town encounters, cathedral defenders, squad survival and extraction |
| [M06](M06_READINESS.md) | Sydney's full escort under fire, movement triggers, failure and recovery |
| [M07](M07_READINESS.md) | Resistance recruitment across reload, Hotwire, SAMs, rope attachment and evacuation |
| [M08](M08_READINESS.md) | Capture, pistol and inventory reset, boss phases and victory |
| [M09](M09_READINESS.md) | Save with Möbius following, revisit keycard gate, reach surface and evacuate |
| [M10](M10_READINESS.md) | Obtain key from carrier, use consoles, destroy targets, acquire ion cannon and enter M11 |
| [M11](M11_READINESS.md) | Petrova, Sydney's rally variants, four lifts, missiles, final score, actual finale playback and profile reset |

[Dev355](M11_READINESS.md) found no explicit calls to spawners 100581,
100582 or 100586 in Mission11.cpp. They remained inactive at sampled
points in both assisted rally branches. Verify alternative routes and
retail behavior before closing the [bindings](SCRIPT_BINDING_CLOSURE.md).
Test floor re-entry and the second silo lift on Vita. At a 50 ms host
simulation step Sydney stopped next to stationary Havoc after rally 03b.
Record whether making room lets her walk off without restarting.

## Proposed admission criteria

- Close every content discrepancy through implementation or independent
  evidence of retail behavior. Trace objectives, triggers, branches, AI,
  cinematics, dialogue, effects and alternate failures. Avoid placeholder
  scripts and silent success. Restore missing surfaces, controls and audio.
- On one release-configured Vita build complete M13 through M11 with no
  mission jumps, forced wins or item grants. Record actual difficulty,
  saves, hashes and transitions. Check alternate branches, difficulties,
  deaths and checkpoint restores separately. Repeat affected routes after
  fixes. A single successful run cannot cover all branches.
- Require zero known reproducible crashes, softlocks, lost progress,
  corrupted saves or forced restarts. Exercise suspend and resume during
  play and menus, repeated loads, low storage, cold launch, clean Quit
  and a long session. Check memory recovery and audio after each transition.
- Retain the project's 60 FPS goal. As a proposed interim beta floor,
  aim for 95% of active gameplay frames within 33.3 ms on each fixed
  combat route, investigate every frame over 100 ms, and clear repeatable
  stalls, audible underruns and simulation drift. Track median, p95, p99,
  worst, memory peak and audio counters. Report loading and movies separately.
  The older dev269 M02 transition route had p95 of 55.59 ms. Remeasure on
  the candidate before drawing conclusions about current performance.
- Validate clean install and upgrade with save preservation, version and
  icon consistency, actionable missing-data errors, a public VPK free of
  retail data, matching symbols, passing CI and documented known issues.
  Keep development navigation disabled in the public build. Verify PSTV
  controls and lifecycle before claiming PSTV support.
- Track Practice and TT independently. A whole-game beta also needs working
  bots, purchases, teams, visible chat and text entry, correct replicated
  health and players, stable joins, package loading, round changes and
  reconnects. Keep public join testing paused during campaign work.
