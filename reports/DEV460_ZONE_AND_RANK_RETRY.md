# Dev460 · Mission rank retry and M02 zone entries

**December 28, 2026 · Internal alpha.** The public download remains
dev419 and the prerelease remains dev433. Three of four new campaigns
stalled at M02 goal 24. A later saved start can pass the two zones that
follow. The difference matters for [campaign beta](campaign/BETA_READINESS.md).

## What happens if a rank cannot be saved

The original score screen now keeps the mission name and earned stars
until the rank store confirms the best result or the player dismisses
the warning. A temporary write failure opens the original Yes/No dialog.
Yes tries the same result again. No returns to the score without a new
rank. A separate input leaves the score. A failed retry opens the question
on a later update, after the first dialog has closed.

The [score patch](../port/patches/commando-a45-rank-save-warning.patch)
checks the value the store publishes after committing the file. An existing
higher rank still wins. The [question](../port/platform/renegade_rank_warning.h)
covers English, French, German, Spanish, Chinese, Japanese and Korean.
It uses the existing translated error title and controls.

The host exercised the original score screen twice with an isolated rank
file. It prevented a write, repeated the failure on Yes and chose No.
The other pass cleared the temporary obstruction before Yes. Three failed
writes preserved the existing record. The successful retry added a record.
The host also checked a locked registry, invalid stored ranks and an exact tie
while the temporary file was unavailable.

**Remaining limit.** When the initial profile load fails, the reader
protects the file by blocking writes. Retrying the score cannot reopen
that profile in dev460. A host test restored access to the file and confirmed
that the store stayed locked until explicitly reopened and validated.
It then accepted a new rank and preserved the previous one. Still verify
a safe in-game reopen, Circle dismissal and teardown with the popup active. Two prompts can have
the same sampled focus state, so verify the new dialog separately on a
second failure. Check actual text fit and readability on each device.

## PSTV test

The hardware specialist verified the paired device, backed up the
executable, two saves and three configuration files, and checked that
slot 02 and the rank staging paths were vacant. A private late M02 save
provided the starting point. With play paused, the test placed an empty
directory at the temporary rank path. This simulated a write failure
without filling the storage device.

| Observation | Result |
| --- | --- |
| Original M02 completion | Frame 233 with a two-star result |
| Failed write | Error 9 and one retained rank. All five original files still matched their hashes. |
| Warning | Dialog 209, enabled focus 6, nonempty text. The temporary directory was already absent before retry. |
| First Cross | The retry saved M02 rank 2 beside M13 rank 3. The score returned with dialog 239 and enabled focus 2. |
| Separate Cross | The original transition finished the 1,631-frame movie in 108,729 ms. The renderer uploaded 1,628 frames and dropped three. |
| M03 | Player control at frame zero and one successful 765,634-byte autosave. |
| Cold launch | The next process loaded both ranks. The rank file matched the score-screen readback byte for byte. |

Both sessions exited cleanly. After the first exit the agent verified
and removed the temporary slot. After the cold check the agent restored
the original profile and verified the five original files. The three
changed files were the ranks, movie unlocks and autosave. All synthetic
inputs were released. The device finished idle with dev460 installed.

These logs establish the state of the controls and files. Prompt
legibility, picture, sound and actual low-storage behavior need separate
checks. No handheld was contacted. The same hardware specialist owns
PS Vita and PSTV testing, with separate access rules and evidence.

## Four new campaigns

Each began at M13 without ranks or assistance. All earned M13 rank 4
and reached M02 with both earlier ranks. The retry limit was ten per
mission. The three stalls each logged five blocked attempts on goal 24,
with objective 203 pending and no completion recorded.

| Step in ms | M01 retries | M01 rank | M02 retries | Last attempt in M02 |
| --- | ---: | ---: | ---: | --- |
| 16 | 6 | 3 | 2 | Blocked at 24 of 46 |
| 33 | 3 | 3 | 10 | Player died at 12 of 46 |
| 50 | 8 | 2 | 3 | Blocked at 24 of 46 |
| 35, 33, 37, 36 | 10 | 2 | 6 | Blocked at 24 of 46 |

### A separate checkpoint before objective 203

An additional 50 ms run began at M13 and stopped deliberately at M02
goal 23. It needed three M01 retries and two M02 retries. Those counts
differ from the first 50 ms run, so the two runs cannot isolate the effect
of saving. The new checkpoint retained M13 rank 4, M01 rank 2, the same
player, 18 objective rows and an empty key ring. It reloaded for 120 frames.

Three unassisted replays started from **the same file**. Passive debugger
traces repeated their outcomes without changing the mission.

| Step in ms | Original callbacks | Completion event 203 |
| --- | ---: | --- |
| 16 | 55 | No |
| 33 | 48 | No |
| 50 | 10 | Once, at 97.60 simulated seconds |

Only the last replay passed the condition that sends event 203. Of the
18 observed objectives, only 203 changed. The saved player received key
6 and the new checkpoint reloaded for 120 frames. A separate continuation
crossed both zones, then ended in player death at goal 5 of 23. Secondary
211 was still pending. It was complete in the seven earlier paired tests.
This difference was already present at the start of the replays.

The next experiment needs a checkpoint and an uninterrupted control with
the same history up to goal 23. Compare the original callbacks, the player,
all observed objectives, ranks and keys before changing any mission code.

## Why the pilot could miss a real entry

In the earlier [dev459 test](DEV459_PROFILE_RECOVERY.md), an absent zone
could not prove arrival. A passive trace of the original script showed
that both observed zones dispatched their events before removing themselves.
A separate script can remove the same zones without the player entering.
The [interactive host](../port/patches/combat-a47-pilot-zone-entry.patch)
now observes the original player entry before the observers run.
The player build excludes this diagnostic.

On the 16 ms replay, 405116 dispatched at 186.45 seconds. The pilot marked
the goal complete at 188.90. For 405117 the pilot sampled geometric arrival
at 201.59 and the engine dispatched at 201.61. The observer therefore keeps
the arriving goal through the engine update following the input sample.

One checkpoint stopped after the first zone. Seven more stopped after both,
including two independent post-award saves played at 16, 33 and 50 ms.
All eight passed a 120-frame cold reload with both ranks, the saved player
and key 6 intact. The seven paired traces agreed on all 18 observed
objective rows. The separate continuation above brings the total to eight
verified pairs with two different secondary-objective histories.

The [paired check](../tools/check_m02_approach.py) rejects missing,
duplicate, stale or reordered entries and mismatched players. Moving the
first entry after the second arrival failed on all seven paired traces.
The [checkpoint runner](../tools/run_campaign_pilot.py) verifies the
requested marker against the player stored in the save. Use the paired
check for a claim about both markers.

## Integration and persistence review

The [Claude archive review](campaign/CLAUDE_INTEGRATION_REVIEW.md) still
accounts for all 891 paths, with 813 byte matches, 588 of 648 implementation
and build files and nine of 13 routes. No route or original mission script
changed since dev459. The 33 ms assisted run won all 12 missions, restored
11 handoffs and saved 12 ranks. It retried M07 once, teleported once,
skipped no route goals, restored 40,180 points and skipped the finale movie.
The unassisted verifier rejected it.

The campaign save specialist compared five earlier M03 saves at three
intervals. Three distinct saves failed all nine loads against a single
identical expected comparison record. The other two passed all six loads.
The comparison stops at its first mismatch. Keep it strict and check the
difference against retail before declaring the behavior correct.

## Build and evidence

The host passed 352 focused tests and 1,430 tests in 190 Python modules.
The frontend check covered 59 dialogs and 731 controls. The console
source check now verifies that the zone observer is guarded for the
interactive host. The canonical build reused the dev318 integrated host
log and ran five groups of 590, 5, 32, 1 and 1 checks. All 837 patches
staged. The ARM build completed 711 steps with the demo and development
checkpoint disabled. All 18 checksums and seven VPK entries passed.
Vita3K received the matching executable without launching.

| Artifact | SHA-256 |
| --- | --- |
| Interactive host | `d34ec03fde088931634406e1e7dcb2591881ac0cf00ad35333e5613bcc90c894` |
| ARM ELF | `d6b9b93715cb98568722a11475d00889bd36efb83dc5e931b441ef1daa901457` |
| SELF | `0642d5c2909618473e17ce5369d8f4c0ce04d1a22fa574ee423db3a2a618b9ac` |
| VPK | `55407b014cc6ef74715077401ab80b6adf402af78af80249c67630b367ab9896` |

The [build record](BUILD_STATE.json) includes the retained log and
checkpoint hashes. Private saves, captures and game data stay local.
See the [roadmap](MILESTONE_ROADMAP.md) for the remaining beta work.
