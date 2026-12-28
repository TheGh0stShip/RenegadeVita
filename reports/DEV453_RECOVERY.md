# Dev453 campaign recovery · December 28, 2026

Dev453 is an internal player build. The [beta checklist](campaign/BETA_READINESS.md)
still requires a complete unassisted campaign on one build. The
[Claude review](campaign/CLAUDE_INTEGRATION_REVIEW.md) separates
the imported pilot's assisted coverage from the results below.

## Saving during player death

The original simulation can still report single-player running while
the player is in the death animation. The corpse timer and animation
finish before the game opens dialog 196. In that interval the host
pilot stops issuing input, but physical controls can still ask to save.

The [writer test](../tools/test_quick_save_writer.py) compiled the
staged save decision, manual dialog guard, autosave and quicksave with
a controlled player and monitored writer. On dev452 the first death
case reached the writer. That reproduction did not overwrite a real
player's file.

The [shared decision](../port/patches/commando-a45-player-save-state.patch)
now requires running single player and a present character who is
neither dead nor destroyed. There is no new control, health or vehicle
test. A rejected request leaves the quicksave preference alone.
A pending autosave waits for eligibility. The harness checks that it
runs exactly once after eligibility returns. The Vita input boundary
logs a rejected quicksave on the button edge. The original save code
owns the decision.

## PSTV recovery through Load Game on dev452

The [earlier M03 manual save](DEV452_SAVE_VALIDATION.md) was loaded
into a vacant slot 02. The original menu restored player 1500000282
with full health, control and three objectives at frame zero.

1. At frame 600 the player was in the death animation at zero health.
   The original star-killed event and dialog 196 followed at frame 719.
2. Load Game opened dialog 145. The game queued the original slot 02
   request, completed session teardown and released the old session
   before handing off the save.
3. The same player returned with health 100, control and three
   objectives at frame zero. EVA selected pending primary 1000.
   The second session ended cleanly after 78 frames.

No save was written. The test verified the original two saves, three
configuration files and executable after cleanup. The [build record](BUILD_STATE.json)
has the session and receipt digests. The separate mission failure
dialog 197, longer survival and handheld recovery remain open.

## Timed PSTV quicksave on dev453

The dedicated PSTV launched dev453 and loaded the exact same M03
file. One 125 ms Select + Square input requested a quicksave. The
player was upright at health 45 on frames 720 and 840, either side
of the input. The save succeeded, writing 762,575 bytes to empty
slot A in 338.445 ms. The rotation marker selected B next.

The [M03 checker](../tools/check_m03_village.py) matched all three
objectives, four script fields, the player instance, selection and
all 21 inventory values between the two native files. The earlier
host-to-PSTV difference of one value remains open.

The player was alive through frame 2760. No ineligible message or
death popup occurred. The 45-second observation target ran about
three seconds long while waiting for buffered logs and opening EVA.
The title quit cleanly after 2,773 frames. The test preserved local
copies of the generated save and rotation file, then removed just
those verified files and the temporary slot 02. The two original
saves, three configuration files and installed dev453 executable
matched their expected hashes. The title was idle.

This is a positive test for a living player. To verify refusal on
hardware, capture a request while the player is actually dying,
the corresponding rejection before the popup and unchanged slots.
The same save produced different outcomes on successive runs.
A fixed delay alone cannot establish the player's state.

### Fresh PSTV launch with slot A

A new dev453 process on the same PSTV loaded the verified quicksave
and its matching rotation file. The original Load Game menu selected
slot A. Player 1500000282 returned at frame zero with health 45,
control and three objectives. EVA selected pending primary 1000.
The session ended cleanly after 210 gameplay frames. No game save
was written. After removing the two temporary files, the two original
saves, three configuration files and executable matched their
pre-test hashes. The title was idle.

The log establishes a short return to play. Visual presentation,
longer survival and death-state refusal remain open.

## Host continuation from the new PSTV quicksave

All six unassisted runs loaded the same quicksave at 45 health and
zero shield. At 16, 33 and 50 ms the player reached marker 1100001
after 19.06, 19.31 and 15.70 simulated seconds. Each new checkpoint
there passed a 360-frame reload with matching vitals, inventory,
three objectives and 454 observers. The three separate runs that
continued without stopping died on the next goal.

## Continuous campaigns and checkpoint continuations

All the runs below used ordinary pilot input without assistance.
A fixed step is simulated time. It does not measure device frame rate.

Three fresh dev452 profiles requested all 12 campaign maps with three
retries per map. Each won M13 at rank 4. The 16 and 33 ms runs passed
the [M01 handoff check](../tools/check_m01_handoff.py).

| Step | M01 | Where the continuous run stopped |
| --- | --- | --- |
| 16 ms | Rank 3 on attempt 4 | M02 goal 24. Objective 203 was pending after 400269. The target for 400270 was absent, so arrival is unverified. |
| 33 ms | Rank 2 on attempt 2 | Death at M02 goals 12, 12, 17 and 15. |
| 50 ms | Four deaths at goal 1 | M01. |

The [dev453 runner](../tools/campaign_pilot/README.md#save-after-a-campaign-handoff)
can now start a fresh profile, follow the original score screens
and save on the last requested map. It checks earlier ranks, vitals
and inventory. Only the last attempt can satisfy the requested goal.
A second process loads the correct map for 120 frames without a pilot.
The optional `--carry-ranks` flag validates and retains just the
previous campaign ranks when restarting from a save.

An independent review found that dropping three retry admissions
from one M01 log could make the verifier accept a zero-retry run.
The host now checks each mission's recorded death count against
its admitted retries before accepting the result. It rejected
that altered trace and accepted all seven complete checkpoint logs.
This final verification change is confined to the Python runner and
its tests. It does not change the packaged executable.

| Fresh start | 16 ms | 33 ms | 50 ms |
| --- | --- | --- | --- |
| M13 through M01 goal 2 | Saved after 3 retries | Saved after 2 retries | Saved after 1 retry |
| M13 through M02 goal 19 | Six deaths at M01 goal 1 | Six deaths at M01 goal 1 | Saved with ranks 4 and 2 after one M01 retry |

All three M01 files kept M13 rank 4, objectives 106 and 107 complete
and 108 pending. The first two successful M01 continuations accidentally
selected a shortened M02 route because the runner followed a symlink
to another directory. Those M02 observations were discarded. After
the directory fix, the 33 and 50 ms runs earned M01 ranks 3 and 2,
restored inventory and both ranks, then died at goals 12 and 14 of the
full 46-goal M02 route. At 16 ms the player died in M01.

The 50 ms M02 save had 203 pending and no key 6. The cold reload matched
18 objectives, 619 observers, 394 objects and 204 statics with one
conversation active. Starting from those same bytes, three runs
completed 203 after 70.85, 73.23 and 142.65 simulated seconds at 16,
33 and 50 ms. They passed 405116 and 405117, then died before 400192.

Three separate captures after key 6 each passed a 120-frame cold
reload. The [dam checker](../tools/check_m02_dam.py) verified player
1500000205, a key mask change from 0 to 64 and exactly one objective
change, 203. The two earlier ranks stayed byte-identical.

Running each of those three saves at each of the three steps produced
nine deaths before 400192. Another nine trials added a walking point
recorded on an earlier successful approach. Only two reached the
extra point and none reached 400192. The default routes are unchanged.
Compare the unsuccessful approaches with the
[earlier successful M02 continuation](campaign/M02_READINESS.md)
before attributing this to a level defect.

## Build and test scope

The 830 staging patches applied with zero fuzz. The 711-step ARM build
linked 1,637 script factories and 38 owner initializers. All 18 manifest
entries verified. The VPK contains seven application files, with no
retail data. Development checkpoints and the demo are off. Vita3K's
installed executable matched the package and the emulator stayed closed.

The canonical build reused the dev318 integrated host log. Current
runs passed the five build test groups (583, 5, 32, 1 and 1 cases),
302 focused cases and 1,437 cases in 191 pure host modules. The
86-case writer and retry run included sanitizer checks. These sets
overlap. The [build record](BUILD_STATE.json) distinguishes the
dev452 starting host, the first dev453 host used through the dam
continuations and the rebuilt host used for key 6 and the nine-way tests.

| Artifact | SHA-256 |
| --- | --- |
| VPK | `8c9cf2450abf4ecdd76a36df0428673dc850642a8ebb33eca8cef1b476737042` |
| ELF | `32e0cab2ecd4ec67e98f682418de0f11582613f014f96f338daf147cef806ab3` |
| SELF | `01388b2dc7d2b5ab1cbb1d7469ebacab963285ff1b24c478d735a4bd920c66cd` |
