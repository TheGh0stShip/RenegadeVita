# Dev528 · The approach to the dam and the gameplay clock

December 31, 2026 · Internal development build

The [dev527 recording](DEV527_M01_CLIFF.md) showed three problems
on the handheld. After a restart, the first reading on the beach briefly
showed 0.2 FPS. Later, as Havoc ran uphill, the view filled with the
ground. In M02 the first take ended on foot approaching the dam and
the second ended near the bridge.

## Restart and pause

The HUD survives a live world reload. Its previous sample extended
through the loading screen. A successful reload now clears the sample
before the first hidden frame. The next visible frame supplies a fresh
baseline. The quarter-second updates and reporting of stalls during
play are unchanged. Pause and power resume each reset the sample before
the first-use cache write. The host checks now cover both transitions.

## M01 camera

On a directed walk, the development pilot estimates the slope from
distance travelled on the ground. Its right stick raises the view on
a climb. It keeps a level view descending. It leaves target tracking,
vehicle controls and player input alone. There are no new physics casts.
The camera helpers are included inside the same development guard as
the pilot.

With the first experiment the camera also pitched down on the descent.
That version failed at the buggy in two of three fixed-step trials and
was dropped. The uphill-only change finished M01 without a restart at
16, 33 and 50 ms and at variable 17–35 ms steps. A separate host probe
at 50 ms recorded a median pitch of 21.7 degrees on the climb, up from
zero, during the portions without a target. At 16 and 33 ms most of
that stretch was spent tracking a target. These are host camera checks.
The view on the handheld still needs review.

## M02 vehicle and checkpoints

The original script can provide a replacement vehicle at the depot
after the first one is lost. The previous route continued on foot.
The [new route](../tools/campaign_pilot/M02.route) checks at the depot
after entering zone 400501, then leaves the vehicle at the dam. In
a trial without the exit the pilot spent 90 seconds trying to drive
into the approach to the terminal. With the exit, reaching zone
405118 took 8.7 seconds in both host runs.

The 33 ms Easy run finished without a restart. The variable-step run
finished on its second attempt, after an earlier death before reaching
the depot. Both pilots were unassisted. The game supplied the vehicle
and the key. At 33 ms both checkpoint comparisons also passed, including
20 frames after each of four fresh-process reloads.

| Route | Goal 25 | Goal 27 |
| --- | --- | --- |
| Campaign | At terminal, objective 203 pending | Objective complete, key six held |
| [Upper road check](../tools/campaign_pilot/checkpoints/M02-dam.route) | Key six held | Both original warning zones visited |

The [replay instructions](../tools/campaign_pilot/README.md#m02-dam-routes)
give the commands for each check. The log reader also accepts the old
46- and 65-goal routes and partial runs started at a checkpoint.

## Build checks

The focused suite passed all 114 tests. Canonical validation reused
the dev318 host results and checked the staging fingerprint for 1,954
files. The main build suite ran 609 tests with one skip. The separate
5, 32, 1 and 1 test groups also passed. All 20 candidate checks passed.
The packaged executable matched the SELF. Vita3K installed the title
and verified all nine files without launching the game. This is a
private build with the development checkpoint enabled.

| Artifact | SHA-256 |
| --- | --- |
| ARM ELF | `203cc4a0d484a31d2112ea7dd65e7ef29265d256ad9381f9fe9a3639626f242e` |
| SELF | `ec04800ff85713f13804cc0ee12faec3ce063dba3a1403aafc86e346afd900bd` |
| VPK | `e4eb65f3420574d3c115089fd94c8f31377039c3001cb04a7ac73ef974bdc407` |

## Handheld recording

After three failed M02 attempts on dev527, the previous executable
and all 29 tracked files were restored and verified. The third attempt
reached the building on the road to the dam on foot. The revised route
keeps the same mission objectives.

The new session uses the verified dev528 executable on the same handheld.
It starts at M02 on Easy with reduced diagnostics and the in-game FPS
display. This is a fresh mission start, so the previous mission's
inventory does not carry over. The original briefing was recorded on
dev527 after the M01 score screen. Capture runs in the background with
stereo sound. A completed M02 take and a review of the picture and sound
are still required.
