# Clearing help text between missions · A3.5-dev486

December 28, 2026 · PlayStation TV · Diagnostic build · Alpha

On the [previous run](DEV485_MOVIE_PLAYBACK.md), the M02 message
“Objective Accomplished” appeared over the M03 beach. The same
transition on dev486 showed the beach without that message. Both
captures show the same viewpoint, reticle, radar and health display.

| What the PSTV showed | Dev485 | Dev486 |
| --- | ---: | ---: |
| M02 scientist scene takes control | Frame 257 | Frame 257 |
| Control returns | Frame 1,809 | Frame 1,807 |
| Rooftop with 23 objectives | Frame 1,846 | Frame 1,843 |
| M02 success | Frame 2,214 | Frame 2,226 |
| Stars on the score screen | 2 | 2 |
| M03 objectives on entry | 0 | 0 |
| M03 beach still | Frame 30 | Frame 31 |
| Previous mission's message visible | Yes | No |

Both runs started in Single Player → Load Game → slot 02 on
`RNEGA3101`. They used the same checkpoint and timed controller
inputs with the mission pilot off. The route left the rooftop by
dropping to the ground. The lift route still needs a hardware test.
The change was visible in the captured image. Zero objectives alone
would not establish that the HUD had cleared.

The M03 briefing lasted 108.719 seconds. The provider uploaded all
1,631 pictures, submitted the last one to VitaGL and drained the
audio queue. The logo and introduction also completed with no
reported drops. These are counts from this run. The diagnostic
stills do not cover the movie itself.

M03 created a 765,634-byte autosave and accepted movement. Across
427 recorded frames the player moved 9.02 game units. Each render
closed and the counters reported zero missing textures, backend
errors or failed writes.

### Why this run cannot verify Quit

The host monitoring process stopped during the M03 briefing. After
checking the paired device, active title and executable, the observer
reconnected. The verified session log covers one launch. It records
the completed briefing, M03 loading, movement, and the request to
leave through EVA.

The resumed host script lacked the variable used to identify the
main menu. Its recovery handler stopped the title during menu
initialization. There is no clean application exit record. The
earlier [dev485 run](DEV485_MOVIE_PLAYBACK.md) exited cleanly.
A [separate PSTV test](DEV487_COMBAT_CAMERA.md) verified normal Quit on
dev486 after reloading M03. The handheld HUD check remains open.

All 16 input requests reported release. The console was idle when
the original dev478 executable, two saves, three settings files,
four diagnostic files and prior capture listing were verified.
All 13 stills matched their transfer hashes and remain private.
The public downloads and the [dev483 video](DEV483_PSTV_VIDEO.md)
are unchanged.

## What changed in the port

The original `CombatManager::Pre_Load_Level` passes a wide empty string
to clear the previous message. The [port patch](../port/patches/combat-a31-gcc15.patch)
had changed the argument to a null pointer. The
[wide string assignment](../staging/wwlib/widestring.h) ignores null.
The [HUD setter](../staging/combat/hudinfo.h) marked the text for
redrawing anyway. The result was a fresh display of an old message.

The [level loader](../staging/combat/combat.cpp) now passes a
zero-terminated, empty `WCHAR` array. This is the same representation
used by the script command to clear help. Only the port's handling
of this call changed. The original string class, objective scripts,
help durations and renderer remain unchanged.

## Checks before deployment

The [HUD test](../tools/test_hud_text_build_once.py) previously
treated a null assignment as a clear. With the mock corrected to
follow the engine, the test reproduced the failure before the fix.
It now runs the staged level reset with an undrawn message and
with a message already on screen. It checks that the next render
shows no old text, releases the previous texture and accepts a new
message.

All 41 focused checks and 1,431 pure host tests across 190 modules
passed. The HUD harness used address and undefined behaviour
sanitizers. Staging applied 851 patches without fuzz. A separate
replay reproduced all three intermediate `combat.cpp` checksums
when the text change was reversed. No other staged engine file
changed.

The incremental ARM diagnostic build passed 11 artifact checksums
and 19 identity checks. The VPK had seven application files.
Vita3K installed the matching executable and stayed closed. A
separate ARM compile of `combat.cpp` with development checkpoints
disabled passed. The last full canonical build was dev485.

## SHA-256 records

| Item | SHA-256 |
| --- | --- |
| elf | `d951d13bc5be16190d6e8b964fc244ec1805400975dc92232f7ba6d9b2c02609` |
| self | `6414c6fdd9231f37c5593a3c4a9e7514a6438ac41be0da4db3e8f09b91ef56ac` |
| vpk | `8a87c4c8fd5c0efc6dd891149980365045eb5394d0071ae7b03d41af3ccd6656` |
| ARM combat object with checkpoints off | `c10fe0bd19cb5b351e4e9c8479ba415e810429c322b2ba6aa588eef570de3ee1` |
| approach | `a89e1ce98d15833ae8742114e87d12c0bef4b2406e5229fc3f0ce23d4f661fc4` |
| session | `1ec84d76b6a49d5824b966d930a2001615ac35944adf3ae0e6bbc449d4f9e2f3` |
| flight | `c82edfe65053fe0267c0502a0427eba8e762106ddc1cfaab847d9c8dc0b3576f` |
| receipt | `144ecec42ea8903981f8c615ae6a0e7737866b07579c0866d74f4ef751186c1c` |
| Dev485 beach still | `a103e63a9cc50399f77c3351572f195e74996f22ae9e3d16edef31655f722593` |
| Dev486 beach still | `c088eea051b0f36093ac0fc3249ee83cf6d1f25bea9d9c4b66b916589bd397d4` |
| M03 autosave | `b4b5206dd27eeedb3b79e22014909db63099f68ddaa46e6a101351207591f270` |
