# Campaign beta readiness · 2026-12-19

**Decision — remain in alpha.** A campaign beta should let a player install
the game, start a new profile, finish the campaign through normal play,
recover from failure and return to the menu with progress intact. Reserve
the whole-game beta label for a build that also supports the advertised
Practice and multiplayer experience. This is a proposed milestone within
the [program roadmap](../MILESTONE_ROADMAP.md). It leaves the
[retail parity contract](../RETAIL_CONTENT_PARITY_CONTRACT.md) in force.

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
| [M07](M07_READINESS.md) | Hotwire, SAMs, rope attachment across reload and evacuation |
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
