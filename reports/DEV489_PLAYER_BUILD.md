# Player build · A3.5-dev489

December 28, 2026 · Internal alpha · PlayStation TV

This build combines the [combat camera correction](DEV487_COMBAT_CAMERA.md),
the [movie display switch](DEV488_MOVIE_FRAMING.md) and the
[HUD reset between levels](DEV486_LEVEL_HELP.md). Press **Square** while
a movie plays to alternate between full screen and the original 4:3
picture. Full screen is the default at launch.

The [public gameplay video](DEV483_PSTV_VIDEO.md) shows dev483.
It keeps every gameplay frame in the selected shot at the console's
own speed. The average there is 25.3 fps. The original PC movies
use a separate 15 fps clock. Dev489 ran with media recording off.

## What the PSTV ran

The console identified itself as PlayStation TV and reported the
active title `RNEGA3101`. The installed executable matched the one
in the new VPK. The test used timed controller input sent remotely
to the game. No campaign pilot ran. The build had development
checkpoints disabled. Loading a normal saved game still works.

### First attempt

The host stopped the title during the scientist scene. The last
live read covered 318,749 bytes. The 384,056-byte log retrieved
before stopping contained the control change at frame 411 and
camera activity through frame 1,273. The player build can
[hold log writes](../port/platform/renegade_quiet_storage.h)
for 30 seconds during play. The observer waited eight seconds,
repeated the movement and waited ten more. The late record
explains the timeout. This attempt gives no exit or completion
evidence. The original files were verified after restoration.

### Repeat

The second run used a timed stick input to enter the scene.
The test allowed 43.8 seconds after that input before starting
the descent. Three prior PSTV runs on dev485 through dev487 put the
rooftop objective about 41 to 43 seconds after the first movement.
The control and objective records were checked after the scene.

| Event | M02 frame |
| --- | ---: |
| Single Player → Load Game → slot 02, before the scientist scene | 0 |
| Original engine took control | 379 |
| Control returned | 2,021 |
| Player on the roof, 23rd objective registered | 2,060 |
| Original Combat success event | 2,443 |

The score screen awarded two stars. Continue played the M03 briefing.
The campaign manager carried its 20-byte state through the transition
and selected M03 as a new level. The earlier rank and movie unlock
survived alongside the new entries.

## Movie playback

Three Square presses selected original, full and original framing.
The opening movies both ran to the end. [Dev488](DEV488_MOVIE_FRAMING.md)
supplies the pictures for comparing the two modes. The measurements
below come from the repeat on dev489.

| Movie | Seconds | Source frames | Uploaded | Dropped | Audio waits |
| --- | ---: | ---: | ---: | ---: | ---: |
| Studio logo | 15.344 | 230 | 230 | 0 | 0 |
| Introduction | 31.646 | 475 | 475 | 0 | 0 |
| M03 briefing | 108.723 | 1,631 | 1,630 | 1 | 0 |

The decoder reported frame 894 of the briefing 91.132 ms late.
The playback threshold was 66.667 ms. The game skipped that picture,
drew the final one and emptied the audio queue. There was no report
of audio pressure at the drop. These counters cannot prove what
a listener heard. On dev488, still capture was active and the two
opening movies dropped nine pictures in total. The builds differ
in instrumentation as well as recording, so this comparison cannot
assign a cause.

## M03 on the beach

The 765,634-byte autosave identified `M03.lsd` with zero objectives,
matching the state at spawn. The game registered objectives on frames
844 and 1,173. The original EVA menu listed two entries and selected
1001 with a label, status and description. The test returned to the
main menu and selected Quit. The lifecycle log ended cleanly with
zero recovered load failures.

The player moved on 139 consecutive frames, travelled 25.24 game
units and ended 22.21 units from spawn. The test also sent camera
input in both directions. All 1,215 renders closed. The frame records
reported no missing textures, backend errors, stream open failures
or audio write failures.

### How fast the game ran

These are intervals between consecutive timestamps in the console's
M03 frame log. The walking interval starts one frame before movement
and ends on the last frame with a position change above 0.001 units.
The full sample includes time standing still.

| Frames | Seconds | Mean fps | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 375–514, walking | 4.24 | 32.77 | 29.68 ms | 35.07 ms | 42.42 ms | 48.56 ms |
| 1–1,215, whole sample | 31.73 | 38.27 | 25.00 ms | 33.78 ms | 38.16 ms | 57.11 ms |

Of the 139 walking intervals, 18 exceeded 33.33 ms. Two intervals
in the full sample exceeded 50 ms. The M02 video covers a different
scene on an earlier build with recording enabled. These samples
cannot measure a speedup between builds.

## Restoration

The PSTV reported release for all 23 input requests. After Quit,
the test retrieved the session log and four diagnostic files, removed
the temporary slot and restored the original dev478 executable, two
saves, three configuration files and the previous diagnostics.
The hashes matched the preflight copies. The original 134 capture
entries were still present. The title was idle. The private logs,
player files and retail data remain outside the repository.

## Build checks

The [canonical build](../tools/build.sh) produced an ARM ELF, a Vita
executable and a seven-entry package. All 18 manifest checksums and
19 package identity checks passed. The build applied 852 staging patches
without changing upstream files. The campaign link check found 1,637
factories, 38 owner initializers, 40,925 slots and 5,148 overrides.
Vita3K installed the matching executable and stayed closed.

The same movie source passed 42 focused host checks on dev488, including
address and undefined behaviour sanitizers. The canonical build ran
596 tests with one skip. Four further groups passed 5, 32, 1 and 1
tests. The build reused the dev318 integrated host validation log.
The linker still warns about the different enum sizes in the FFmpeg
and game objects and the missing GNU stack note in `crtn.o`.

## Limits

The repeat started at a checkpoint late in M02. The route down from
the roof leaves the lift and front door untested. Finish M03 in the
same session and repeat on handheld. The recorded timings do not
establish campaign performance. Check moving scenes, the edge of the
wider view, subtitles with matching data and gallery playback visually.
The [campaign beta criteria](campaign/BETA_READINESS.md) remain open.
Public packages dev419 and dev433 are unchanged.

## SHA-256 records

| Item | SHA-256 |
| --- | --- |
| ARM ELF | `26ad3673dea4769c86929bc542d7d844ddcd77cc9305e174c22d5df575ea45ff` |
| PSTV executable | `537b6ab01776a250c7f0528038bfa8cd6ebf29dfe9083c52b7b1942b49b662fc` |
| VPK | `bc418d39bf55dab44c8c699f3be22ae7e00d52064d87ef08d7d50b891eaa3adc` |
| Session log | `6cd4c5935b00d386325fb0081c837a4d21eda36b19616a40516d099a7a116922` |
| M03 frame records | `2f5f701c529370e8177b9e81e0288278d56f733e2fe4273935f8ab37fdf6b293` |
| Hardware receipt | `0ce375abccce654e231bb4a16bd7eb7f48c388113c79120b8e271327ba3a2f08` |
| First attempt log | `b790cdeb5e05dbb3fd6218af49a29fbc981a67e0293358aed42a49a0de42895f` |
| First attempt receipt | `bd429c46582ffbd75c46dc6a952c2a2b3b8bc245078dbf2fe8b383d889178e07` |
