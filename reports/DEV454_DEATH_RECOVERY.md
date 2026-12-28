# Dev454 campaign recovery · December 28, 2026

Dev454 is an internal alpha. The [Claude integration review](campaign/CLAUDE_INTEGRATION_REVIEW.md)
tracks the imported work. The [beta checklist](campaign/BETA_READINESS.md)
still requires a fresh campaign through the finale and recovery on the
same player build. Public downloads are unchanged.

## How the save check works

[Dev453](DEV453_RECOVERY.md) protects the interval between death and
the original popup. Its input handler also sampled eligibility just
before the request. That sample could not establish which branch the
actual save function took. In dev454 the [rejection record](../port/patches/commando-a45-quicksave-refusal.patch)
comes from the return path in the original `CombatGameModeClass::Quick_Save`.
The input handler records the request once. The engine retains the same
decision, pending autosave and rotation policy.

The [Vita runtime](../port/platform/vita/a31_vita_runtime.cpp)
records the first dead or destroyed player after active campaign
simulation and requests an asynchronous log flush. The observer resets
on a new world, including a restart. It leaves the original end event
and WWUI in control. The notice and popup have priority when normal
logging is capped. A missing request or refusal cannot prove either
outcome.

The [campaign log reader](../tools/extract_campaign_log_signatures.py)
separates each load and identifies the active dialog. ID 196 means
player death and 197 means mission failure. Older records with no ID
and unknown IDs stay unidentified.

## Dedicated PlayStation TV

[Dev466](DEV466_QUICKSAVE_FEEDBACK.md) adds a player message to this
refusal. The dev454 result below established that the game rejected
the request and preserved the files.

The first launch loaded the [native M03 slot](DEV452_SAVE_VALIDATION.md)
with player 1500000282 at 100 health, control and three objectives.
Health was 10 at frame 480. The new notice recorded death at frame
537. The player was at zero health on frame 600. Combat reported
the death at frame 712 and WWUI opened dialog 196, 175 frames after
the first notice. Circle returned to menu 128 and Quit ended cleanly.

The preceding log read ended mid-line. The first driver skipped the
input because it lacked a complete preceding sample. There was no
quicksave request, refusal or save write. Both original saves, all
three configuration files and the installed executable matched after
cleanup. The title was idle.

The new byte check accepts a previously incomplete ordinary line only
when the next sample preserves the exact prefix and the entire death
record begins in the new bytes. A marker that has already started is
stale. Replaying the PSTV log accepted all 368 split positions in
the preceding line, including its boundaries. It rejected all 82
interior marker splits in each direction. Timing, player, process
and menu checks are separate requirements.

### Verified refusal in a fresh launch

The same PSTV loaded the same native file in another process.
The test checked the previous log, process identity, mission and
player before allowing a single input. The player had 100 health
on frames 0 and 120.

| Session line | Observation |
| --- | --- |
| 1548 | The player entered the death state at frame 156. |
| 1554 | The input handler recorded one quicksave request. |
| 1555 | The original save function rejected it with the player present, dead and not yet destroyed. |
| 1575 | Frame 240 showed the later destroyed state at zero health. |
| 1602 | Combat reported the star killed at frame 314. |
| 1604 | The active WWUI dialog was 196. |

The test sent Select + Square for 125 ms and verified the release.
All 30 captured byte ranges matched the final session. The reader
found one fresh notice, between bytes 237,499 and 238,653. Both
samples ended on line boundaries in this session. Split reads were
tested separately on the host.
The save directory saw no writes and the rotation preference
stayed unchanged. Circle returned to the main menu and Quit ended
cleanly. The two original saves, three configuration files and
dev454 executable matched after removing the temporary test slot.
The title was idle.

This verifies quicksave refusal during one M03 death on PSTV. The
[positive control](DEV453_RECOVERY.md) used a living player on
dev453. Neither session covers manual saving during death, mission
failure, handheld controls or visible menu quality.

## Campaign attempts with ordinary pilot input

The [pilot](../tools/campaign_pilot/README.md) ran on the host.
No run here used assistance. A route goal counts progress through
the pilot instructions. A mission objective belongs to the game.
Their numbers have different meanings.

### Checking the path after key 6

The [dev453 saves](DEV453_RECOVERY.md) permit a controlled comparison.
A private route on the earlier host suppressed optional pickup detours
between 405117 and 400192. Each of three saves ran at 16, 33 and 50 ms.
All nine runs ended in death before 400192. No route change was kept.

An older save with objective 203 pending needs a 27-goal continuation.
The initial control mistakenly used the 21-goal post-key route and was
excluded. With the correct route, the 16 ms control died at goal 9,
the 33 ms control stopped at goal 5 and the 50 ms control reached
400193. Its new checkpoint survived 1,100 frames in a fresh process.
The successful run reproduced the older arrival times. The new save
had different bytes.

### Uneven simulation steps on dev454

These patterns repeat rounded median frame times from 120-frame
summaries in four verified M02 PSTV logs. They are synthetic host
inputs. They cannot reproduce individual hardware frames.

| Source segment | Repeated steps in ms | From the dev453 dam save | Fresh start at M13 |
| --- | --- | --- | --- |
| Approach | 35, 33, 37, 36 | Stopped at goal 5 | Reached M02 after three M01 retries |
| Action | 37, 35, 34, 35, 33, 32, 32 | Stopped at goal 5 | Five unsuccessful M01 attempts |
| Objective pending | 38, 39 | Completed 203 at 79.46 s, died at goal 9 | Five unsuccessful M01 attempts |
| Objective complete | 21, 21, 21 | Stopped at goal 5 | Five unsuccessful M01 attempts |

All four fresh profiles earned M13 rank 4. On the first pattern the
[handoff check](../tools/check_m01_handoff.py) confirmed M01 rank 2,
both saved ranks, vitals, inventory and control on entry to M02.
The five attempts ended at goals 14, 14, 5, 28 and 17 of 46.

On attempt four, objective 203 became pending at 5,409.82 simulated
seconds. The pilot reported target 400270 absent. That cannot prove
the player passed through its trigger. After three timeouts on goal
24, the game completed 203 at 5,590.47 s. The pilot recorded key 6
at 5,598.26 s, reached 405116 and 405117 and died before 400192.
A repeat intended to capture a new save at goal 25 ended in M01.

Each pattern also ran against each of the three post-key saves.
All 12 attempts retained the two earlier ranks and died at goal 3
of 21 after reaching 405117. The trials leave the reason for this
difference between saves open.

### M02 win from the older checkpoint

Using the older pending save and a fixed 50 ms step, dev454 reached
203 at 114.95 s, 400192 at 191.06 s and 400193 at 494.10 s. It won
M02 at 600.78 s with 24 health. The [handoff check](../tools/check_m02_dam.py)
verified rank 3, restored inventory, control and the first M03 marker.
This was one process from the older dam save, with no death, retry
or intervening reload. The fresh profiles did not win M02.

M03 secondary 1002 remained pending. The pilot timed out five times
at goal 15 of 45 and stopped alive. Other host continuations have
[reached goal 20](campaign/M03_READINESS.md). M03 progression
and unassisted completion on a player build remain open.

### Comparing arrivals at 405117

The [host checker](../docs/DEVELOPMENT.md#comparing-m02-pilot-logs-at-405117)
compared 23 distinct logs. It used only observations from the
attempt that reached 405117. Each had 18 objective IDs.

| Starting point | Attempts reaching 405117 | Last recorded state of 209 | Arrivals at 400192 |
| --- | ---: | --- | ---: |
| Older save, objective 203 pending | 1 | Complete | 1 |
| Fresh profile, fourth M02 attempt | 1 | Complete | 0 |
| Three post-key files, four uneven patterns | 12 | Pending | 0 |
| Same three files, optional pickups suppressed on the earlier host | 9 | Pending | 0 |

The first two runs reported the same position at 405117,
`1033.3,881.6,34.2`, and the same 18 pairs of objective type and
status. The other 21 differed only on 209. Its completion is
insufficient to predict passage to 400192.

The [pilot](../port/developer/campaign_pilot.cpp) records each
objective ID and status pair only once, up to 64 pairs. A return
to a previously seen status can go unreported. Position is rounded
to one decimal place. Compare intervening player and world events
before assigning a cause. No gameplay or route change followed.

## Build and validation

The 831 staging patches applied without fuzz. The ARM build completed
711 steps with 1,637 script factories and 38 owner initializers. The
seven-file VPK excludes retail assets, development checkpoints, the
pilot and the demo. All 18 manifest entries verified. The Vita3K
installation matched the packaged executable. Vita3K was not launched.

The build reused the integrated host validation log from dev318.
Current build groups passed 584, 5, 32, 1 and 1 tests. There were
42 focused checks including sanitizer runs, 319 broader checks and
1,438 pure cases before the byte reader update. The final reader passed
16 failure and retry checks and 1,439 pure cases across 191 modules.
The subsequent approach comparison passed all 12 M02 tests and
1,442 pure cases. These groups overlap. The log tools changed after
packaging and do not ship in the VPK.

| Artifact | SHA-256 |
| --- | --- |
| ELF | `485dfadde74ba62bee253f20263f2f784dd5a808cd4193b0c8d84a0683beb447` |
| SELF | `f0bca3e7df562c6be467a5ebc6edf3b223cedfd11cb01891b9a839690cf99ca9` |
| VPK | `b915d81a4e6ee4309fe0eea4a7880d1ce676a8e22d46296f87539839fc3b3012` |

The [build record](BUILD_STATE.json) includes the host, log and receipt
digests. Saves and device logs stay private. The handheld, mission
failure dialog 197, extended play, visuals, audio and lifecycle still
need separate evidence.
