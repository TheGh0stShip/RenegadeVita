# M02 to M03 and the last movie frame · A3.5-dev485

December 28, 2026 · PlayStation TV · Diagnostic build · Alpha

The PSTV continued from a checkpoint before the M02 scientist scene
through the rooftop, mission success, score screen and full M03 briefing.
The game loaded M03 from its original mission data. The test used
short, timed controller inputs. The mission pilot was off.

## What happened on the console

The paired PSTV ran `RNEGA3101` with the executable identified below.
Both startup movies ended without a skip. From the main menu the test
selected Single Player, Load Game and slot 02. The player walked into
the scientist scene from outside zone 400193.

| M02 game frame | Observation |
| ---: | --- |
| 0 | Player control, 22 objectives |
| 257 | Control passes to the scene |
| 1,809 | Player control returns |
| 1,846 | Rooftop position and 23 objectives |
| 2,040 | Movement on the roof, 94 health |
| 2,160 | On the ground near the exit, about 29 health |
| 2,214 | Original Combat mission success event |

The game recorded M02 rank 2 and displayed the original score screen.
Cross selected Continue. The movie finished before the campaign
manager restored its 20-byte state and selected `M03.mix` with
`save=0`. There was no intervening relaunch or second Load Game.

M03 granted control on frame zero. Its 765,634-byte autosave contained
no objectives. The 432 recorded frames show the player moving 9.04
game units from the starting position. Each render closed and the
counters recorded no missing textures, backend errors or failed writes.
The game returned to the menu and exited cleanly.

The 14 private stills include the two-star score and the M03 beach.
On frame 30 of M03 the HUD still said “Objective Accomplished”.
The game reported zero objectives at entry and again at frame 397.
The port's level initialization passes a null pointer to clear the
prompt. The original wide string assignment ignores a null pointer,
leaving the previous text in place. Verify the correction on the
same route before closing this issue.

## Playback on PSTV

| Movie | Duration | Decoded | Uploaded | Dropped | Last picture drawn |
| --- | ---: | ---: | ---: | ---: | ---: |
| EA and Westwood | 15.344 s | 230 | 230 | 0 | 230 |
| Introduction | 31.637 s | 475 | 471 | 4 | 475 |
| M03 briefing | 108.727 s | 1,631 | 1,629 | 2 | 1,631 |

The last column records the source frame submitted to VitaGL at
`glEnd`. Upload counts alone cannot establish that the frame reached
the renderer. The test does not measure the HDMI output or establish
the quality of the audio. All three movies drained their output queues
and reported zero audio waits.

The first logged drops in the introduction and briefing were 67.606
and 73.256 ms late. Both exceeded the 66.667 ms threshold with no
reported audio pressure. The provider samples the remaining drops.
We cannot assign a cause to each one. Diagnostic stills and log
transfers were active. Check timing again without that overhead.
The [subtitle data check](MOVIE_SUBTITLE_RESTORATION.md) describes
why the installed edition has no original subtitle track available
to this provider.

## Why a picture was discarded

Four previous PSTV sessions logged a drop on decoded picture 1,631 of
`R_L03.bik`. It was the only drop in each of those runs. The picture
was between 3.743 and 12.055 ms late, well within the 66.667 ms limit.
The audio queue held 3,978 or 6,026 samples. Before dev485 a queue below
6,144 samples could trigger a drop even after the demultiplexer had read
the last packet.

The [Vita movie provider](../port/platform/a4_binkmovie_boundary.cpp)
now treats the remaining queue as a normal drain once packet reading
ends. Skipping a picture at that point cannot fetch another audio packet.
The original late-frame rule still applies. A different dev462 run
dropped picture 693 at 87.693 ms late with 61,322 audio samples queued.
That case is outside this fix.

There was a second failure in the test for a silent movie. The
[movie mode](../staging/commando/movie.cpp) and
[game mode manager](../staging/commando/gamemode.cpp) can update twice
before a draw. Natural completion could release the texture immediately
after upload. Dev485 records the source picture number on upload and
again after the textured quad is submitted. Natural completion waits
for the latest upload to reach that draw and for audio to drain. Skip
and error handling keep their own exit paths.

### What a player could see

The user-supplied PC install has 14 Bink files. Each has a 15 fps source
time base. A video-only host decode compared the last five pictures of
each at 320 × 240, the port's upload size. All eleven mission briefings
and the finale ended with five black pictures. The EA logo ended with
two black pictures. The intro's last picture differed from its predecessor
at 76,798 of 76,800 pixels. The earlier M03 drop therefore lost no
story content. This comparison measures picture data only.
The [live PSTV gameplay clip](DEV483_PSTV_VIDEO.md) has its own timing.

## Controller route and test limits

The [dev484 checkpoint](DEV484_OBJECTIVE_HUD.md) starts on the upper
floor before the scientist scene. A previous host run followed the
lift and front door. Another host check found the player could walk
off the roof and reach the original exit zone. The drop costs most
of the player's health. This route checks the mission trigger. It
leaves the lift, key pickup and front door unverified on hardware.

A local host input test substituted fixed joystick samples for the
pilot's decisions. It kept the original movement, collision, damage
and mission callbacks. Nine rooftop starts reached mission success
across three stick sequences and three time steps. Reusing the best
sequence before the scene failed at all three time steps because
the player faced another direction. With the corrected stick direction,
16, 33 and 50 ms steps reached mission success from the approach.
The check used the engine's mission result and sampled player positions.
The inactive pilot's terminal position summary was invalid and excluded.
The test executable and its inputs are private. No pilot changes ship.

## Further play and build checks

The original M03 autosave from this run loaded in three separate
host runs at 16, 33 and 50 ms steps. The player died at route steps
14, 14 and 20 of 45 respectively. None completed M03. The remaining
campaign and handheld tests are open.

Two tests initially reproduced the audio queue and final draw defects.
The corrected scheduler passed address and undefined behaviour sanitizer
checks. All 51 focused checks and 1,431 pure host tests in 190 modules
passed. The canonical ARM diagnostic build reused the dev318 M00 host
validation. All 18 artifact checksums and 19 identity checks passed.
The seven-file package installed in Vita3K with the matching executable.
The emulator stayed closed.

The PSTV is idle again. The previous dev478 executable, saves, settings
and diagnostic files were restored and verified. No player download
changed. No handheld was used.

## SHA-256 records

| Item | SHA-256 |
| --- | --- |
| self | `ec0d21517af7d4091c4c0639d00281b6c828440b188a05e17882d3334f64a430` |
| vpk | `dcbce95cc1da21e20ad0da9a3ac07ef9d9e7218d837ca8851400203e568e5a48` |
| elf | `b50f88643c2301853539a81521074573d051454a64afa63d1e463f27611b747b` |
| approach | `a89e1ce98d15833ae8742114e87d12c0bef4b2406e5229fc3f0ce23d4f661fc4` |
| M03 autosave | `744289c98773b0ffd5a20cfe2b19bbdbb0808b870f2d1915bae1643647ec56e3` |
| session | `1e9d3441d34e56e6230cf36c1c1c4262e5bc330813bf03c9a01bdafd6596c2b8` |
| flight | `4f53b528f3a15d7078b3d2d3aa756f294d5c460eac22bad6d28cfc51613826e9` |
| receipt | `86801b397a02c067ae79d441a288ebf36fac9c42c046b1bd1336f6f9c8fd738d` |
