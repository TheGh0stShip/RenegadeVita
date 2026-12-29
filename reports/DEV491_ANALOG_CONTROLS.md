# Analog movement and camera control · A3.5-dev491

December 28, 2026 · Internal alpha · [Controls](../docs/CONTROLS.md)

In M02 on PlayStation TV, moving the left stick a quarter of the way
to either side did nothing on dev490. The same push forward moved the
player. With dev491, the player can strafe gently in both directions
and walk diagonally with the stick. Short movements of the right
stick also change the direction of the next walk.

## What changed

The Vita adapter applies a 15% radial dead zone to the left stick.
The original desktop slider then applied a second 15% dead zone and
a gain of 1.5 to the horizontal axis alone. A push straight sideways
had to exceed about 28% of the physical range before it registered.
The [Vita patch](../port/patches/combat-a53-analog-sliders.patch)
skips that second adjustment. Desktop builds keep the original path.

A small right-stick tilt can produce less than one mouse unit per
frame. The adapter used to carry fractions until it had a whole unit
and discard any remainder on release. Repeated light taps could
therefore disappear. Vita now passes the fraction to the original
mouse sliders on each frame. Sensitivity, inversion, the 50 ms time
clamp, action bindings and the game's camera integration are unchanged.

## Paired PSTV comparison

Both player builds ran as `RNEGA3101` on the same paired console.
Timed inputs selected Single Player → Load Game and the same M02
dam checkpoint. The six input files matched byte for byte. The
campaign pilot, development checkpoints and media recorder were off.

| Input | Dev490 | Dev491 |
| --- | ---: | ---: |
| Right for 6.8 s | 0 | 5.11 units |
| Left for 6.8 s | 0 | 5.01 units |
| Forward for 5.95 s | 4.37 units | 4.38 units |
| Equal forward and right, angle from forward | 12.36° | 45.25° |
| Change in forward travel after 16 camera nudges | <0.01° | 1.27° |

The left stick started at (128, 128). The right, left, forward and
diagonal positions were (160, 128), (96, 128), (128, 96) and (160, 96).
For the camera, the right stick went to (150, 128) for 80 ms and
returned to center for 145 ms, repeated 16 times. The final forward
input matched the first.

Distances use horizontal displacement in game coordinates. Each
movement starts one frame before the first step over 0.001 units.
A gap of more than eight frames separates movements. Angles compare
the directions of those displacements. The last row estimates a
turn from the direction of travel. It does not measure the camera
directly. As a cross-check, the horizontal velocity at frames 720
and 840 gives diagonals of 12.38° and 45.24°. The velocity at frames
720 and 1200 also shows a 1.31° change on dev491. The two builds took
different paths after the first input, so these runs cannot establish
a change in frame rate.

The initial dev490 run stopped when a 64-step camera sequence exceeded
the bridge's 32-step limit. The host stopped the game. Its first
attempts to restore the executable could not create the replacement
journal. The executable and backup still matched their expected hashes.
The table uses a complete repeat with a 32-step sequence. Both complete
runs exited through EVA and Quit. All 1,340 dev490 and 1,294 dev491
frame records showed completed renders. Neither run logged a backend error
or audio write failure.

The original executable, two saves, three settings files, four flight
files and two first-use histories matched after restoration. All 134
original capture paths remained. The console was idle. Raw logs,
controller files and saves stay private.

## Validation and limits

The two new movement and camera cases failed against the old code.
The revised adapter passed the focused suite of 31 tests, including
the address and undefined behavior sanitizer harness. It covers both
binding slots, vehicle turn inheritance, neutral and reversal, and
uneven frame times. The standalone input executable passed all 26
checks. The pure suite passed 1,431 tests across 190 modules.

The canonical build ran 596 tests with one skip and four additional
groups of 5, 32, 1 and 1. It reused dev318's integrated host validation
log. The build used 853 staging patches and passed the ARM script
link check, 19 identity checks and 18 artifact checksums. The VPK
contained seven application files. Vita3K received the matching
executable and stayed closed. The linker still warned about mixed
enum sizes and the missing GNU stack note in `crtn.o`.

The [published gameplay video](DEV483_PSTV_VIDEO.md) shows dev483.
These measurements do not assess how the controls feel in hand.
Check drift on worn sticks, steering in a vehicle, the route into
M03 and physical handheld play before closing those checks.
[Campaign beta](campaign/BETA_READINESS.md) remains open. Public
dev419 and prerelease dev433 are unchanged.

## SHA-256 records

| Item | SHA-256 |
| --- | --- |
| Dev491 ARM ELF | `098696e4635cff0e38525a5a11301872652d1c9d96ec911fd9b3854c4caf68fa` |
| Dev491 VPK | `ca627be43c41803774a4bd702faed1dadc113d5a71f717e7f2eef65a1a5646f2` |
| Dev490 PSTV executable | `f4ed4047d49a3140519d717f85ba25b6ae5916ef85940a3d29b5c6eca2db6dc7` |
| Dev491 PSTV executable | `936781c9acde5a39bb893f8baf7e825b62d9428db7b5ebbedc941288995e8989` |
| Dev490 repeat session | `07c6dc63a7d4443e7c54dc74ec815373d7e9e0c6fe2991c9a37e6ad7b6ef4b1c` |
| Dev490 repeat frames | `1de3e8471c480319c3776516f60fb688fa7d8e31a61966f4dcc8f87af350d68e` |
| Dev490 repeat receipt | `5ad2c516a6925c1cb3eed17b06c78a9012597458b5d5b037842189bf3c1c986b` |
| Dev491 session | `517eab2b91fe4670ceece4a59deb476a6d3df29fe25a8d4323e66d9527e6391f` |
| Dev491 frames | `c9d6aa1061309446e7a3c91c13462ff256164c9d6913ef0a157022ce1e0133e1` |
| Dev491 receipt | `d2e4704cdd4692ff20e9670284bbc7a7e99049dd9b5b571b7dd03a41a90db159` |
