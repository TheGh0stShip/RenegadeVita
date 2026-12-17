# Dev282 | Squad movement, reinforcement orders and cover

## Engine changes

M02_Nod_Soldier::Created declared a local my_home_point, leaving the
registered field in save slot 1 untouched. Sound_Heard uses that field
on an area-matched recall. Assign the member in M02 and the demo script.
The existing area, no_return_home, action ID and preplacement checks
still apply. Existing saves can contain an incorrect point. This change
does not infer an old spawn location from a soldier's current position.

ActionClass::Modify converts script parameters to safe references.
Goto previously inherited a no-op. Attack copied the raw MoveObject
field even though the engine uses MoveObjectRef. The attack mode and
blocked timer were also reset when only movement was requested.
Update the safe reference or fixed destination, preserving a running
waypath and keeping attack state independent of movement-only orders.
Queue changed dynamic goals via FirstCall so an active door, ladder or
elevator path action can finish. Do not restart an unchanged destination.
Docking and conversation retain their own movement code. No new solver,
formation, enemy sensing, weapon rules or spawn policy.

CoverManager now keeps its floating-point distance limit. A safe point
4.5 units away was excluded by a 4.75-unit limit truncated to 4.
Soldiers check for a flanked position before issuing a cover order and
release reservations on death, failed movement, charging and moving
to a random attack position. Releasing a reservation clears the old
covered-attack phase. No-progress completion now uses the existing
innate path failure recovery. Script-owned completion IDs remain separate.
These corrections can change route choice and random draw sequences.
They implement the intent of the source, with retail comparison pending.

## Host evidence

Run `python3 -m unittest -v tools.test_squad_movement` after staging.
The fixture compiles the original and staged methods under ASan/UBSan.
World objects, command routing, path initialization and timers use test
doubles. It exercises decisions and requests, not actual traversal.

| Case | Original | Dev282 |
| --- | --- | --- |
| M02 area 3 recall, home 12, player 50 | Field untouched, followed 50 | Returned goal 12 |
| Busy then released, duplicate recall | No new path | One new path |
| Escort redirected from 50 to 72 | Kept following 50 | Followed 72 |
| Movement-only attack update | Lost object mode and blocked state | Preserved both |
| Death or failed path | Spot still reserved | Available to next soldier |

M02 area 3 rotated through 400243, 400244 and 400242 with the authored
soldier arguments. A failed spawn attached no script. M08_PetraA25_Tank
kept waypath 100437, stopped on sight, scheduled one ten-second timer
and resumed patrol when the callback fired. These existing behaviors
passed on both variants. No new vehicle or reinforcement behavior was
invented. Local test logs are under `build/dev282-ci/`.

## Open comparisons

The M04 mess hall handler still requests M04_ForeDeck_Reinforcement_03_JDG
on spawner 100875. The released script sources contain the request with
no corresponding registration. The similarly named handler for spawners
100853 and 100854 has no demonstrated equivalence. No alias was added.

Compare a fresh M02 area activation and recall, M01 escort retargeting,
M08 tank patrol and contested cover on hardware after authorization.
Check a separate old save for compatibility. No physical result or FPS claim.

## Package validation

22 focused checks and 583 canonical checks passed with the retained dev258 archive probe. All 697 ARM steps passed. Vita3K installed the hash-matched SELF without launch.
The integrated host gameplay log was retained from dev211. The package manifest verified all 18 entries and the diagnostic archive matched 16 candidate files.

- VPK SHA-256 71fd20954ddcaf2981e7baa246af1279b80965453213b99702a5da4c6e18e262
- SELF SHA-256 9fd6ed0846b85ed4c8ecfdd3f9de6b6a2d9516471faf51f6e5aa5a044c1c391b
