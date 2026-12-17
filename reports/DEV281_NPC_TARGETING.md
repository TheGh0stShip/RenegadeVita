# Dev281 | Soldier target selection after a kill

## Scope

The original attack action in Combat/action.cpp ends when its target
has no health. SoldierObserverClass::Action_Complete clears that target
when the relevant completion arrives. Until then, Enemy_Seen and Damaged
can both prefer the nearer corpse to a living opponent. The attack planner
also checks for a null pointer but can select an attack on a dead object.
A delayed damage event can promote a dead attacker.

Dev281 applies the attack owner's health rule to these paths. On replacing
a dead or cleared reference while already in combat, a valid sight event
expires the prior action delay. The regular Set_State and Think paths
still own the decision, busy checks, script controls and dialogue. Damage
retains the original bullet-heard reaction and hostility check. A dead
damager can still cause a reaction without becoming the target.

This deliberately corrects an inconsistency in the released source.
Whether the retail executable exhibits the same timing is unknown.
No sight range, aim, difficulty, damage, navigation, mission commands,
save layout or script registration changed. Only soldiers using the
innate observer are in scope. Vehicles and mission-owned AI are separate.

## Reproduction

Run `python3 -m unittest -v tools.test_innate_target` with host g++ and
sanitizers. The same fixture executes the original and patched callbacks,
Set_State, the decision portion of Think and the target guard from
State_Act_Attack. Position, health, action dispatch and dialogue use
observable test doubles. The staged callback text matched the fixture
input with SHA-256
`6cfcb9baa841521bd4c8a393cc27ee1533c07e398e33c8326b29f3bd68f0acd6`.

| Event | Original | Dev281 |
| --- | --- | --- |
| Dead target at 1, living enemy seen at 12 | Ignored | Fresh decision |
| Living enemy at 12 damages soldier targeting corpse at 1 | Corpse retained | Living attacker selected |
| Delayed damage from closer dead attacker | Dead attacker selected | Live target retained |
| Dead reference at attack planning | Passed guard | Exits attack planning |
| Missing reference during combat | Prior delay persists | Fresh decision |

Checks also cover live distance and ties, friendly damage, repeated
sight, hibernation, disabled sight, busy and disabled actions, resuming
decisions and the idle-to-combat alert. No duplicate alert or dialogue
was observed during same-state replacement in this fixture.

## Device comparison pending

Use the same M01 or M02 save with two visible opponents. Observe the
nearer target dying before the current attack completes, then check
target choice, shot timing, cover movement and squad speech. Repeat
during a scripted hold and an obstructed path. Check NPCs in both
factions. Watch for an old completion interrupting the replacement.
There is no dev281 hardware, retail comparison or FPS result.

## Package validation

20 focused checks passed. Canonical validation passed 582 checks and skipped one archive test. All 16 archive tests passed separately with the dev258 engine probe. All 697 ARM steps passed. Vita3K installed the hash-matched SELF without launch.
The integrated host gameplay log was retained from dev211. The package manifest verified all 18 entries and the diagnostic archive matched 16 candidate files.

- VPK SHA-256 5d040fa341bedde70d6f29d2bf037e610b9c38615f0c988ce0d3ce5199286c42
- SELF SHA-256 a1c26c55dd28a9582a323a8f67565451137ed952c38179d03f280a4ff0206de8
