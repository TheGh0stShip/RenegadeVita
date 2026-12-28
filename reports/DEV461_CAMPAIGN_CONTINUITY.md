# Campaign saves and the M04 rescue · December 28, 2026

**Dev461 remains the internal alpha.** An unassisted host pilot reached
M04 from a new profile by continuing from selected saves. That took ten
linked stages, two host binaries and several attempts. Four new runs
from the beginning all stopped before M03. No player package or public
download changed.

## What the pilot now verifies

The [host runner](../tools/campaign_pilot/README.md) can take a second
save after the pilot continues from an earlier checkpoint in the same
process. Each save has its own comparison record. Separate processes
reload the two states without pilot input and run 120 frames apiece.
The checks include the player, keys, ranks, original save data and
the observed actions in the requested route. For a key pickup the
relevant save has to contain the requested key. A key the player
already held establishes possession only. A failed continuation still
fails the run even when the first save reloads.

An independent review caught a gap in matching the key number that
the log omits. The runner now reads it from the route. The final
checks passed on 13 pairs of real saves, including two M02 dam pairs,
two M03 optional objective pairs, seven key checks across M03 and M04
and two M04 rally checks. These selected successes overlap the campaign
tests below. They are unsuitable for estimating the overall pass rate.

## How far the unassisted pilot got

Each continuation used the exact bytes saved by its predecessor. The
pilot retained the profile and original mission results, with no
assistance. The host used fixed steps of 16, 33 or 50 ms. The first
five stages used the earlier dev461 host. The last five used the updated
host. The [machine record](BUILD_STATE.json) gives the individual hashes
and the goals within each route or suffix.

| Stage | Result and limit |
| --- | --- |
| New Game to M02 | The selected 33 ms run won M13 and M01 after seven and six retries respectively. It saved at M02 goal 23. A new process earned key 6 and completed primary 203. |
| M02 to M03 | A later continuation recorded player entries at 405116, 405117 and 400192. The scientist comparison verified primary 201 complete, 205 pending and key 1. A subsequent run entered M03 with three ranks. |
| M03 to M04 | After the optional 1004 failure, primary 1000 completed. The pilot still had to accomplish 1008. One of 12 final attempts from four later saves reached M04. The other 11 ended in player death. The M04 save retained M13 rank 4, M01 rank 3, M02 rank 3 and M03 rank 2. |
| M04 | Two later saves showed key masks 6 and 14. The third card was present while 700 was pending. Starting from that file, the original script completed 700 after 3.0 to 3.1 seconds at all three intervals. A separate branch reached the rescue area. |

The selection matters. Of 18 starts from six post-203 saves, 17 ended
in death before 400192. One reached goal 45 and died. With six later
checkpoints, nine of 18 attempts reached M03 and survived the reload
test. The other nine ended in death. Some older route segments recorded
unavailable targets, including M03 markers 1100000, 1100014 and 1144502,
card objects and M04 markers 100429, 100425 and 101137. These runs do
not establish every crossing or interaction.

In four fresh attempts, the 16 ms and first 33 ms runs exhausted their
retries at M01 goal 1. The 50 ms run ran out of time at M01 goal 6.
The second 33 ms run stalled at M02 goal 24. Repeating a continuous
campaign under normal controls remains a [beta requirement](campaign/BETA_READINESS.md).

## Where the results diverge

**M02.** Replaying each of two earlier 33 ms checkpoints at three
intervals produced one objective 203 notification per replay. For the
50 ms checkpoint the original script received 135, 79 and 55 callbacks.
The monitored value stayed at 100 in every callback. The condition
never qualified and the script sent no notification. This narrows the
difference to what happened before that decision. An independent
27-goal route without prior ranks passed both saves at 16 and 50 ms.
At 33 ms the first save reloaded but the continuation stalled.

**M03.** The previous pilot waited for success after secondary 1004
had already failed. The new route accepts a final success or failure
only for secondaries 1001, 1002 and 1004. It records the actual result.
Missing, hidden, pending and primary objectives cannot satisfy that
wait. Both sides of the 1004 check retained the failure. No objective
or game script was changed. The M03 and M04 routes now check the
player's key ring when picking up cards.

The save specialist rechecked five original M03 files and their
comparison records. Three files from the same saved moment still
differed by one inventory value each. The 611 observers and the other
measured groups matched. Keep the comparison strict and obtain the same
saved moment on a stock PC installation.

**M04.** The original [rally script](../staging/scripts/Mission04.cpp#L9530-L9638)
sends the end check when it counts the player and all three prisoners.
The following two 33 ms runs share one starting save. The table reads
the actual saved script variables 5 through 8. The three stored IDs
matched the corresponding companions in the log.

| Checkpoint in the 55-action suffix | Player counted | Prisoners counted | Primary 800 |
| --- | --- | --- | --- |
| First pair, 44 | No | 2 | Pending |
| First pair, 45 | Yes | 1 and 2 | Pending |
| Second pair, 45 | Yes | 1 and 2 | Pending |
| Second pair, 46 | Yes | 1 and 2 | Pending |

Both logs recorded the player entering zone 101194. Prisoner 3 was
uncounted in all four saves. The separate longer run finished all 55
pilot actions and timed out without a mission win. Two checks from a
different starting file ended in player death before the rally.
Objective 800 alone cannot establish the end check. Next, trace the
third prisoner's movement, entry callback and the original controller
event together. Require a genuine mission result and M05 handoff.

## Separate assisted run

With the final routes at 33 ms, the assisted pilot won 12 missions,
made 11 handoffs, saved 12 ranks and reached the main menu. It retried
M07 twice, restored 54,798 health and armour points, skipped the finale
movie and used zero teleports or skipped goals. The unassisted verifier
rejected it. See the [Claude integration review](campaign/CLAUDE_INTEGRATION_REVIEW.md).

## PSTV recovery on the unchanged player build

The device specialist loaded a copy of the 765,634-byte M03 autosave
through a verified vacant manual slot. This checks the saved bytes.
Selection through the autosave menu remains open. Control returned
on frame zero. The objective count rose from zero to one at frame 851
and two at frame 1120. A new manual save in a second vacant slot took
231 ms and contained primary 1000 and secondary 1001 pending, aged
15.0 and 6.8 seconds respectively.

After a cold launch, control and both objectives returned on frame
zero at the same position and full health. EVA reported two rows with
1001 pending in both sessions. Both sessions exited cleanly. The
specialist removed the temporary files after checking their hashes,
verified all five original files and left the PSTV idle. The receipt
verified 59 files. This leaves visual presentation, inventory parity,
handheld behavior and repeat latency open.

Comparable M02 to M03 writes on dev448, dev459, dev460 and dev461 took
564, 228, 249 and 1,333 ms respectively. A single sample per build
cannot establish a trend. The [earlier report](DEV461_RANK_RECOVERY_AND_M02.md)
records the dev461 flush and close time.

## Validation and scope

The host rebuild passed 369 focused tests and 1,430 tests in 190
Python modules. The two suites overlap. VitaSDK compiled the pilot
with development support enabled and disabled. After removing debug
information, the disabled object matched dev461 byte for byte. The
player executable and existing Vita3K installation are unchanged.
No handheld session or new emulator run was performed. The saves,
game data and raw device logs remain private.
