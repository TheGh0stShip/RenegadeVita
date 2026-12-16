# Dev254 quicksave rotation

## Build and evidence

The 697-step ARM build completed with 685 configured inputs, 635 original
units and zero unmapped staged sources. The 73 ASan/UBSan probes with leak
checking, 1,690 Python tests and 583 canonical checks passed. Integrated
play remains held and the integrated host log is retained from dev211.
All 18 manifest entries, 16 diagnostic payloads, the seven-entry VPK and
installed Vita3K SELF matched. No launch or physical deployment.

The ARM compiler warned about possible truncation of the temporary path.
Configure rejects paths of 1,024 bytes or more. The 1,028-byte buffer fits
1,023 bytes plus the four-byte extension and terminator.

Local evidence includes build/dev254-complete.log, build/dev254-ci/
asan-probes-155735.log, python-160539.json and verification-161655.log,
plus local-builder/logs/dev254-inputs.json. See BUILD_STATE.json for hashes.

## Separate first-run experiment

The host WWAudio probe reproduced full volume on first run in all four
categories. An isolated change used the original defaults loader, yielding
31/43/50/100 for music, effects, dialogue and cinematics. A synthetic INI
changed them to 9/27/78/66. Saved preferences restored 15/37/40/95 in
all three runs. This experiment is outside the dev254 package. See
build/dev254-ci/volume.log and first-run/{volume,volume-override}.log.

## Restoring the original preference

Commando's CombatGameModeClass::Quick_Save reads Options/QuicksaveA,
prioritizes a missing slot, writes through SaveGameManager, then selects
the other slot after a successful write. The previous Vita registry kept
that preference only in process memory. With both slots present, the
first quicksave on every launch targeted A.

The isolated test ran the staged function against the dev253 registry.
Following A, B, A and a restart, it selected A again. Dev254 selected B.
The port now persists only that preference under user/config/quicksave-v1.cfg
through the existing replacement and recovery functions. Quicksave contents,
the engine slot selection rules and the save serializer are unchanged.

With missing or malformed preferences, two known, unequal file times let
the port select the older slot. A tie without a preference retains the
engine default. Existing valid preferences take priority over timestamps.
A refused preference write leaves the previous record intact and rotates
in memory. A restart after such a failure can still use the old preference.

## Test scope

The fixture compiles the staged quicksave function with the real registry,
path resolver, file enumeration and replacement code. A disposable writer
stands in for world serialization. Separate processes cover equal timestamps,
a failed save, both missing-slot overrides, a legacy pair, malformed input,
interrupted replacement and refusal of the temporary metadata write.
See build/dev254-ci/quicksave-before.log and quicksave-155926.log.
No user save or retail data was changed. No conclusion about the separate
dev236 save hang, full reload or physical storage follows from these tests.

## Remote audio timeout

The dev252 GitHub host job 153817916405 timed out after 600 seconds in
the sanitized deferred-position test. The exact remote stall is unknown.
The local fixture mixed 589,581 buffers during 200,000 game calls. The
device normally blocks on audio submission outside the mutex. The test
had no submission step, so the mixer could acquire the lock repeatedly
while the game thread waited. After four consecutive buffers without game
progress the revised fixture yields outside the lock until progress resumes.
The provider, 600-second deadline, game calls and checks are unchanged.

The local baseline took 19.404 seconds and the first revised run took
1.420 seconds. Five more sanitized runs each verified 25,084 observations
and 15,324 to 18,829 deferred updates. Both build configurations passed.
These are host scheduling observations only. See position-before.log,
position-paced.log, mix-replay-*.log and position-unit.log in build/dev254-ci.

The separate [M01 audit](campaign/M01_READINESS.md) keeps the three
Hand of Nod evacuation attachments unresolved.
