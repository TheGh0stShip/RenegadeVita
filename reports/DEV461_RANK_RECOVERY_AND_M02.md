# Dev461 · Rank recovery and the M02 campaign test

December 28, 2026 · Internal alpha for PS Vita and PlayStation TV

The original score screen can recover a valid rank file when access
returns after a failed startup read. On PSTV the player could decline
after a second failed write and continue to M03. That test began with a
late M02 save. Both unassisted host runs targeting M03 from New Game ended in M02 after ten retries, at goals 17 and 15. Keep the public downloads unchanged.

## What happens to an existing profile

[Dev460](DEV460_ZONE_AND_RANK_RETRY.md) handled a temporary write
failure after a successful load. If the **initial read** failed, the
store stayed locked. In dev461, choosing Yes makes the
[score screen](../port/patches/commando-a45-rank-save-warning.patch)
ask the [rank store](../port/filesystem/renegade_mission_ranks.h)
to reopen the configured file. The store commits the recovered record
only after parsing and closing it successfully. It retains the best
rank for the actual mission.

A missing primary can recover from a valid previous file. A malformed
primary still blocks the retry, even with a good backup. A failed
startup followed by two missing files cannot create a blank replacement.
An ordinary first launch with no profile can still start a new one.

The host checked the displayed stars in the original score controls.
Five cases covered a second refusal followed by No, Circle dismissal,
shutdown during the prompt, a successful write retry and a successful
reopen. Six warnings appeared across the five cases. The store tests
also exercised invalid and missing files under ASan and UBSan.

## Physical PSTV

The hardware specialist backed up the current executable, three
configuration files and two saves. The test used a temporary copy of
a late M02 save in vacant slot 02 and verified the menu row twice.
The test obstructed only the temporary rank file while the game was
paused, then repeated the obstruction for the retry.

| Action | Verified result |
| --- | --- |
| Finish M02 | The original mission reported success at frame 376 and awarded two stars. The first write failed with error 9. |
| Choose Yes | The second write also failed. Two distinct samples recorded dialog 209 with Yes focused. |
| Move to No and confirm | Sample 3 showed No in focus. Sample 4 returned to the score with Continue focused. The rank file matched the original after both failures and after No. |
| Press Continue separately | The transition movie ran for 108,726 ms. It uploaded 1,630 of 1,631 frames and dropped 1. |
| Enter M03 | The player had control at frame zero. The game wrote one autosave. |
| Exit and launch again | A new process loaded only M13 with three stars. The declined M02 rank remained absent. |

Two sessions ended cleanly. Only the autosave and movie unlocks had
changed. The agent restored those files, removed the temporary save
after checking its hash and verified all five original files. All
inputs were released. The device finished idle with dev461 installed.
The 765,634-byte autosave took 1,333,128 microseconds, including
1,205,103 to flush and close. Dev460 took 248,558 microseconds for
the same byte count. Repeat the timing before attributing the difference
to a change in the build.

The logs establish focus, transitions and file contents. Prompt
legibility, picture, sound, real storage pressure and a startup read
failure on hardware still need testing. No handheld was contacted.

## M02 from New Game

The [host runner](../tools/campaign_pilot/README.md) can save after
goal 23 and observe the same live pilot through goal 25. The save follows
the simulation step that consumed the input. The live attempt keeps its
clock and cannot restart after that save. A second process checks the
checkpoint for 120 frames. A successful reload cannot turn a failed
continuation into a pass.

All runs below started with an empty rank profile, completed M13 with
four stars and used no assistance. Each allowed up to ten retries per
mission. A and B are separate starts. The observer runs collected event
counts with a debugger. The last two runs targeted the first checkpoint
in M03 without any diagnostic stop in M02.

| Run | Step in ms | M01 retries | M01 stars | M02 retries | Last result |
| --- | ---: | ---: | ---: | ---: | --- |
| A | 16 | 10 | — | — | Player died in M01 at 1 |
| A | 33 | 7 | 3 | 6 | Planned stop in M02 at 25 |
| A | 50 | 4 | 2 | 6 | Blocked in M02 at 24 |
| B | 33 | 5 | 2 | 0 | Planned stop in M02 at 25 |
| B | 50 | 2 | 3 | 10 | Player died in M02 at 17 |
| Observer | 33 | 2 | 2 | 10 | Player died in M02 at 14 |
| Observer | 50 | 2 | 2 | 10 | Player died in M02 at 12 |
| Through M02 | 33 | 2 | 3 | 10 | Player died in M02 at 17 |
| Through M02 | 50 | 2 | 2 | 10 | Player died in M02 at 15 |

### Same checkpoint, different replay intervals

Three attempts reached the split. All three checkpoint files passed
their independent 120-frame reload. We then restarted each from the
same file and rank profile at 16, 33 and 50 ms. Each replay agreed
with its own live attempt. The table gives the number of callbacks
observed at each replay interval.

| Checkpoint | Objective 211 at save | 16 ms | 33 ms | 50 ms | Outcome in each replay |
| --- | --- | ---: | ---: | ---: | --- |
| A at 33 ms | Pending | 12 | 9 | 8 | One event sent, 203 completed |
| B at 33 ms | Pending | 11 | 15 | 10 | One event sent, 203 completed |
| A at 50 ms | Complete | 135 | 79 | 55 | Zero events sent, 203 pending |

Each save had 18 objective entries and the same player ID. Only 203
changed in the successful attempts. The saved key mask went from zero
to 64 and the resulting files passed another 120-frame reload. The
stalled attempt kept all objectives unchanged. A previous campaign
completed 203 with 211 already complete. Neither the step interval nor
211 alone explains these results.

Six longer continuations from the two successful checkpoints recorded
both original player entries at 405116 and 405117. All six ended in
player death at goal 5 of the 23-goal suffix. Passing 203 still leaves
a separate obstacle before M03.

The coordinator found two invalid traces the first verifier accepted.
It now checks the saved player, zone entry, action order, clock, mission
and terminal goal. It accepted a recorded 50 ms run and rejected five
altered copies, including a missing zone event and a changed mission.

## Save comparison in M03

The campaign save specialist grouped five distinct files by the time
and objective state they recorded. Rechecking all five at 33 ms before
the first simulated frame isolated one changed inventory value per
failure. Three files had identical expected data from the same moment.
Objectives 1000 and 1001 had been pending for 38.1 and 29.9 seconds.
The two objective rows, 228 object rows, 280 static rows and two
conversation rows agreed. Both sides counted 611 observers. The two earlier controls passed and survived 120 frames.

The local PC installation supplied no paired retail save for that
moment. Keep the strict check until the original PC behavior can be
compared. The three failures do not establish three independent causes.

## Claude integration and beta limits

All 891 indexed paths remain present. Of those, 813 match Claude’s
archive byte for byte, including 588 of 648 code and build files and
nine of 13 routes. All 13 routes are unchanged since dev460.

The assisted run completed 12 missions, restored 11 handoffs and
saved 12 ranks. It retried M07 three times, used one teleport,
restored 46,828 points and skipped the finale movie. It skipped no
route goals. The unassisted verifier rejected that run.

The primary lead owns integration. The coordinator independently
checks campaign evidence. One hardware specialist covers both
platforms with separate permissions and results. The former handheld
specialist now owns campaign save comparisons. The next tests compare
the original M02 event state across the three checkpoints, follow
ordinary play through M03 and obtain the stock PC comparison. The
[beta checklist](campaign/BETA_READINESS.md) still requires a complete
unassisted campaign, device checks and install and upgrade coverage.

## Build and evidence

The focused host suite passed 365 tests. The Python run passed 1,430
tests in 190 modules. The canonical build reused the dev318 integrated
host log and ran its current groups of 590, 5, 32, 1 and 1 checks.
All 837 patches staged. The ARM build completed 711 steps. The seven
package entries and 18 checksums passed inspection. Demo and developer
checkpoint options were off. The installed Vita3K executable matched
the package. Vita3K was left closed.

| Artifact | SHA-256 |
| --- | --- |
| Host | `dcdbbd653d77250994922fee42a6cab71e76d1f25dee9da312de7d3b4da4e1d6` |
| ARM ELF | `2c36ba9bf323a2b793aaf76aac5559a2ae408a93a5661f227e88e8968aa0a1b4` |
| SELF | `f2a7e81844d172d03d8d04861f7694f800381847fe00a29d62decc8ebc8bff99` |
| VPK | `c5e12836c55ebba42d047770582169082a98b158f0400f791cb2ba97444897e4` |
| PSTV receipt | `19e09578f06e96187193de036ef139a39d43efd693d79d0d0b7adbb07e20d7f2` |
| PSTV combined log | `bea7ab8080338bcd56d9ca56f43429657e161f9ceb58602aaade63caaa06452e` |

[Build state](BUILD_STATE.json) records the individual trials and file
hashes. Saves, retail data and device logs remain private.
