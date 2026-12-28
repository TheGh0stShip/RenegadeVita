# Dev459 · Profile recovery and campaign progress

December 28, 2026 · Internal alpha · [Beta checklist](campaign/BETA_READINESS.md) · [Eight-hour report](DEVELOPMENT_2026-12-28_0708.md)

## What players could lose

If a configuration write stops between renaming the previous file and
installing the new one, a later launch has to recover the previous file.
The old readers ignored a failed recovery. An absent primary file then
looked like a new profile. That allowed a later write to replace progress
with defaults. The host reproduced the failure before the change.

The [shared reader](../port/filesystem/renegade_profile_file.h) now checks
the primary and its `.previous` backup. Only two confirmed missing files
allow a new profile. If the primary is missing and the backup is a regular
file, the reader tries to restore it. On failure, it blocks writes to the
affected store. This applies to mission ranks, movie unlocks and settings.

With both files present, the reader leaves the backup in place until
the primary parses and closes successfully. A damaged primary requires
intervention. In the host test, a truncated rank file beside a valid backup
returned error 22. Both files survived. After the tester moved the damaged
copy aside, a new process recovered all three ranks byte for byte.

The original score screen awards one to five stars. The
[replay list](../port/patches/commando-a45-valid-mission-stars.patch)
now ignores out-of-range values before drawing icons or checking unlocks.
The next legitimate result can replace a bad stored value. A lower score
still preserves a legitimate higher rank. Failed rank writes appear in
the log. The player still needs a visible warning.

## Campaign checks on the host

One test started with only the backup of a two-rank profile. A separate
M02 dam save provided the starting world. The restored M13 and M01 ranks
were 4 and 2. The run earned M02 rank 3, entered M03 and reloaded for
120 frames in a fresh process. The truncation test used this three-rank
profile. That combined setup cannot establish continuous progress.

In three more private profiles, the [starting slot experiment](DEV458_SAVE_IDENTITY.md)
again credited M02 with rank 3 at 50 ms. The slot was either unchanged,
removed or replaced with M07 after loading. Each run reached M03 goal 1.
All started from the same saved game without pilot assistance.

### New profiles

Each run began at M13 with zero ranks and allowed up to ten retries per
mission. All four earned M13 rank 4. None completed M02.

| Simulation interval in ms | M01 retries | M01 rank | M02 retries | Last M02 attempt |
| --- | ---: | ---: | ---: | --- |
| 16 | 3 | 2 | 5 | Blocked at 24 of 46 |
| 33 | 1 | 2 | 10 | Player died at 15 of 46 |
| 50 | 1 | 2 | 0 | Blocked at 24 of 46 |
| 35, 33, 37, 36 | 8 | 3 | 0 | Blocked at 24 of 46 |

Each of the three blocked attempts logged objective 203 as pending,
five timeouts and no completion event. Sampled time on that goal
spanned 170.48, 203.41 and 162.73 simulated seconds respectively.
The next comparison should capture the state immediately before the
original callback on these fresh starts and on a successful saved start.

### When the pilot sees an event

The development pilot could spend several seconds following a recovery
path after the original mission had completed an objective. It now drops
that path when the live objective satisfies the goal. The ordinary goal
check still decides whether to advance. No mission script or route changed.

Starting from the same dam save, goal 5 of 27 corresponds to goal 24 on
the full route. Times below are simulated seconds from that run.

| Interval | Objective 203 completed | Dev458 recognised it | Dev459 recognised it |
| --- | ---: | ---: | ---: |
| 16 ms | 86.96 | 95.64 | 86.96 |
| 33 ms | Pending | Five timeouts | Five timeouts |
| 50 ms | 114.95 | 121.30 | 114.95 |

Separate passive traces recorded the original event, its delivery,
the status change and the key grant in order at 16 and 50 ms. None
appeared at 33 ms. A second trace checked entry into the original
script. At 33 ms it ran four times with its completion flag clear and never
entered the completion branch. The script was receiving callbacks in
that replay. At 50 ms an extra callback after completion did not repeat
the award. This isolates the saved replay only. The fresh runs did not
record the internal flag.

At both successful intervals, the checkpoint comparison
preserved the player and all 18 objectives apart from the expected status
change to 203. Key 6 was added. Both saves reloaded for 120 frames.
Continuing past that point, the 16 ms attempt ended in player death
at goal 9 and the 50 ms attempt reached M03. The shorter delay fixes
the pilot’s reaction to completed events. It cannot explain a pending
objective or establish that a player would get stuck.

### Nine replays with earlier ranks

A separate check used the three [dev457 goal 23 saves](DEV457_RESTART.md)
with M13 rank 4 and M01 rank 3. Each save was played at all three
intervals. Every replay entered the original script with its completion
flag clear. Eight never reached the branch that sends event 203.
This rules out a missing callback or an already set flag as a sufficient
explanation for those eight replays. It does not identify the reason
for the three fresh stalls.

Only the save created at 33 ms and played at 16 ms reached event 203.
The pilot later counted waypoint 405116 after its target disappeared.
The independent checkpoint verifier rejected that arrival. A new replay
stopped immediately after the key grant at 148.77 simulated seconds.
The strict comparison confirmed the objective and key changes, both
previous ranks and 120 frames in a fresh process. The waypoint remains
unverified. Compare the original zone entry and removal events before
crediting that step.

### Assisted regression run

The 33 ms host run completed all 12 missions with 11 state transfers,
12 rank records, zero retries, zero teleports and no skipped pilot goals.
It restored 47,997 health and armour points, used other pilot assistance
and skipped the finale movie. It returned to the main menu. The verifier
accepted the assisted run and rejected the same log as unassisted.
See [Claude’s integration review](campaign/CLAUDE_INTEGRATION_REVIEW.md).

## PlayStation TV

The dedicated PSTV started with one rank, M13 at 3. Both original
saves, three configuration files and the dev458 executable were backed
up. A verified copy of the [late M02 save](campaign/M02_READINESS.md)
went into the empty slot 02. Two reads confirmed row 0 and slot 02
before the player loaded it. The first frame had 23 objectives.

While the game was paused in EVA at frame 120, the tester read the
private copy back, verified its hash and removed that copy. The original
rank file was still intact. After resume, the mission succeeded at frame
311. The original score screen wrote M02 rank 2. A readback before leaving
the score screen contained both M13 at 3 and M02 at 2.

The next movie played without a skip request. It finished after 108,718 ms
with 1,631 frames decoded, 1,626 uploaded and five dropped. The same
process loaded M03, restored two rank entries, wrote an autosave and
returned control on frame zero. The game exited to the main menu.
The dialog log had hit its sampling limit, so the test checked activation
and exit of the same menu instance. The first Quit ended cleanly.

A new process opened the same title and read two ranks without error.
The file still matched the copy read at the score screen, including
M13 at 3 and M02 at 2. The second process opened the Quit dialog and
exited cleanly. Only the rank file, movie unlocks and autosave had
changed during the test. One post-Quit device status check timed out.
The agent rechecked paired identity, idle state and profile hashes
before restoration. After restoration, both saves and all three
configurations matched the original backups. The title was idle and
dev459 remained installed. This case began near the end of M02.

## Verification and limits

The focused run passed 351 tests including sanitizer checks. The pure
Python run passed 1,428 tests across 190 modules. There is overlap.
The build reused the dev318 integrated host log. Current build groups
passed 590, 5, 32, 1 and 1 tests. All 835 registered patches staged
without fuzz. All 711 build steps and 18 checksums passed.

The player package contains seven files. The development checkpoint
and tutorial demo were disabled. The ARM executable matched the
Vita3K installation. The emulator stayed closed.

| Artifact | SHA-256 |
| --- | --- |
| Host runtime | `0c6d4722bbcf53b7207d98c5334fb6666c6369dc966cb45d134bc873bb5352ab` |
| ELF | `30492865877bb550de202932d20466230401852ce74770c3710276f872642fc7` |
| SELF | `0487d39d58d750cd6dce17f66067ca1224bf420039aafd672818c31e1a3fb17b` |
| VPK | `72d80d379120fbd7eb8934b59b339fc6fa724ea1894495f273da0019c074ec08` |

[Build state](BUILD_STATE.json) records the evidence hashes. No handheld
was tested on dev459. Physical storage failures, the three M03 inventory
differences, visual and audio quality, and an ordinary campaign through
the ending remain open. Public downloads are unchanged.
