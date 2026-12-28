# M01 readiness

## Dev461 · Fresh histories

In the first [checkpoint series](../DEV461_RANK_RECOVERY_AND_M02.md), all five profiles completed
M13 with four stars. The 16 ms run ended in M01 after ten retries.
The 33 ms runs earned three and two stars in M01. The two 50 ms runs
earned two and three. All four retained both ranks on entering M02.

## Dev460 fresh profiles · December 28, 2026

All four [new campaigns](../DEV460_ZONE_AND_RANK_RETRY.md) earned M13 rank 4 and entered M02 with
both ranks intact. At fixed intervals of 16, 33 and 50 ms, M01 earned
3, 3 and 2 stars after 6, 3 and 8 retries. The variable run earned
2 stars after 10 retries. No profile completed M02.

## Dev459 fresh profiles · December 28, 2026

All four [new host campaigns](../DEV459_PROFILE_RECOVERY.md) earned
M13 rank 4. At 16, 33 and 50 ms M01 earned rank 2 after three, one
and one retries respectively. The uneven interval run earned rank 3
after eight retries. All four restored both previous ranks in M02.

## Dev458 fresh profiles · December 28, 2026

The four fresh host profiles reached M02. None completed it. See the [test conditions](../DEV458_SAVE_IDENTITY.md).

## Dev457 fresh profiles · December 28, 2026

Each [fresh host campaign](../DEV457_RESTART.md) reached M02. M13 earned rank 4
in all four. The 16, 33 and 50 ms attempts each restarted M01 once.
Their M01 ranks were 3, 2 and 2. The uneven run used 35, 33, 37 and
36 ms repeatedly and earned rank 3 after three M01 restarts. None
started from a save or used pilot assistance.

## Dev456 fresh profiles · December 28, 2026

The [new host trials](../DEV456_LOAD_REQUEST.md) started at M13 and allowed
ten retries per map. Three fresh host profiles reached M02 goal 11 and
reloaded the same driver seat. The 16 and 33 ms runs each needed one
M01 retry. The 50 ms run needed seven. The uneven timing run ended
in M01 after eleven deaths. The earlier four-retry trials used
separate profiles.

## Dev455 continuations · December 28, 2026

Three of six [unassisted saved starts](../DEV455_LOAD_RECOVERY.md)
completed M01 and reached M02 goal 11. The 33 ms seed passed at 33 ms.
The 50 ms seed passed at 33 and 50 ms. The two attempts from the 16 ms
seed and the 50 ms run from the 33 ms seed ended in M01. The successful
runs retained M13 rank 4 and wrote M01 ranks 3, 3 and 2 respectively.

Three new profiles at 33 ms, 50 ms and a repeating 35, 33, 37, 36 ms
all earned M13 rank 4. Each used its four retries and ended in M01
after five deaths. None reached the M02 checkpoint.

## Dev454 fresh profiles · December 28, 2026

All four [uneven host runs](../DEV454_DEATH_RECOVERY.md) earned
M13 rank 4. The 35, 33, 37, 36 ms pattern finished M01 after
three retries, earned rank 2 and passed the handoff checks.
That run reached M02 goal 28. Three other patterns and a repeat
of the first one each stopped after five M01 attempts. The same
input schedule does not guarantee the same result.

## Dev453 terminal checkpoint · December 28, 2026

Three fresh M13 profiles [saved after M01 goal 2](../DEV453_RECOVERY.md)
and passed a 120-frame cold reload with M13 rank 4. The 16, 33 and
50 ms runs needed three, two and one M01 retries respectively.
After resuming, the 16 ms run ended in M01. The other two earned
M01 ranks 3 and 2, restored both ranks and inventory and died at
goals 12 and 14 on the full M02 route. The runner now keeps later
routes beside the path supplied for the first map.

## Dev450 fresh profiles · December 28, 2026

The [reviewed host pilot](CLAUDE_INTEGRATION_REVIEW.md) began three
unassisted profiles on M13 with three retries available per map.
All three won M13 on their first attempt and saved rank 4. The two
fixed-step runs restored both ranks and reached the first M02 marker.

| Step in milliseconds | M01 attempts | Outcome |
| --- | ---: | --- |
| 16 | 4 | Rank 3, then four unsuccessful [M02 attempts](M02_READINESS.md) |
| 50 | 3 | Rank 2, then four unsuccessful M02 attempts |
| Repeating 16, 33, 50, 33, 66, 25, 41, 33 | 4 | Died at goals 1, 3, 1 and 1. Only the second attempt used terminal 107809 and reached objective 108. |

These profiles used the same current routes. The uneven run is one
synthetic timing pattern. It does not reproduce a measured handheld trace.

## Dev449 fresh profiles · December 28, 2026

All three runs cleared M13 on the first attempt and wrote rank 4.
The pilot ran without assistance and allowed three restarts per
mission. The 16 and 50 ms profiles passed the
[M01 handoff check](../../tools/check_m01_handoff.py), including all
four primary objective transitions, both ranks, inventory, player
control and the first marker in M02. The 33 ms run failed all four
M01 attempts before the first terminal. The checker rejected it.

| Step | M01 result | M02 attempts ending in death, by goal |
| --- | --- | --- |
| 16 ms | Rank 3 after three retries | 17, 14, 17, 17 |
| 33 ms | Died at goal 1 four times | Did not reach M02 |
| 50 ms | Rank 2 after one retry | 14, 36, 17, 12 |

At 50 ms, the second M02 attempt accomplished primary 203, checked
key 6 and reached 400192 and 401080. It ended before 401102.
The [M02 wins from saves](M02_READINESS.md) remain separate evidence.
The earlier 33 ms success on dev447 did not repeat in this test.

## Dev447 host repeat · December 28, 2026

Three fresh profiles used the original routes from M13, with three
ordinary retries allowed per mission and no assistance. All three
passed the [handoff check](../../tools/check_m01_handoff.py). Each
winning M01 attempt completed primaries 106, 107, 108 and 113. The
next mission restored state and inventory, reloaded both ranks and
reached marker 405119 under player control. No run completed M02.

| Step | M13 retries | M01 retries | Ranks M13 / M01 | Four M02 death goals |
| --- | ---: | ---: | --- | --- |
| 16 ms | 0 | 2 | 4 / 3 | 14, 14, 12, 14 |
| 33 ms | 0 | 2 | 4 / 2 | 14, 14, 12, 12 |
| 50 ms | 0 | 1 | 4 / 2 | 12, 12, 12, 17 |

The 16 ms run reached M02 for the first time in this comparison.
The host now follows Vita's release rule for a held key after an input
flush. There is no demonstrated causal link to the changed outcome.
At each speed the pilot's timed samples matched the dev446 run until
the first M01 restart. The first differing samples were at 729.69 /
729.71 s, 749.08 / 748.98 s and 829.02 / 828.92 s respectively.
`Restart_Mission_After_Death` uses `RunningClock` to let the original
game wait for elapsed time. Its destructor adds that real duration to
the stepped clock. A fixed simulation step alone cannot reproduce a
restart exactly.

## Dev446 beach and EVA on PSTV · December 28, 2026

The internal player build loaded an existing beach autosave on the
paired PSTV. Its earlier play history is unknown. This session used
remote controller input with no pilot or developer checkpoint support.
It started with control enabled at (153.480, −49.438, −8.049) and no
listed objectives.

| Frame or action | Observation |
| --- | --- |
| 576–600 | The start conversation began. At frame 600 the player was at (123.503, −70.404, −7.252) in the beach trigger. |
| 798 | The objective count rose to one and the conversation explaining how to view objectives began. |
| Select + Down | The player had moved 45.258 horizontal units. WWUI selected tab 0 of seven. The visible list selected its only row, primary 106 pending. Label, status and description were nonempty. |
| Circle, then move left | Gameplay resumed. By frame 2,520 the player had moved another 3.825 units to (119.595, −79.889, −7.546). |
| Select + Up, then Circle | Map opened on tab 1. The objectives list was hidden. Gameplay resumed a second time. |
| Start, Exit Game, Quit | Start retained Map with no explicit tab request. Quit completed after 3,236 gameplay frames, with teardown complete and no reported render error or recovered failure. |

The original `M01_Announce_First_ObjectiveZone_JDG` in
`staging/scripts/Mission01.cpp` connects zone 116380 to the intro.
The conversation completion path posts the primary defined in
`mission1.h` as 106. The new EVA diagnostic samples the original dialog
after it opens. It cannot verify how the text, map or scene looked or
how the conversations sounded. Neither a physical controller nor the
handheld front panel was tested. Both saves and all three configuration
files matched their preflight hashes after exit. The PSTV is idle.
Session and receipt hashes are in [build state](../BUILD_STATE.json).

## Unassisted host progression · December 28, 2026

The [short beach route](../../tools/campaign_pilot/checkpoints/M01-beach.route)
starts a fresh M01 and stops only after entering the authored zone and
observing 106 pending. Each checkpoint was reloaded in a separate
process without the pilot. All three matched inventory, vitals, one
objective, 291 objects, 255 statics and one conversation. Each survived
600 idle frames. These runs use the same M01.mix with SHA-256
`3d814a11fb306b425da74d40648f17053644e6a58ce521182d7c178683b354eb`.

| Simulation step | Entered zone | Primary 106 pending | Cold reload |
| --- | --- | --- | --- |
| 16 ms | 6.19 s | 9.94 s | Passed |
| 33 ms | 6.20 s | 10.00 s | Passed |
| 50 ms | 6.25 s | 10.10 s | Passed |

The longer tests used the unchanged default campaign routes. With a
1,800-second limit, the 33 ms pilot finished M13 and M01 after one
M01 retry. The 16 and 50 ms runs timed out at M01 route goal 3.
Separate fresh profiles ran through the M02 transition with a
4,800-second limit and up to three normal death-menu restarts per
mission. None received assistance.

| Step | M13 | M01 | Ranks read back | First M02 attempt |
| --- | --- | --- | --- | --- |
| 16 ms | Won | Four deaths before the terminal | M13 4 | Never entered |
| 33 ms | Won | Won after two restarts | M13 4, M01 3 | Control and marker 405119 |
| 50 ms | Won | Won after one restart | M13 4, M01 2 | Control and marker 405119 |

The [handoff checker](../../tools/check_m01_handoff.py) accepted both
arrivals and rejected the 16 ms run. It required primaries 106, 107,
108 and 113 to progress from pending to accomplished on the **same
winning attempt**. Both score transitions, saved ranks, inventory
and vitals checks preceded M02 movement. The two pilots then exhausted
their retries in [M02](M02_READINESS.md). All three full commands
returned failure. No complete campaign or handheld pass is implied.

The earlier deaths followed the Hand of Nod trigger and scripted
buggy encounter. Shortening one pilot stop helped a standalone 33 ms
attempt reach the terminal but failed to reproduce from M13 at any
step. An experimental path through 100978 reached 107 at 50 ms and
then timed out. Neither experiment changed the shipped route, pilot
rules or game. Compare timing and player movement at the trigger before
attributing these deaths to mission logic.

## Unassisted arrivals from M13 · December 28, 2026

Three fresh host profiles on the dev445 pilot reached M01 through the
original score handoff. Each reloaded one saved rank. The pilot had
no assistance or retries. All three players died on the way to the
Communications Center terminal, before completing the first M01 route
goal. The times below include M13. The first pilot goal spans several
in-game events, including the activation of objective 103.

| Step | M13 win (s) | M01 death (s) | Last horizontal position |
| --- | ---: | ---: | --- |
| 16 ms | 397.31 | 729.31 | (−206.3, 491.7) |
| 33 ms | 384.13 | 748.19 | (−219.5, 488.5) |
| 50 ms | 375.08 | 827.67 | (−251.4, 473.3) |

Divide the approach into shorter movements and check where the pilot
diverges from ordinary play. A death with control present does not
establish a broken mission trigger.

## Dev377–378 · 2026-12-20 · PSTV sound cache comparison

Independent quiet launches reached the same beach position through
frame 2880. Intro command 41 ran at 12.016 and 12.012 s. The cache
served 10 and 12 requests. stpgrr4.wav took 141 µs on dev377 versus
8288 µs on dev376. No failed resident loads or silent writes in either
prefix. No new visual, listening, movement or objective check.

| First 2880 frames | dev377 | dev378 |
| --- | ---: | ---: |
| Preparation / preparation + active + gaps, s | 13.063 / 70.465 | 12.981 / 68.961 |
| Late frames / over 100 ms | 127 / 11 | 128 / 10 |
| Excess, s | 4.649 | 3.464 |
| Final 120 median / p95 / p99, ms | 16.443 / 19.087 / 19.624 | 16.552 / 18.687 / 19.808 |
| Worst, ms | 986.396 | 890.444 |
| Late simulation / render, s | 6.271 / 2.611 | 5.182 / 2.549 |
| Sampled heap peak, bytes | 80239776 | 80604272 |

Dev378 named W3D calls took 411.743 ms on late frames. The first 120
frames included 59 requests, 22 unsuccessful. Optional fallback and
actual missing assets remain to be distinguished. No general speedup
claim. Evidence under build/dev378-ci/pstv/m01/comparison.json.

## Dev376 · 2026-12-20 · Standalone PSTV repeat

The intro dispatched both explosion sounds at 4.025 s and completed
cleanup command 41 at 12.004 s. The log reached 4,200 frames. At 2,880
the player position matched dev375. There were 61 positional reads
(2,876,812 bytes), no fallback, 61 resident loads with zero failures,
4,619 output writes and no failed or starved writes. No new visual or
listening check. These are independent counters.

| First 2,880 frames | dev375 | dev376 |
| --- | ---: | ---: |
| Over 33.333 / 50 / 100 ms | 129 / 32 / 10 | 130 / 31 / 11 |
| Excess, s | 4.470 | 3.840 |
| First 120 frames excess, s | 4.222 | 3.058 |
| First 120 late sound time, s | 1.087 | 0.330 |
| Late simulation / render, s | 6.055 / 2.714 | 5.567 / 2.606 |
| Final 120 median / p95 / p99, ms | 16.541 / 18.982 / 19.202 | 16.434 / 19.029 / 19.833 |
| Worst frame, ms | 1252.898 | 899.409 |
| Sampled heap peak, bytes | 82,340,752 | 80,363,520 |

At frame 887, reading 12,896 bytes of stpgrr5.wav took 658.614 ms
of a 676.668 ms frame. The local stock archive definition maps to
Run in Grass Twiddler. The emitter was not identified. See
build/dev376-ci/pstv/m01/comparison.json and build/dev376-ci/surface.json.
This repeat did not test normal campaign entry from M13.

## Dev375 · 2026-12-20 · Standalone PSTV beach

One standalone M01.mix launch passed the historical dev197 stop point.
X1C_Intro.txt dispatched both explosion sounds at 4.049 s and object
cleanup at 12.006 s. The recorder reached 9,360 frames. Post-HUD images
at 4204, 5131 and 5853 show the beach, sky, cliff, pistol in different
poses, radar, health and ammunition. No retail comparison or audible
verification. This did not test M13 transition, movement or objectives.

Before remote captures, the first 2,880 frames missed 33.333 ms 129
times, including ten over 100 ms. Frame 8 took 1.253 s. Slow frames spent
494.490 ms repositioning streams and 724.121 ms reading sounds. No load
failures in 62 requests. Reproduce with tools/frame_budget_report.py
on build/dev375-ci/pstv/m01/runtime.log using --launch 2 --first-windows 24.
The later series/manifest.json identifies a sparse 960×544 APNG without
audio. Capture writes affect timing. Original save hash verified after exit.

## Dev363 · 2026-12-19 · Checkpoint immediately after opening the pen

**Reproduced and corrected on the host.** The old claim below that the
mission can finish independently of the prisoners is incorrect. The six
placed actors have death monitors. Killing either a GDI prisoner or a
civilian caused mission failure. Neither outcome permits a victory.
The three Hand of Nod escort bindings are a separate unresolved question.

The controller checks completion synchronously before setting
`prisoners_are_freed`. A later civilian movement callback normally
checks again. The gate emits logical sound 400005. SoundScene processes
at most four listeners per frame, and Save_Dynamic does not store the
single-shot queue. Saving one simulation update after gate activation
can interrupt delivery. In a trace at 16, 33 and 50 ms, three, zero and
one GDI prisoners respectively heard the sound before saving. No civilian
heard it in any of the three runs. After reload objective 113 was
accomplished, a civilian remained at the pen and M01 did not finish
during 90 seconds of simulation.

The controller now schedules a two-second custom event alongside the
original notification. A transient flag suppresses replay on uninterrupted
play. A restored timer resends the original logical sound only with the
gate open, prisoners freed, SAM destroyed and absent, SAM objective
inactive and finale not started. The soldiers and civilians use their
existing saved `sam_is_destroyed` flags to ignore repeat orders. This
preserves the movement, dialogue and mission result owners. No new save
fields or forced success. Older saves already stuck at the gate lack
this timer. Use a pre-gate save to recover that case.

### Host reproduction

Use M01.mix with A31_HOST_M01_PEN and A31_HOST_REPLAY_FRAME_MS set
to 16, 33 or 50. All seven cases passed at all three steps under ASan
with leak detection. All 42 cycles reported zero audio decode failures.

| A31_HOST_M01_PEN | Host mode | Required result |
| --- | --- | --- |
| handoff | CAMPAIGN_HANDOFF | Gate and finale, original Score, inventory and vitals restored in M02 |
| terminal | CAMPAIGN_RESUME | Save during the EVA chain, recover the unlock and win |
| sam | CAMPAIGN_RESUME | Save two seconds into the five-second SAM delay, open the gate and win |
| gate | CAMPAIGN_RESUME | Save after one gate update, restore the signal once and win |
| finale | CAMPAIGN_RESUME | Save after prisoner cleanup, complete the finale without reissuing the signal |
| soldier | CAMPAIGN_RESUME | After reload a GDI prisoner death fails the mission while Havoc lives |
| civilian | CAMPAIGN_RESUME | After reload a civilian death fails the mission while Havoc lives |

The probe places the player, selects HUD targets, applies the original
soldier action control and supplies damage. It supplies movie completion
at handoff. No direct mission-controller commands or injected wins.
Approaching the gate at least one step before use mattered in the
diagnostic. Same-frame teleport and activation produced no listener
callbacks. Do not count that as evidence of a normal walking failure.

The local Steam M01.mix SHA-256 was
`3d814a11fb306b425da74d40648f17053644e6a58ce521182d7c178683b354eb`.
The corrected sanitizer executable SHA-256 was
`a095d0e6eb17b6655490035665405fb3c93efbb64d91ca040383b20e1ae6ca9f`.
Private builder logs with verified manifests include dev363-pen-230647
and dev363-near-230813 for approach timing, dev363-detention-231036
and dev363-gatetrace-231145 for reproduction, dev363-restored-231404
and dev363-steps-231510 for regression. The original exploratory harness
expected victory in the death cases. The retained probe checks failure.
Natural play, prisoner movement on screen and a real Vita save/restart
at the gate still need verification.

## Dev259 host correction, 2026-12-16

The original audit below overstates independence from detention actors.
The zero-delay gate completion check runs before prisoners_are_freed is
set. In a nearby host interaction, three civilians received the 400005
notification and a second check observed the updated flag. The same
interaction injected from far away stalled. The native sound type now
carries the complete event ID. The host reproduced the nearby route
twice with the candidate scripts and reached M02 selection. A route
with no responding prisoners remains open. The gate requires the site
to be gone first, as noted later in the audit. See [the diagnostic
scope](../DEV259_CAMPAIGN_TRANSITIONS.md).

## Dev254 escort events and archive search, 2026-12-16

Compiling the original and staged Mission1.h event enums gave identical
values. A poke sends 179 to the controller, which sends 180 back to the
assigned escort. The two church soldiers handle church exits 149 and 150.
The two Hand of Nod exit zones instead send 151 and 152. Neither church
soldier nor the communications-center escort contains a named or direct
numeric branch for those two events. The controller forwards them.

A case-insensitive ASCII and UTF-16LE search covered 18,798 member payloads
in 30 Steam MIX-format archives, including always.dbs. The only contiguous
`honescort` match was inside the evacuation control file. The underscored
form occurred in six separate war-room and exit-zone names in m01.ldd
and a bundled multiplayer scripts library. That library also names four
other evacuation control files. These are static data observations only.
Indirect construction or a missing original handler remains possible.
Keep all three evacuation attachments open. Do not alias the church events.

Local evidence under build/dev254-ci includes escort-source.log,
escort-retail.log and escort-names.log.

## Archived dev197 freeze revisited on 2026-12-16

Local build/dev250-ci/transfer-evidence contains 8 and 5 verified extracts
listed in batch-001-verified-files.json and Published-verified-files.json.
All six local dist files match their archived SHA-256 manifest. The VPK
hash is `b01c61f254edaeff1ce49e9d73424ac3c33e15ac6912023cff57c19d94304cdb`.
The ELF hash is `8c48c10dd9420db49f22d0a42ca4575deff9dcef657490b1948b2b337a1e1201`.
Runtime logs identify dev197 by label only. They lack embedded binary hashes.

- Physical PSTV a35-dev197-m01-freeze-runtime.log ends with X1C_Intro.txt
  pending 1.067 s, current 1.194 s. SHA-256
  `29280d85dd7cc9398b8098d898c765b70db357fff7afb649cfacf32d1bec68f6`.
  Four companion telemetry files record six frames and eight events.
  Frame 1 took 4,169,698 µs including 1,559,547 simulation and 2,610,149
  rendering. Frame 6 took 592,522 µs including 525,449 simulation and
  67,070 rendering.
- Vita3K runtime-before.log ends at the same pending time, current 1.167 s.
  SHA-256 `23a94bc76e5231e92dff4250aed8d82ad2022604fd163acea6184d6f9c78cae7`.

The two-command budget visible at the end has since been removed. Neither
log nor the six frames identify the stall site. No matching video was
present in these extracts. Dev251's [isolated audio fix](../DEV251_MOVING_SOUND.md)
has no demonstrated causal link to this historical freeze.

## Dev249 reinforcement path, 2026-12-16

Treat ordinary Hand of Nod reinforcements and the unresolved evacuation
attachments as separate questions. A [mission account](https://cnc-central.fandom.com/wiki/Rescue_and_Retribution)
associates reinforcements with the SAM site. The [objective list](https://cnc.fandom.com/wiki/Rescue_and_Retribution)
places the clergy evacuation at the church. Both are secondary leads.

Steam M01.LDD binds the SAM site 100031, mission controller 100376, war
room controller 124044, zones 123846 and 123847, and speech zone 124260.
In staged Mission01.cpp the site callback near 3318 sends a delayed custom.
The controller around 822–835 checks the Hand's health before scheduling
the announcement and two drops. Around 886–899 it attaches Test_Cinematic.
In always.dat, both X1I_GDI_HON_TroopDrop01 controls have 59 parsed records
with no parser errors. At frames 401 and 489 they create soldiers in slots
5 and 7, attach the 01/02 scripts for A or 03/04 for B and play the
troop-drop animation. Those four attachments have registered owners.

The retail-free host probe `--m01-reinforcements-selftest` invokes the
registered original callbacks with recorded command arguments. It checks
the suppression branch, ordinary A/B scheduling, path and speech triggers,
surviving-speaker fallback, unrelated callbacks, release and replacement.
It cannot establish integrated timing, actual navigation or speech playback.
The three evacuation references below remain unresolved. No new alias.

## Steam escort audit, 2026-12-16

Keep the three unresolved evacuation attachments open. The Steam M01
control file `xg_m01_honescort_evacanim.txt` attaches the waypath, chopper
and rope scripts at lines 37, 45 and 52. No other M01 text control file
contained the control basename in a case-insensitive search. Neither
level member nor the inspected Game.exe or Scripts.dll contained the
contiguous ASCII token `honescort`. This does not decide reachability.

Two similarly named exit zones are present in the Steam level and have
dev248 factories. In the pinned original Mission01.cpp at 3117–3137,
they send the two leaving-HON events to the mission controller. At
1154–1170 the controller conditionally forwards those events to the
current escort. It does not start that evacuation control file there.
The war room controller at 20162 coordinates a separate conversation.
Neither route establishes the missing attachments' behavior.

In staged dev248 Mission01.cpp, lines 1171–1179 assign the poked soldier
as escort. The three named start-escort handlers at 9609, 9876 and 10139
belong to the two CHURCH Chinook soldiers and one COMM Chinook soldier.
The first two handle church exits. No staged script contains a named HON
exit receiver beyond the controller cases at 1228 and 1237. Numeric,
indirect or unreleased handlers remain possible. Check the independent
retail sequence before choosing any fix.
The separate ChurchArea controllers are insufficient evidence for an alias.

Evidence class: static source and retail-metadata audit plus deterministic
staging. No build, no Vita3K, no physical run. This report does not claim that
M01 completes on hardware. Line numbers refer to `staging/scripts/Mission01.cpp`
after this change.

## Completion chain (primary objectives)

Controller: `M01_Mission_Controller_JDG` (object 100376), declared at :45.
Primary state starts false (`player_has_unlocked_pen` :288,
`commcenter_sam_objective_active` :291, `prisoners_are_freed` :292,
`commcenter_sam_destroyed` :320).

1. Prisoner objective added by `M01_Objective_Pog_Controller_JDG` :11570.
   It is marked accomplished when announced (:1496), which adds the
   unlock-gate objective (:1398).
2. Unlock the pen through either of two routes:
   - Poke the Comm Center PCT. Its Poked handler (:11515) sends
     `M01_PLAYER_HAS_POKED_COMM_CENTER_PCT_JDG` (:1295). That plays an EVA
     chain driven by `CUSTOM_EVENT_SOUND_ENDED` (:366-396). Its last line
     sets `player_has_unlocked_pen` and sends `M01_CLEAR_UNLOCK_GATE_OBJECTIVE_JDG`.
   - Destroy the Comm Center (:522-541).
   `M01_CLEAR_UNLOCK_GATE_OBJECTIVE_JDG` (:1414) announces the SAM objective
   if the SAM is alive (:1425-1427 -> :1358, which sets
   `commcenter_sam_objective_active` :1366 and adds the objective at :1375).
3. Poke the pen gate. The gate script's Poked handler (:15662) sends
   `M01_PLAYER_HAS_POKED_PEN_GATE_JDG` (:1308). That opens the gate, marks
   `M01_OPEN_THE_GATE_JDG` accomplished (:1329), sets `prisoners_are_freed`
   (:1348-1351) and sends `M01_CLEAR_PRISONERS_PASS_JDG` (:1500).
4. Destroy the Comm Center SAM. The SAM's Killed handler (:15699) sends
   `M01_COMMCENTER_SAMSITE_HAS_BEEN_DESTROYED_JDG` (:772). If the objective
   is active, this leads to `M01_PASS_COMM_SAM_OBJECTIVE_JDG` (:1444), which
   clears the active flag. If the prisoners are already free, it also
   schedules `M01_DO_END_MISSION_CHECK_JDG` after **60 s** (:1449-1451,
   original authored delay).
5. `M01_DO_END_MISSION_CHECK_JDG` (:1506) requires `!commcenter_sam_objective_active
   && prisoners_are_freed`. It runs one-shot (`final_conv_played`): weather
   reset, detention actors removed, player moved, then `Invisible_Object` +
   `Test_Cinematic` `X1Z_Finale.txt` (:1574-1575), and `M01_END_MISSION_PASS_JDG`
   is scheduled after 20 s (:1577).
6. Success is reached by two original routes:
   - `M01_END_MISSION_PASS_JDG` -> `Commands->Mission_Complete(true)` (:1591).
   - `X1Z_Finale.txt` `Send_Custom 100376,0,0` at frame 618 (about 20.6 s)
     -> type0/param0 -> `Mission_Complete(true)` (:405).
   `CombatGameMiscHandlerClass::Mission_Complete` only latches
   `PendingCampaignContinue=true` (`staging/commando/combatgmode.cpp:1716`),
   so the duplicate call is idempotent.

The secondary objectives (HON, church, turrets, barn, GDI base POW/commander)
do not gate success.

## Audit results (retail Vita3K copy, read-only)

| Check | Result |
| --- | --- |
| Script names bound by M01 level data plus closure (`tools.audit_mission_content_bindings`) | 528 level bindings, 573 total, 275 scripts; **0 unknown**. Owners are Mission01/03/11, Test_Cinematic, Test_DAK/DAY/RMV_Toolkit, Toolkit, Toolkit_Objects/Powerup. All of them are in the Scripts.dsp list that CMake links (`CMakeLists.txt` `RENEGADE_SCRIPT_DSP_SOURCES`), and lookup goes through the original `ScriptRegistrar` (`port/platform/renegade_script_static_provider.cpp`). |
| Literal presets created by scripts | 0 missing |
| Cinematic `.txt` named in Mission01.cpp (157 incl. the 18 M01.mix members) | All resolve except `X01_ConYardDrop.txt` (:18007) |
| Cinematic models (81) / animations (133) | Missing: `C_havoc` (`xg_ev5.txt` frame 600) and `v_GDI_trnspt.XG_HD_Transport` (`x1i_gdi_drop_mediumtank.txt`) |
| Cinematic `Create_Real_Object` presets (29) | All resolve in objects.ddb plus the M01 overlay |
| `kM01ScriptSpawnPresets` (`port/platform/vita/a31_vita_runtime.cpp:3333`) | All 17 resolve |
| M01 preparation block models (`a31_vita_runtime.cpp:5278-5334`, 32 entries) | All 32 `.w3d` files present |
| Conversations (`tools.audit_mission_conversations`) | 89 level conversations, 0 invalid orators. One unlocated literal, `M01_TurretBeach_TurnOverTank_Conversation` (:8069), is in a script outside the discovered closure. |
| Script save variables (115 scripts) | **2 duplicate-ID defects** (fixed below) |

The missing items are non-blocking:
- `X01_ConYardDrop.txt`: `Test_Cinematic::Load_Control_File` returns when
  `Text_File_Open` fails, so `Controls==NULL` and the controller destroys
  itself (`staging/scripts/Test_Cinematic.cpp:213-216, 1076-1078`). This
  matches retail PC behavior.
- `xg_ev5.txt`/`C_havoc`: no Mission01 source or level binding launches
  `xg_ev5.txt`. Mission01 drives the EV5 models directly (:11873-11944).
- `X1I_GDI_Drop_MediumTank.txt` is only referenced from a commented-out line (:1804).
- 14 weapon eject/muzzle-flash phys definition IDs are not located in the
  retail database. This is also true on retail PC; they are not on the
  completion path.

## Blockers found / fixed

Fixed: original save-ID collisions that leave script members uninitialized
after load.
`ScriptImpClass::Auto_Save_Variable` drops a duplicate ID
(`staging/scripts/scripts.cpp:681-686`). Loaded script objects never run
`Created`, so these members held indeterminate memory after any save/load:
- `M01_TailgunRun_NOD_Commander_JDG::playerSeen` (ID 2, shared with
  `firstTimeDamaged`). Now ID 3.
- `M01_Church_Priest_JDG::prayerSound` (ID 1, shared with `lucky_charms`). Now
  ID 2. A garbage sound ID was then passed to `Start_Sound`/`Stop_Sound`.

The fix is `port/patches/scripts-a36-m01-save-variable-ids.patch`, registered
in `tools/stage_sources.sh` after the Duncan beacon patch and anchored to
SHA-256 `9c28882b…cb901`. Staging regenerated with 507 ordered patches at
fuzz 0 (inventory `3e26cc91…ff1e0f`). Only `Mission01.cpp` and the inventory
changed. Saves made before this change still lack the new IDs, so those two
members stay indeterminate on old saves. New saves round-trip.

No blocking missing script, preset, model, animation or conversation was found
on the primary path.

## Residual risks (open, need runtime evidence)

1. M01 intro/beach freeze. KNOWN_GAPS/PORT_STATUS report a native freeze
   during the M01 intro aircraft sequence (issue #1 PSTV; "M01 beach freeze").
   Dev375 passed this point once on PSTV. Repeat and transition runs remain open.
   Retained-log boundary (read-only, 2026-10-07): the Dev197 PSTV log
   (`build/device-evidence/a35-dev197-pstv-20260927/a35-dev197-m01-freeze-runtime.log`)
   and the Dev197 Vita3K log
   (`local-builder/logs/dev197-m01-guest-debug-20260926/runtime-before.log`)
   both end on an `X1C_Intro.txt` yield with `pending_time=1.067` (current
   1.194 and 1.167). Dev192 also ended after the `X1C_AG_Missile` instance was
   consumed. Frame 32 (1.067 s) of retail `X1C_Intro.txt` creates slot 5
   `X1C_AG_Missile`, plays `X1C_missile.X1C_missile`, then runs
   `Play_Audio "SFX.Missile_Launch_2second",5,"XO_missile11"`. That reaches
   `Command_Play_Audio` -> `Create_3D_Sound_At_Bone`
   (`staging/combat/scriptcommands.cpp:980`), and the preset resolves to
   `missile_launch_2s1.wav` (8-bit PCM, valid header). The next authored X1C
   records are at 2.667 s, and a slow-frame record is written only after a
   frame returns. The logs therefore cannot say whether the stall is in that
   command, in the missile's animation or render, or elsewhere in the frames
   that follow. No fix is claimed.
   Next-run breadcrumbs: `A4 M01 cinematic command begin/end` (first 160 `X1*`
   commands, `port/patches/scripts-a36-m01-intro-command-breadcrumbs.patch`)
   and `A4 M01 intro phase: frame=N phase=simulation-begin|render-begin|audio-begin|audio-end`
   (first 120 M01 frames, with one log sync per frame). A trailing `begin`
   with no `end` names the command. Otherwise the last phase line names the
   stalled frame stage.
2. Finale preparation (static audit of `X1Z_Finale.txt`, retail Vita3K copy,
   read-only). The generic `Prepare_Original_Level_Loading_Resources` path
   (`Warm_Level_Cinematic_Preset_Models`) now covers the finale:
   - All 8 `Create_Real_Object` presets (`GDI_Transport_Helicopter_Flyover`,
     `Civ_Female_v0a`, `Civ_Male_v1a/v2a`, `GDI_Prisoner_v0a/v1a/v2a`,
     `GDI_MiniGunner_3Boss`) are soldier (factory `0x4010f`) or vehicle
     (`0x40129`) definitions, so they are warmed with their weapon models
     (`v_gdi_trnspt`, `c_ag_civ4`, `c_ag_civ1_male`, `c_ag_civ2_male`,
     `c_ag_gdi_pr/pr1/pr2`, `c_ag_havoc`).
   - All 18 distinct `Play_Animation` names parse (host re-implementation of
     `Parse_Cinematic_Play_Animation_Name`) and map to existing files
     (`X1Z_CAMERA`, `X1Z_Traject_01..04`, `x1z_trnspt`, ten `H_A_X1Z_*`, one
     `H_B_X1Z_CivF01`, `v_gdi_trnspt`). `Get_HAnim` -> `Load_3D_Assets` also
     registers the HLOD prototypes in `X1Z_CAMERA.w3d` and
     `X1Z_Traject_01..04.w3d`, so those `Create_Object` models are prepared
     as a side effect.
   - Remaining `Create_Object` model `o_crate_sm` (slot 20, ROOTTRANSFORM host,
     4 KB in `always.dat`, used only by the finale) is now in the M01 warm list.
   Still unprepared: finale sounds (`Play_audio` presets, two unlocated, and
   `01_A`). Preparation stops at the 24 MB vitaGL free-memory floor, which skips
   the animation pass; check `A4 cinematic animation preparation: archive=M01.mix`
   for `memory_floor=0` and `loaded=` equal to `named=` on hardware.
3. Two finale `Play_audio` presets (`M00NSMG_KILL0053I1GBMG_SND`,
   `M03DSGN_DSGN0039RIGBMG_SND`) are unlocated (cosmetic). Eleven oversized
   M01 WAV RIFF headers also still need decoder validation.
4. Ordering of the two success routes, and teardown while the X1Z cinematic is
   still alive (the 20 s timer fires before frame 618), need a runtime trace.
5. Score screen, `campaign.ini` continuation to M02, and saves taken
   mid-cinematic remain unverified. Duplicate preset names (`NOD_Apache`,
   `Nod_Cargo_Plane`) resolve to the first definition, as in the original.
6. The SAM-path end check waits 60 s after the SAM dies if the prisoners were
   freed first (authored). Testers should not mistake that for a hang.

## Physical test route

Use the candidate built from this commit with the full-port (campaign) profile.
1. Start New Campaign (or M01 direct entry). Confirm that the X1C intro
   reaches control without freezing. Capture the log breadcrumbs
   `A4 M01 retained preparation` and `A4 slow campaign cinematic command`.
2. Follow the beach -> GDI base -> Comm Center route. Destroy the Comm Center
   SAM site first; it is the fastest deterministic order.
3. Enter the Comm Center and poke the PCT (Triangle = `INPUT_FUNCTION_ACTION`).
   Wait for EVA "data acquisition complete" (the unlock objective clears).
4. Poke the detention pen gate (Triangle). The gate opens and the prisoners
   objective completes. Expected: within about 1 s the finale fades in
   (`X1Z_Finale`), and mission success fires at about 20 s.
5. Alternate order: free the prisoners before killing the SAM. After the SAM
   dies, expect a deliberate wait of about 60 s before the finale.
6. Save/load check: quicksave near the church and the tailgun commander
   before step 2, reload, and confirm no audio/AI anomaly.
7. Confirm the score screen appears, then continuation to M02 loads. Collect
   `ux0:data/renegade/user/logs/*` and any psp2dmp.

## Full audit (2026-10-07)

Evidence class: static source, retail-metadata (Vita3K retail copy, read-only)
and `arm-vita-eabi-g++ -fsyntax-only` of the patched `Mission01.cpp` (rc 0). No
build, no Vita3K, no hardware. Receipts are in the ignored
`build/m01-full-audit/`. Line numbers below are `staging/scripts/Mission01.cpp`
after this change unless they say otherwise.

| Check | Result |
| --- | --- |
| Level/preset script bindings (`audit_mission_content_bindings`) | 573/573 registered; 0 unknown; 0 bindings with fewer values than the descriptor (538 "excess" are a single `0`/empty value on a 0-parameter script) |
| Literal `Attach_Script` calls in Mission01 | 95; 86 literal, all registered with equal counts; 9 use `flyovers[random]`, all indices in bounds (`Get_Random_Int(0,N)` is `[0,N)`) |
| Cinematic `Attach_Script` (all M01-referenced `.txt`) | 33 distinct names, all registered; extra `FUSELAGE` value only on 0-parameter scripts |
| `Start_Timer` ids | every id is handled by the owning script's `Timer_Expired` |
| `Send_Custom_Event` receivers | 6 sends with no receiver anywhere (`M00_CUSTOM_SAM_SITE_IGNORE` to the HON SAM, `M01_GDI_BASE_POWS_OVER_JDG`, `M01_HON_CUE_WARROOM_LEVEL_ACTORS_JDG`, `M01_MODIFY_YOUR_ACTION_07/10_JDG`, `M01_YOUR_OPERATOR_IS_DEAD_JDG`); original no-ops, none on the primary chain |
| Cinematic `Send_Custom` | one: `X1Z_Finale.txt` frame 618 -> 100376 type 0 param 0 -> `Mission_Complete(true)` (:440) |
| Hard-coded `Find_Object` ids absent from level data | 18 ids (34 sites). Every site reaches only NULL-safe `Commands` (`SCRIPT_PTR_CHECK`), e.g. `Get_Position(NULL)` returns the origin (:8223, :8271 evac spots). Retail-identical |
| Missing cinematic `.txt` | `X01_ConYardDrop.txt` (:18058, known); `XG_M01_Detention_EvacAnim.txt` and `XG_M01_HumveeDrop.txt` only in commented-out lines |
| Literal presets/sounds/anims/models (151 presets, 89 anims, 4 models) plus string arrays | unresolved in every retail archive: `M01_Nod_HupHup` (:5503, `Create_3D_Sound_At_Bone` returns 0), `H_A_442A` (:3820) and `H_A_V11A` (:3916, :4095) looping `Action_Play_Animation` (NULL anim handled in `AnimChannelClass::Set_Animation`), `01-I048E` in the Comm Center ambient table (`Create_Sound` returns 0). All retail-identical, cosmetic |
| Objective chain | unchanged from the chain above; both `Mission_Complete(true)` routes (:440, :1626) intact; `endMission_conv` route (:2525) is unreachable (never assigned) |
| Port patches touching M01 | Duncan beacon handoff (adds a 3.5 s fallback that calls the same original beacon/conversation code once; `gaveIonBeacon` guards a double grant), save-variable IDs, cinematic original dispatch (budget yield removed; `Parse_Commands` matches upstream), command timing and the intro breadcrumbs (log only). No defect found |

### Defects fixed

1. **Save/load: unregistered constant tables (crash risk).** Both of these are
   filled only in `Created()`. A loaded script never re-runs `Created()`, so
   after any M01 load they hold indeterminate heap data:
   - `M01_GDI_Base_Artillery_Controller_JDG::locs[35]` (102294): the next
     `M01_PICK_A_NEW_LOCATION_JDG` places the bomb sound and then
     `Create_Explosion("Ground Explosions Twiddler", ...)` at a garbage
     position.
   - `M01_PrisonPen_Civilian_JDG::wanderSpot[10]` (detention-pen prisoners
     101929-101931, primary objective actors): `Timer_Expired` issues
     `Action_Goto` to a garbage position.
   Fix: `port/patches/scripts-a36-m01-load-position-tables.patch` moves each
   table into an `Init_*` helper that `Created()` calls. The helper is also
   called right before the table is indexed. The values are the same
   constants, so first-load behavior is unchanged.
2. **Indeterminate controller IDs.** `M01_Mission_Controller_JDG::Created`
   left 31 conversation, sound and object IDs unset. Several are compared in
   `Action_Complete`/`Custom` before they are assigned, and seven are never
   assigned (`endMission_conv` gates a `Mission_Complete(true)` branch). A
   stale value that equals a live conversation ID (IDs restart at 1000 each
   level) would take the wrong branch. Fix:
   `port/patches/scripts-a36-m01-controller-id-init.patch` sets them to 0,
   which no conversation (>= 1000) or sound (>= 1000000000) uses. Saves still
   restore them, because all of them are registered.

Both patches are registered after the intro-breadcrumb patch in
`tools/stage_sources.sh`, anchored to the previous final `Mission01.cpp`
(`3e873be0...0dba1`). No earlier anchor moved. Staging was regenerated at
fuzz 0: 527 ordered patches, inventory `982ace83...ab7b`. Only `Mission01.cpp`
changed (new SHA-256 `21e55a66...faea`).

### Deferred (not fixed)

- `Has_Key` (`staging/combat/scriptcommands.cpp:2406`) dereferences `object`
  without a NULL check. M01 calls `Has_Key(STAR, n)` at :1095-1097 (a card
  carrier dies) and :5974 (`M01_Comm_Base_Commander_JDG::Killed` with
  `killer == STAR`, which is also true when both are NULL). `STAR` is NULL
  once a dead player's corpse is deleted (`soldier.cpp:2630-2637`). This is
  a retail-identical latent crash. A one-line `SCRIPT_PTR_CHECK_RET(object,
  false)`, matching `Grant_Key`, is the suggested fix. It was left out of this
  M01-scoped change because it touches the shared combat command table.
- `Create_3D_Sound_At_Bone`/`Create_3D_WAV_Sound_At_Bone` do not NULL-check
  `obj` or `Peek_Model()`. Every M01 caller passes a live object (the
  `Test_Cinematic` `Play_Audio` path checks the slot object first). The
  attached sound holds a reference to the model (`REF_PTR_SET`), so the
  X1C missile sound cannot outlive its model. No intro-freeze cause was
  found on this path.
- `M01_TurretBeach_Engineer_JDG::last_health` and
  `M01_MediumTank_ReminderZone_JDG::reminderConv` are still unregistered
  (cosmetic AI/reminder state).
- Runtime evidence is still needed for everything listed under the residual
  risks above. After a mid-mission load, run the save/load test-route step
  near the GDI base artillery and the detention pen.

## Soft-lock hunt (2026-10-07)

Evidence class: static source review, retail metadata (Vita3K retail copy, read-only:
`m01.ldd` conversation key flags, `always.dat` EVA wave headers, the existing
`s4-all-map-bindings/m01-bindings.json`), deterministic staging (rc 0, fuzz 0,
545 ordered patches) and `arm-vita-eabi-g++ -fsyntax-only` of the patched
`Mission01.cpp` (rc 0, no new warnings). No build, no Vita3K, no hardware. Line
numbers are `staging/scripts/Mission01.cpp` after this change.

Success needs only `prisoners_are_freed && !commcenter_sam_objective_active`
(:1610). No objective status, counter or secondary gates it.

### Fixed

1. **PCT unlock lost after save/load (or a stuck EVA line). Reachable, high.**
   The PCT poke is one-shot (`poked`, :11620). The unlock is driven only by
   five chained `CUSTOM_EVENT_SOUND_ENDED` events (:431-459). Those lines are
   IMA ADPCM `00-n000e/002e/026e/028e/030e.wav` in `always.dat`, about 8.2 s
   in total. Dynamic sounds are not saved (`SoundSceneClass::Save_Dynamic`
   writes nothing), and `Update_Play_Position` never ends a sound whose
   `m_Length` is 0. So a save taken during the chain and then loaded, or a line
   that fails to decode, leaves `player_has_unlocked_pen` false for good. The
   only way out is to destroy the Comm Center, which the game never suggests.
   This is retail-identical, but it is a real soft-lock.
   Fix: `port/patches/scripts-a38-m01-pct-unlock-watchdog.patch`. The poke also
   arms a 30 s controller custom (:1373; custom timers are saved). When it
   fires (:1391) with the pen still locked, it zeroes the five line IDs so a
   late line cannot repeat the unlock, then runs the exact
   line-5 action (`M01_CLEAR_UNLOCK_GATE_OBJECTIVE_JDG` and
   `player_has_unlocked_pen = true`). On the normal path the chain finishes
   first and the watchdog does nothing. Log: `A4 M01 PCT unlock watchdog`.
2. **"Open the gate" objective never added. Reachable, medium (guidance, not a
   hard blocker).** `M01_Remove_Unlock_Gate_Objective` is **not key** in
   `m01.ldd`. The key conversations that can be playing at that moment include
   `Kane_and_Havoc`, `Kane_and_Number02_01` (both in the Comm Center where the
   PCT is), `Add_Unlock_Gate_Objective` and `Radar_Scrambled`. If one of them
   is playing, `ActiveConversationClass::Start_Conversation` stops the new
   conversation with INTERRUPTED before `Monitor_Conversation` runs. M01's
   `Action_Complete` is also limited to `ACTION_COMPLETE_CONVERSATION_ENDED`.
   As a result `M01_OPEN_THE_GATE_JDG`, its radar blip and its POG are never
   added. A typical trigger is killing the SAM first, then poking the PCT during
   the Kane hologram talk. The gate still works, but no primary objective points
   at it. Fix: `port/patches/scripts-a38-m01-open-gate-objective-fallback.patch`.
   The original objective block moves into `A38_Add_Open_Gate_Objective` (:276),
   which adds it at most once and records `open_gate_objective_added` (new
   save ID 90). Both start sites (:853, :1526) arm a 30 s fallback (:1381). The
   fallback adds the objective only if the callback has not and the gate is
   still closed. The conversation has 2 remarks, so on the normal path the
   callback adds the objective first. Log: `A4 M01 open-gate objective fallback`.

Both patches are registered after `scripts-a36-m01-controller-id-init.patch`.
The existing `3e873be0…dba1` anchor is unchanged. Staging was regenerated and
only `Mission01.cpp` (SHA-256 `c05156b1…fff5`) and `PATCH_INVENTORY.json`
changed. Saves made before this change carry no watchdog or fallback timer, so
an old save already stuck in the EVA chain stays stuck.

### Checked, not reachable or retail-identical (no change)

- `endMission_conv` (:2588 branch) is never assigned. With the controller-ID
  init it stays 0, so the branch is dead and `Mission_Complete(true)` comes only from
  :468 (X1Z frame 618) or :1695 (`END_MISSION_PASS`).
- SAM-pass 60 s branch (:1548): the pen gate accepts a poke only after
  `samDead` (:15774), which is set 5 s after the SAM's `Killed` (:15791). The
  synchronous SAM pass therefore always runs before the prisoners can be freed,
  and the 60 s delay is unreachable. This corrects residual risk 6 and test
  route step 5 above: the prisoners cannot be freed before the SAM dies.
- Gate poke re-announcing the SAM objective after the SAM is dead
  (`Find_Object(M01_COMMCENTER_SAM_JDG)` at the gate): `PhysicalGameObj::
  Completely_Damaged` sets the SAM delete-pending, and the 5 s `samDead` delay
  covers it. Not reachable.
- Completion before activation: the SAM dying before its objective
  (`commcenter_sam_destroyed`), and the Comm Center dying before or during the
  PCT chain, are both latched by the original code. The SAM `Killed` receivers
  (controller 100376, pen gate 101117) are persisted level objects.
- Counters (prisoners, HON, church, barn, turrets): none gates success.
  Undercounts only affect secondaries. They were not exhaustively traced in
  this timebox.
- Lost actors: no NPC, vehicle or item is on the primary chain. The detention
  prisoners can die without blocking the gate, and the finale destroys any
  survivors (:1610 onward).
- Save/load: delayed customs (`samDead` 5 s, finale 20 s, the new 30 s timers)
  are saved by `ScriptableGameObj` `CHUNKID_CUSTOM_TIMER`, and conversation
  monitors are relinked. A save made mid-finale still reaches
  `Mission_Complete` through the saved 20 s timer.
- Comm Center destroyed during the PCT chain: `CLEAR_UNLOCK_GATE` runs twice
  (duplicate SAM announcement or objective), as in retail and cosmetic. The
  watchdog adds no third run.
- Still deferred: `Has_Key(NULL)` (see Full audit).

Physical check: poke the PCT, quicksave within about 5 s, load, and wait. The
unlock should arrive about 30 s after the poke, with the watchdog log line.
Then kill the SAM first and poke the PCT during the Kane talk. The "Open the
gate" objective should appear within 30 s.

## Follow-up fixes (2026-10-07)

Evidence class: static source review, retail metadata (Vita3K retail copy,
read-only: `m01.ldd` conversation records, `M01.mix` `x1d_gtower_flaredrop.txt`),
deterministic staging (`bash tools/stage_sources.sh` rc 0, zero fuzz, 572 ordered
patches, inventory `bb6441b9…21d5`), `tools/audit_script_save_state_gaps.py`
and `arm-vita-eabi-g++ -fsyntax-only` of the patched `Mission01.cpp` (rc 0, no
diagnostics on changed lines). No build, no Vita3K, no hardware. Line numbers
are `staging/scripts/Mission01.cpp` after this change (SHA-256 `c492bcb4…f11a`).

Patch: `port/patches/scripts-a38-m01-followup-save-and-turrets-fallback.patch`.
It is registered after `scripts-a38-m01-open-gate-objective-fallback.patch` and
anchored to that patch's output (`c05156b1…fff5`). No earlier anchor moved.

### Fixed

1. **Unsaved members that are read after a load.** These were the last two
   M01 save gaps. `audit_script_save_state_gaps` now reports `gap_vars=0` for
   Mission01.
   - `M01_TurretBeach_Engineer_JDG::last_health` (now ID 6, :15965).
     `Damaged` restores it with `Set_Health` whenever the gunboat hits the
     engineer. After a load it held indeterminate memory, so the next gunboat
     hit set his health to a garbage float.
   - `M01_MediumTank_ReminderZone_JDG::reminderConv` (now ID 5, :19420; also
     set to 0 in `Created`, :19428). `Action_Complete` re-arms the 30 s
     reminder timer only when the ending conversation matches this ID.
     Conversation monitors are relinked on load, so after a load during a
     reminder the comparison failed and the second "get in the tank" reminder
     never came. Cosmetic, but it changed behaviour after a load.
2. **LOW gate: turrets objective (`CONVERSATION_GATED_OBJECTIVES.md`,
   `M01_Mission_Controller_JDG` turrets_conv).** `M01_Add_Turrets_Objective` is
   non-key and has 2 remarks in `m01.ldd`. It starts on the first barn
   approach (:1974 -> :2026). If a key conversation is active at that moment,
   `ActiveConversationClass::Start_Conversation` interrupts it before
   `Monitor_Conversation` runs, so `M01_ADD_TURRETS_OBJECTIVE_JDG` never fires.
   That loses:
   - secondary objective 109, its POG and the two turret radar blips;
   - `M01_Locke_Sending_C4_Conversation`;
   - the `X1D_GTower_FlareDrop.txt` supply drop (:2089). In retail `M01.mix`
     that drop is a `SignalFlare_Gold_Phys3` plus two `POW_MineRemote_Player`
     crates.

   None of these gates success. The turrets can still be destroyed and the
   turret pass custom still runs.
   Fix, using the same pattern as the open-gate fallback:
   - The announce arms a 30 s controller custom
     `M01_A38_TURRETS_OBJECTIVE_FALLBACK_JDG` (438003, :2037). Custom timers
     are saved.
   - The fallback (:2041) resends `M01_ADD_TURRETS_OBJECTIVE_JDG` only if it
     has not run yet. It logs `A4 M01 turrets objective fallback`.
   - The ADD case (:2051) is latched by `turrets_objective_added` (save ID 91,
     :275). The objective, the blips, the C4 line and the supply drop
     therefore happen exactly once, whether the callback or the fallback
     comes first.

   On the normal path the 2-remark conversation ends well before 30 s, and
   the fallback does nothing.

### Idempotency review: PCT watchdog, open-gate fallback, Comm Center destroyed (no change)

Three writers set `player_has_unlocked_pen` and send
`M01_CLEAR_UNLOCK_GATE_OBJECTIVE_JDG` (:1519):

| Writer | Location | Guard |
| --- | --- | --- |
| EVA line 5 `SOUND_ENDED` | :460 | none (retail) |
| Comm Center destroyed | :606 | `player_has_unlocked_pen == false` |
| PCT watchdog | :1396 | `player_has_unlocked_pen == false` |

- **Watchdog vs. Comm Center destroyed.** Both check the flag and set it in
  the same synchronous handler, so at most one of them unlocks. The watchdog
  cannot double-fire with the destroyed path in either order.
- **Watchdog vs. line 5.** If the watchdog fires first, it zeroes the five
  line IDs. Sound IDs are >= 1000000000, so a late `SOUND_ENDED` can never
  match a zeroed ID. If line 5 ends first, the flag is already set and the
  watchdog does nothing.
- **Comm Center destroyed vs. line 5 (retail duplicate, kept).** If the Comm
  Center dies during the ~8.2 s EVA chain, line 5 still sends a second CLEAR.
  The effects are:
  - duplicate `Remove_Unlock_Gate_Objective` or `Add_Comm_SAM_Objective`
    speech;
  - a second `M01_PASS_UNLOCK_GATE_OBJECTIVE_JDG`;
  - a duplicate SAM `Add_Objective`, which `ObjectiveManager::Add_Objective`
    ignores (`staging/combat/objectives.cpp:491`).

  `commcenter_sam_objective_active` cannot be re-armed after the SAM pass,
  because CLEAR takes the SAM-destroyed branch once `commcenter_sam_destroyed`
  is set. This was left unguarded on purpose. `M01_ADD_UNLOCK_GATE_OBJECTIVE_JDG`
  arrives 10 s after the prisoner announcement (:1603). If it lands between
  the two CLEARs, the second CLEAR is what marks that objective accomplished.
- **Open-gate fallback.** It can be armed up to three times: the SAM-destroyed
  path (:840), CLEAR, and the duplicate CLEAR. Each arm, and the conversation
  callback, goes through `A38_Add_Open_Gate_Objective` (:280), which is
  latched by `open_gate_objective_added` (ID 90). Each fallback also skips
  when `gate_objective_done` is set. The objective is added at most once.
- Residual completion-before-activation cases, retail-identical and not
  blocking:
  - "Unlock the gate" is added after an early unlock and stays pending.
  - The conversation callback can add "Open the gate" after the gate was
    already poked.

  Both are left to the ObjectiveManager early-status memory being added in
  `objectives.cpp`.

### Deferred

- Saves made before this change lack IDs 5, 6 and 91. Those members stay
  indeterminate on such saves, and no turrets fallback timer exists in them.
- The tank reminder conversations are non-key and monitored. A key
  conversation can still pre-empt one, which ends the reminder chain. This is
  cosmetic.
- `CONVERSATION_GATED_OBJECTIVES.md` still lists the turrets gate as LOW until
  the audit is re-run against this staging.
- Physical check: on the first barn approach, the turrets objective, the Locke
  C4 line and the flare/C4 supply drop should appear once (no second drop).
  The fallback log line should be absent on the normal path. After a
  save/load near the turret beach, gunboat hits on the engineer should not
  change his health oddly.
