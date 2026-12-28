# M02 cinematic loading and the scientist sequence

**The port made four invalid animation requests during loading.** In a
separate finding, the PSTV showed an interior wall after camera control
returned and before the move to the rooftop. No script timing, save data,
input policy or gameplay playback code changed.

## Which part belongs to the port

The [Vita loading screen](../port/platform/vita/a31_vita_runtime.cpp)
passed short names from `Play_Animation` directly to
[WW3D](../staging/ww3d2/assetmgr.cpp). On a cache miss, `Get_HAnim`
uses the part after the dot to request the W3D file. A bare name
returns null before the file is opened. At playback the original
[human animation controller](../staging/combat/animcontrol.cpp) builds
the key with a skeleton prefix first.

Dev481 uses that controller's default skeleton A for bare `H_A_`
clips before comparing names. The filter accepts only letters, digits
and underscores within the W3D name limit. Existing hierarchy names,
other skeletons and model paths keep their original handling. Once an
actor exists, its model still determines the playback skeleton.

A read-only scan of the twelve campaign MIX files found four distinct
short names in 119 uncommented commands. A command in a file does not
establish that the mission reaches it. The four animation headers in
`always.dat` identify `S_A_HUMAN`. Their combined archive size is
127,600 bytes. Runtime memory use must be measured separately.

| Animation | M13 | M01 | M02 |
| --- | ---: | ---: | ---: |
| `H_A_TROOPDROP` | 6 | 0 | 69 |
| `H_A_X5D_PARAT_1` | 2 | 2 | 11 |
| `H_A_X5D_PARAT_2` | 2 | 3 | 11 |
| `H_A_X5D_PARAT_3` | 0 | 2 | 11 |

The [recorded first-use list](../port/platform/recorded_first_use.txt)
already requests the three parachute clips in M01 and two in M02.
The change can bring those loads forward. It does not establish a
missing animation at playback or a frame-rate gain.

## The other fourteen names

All fourteen had a hierarchy already. Eleven appear in
`X2C_MammothDlv.txt`, for which no M02 caller was found. One is
the [demo camera](../staging/scripts/MissionDemo.cpp). Neither finding
proves those files can never be reached. Two requests have callers in
[Mission02.cpp](../staging/scripts/Mission02.cpp).

* The medium tank drop requests `XG_HD_Transport`. No matching animation
  file was found in the inspected retail archives. The mammoth drop
  text also references this clip.
* The power-up drop creates a GDI transport but requests a Nod Chinook
  clip. Its file exists. The required `V_NOD_CHINOOK` hierarchy was
  not found. The [original loader](../staging/ww3d2/hrawanim.cpp)
  requires the hierarchy to load the animation.

Check the two drops in motion before attributing either warning to
the port. The scan covers level text files beyond the current scene.
None of these fourteen names belongs to the scientist sequence.

## What the player saw on dev480

The PSTV opened the same saved scene through the original Load Game
menu. Control started locked with 22 objectives. The mission log first
reported control at frame 1597 and 23 objectives at 1621. The capture
and frame recorder use their own counters.

| Frame in the recording | Evidence |
| --- | --- |
| 1611 and 1621 | The camera belonged to the player. Both images show a wall with a red stripe. |
| 1622 and 1623 | The player moved 11.38 game units in one sample. The camera followed on the next sample. |
| 1676 | The rooftop and “Infiltrate Cargo Plane” were visible. |
| 1741 | A released 200 ms right-stick input changed the view with the player stationary. |

Capture stalls affect elapsed time. These frames establish the order
of events. They cannot measure the normal duration of the wall view.

The original `X2K_Midtro.txt` releases the camera and clears the
fade at authored frame 1170. [Test_Cinematic](../staging/scripts/Test_Cinematic.cpp)
returns player control and the HUD. [Mission02](../staging/scripts/Mission02.cpp)
separately starts timer 9 at zone 400193. The timer moves the player
and sends the events for objectives 201 and 205. The port previously
added a guard against re-entry. The original code also has separate
release and relocation paths. Compare entry from normal play with a
reload and a retail reference before changing that sequence.

An initial process check incorrectly reported that the title was idle
during boot. The device refused the attempted executable replacement.
The title list confirmed the same game was running. The complete log
includes that one launch through clean exit. The early snapshot was
excluded. Subsequent checks used the title list.

## Same checkpoint on PSTV

Both builds loaded the [dev450 checkpoint](campaign/M02_READINESS.md)
through slot 02 with the same player settings. The original controller
resolved exactly the four predicted names. No other request changed
from a hit to a miss.

| Measurement | Dev480 | Dev481 |
| --- | ---: | ---: |
| Distinct names attempted | 91 | 91 |
| Successful animation lookups | 73 | 77 |
| Time in that loading step | 19.884 ms | 29.710 ms |
| Memory cutoff reached | No | No |
| Free heap at level start | 79,720,888 bytes | 79,720,960 bytes |
| Recorded gameplay frames | 1,757 | 1,843 |

The measured step took 9.826 ms longer in this pair. One run per build
cannot establish a typical cost. The heap readings describe level
start only. The separate soldier animation pass resolved 303 of 303
in both loads.

**Dev481 still showed the delay in camera movement.** No input was
sent from the start of the scene until after the objective changed.
Control returned in the mission log at frame 1592. The objective
count rose to 23 at 1625. In the recorder the camera reached the
original player position at 1594. The player moved at 1626 and the
camera followed at 1627. The camera samples were 908.089 ms apart,
with no screenshot taken during that interval. The image at 1729
shows the roof and “Infiltrate Cargo Plane”. Only dev480 captured the
interior view. Neither run establishes fresh entry or continuous play
into M03.

All 3,600 frames closed without a recorded missing texture, backend
error, incomplete render, stream open failure or audio write failure.
Both sessions exited cleanly. After each session the PSTV was idle
with the original dev478 executable, two saves, three settings files,
four recorder files and the prior 134 capture entries verified.

## Tests and package

The [regression test](../tools/test_shared_files.py) failed on the old
collection loop and passed with the change. It runs under ASan and
UBSan and uses a stand-in to test which requests reach the controller.
The 17 focused checks and 1,431 Python tests in 190 modules passed.
The canonical suites ran 592, 5, 32, 1 and 1 tests with one skip in
the first suite. The integrated gameplay log came from dev318. No
fresh integrated gameplay pass is claimed.

Both diagnostic and player ARM objects call the original controller.
Only the diagnostic configuration was packaged. The build used the
local VitaSDK after its default location was absent. The script stopped
at the final install because the default Vita3K directory did not exist.
Rerunning the same installer with the existing profile succeeded.
All 18 manifest entries and 19 identity checks passed. The 32-bit
ARMv7 ELF links 1,637 script factories. The seven VPK members match
dev480's inventory. Vita3K's installed executable matched the packaged
SELF. The emulator was not launched.

Dev478 remains the internal player binary. No handheld was accessed.
The private logs, saved games and captures stay outside GitHub.

## SHA-256

| Item | Digest |
| --- | --- |
| Dev481 VPK | `dece978fb20791ef93971973ce227e7030bf652bab9b77d8a654d833d3149231` |
| Dev481 SELF | `6745f0d3042d9d4fb2685287b3f7d9a70d50b46148f8ee8d199fd5fafcf23201` |
| Dev481 ELF | `3297001cfc6e71147a8a9f5d484bc43b19c4d9122e25a4f604b9fad22b425afc` |
| Shared checkpoint | `28a95a0214f491ff6e840edabcf0aaa2752cdd52106fe84a1a0a47e4e01fc7b8` |
| Dev480 PSTV receipt | `d6eaf022d0da77c0c1fc5ccf61c288b48e2655d6b7b5e69bd6cfe1d9bfb1c8d4` |
| Dev481 PSTV receipt | `7180c701cce5b32d506ca1e6d77fb22473eb3e05fba909bbfb99a4b11c9c2538` |
