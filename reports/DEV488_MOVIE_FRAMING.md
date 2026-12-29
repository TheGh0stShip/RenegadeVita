# Movie display modes · A3.5-dev488

December 28, 2026 · Diagnostic build · PlayStation TV

Press **Square** during a prerecorded movie to see the original
proportions. Press it again to fill the screen. The choice lasts
through the rest of the session. Restarting the app restores the
[full-screen default](../docs/releases/A3.5-dev419.md).

## What changed

All 14 Bink files in the tested PC installation are 800 × 600 at
15 frames per second. A full-width picture on 960 × 544 makes the
image 32.35% wider relative to its height. Original mode
keeps all four edges and places the image in the centre. Existing
black bands in the source stay in the picture. The switch has no
effect on the gameplay camera or in-engine scenes.

The [movie provider](../port/platform/a4_binkmovie_boundary.cpp)
uses the decoded dimensions and the logical screen shape before
rounding for the 320 × 240 upload. The whole physical viewport stays
in place. The projection changes instead because the pinned vitaGL
implementation halves integer viewport dimensions, losing a pixel
at odd widths. The new mode clears the colour buffer to black on
each movie draw. The [game mode manager](../staging/commando/gamemode.cpp)
can draw a dialog between the two calls. A single clear at the start
of a frame could leave that dialog visible beside the picture.

The provider restores the scissor and clear colour before handing
back to the subtitle renderer. Holding Square across a movie boundary
does not trigger another change. A failed controller read preserves
the last sample. A simultaneous skip takes priority.

## What the console showed

The paired PSTV launched the verified executable with recording
limited to still pictures. Three Square presses changed the display
without skipping either movie. For each of the six fitted pictures, all
127,296 pixels in the two 117-pixel margins were black. The central
726 columns contained the picture. Full-screen views filled the width
again. Original mode carried from the logo into the introduction.

| PSTV stills | Movie | Mode | Source frames, counted from zero | Image correlation |
| --- | --- | --- | --- | ---: |
| 2 | EA and Westwood | Full | 74 | 0.9997 |
| 3–4 | EA and Westwood | Original | 149, 225 | 0.9980–0.9986 |
| 5–6 | Introduction | Original | 68, 143 | 0.9943–0.9944 |
| 7–8 | Introduction | Full | 218, 293 | 0.9955–0.9976 |
| 9–10 | Introduction | Original | 368, 443 | 0.9953–0.9979 |

The comparison decoded only the video from both local source files.
It reduced each frame to 120 × 68 greyscale, subtracted its mean and
compared it with both the entire hardware image and the centre crop.
The table gives the best match across all frames. Four previous
dev487 stills all matched full-width playback above 0.995. After
switching back to full width, the bitmap for intro frame 218 matched
the dev487 bitmap byte for byte. The black first picture on dev488
carries no usable detail for that comparison.

The main menu, Single Player, Load Game and M03 all filled the screen
after the last switch. A copy of the [dev487 beach autosave](DEV487_COMBAT_CAMERA.md)
loaded from slot 02. The player moved 10 game units to a rock and
turned the camera both ways. The first objective appeared in the log
on frame 759. EVA selected primary 1000 with its label, status and
description. All 895 M03 renders closed without a reported missing
texture, backend error, stream open failure or audio write failure.
Quit ended the session cleanly. The console reported release for all
20 input requests. All 21 stills and the restored player files,
four diagnostic files and prior 134 capture entries were verified.

## Timing and limits

The logo dropped 3 of 230 frames and the introduction dropped 6 of
475. Both submitted their final picture and drained audio with zero
reported audio waits. The first late frame of the logo occurred
before the first toggle. This run includes screenshot readbacks
and cannot isolate the cause of the dropped pictures.
The [dev489 player test](DEV489_PLAYER_BUILD.md) repeats the
startup sequence with media recording off.

The [host fixture](../tools/movie_subtitle_abi_test.cpp) runs the
controller, movie renderer and original subtitle code with synthetic
graphics and decoder calls. It reproduced the width failure before
the change. Afterward, 42 focused tests passed, including address and
undefined behaviour sanitizer runs. The pure suite passed 1,431 tests
in 190 modules. The incremental ARM package passed 19 identity checks
and 11 artifact checksums. Vita3K installed the matching executable
and stayed closed.

This installation reported no matching subtitle data. Caption
appearance on the console, handheld input and the movie gallery
still need separate checks. The raw pictures, logs and player files
stay private.

## SHA-256 records

| Item | SHA-256 |
| --- | --- |
| ARM ELF | `98c9911e82d877cdb31b0972791c8cb6ac4e82326375d5b0563d72f91b3961b5` |
| PSTV executable | `73c9fc229fd4ab9d8f9c886930731b40783e50cb29944fd54bcc2fd30bbf4c47` |
| VPK | `7912186faa89c396f989190ac59e5295c232bffd3ba547c8758e422f070a6bc3` |
| Session log | `5258f38e4224adc04adc0b8f692e9e831e20ead365a83f0a4cbf65c8cd92e0ae` |
| M03 frame records | `052defc981f621c260c88fee22427b3a86882b1d456ac5154301341f7541e094` |
| Hardware receipt | `108221d6f614ed1110761faf2696b8b34d158c12d2bb19b15fd845dee1e76763` |
| Intro frame 218 on both builds | `3d93aca2f877b58bc3dd32b63ffc06007c929e22b17396bff587d9cdbec448ec` |
