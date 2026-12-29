# Dev497 · Campaign objectives and mission transitions

**Three mission fixes passed focused tests.** Separate assisted host runs
covered M03 through M11 at two simulation steps. The M05 town run ended
in a player death twice at 33 ms. Development remains in alpha.

## What changed

- **M06 courtyard.** The [mission controller](../staging/scripts/Mission06.cpp)
  now receives the new actor's ID before adding objective 604. The old
  fixed ID could be absent or refer to someone else. The [existing ending](../staging/combat/mendozabossgameobj.cpp)
  marks a pending 604 complete before the single mission success call.
  It leaves missing, failed, hidden and already completed records alone.
- **M10 secondary objectives.** A conversation can end inside its start
  call. [Six handlers](../staging/scripts/Mission10.cpp) now subscribe first
  and use the same callback if creation fails. This protects credit for
  1008, 1009, 1010, 1011, 1014 and 1017. Primary counts and mission
  completion rules are unchanged.
- **M11 rescue.** If the museum reports Sydney's position before the
  rescue objective exists, the [controller](../staging/scripts/Mission11.cpp)
  now uses the existing delivery flag when adding the objective. Priority
  stays hidden until the ping and the original actor check both succeed.

The [callback tests](../tools/test_campaign_objective_delivery.py) compiled
the staged code with address and undefined behavior sanitizers. Tests
failed on the three previous implementations at `9547dd4f` and passed
on dev497. They exercise a decoy at the obsolete ID, missing actors,
completion state, all six M10 conversations under normal, interrupted
and missing dialogue, both M11 delivery orders and duplicate delivery.
The tests use a simulated command interface. The [static conversation
audit](campaign/CONVERSATION_GATED_OBJECTIVES.md) treats secondary effects
as LOW even when the monitor runs first.

## What the host actually ran

Each row started separately with the original mission archive, an
isolated profile and the existing host driver. The driver can move the
player, assist encounters and supply interactions. These tests establish
specific script outcomes. They leave continuous, unassisted play and
on-screen presentation unverified. The intervals below are simulation
settings. They do not measure frame rate.

| Mission | 16 ms step | 33 ms step |
| --- | --- | --- |
| [M03](campaign/M03_READINESS.md) | Both boat destinations, frames 4,067 and 7,047 | Both destinations, frames 1,970 and 3,410 |
| [M04](campaign/M04_READINESS.md) | Prisoner rescue and M05 load | Prisoner rescue and M05 load |
| [M05](campaign/M05_READINESS.md) | Town and cathedral completed, M06 loaded | Player died at frame 509 in two runs |
| [M06](campaign/M06_READINESS.md) | All 12 escort stops, 604 tracked the live actor, M07 loaded | Same, with a different actor ID |
| [M07](campaign/M07_READINESS.md) | Evacuation completed, M08 loaded | Evacuation completed, M08 loaded |
| [M08](campaign/M08_READINESS.md) | Victory at 7,254, M09 loaded | Victory at 3,687, M09 loaded |
| [M09](campaign/M09_READINESS.md) | Evacuation and victory at 12,862, M10 loaded | Evacuation and victory at 7,864, M10 loaded |
| [M10](campaign/M10_READINESS.md) | Victory at 843, M11 loaded | Victory at 412, M11 loaded |
| [M11](campaign/M11_READINESS.md) | Finale, score boundary and return to menu | Finale, score boundary and return to menu |

M03 covered navigation only. The host replenished player health 501
and 316 times respectively. A preliminary run could not write its
checkpoint because its isolated test folder lacked a save directory.
Both listed runs used a fresh folder with that directory present.

In M05 the [existing test route](../tools/host_a30_definitions/m05_cathedral_probe.h)
waits until frame 1,200 for the first contact. Both 33 ms deaths occurred
before that contact. The test spends more simulated time waiting at a
longer step. These results alone cannot distinguish a route limitation
from a gameplay defect. The next comparison should follow ordinary
movement through the opening and check objective 503 before the town
encounters. No trigger or difficulty change was made.

## Build and scope

Dev497 includes the [mapped texture changes](PERFORMANCE_HYPOTHESIS_LEDGER.md#dev496-mapped-textures)
and preserves the first generated-coordinate diagnostic when a
camera-position stage shares a draw with a texture transform. The
native package has development checkpoints disabled. The build used
the retained dev318 validation log alongside fresh focused checks,
the host mission runs and the ARM build. [Build records](BUILD_STATE.json)
contain the artifact hashes. The local emulator installation was
verified without launch. No device was accessed.
