# Dev498 · M04 prisoner rescue and campaign objectives

**One continuous assisted host run finished M03 through M11.**
At a 33 ms simulation step all nine missions reported victory, with
eight verified handoffs. At 16 ms the same start carried through M05,
then failed during Sydney's escort in M06.

## Why the M04 escort stopped

In two continuous host runs from M03, the player reached the submarine
and prisoner 3 stayed alive outside rally zone 101194. The original
mission correctly withheld victory. Both runs timed out. Starting M04
directly at the same steps succeeded, which hid the problem in isolated
mission checks.

In a separate instrumented 33 ms replay the prisoner's X coordinate
oscillated around 9.3 at Y −13.9. The next path point stayed at
(8.63, −13.89). The remaining path stayed at 33.61 game units. The
movement action was still active at priority 100. The
[script's one-second timer](../staging/scripts/Mission04.cpp#L9196-L9246)
requested priority 50. [ActionClass](../staging/combat/action.cpp#L3329-L3365)
rejects that request while the higher-priority action is active.

An initial experiment refreshed the player's order on each ordinary
tick. Both runs finished. The final fix restricts that retry to the
same observer, action and priority, with less than half a unit of
movement over the last sample and more than one unit left to the goal.
It leaves busy mechanism actions alone. The existing timer, pathfinder,
speed, destination, collision, difficulty, prisoner count and
[mission end check](../staging/scripts/Mission04.cpp#L9547) still apply.

| M03 start | Before the M04 change | Player entered zone | Player and prisoner 3 overlapped | Result |
| --- | --- | ---: | ---: | --- |
| 16 ms | Timed out at step 64 of 64 | 937.96 s | 941.24 s | Won M04 and loaded M05 |
| 33 ms | Timed out at step 64 of 64 | 977.11 s | 981.70 s | Won M04 and loaded M05 |

Times are cumulative simulation seconds. Direct M04 starts also won at
16, 33 and 50 ms. An additional 50 ms run won M03 and M04 in sequence.

## Other changes

- **M03** keeps the authored room marker until the keycard drops. A
  pending objective can then point at the card itself, including when
  the drop precedes the briefing callback. Only the engine's power-up
  grant counts as a pickup. A delayed timer cannot reopen a collected
  card. Objective 1004 now posts one completion message and retains
  its delayed scene. Both routes collected the card. Neither logged
  objective 1007 as pending, so the marker evidence comes from the
  [controller tests](../tools/test_campaign_marker_targets.py).
- **M05** removes the correct marker when 504 or 506 ends. Neither
  operation targets Gunner's objective 501. Relocation events no longer
  send a status to a nonexistent objective. M03's keycard briefing and
  M05's opening contact register their callbacks before playback and
  use the existing objective handler if conversation creation fails.
- **M05, M06 and M09** use the [script command](../staging/combat/scriptcommands.cpp#L196-L214)
  that now returns the engine's busy state. It previously discarded the
  return value. [Callback tests](../tools/test_campaign_path_actions.py)
  cover the three movement retries, idle and busy actions, an existing
  matching order and missing actors. The M04 fix uses the same query.

## How far the host got

The long runs started with fresh profiles at M03. The driver
provided invulnerability, equipment, health, armor and keys. M03 key 1
was explicitly left out for the pickup. Across the nine missions at
33 ms it recorded 36,147 points of restored health and armor, no deaths
or restarts, and zero teleports or skipped goals. These are fixed
simulation steps. Display rates, video playback, physical controls and
the visible markers remain unverified.

| Starting mission | Step | Continuous result |
| --- | --- | --- |
| M03 | 33 ms | Won M03–M11. M11 loaded with eight previous ranks. |
| M03 | 16 ms | Won M03–M05. Sydney died during M06 objective 611, step 12/25. |
| M06 | 16 ms | Won M06. M07 reported mission failure at step 17/34. |

The first 16 ms control using the old busy query won M06. Its timeline
had already diverged in M05. A second comparison used the same four
missions, fixed step and fresh profiles for both binaries. Both lost
Sydney at (−1.5, 24.5, −9.0) before the player entered zone 101570.
A separate trace reproduced this death without any true busy response.
The changed return value cannot explain that traced failure.

Sydney stopped about 2.9 units from target 101569, inside the
[three-unit arrival radius](../staging/scripts/Mission06.cpp#L545-L559).
Check passage through the corridor and the second zone before changing
movement. The evidence does not establish that the stop is a script bug.

A separate test started each mission immediately with assistance off,
no restarts and the same host binary. Sixteen attempts ended in player death.
Both M07 runs reported mission failure. At 16 ms the player had zero
health. At 33 ms Sydney died and the player had 57 health left.
The table gives the active route step when each attempt ended. These
failures alone do not establish a defect in game difficulty.

| Start | 16 ms | 33 ms |
| --- | ---: | ---: |
| M03 | 20/45 | 20/45 |
| M04 | 4/64 | 2/64 |
| M05 | 16/43 | 24/43 |
| M06 | 2/25 | 2/25 |
| M07 | 14/34 | 3/34 |
| M08 | 10/38 | 7/38 |
| M09 | 9/68 | 9/68 |
| M10 | 4/25 | 4/25 |
| M11 | 1/60 | 1/60 |

In M05 the moving player completed Hotwire's objective 503 at 182.34 s
and 232.96 s respectively. Dev497's separate 33 ms town test waited
until frame 1,200 to move and died at frame 509. This comparison
narrows the opening failure. The same moving inputs passed the opening
before this patch. No difficulty or route changes were made.

## Verification

The prior code failed the negative controls for the card, duplicate
completion, marker routing, conversation startup, busy query and
prisoner retry. Dev498 passed 144 focused tests, including sanitized
C++ callbacks, and 1,431 pure host tests. The canonical build used
the retained dev318 host log alongside fresh tests and mission runs.
The [build record](BUILD_STATE.json) contains the hashes. All 18 artifact
hashes and 19 identity checks passed. The seven packaged files matched
the local Vita3K installation. The emulator was left closed.
No physical device was accessed. Development remains in alpha.
