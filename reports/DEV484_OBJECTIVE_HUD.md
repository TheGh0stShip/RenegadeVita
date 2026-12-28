# M02 objective markers and return to the roof · A3.5-dev484

December 28, 2026 · Diagnostic ARM build · Internal player build dev478 · Alpha

**All 11 objective icons now fit on the 960 × 544 screen.** The PSTV
recording shows the full cycle and a return to the first selection.
Entering the scientist scene on foot still leaves a brief view of a
wall after the fade. Four host runs continued into M03 from checkpoints.
The hardware run ended on the roof.

## What the PSTV showed

The paired PlayStation TV launched `RNEGA3101` with the executable
identified below. Timed controller inputs selected Single Player and
Load Game, then opened the M02 checkpoint outside the trigger. A short
movement entered the scene. The campaign pilot was off. The first
attempt stopped early because the test script read a control event
from before the scene. The repeat used the same executable and checked
only events after the loss of control. All measurements below are
from the repeat.

| Event | Mission log frame | Recorded picture |
| --- | ---: | --- |
| Control passes to the scene | 319 | The cinematic camera takes over at 321. |
| Control returns | 1829 | The fade ends. Frame 1830 shows a close surface. At 1831 the camera faces the lift wall. |
| Objective count rises from 22 to 23 | 1866 | The player moves at 1867. The objective alert appears over the wall. |
| Camera reaches the roof | — | Frame 1868 shows the exterior and the new objective. |

The recording retained every picture from 1825 through 1872. The
first wall and roof images are 975.379 ms apart. The corresponding
camera samples are 975.419 ms apart. The previous [mid-scene
reload](DEV481_CINEMATIC_LOADING.md) measured 908.089 ms between camera
samples. The delay also occurs when the player
walks into the trigger. A mid-scene reload is unnecessary to reproduce it.
A matching retail playthrough is still needed to judge the timing.

After the icon animation finished, the game received 11 Select
releases. The selected icon changed from the first target to the
plane and through the remaining targets. Three objectives share the
same picture, and two of them also display the same rounded distance.
The order of the icons behind the selection changes on those steps.
The following frames show the selection before input and after each tap.

| Selection | Recorded frames | Visible result |
| --- | --- | --- |
| Initial and tap 1 | 2072, 2101 | Initial target, then the cargo plane |
| Taps 2–4 | 2155, 2192, 2240 | Three matching icons with the stack advancing behind them |
| Taps 5–6 | 2285, 2326 | Disable, then Destroy |
| Taps 7–10 | 2371, 2403, 2445, 2494 | Four different Eliminate targets |
| Tap 11 | 2521 | Initial icon and range restored |

The development recorder saved 2,338 of the 2,652 M02 frames at
480 × 272. Some intervals between selections have gaps. Frame numbers
above identify captured states, not the first instant each input took
effect. This private video has no audio. All 2,652 frame records
closed with zero reported incomplete renders, missing textures,
backend errors, audio stream open failures or audio output failures.
The counters do not establish visual or audio parity.

The second run exited cleanly. All controller inputs were released.
After each attempt the idle PSTV matched the original dev478 executable,
two saves, three settings files, four diagnostic files and the prior
134 capture entries. The handheld was untouched.

## Why the stack was clipped

The original [objective manager](../staging/combat/objectives.cpp) counts pending
objectives with a positive HUD priority. The M02 approach has 22 objectives,
11 of which qualify. Their [HUD](../staging/combat/hud.cpp) draws the active
64-pixel icon at x = 880 on a 960-pixel screen. Each following icon starts
10 pixels farther right. At rest, two fit, six extend past the edge and
three start entirely outside the screen. The older dev480 image shows the
stack cut off after the rooftop move. The arithmetic comes from the
original layout, so this finding does not establish a Vita regression.

The [layout change](../port/patches/combat-a45-hud-objective-stack.patch)
keeps the first two layouts intact. With 11 markers the selected icon now
starts at x = 790, the last one ends at x = 954 and adjacent left edges
stay 10 pixels apart. Longer lists share a maximum of 128 pixels
between the first and last left edges. The selected icon, arrow, action
and distance use the same new position. The game still controls the
order, selection and fly-in. The icons overlap by design. Select brings
each to the front.

The [regression test](../tools/test_hud_text_build_once.py) failed on
an out-of-bounds quad before the change. The updated HUD passed with
1, 2, 3, 8, 11 and 27 markers, including selection wraparound, shrinking
lists and frames that reuse the icons. The existing frame comparison
still matched the original output for one and two objectives.

## Entering the scientist scene

The previous [PSTV check](DEV481_CINEMATIC_LOADING.md) resumed during
the scientist scene. This time the start point is after the lift and
outside zone 400193. The checkpoint came from a host replay of the
dev448 dam save. A local observation build saved the approach without
moving the player or changing the mission. The single-snapshot verifier
rejected the extra observation. Checking all three records in order
matched the input, observation and final player identifiers and key
rings. The observation build is excluded from the progression results.

Each of three standard host runs waited two seconds, entered the zone, lost
control to the cinematic, returned to the roof, completed 201 and
activated 205. All three continued in the same process, won M02 and
reached the first beach waypoint in M03. Each wrote and reloaded M02
rank 2. The M03 checkpoints passed 600 frames each in a new process.
The built-in campaign pilot supplied inputs without assistance or
retries. The host substitutes movie completion. These tests do not
establish movie playback or a complete campaign from New Game.

| Simulation step | Enter 400193 | Rooftop objective | M02 win | M03 beach |
| --- | ---: | ---: | ---: | ---: |
| 16 ms | 2.19 s | 42.16 s | 106.03 s | 144.96 s |
| 33 ms | 2.24 s | 42.21 s | 100.48 s | 151.67 s |
| 50 ms | 2.30 s | 42.30 s | 94.20 s | 128.20 s |

Times are simulated seconds from the approach checkpoint. The
[cinematic controller](../staging/scripts/Test_Cinematic.cpp) releases
the camera and clears the fade at authored frame 1170. The
[game object manager](../staging/combat/gameobjmanager.cpp) pauses
ordinary objects during the cinematic. The [zone's one-second timer](../staging/scripts/Mission02.cpp)
moves the player separately. This explains why control can return before
the player moves. No script, clock or camera timing changed.

## Earlier starting points

At a 50 ms step, a separate host run continued uninterrupted from the
dev448 dam checkpoint. It cleared objective 203 at 114.95 s, reached
400192 at 183.16 s, reached 400193 at 447.11 s and activated 205 at
487.10 s. M02 ended at 547.04 s with rank 3. M03 reached the beach
at 583.08 s. The player inventory and control checks passed, followed
by 600 frames after reload in another process. All four checkpoint
runs used the standard host with the clock starting at 10,000 ms.

Two longer tests starting at M13 with the clock at 17,000 ms exhausted
their three retries. At a 33 ms step the player died in M01. At 50 ms
the player completed M13 and M01, then died in M02. The furthest M02
attempt reached 405117 and died approaching 400192. At 405117, the last
observed status of all 18 objective IDs matched the successful dam run.
This comparison does not cover every script variable, encounter or
frame. The deaths alone cannot establish a port defect.

## Build and scope

The HUD and objective lifecycle suites passed 14 checks, including the
HUD harness with address and undefined behaviour sanitizers. The pure
host suite passed 1,431 tests across 190 modules. Staging applied 851
patches without fuzz. The player HUD object compiled for ARM with the
development checkpoint option off.

The canonical diagnostic build used the retained dev318 M00 validation
log. Its 592-test group had one skip. The M02 and M03 results above
come from a separate, current host executable. The ARM link registered
1,637 script factories. All 18 artifact hashes and 19 identity checks
passed. The seven-file package installed in Vita3K with a matching
executable. Vita3K stayed closed. The public packages and the
[dev483 video](DEV483_PSTV_VIDEO.md) are unchanged.

## SHA-256 records

| Item | SHA-256 |
| --- | --- |
| Host runner | `0f834e8fc4e01aabf29457fa17c990c7e26fd056cc39c0b392a8f707af5656e2` |
| ARM player HUD object | `1ece413485ffaee9f6ca58d361e3bb221c731bd423452f35f0a9322698543855` |
| Diagnostic ELF | `5e578910184652ef60faba91976da716f8e8eb273838dcce93090c99fa644f28` |
| Diagnostic VPK | `00f3db6eb7ce8f28b6fa0e5cff7e103ae271bcdd9d831dd852cefd28f4e002bc` |
| PSTV executable | `b7847e712ff431fad7b209252918c07b3a0f900c82f9f0f9212b3fb424878e2e` |
| Private approach checkpoint | `a89e1ce98d15833ae8742114e87d12c0bef4b2406e5229fc3f0ce23d4f661fc4` |
| Private dam checkpoint | `0f333c9d70972a651e8b85deeca90b3ba15220e4879d0606d56021924bdb8773` |
| Private session log | `343236c0130579aa1339583da829c8276f07c63e023dcc615efe8c6ee3fb144b` |
| Private frame log | `4f326b34aa8f379600abc30e4441b2f62b665cff4897f69f84d1c952f5310232` |
| Private restoration receipt | `06a00a1257f9c2d6213d2a7640226a59baa1e01221324c988d23afbeabfe3023` |
