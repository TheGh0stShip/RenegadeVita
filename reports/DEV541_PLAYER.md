# Dev541 · Player build on PS Vita and PlayStation TV

December 31, 2026 · [Release notes](../docs/releases/A3.5-dev541.md) · [Install guide](../docs/INSTALLING.md) · [Campaign checklist](campaign/BETA_READINESS.md)

Both consoles loaded an M05 save and returned to the menu through EVA using the exact `eboot.bin` from the public VPK on existing installations. The [PS Vita screenshots](../docs/HISTORICAL_SCREENSHOT_TIMELINE.md) show the briefing, gameplay and the pending objective. Fresh installation on hardware, a full unassisted campaign, suspend and resume, and extended restart testing remain open.

## Package

The [source used to compile dev541](https://github.com/TheGh0stShip/RenegadeVita/commit/3054ad68248301121b474f224607caf05bfec3cd) contains the [dev540 engine changes](DEV540_TEXTURES_AUDIO_AND_WEATHER.md). The public build disables development checkpoint launches and the tutorial demo. Frame profiling starts off. The seven-file package contains the executable and application metadata. It expects the two original TTF files alongside the retail Data folder. It contains no fonts, game data, saves or diagnostic captures.

The canonical build reused retained host validation. Its 611-test suite reported one skip. Four further suites ran 5, 32, 1 and 1 tests. All other reported tests passed. The build checked 950 ordered staging patches, completed 711 ARM build steps and passed 19 identity checks. All seven installed files in Vita3K matched the VPK. The emulator was left closed.

| Artifact | SHA-256 |
| --- | --- |
| VPK · 6,790,694 bytes | `966d26372fd0f5bd2dbdc36fef52f53d85b5551743d02785f726a31a83b98a0b` |
| Packaged executable | `bcf7f3d33805323692015e94d02a64f054a138ddb5884c54845133b1f17a6910` |
| ELF | `c06d684ec04293f38d5653409af75c1292cbe55011b741cb1a6340538b675995` |
| Compressed fixed-function shader table | `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903` |
| Developer shader ZIP | `137b2b99a3334905424ee5db743e3dbf1252953763a71119d6e20f2a1d61f9e7` |

## Physical checks

In the first test on each console, the game identified the device, completed both intro movies, loaded both loose fonts and passed glyph probes for all 15 text styles. The frame profiler was off. Neither initial session reported a render error or a recovered load failure. Both initial sessions ended through the game’s Quit dialog with a clean lifecycle record.

| Console | What the check covered | Restoration |
| --- | --- | --- |
| PS Vita | Four button presses. The 83-second USB recording shows the main menu, Single Player, the return to the main menu, Quit confirmation and LiveArea. It contains stereo 48 kHz audio. | Restored the original executable, verified 29 tracked files and removed the two temporary loose fonts. |
| PlayStation TV | Fourteen button presses. Single Player → Load Game opened a temporary M05 save in slot 02. The engine returned control, ran 767 frames and opened EVA. Exit returned to the original menu, then Quit ended the title. | Removed the temporary save, restored the original executable and verified 23 tracked files. Existing retail fonts stayed in place. |
| PS Vita · [follow-up 05](USB_STREAMING_20261231.md#m05--deadly-reunion) | Loaded slot 02, ran 2,162 game frames and returned through EVA. The final Quit dialog remained open after two remote Cross taps. The test stopped the title. | Verified the original executable and 29 tracked files. Removed the temporary save, loose fonts and FPS flag. |
| PS Vita · [follow-up 06](USB_STREAMING_20261231.md#m05-briefing-on-usb) | Loaded the same save, ran 1,305 frames and returned through EVA. One remote Cross press at the final dialog quit cleanly. | Verified the original executable and 29 tracked files. Removed the temporary save, loose fonts, FPS flag and loading override. |

All three M05 recordings had intermittent dark frames during loading. More frequent redraws in run 06 added about two seconds to loading and left the longest gap unchanged. A direct view of the handheld screen and a test with physical buttons are still needed.

The PSTV check used no movement route. Its frame times cannot predict gameplay performance. The final mixer counters show 6,734 buffers written with no failed or starved writes. One entry in the shared resource list failed preparation and 15 sound prefetches were unavailable. The log alone cannot establish complete audio or visual fidelity. The [earlier performance comparisons](DEV540_TEXTURES_AUDIO_AND_WEATHER.md#handheld-comparisons) used separate development builds and saved settings.

One external handheld test record incorrectly labels its admission step as PSTV. The paired device, running title check, in-game model log and USB recording independently identify the handheld. The original record remains unchanged.

## Shader coverage

The executable contains the same 84,344-byte compressed table and [1,386 programs](../docs/SHADERS.md) as dev433. The separately downloadable ZIP matches the tagged export byte for byte. On both systems the renderer loaded 39 frequently used programs and linked 83 combinations. PSTV unpacked all 30 blocks during M05 loading. The M05 summary recorded two additional links, no disk loads and no compilations. No new cache keys needed importing.

The initial handheld run covered the opening set only. Handheld runs 04–06 unpacked all 30 blocks. Runs 05 and 06 each recorded two M05 links, no disk loads and no compilations. No new shader keys were found.

| Private session log | SHA-256 |
| --- | --- |
| PS Vita | `4ede360a1a541b07529506f32b942c57bbcf90fc75500c8aadb55fb4b47bab86` |
| PlayStation TV | `df215c5cbe1c0b125250e999328e0f4f03a70fa9b09a944c39b4a539fc28835c` |
| PS Vita · follow-up 05 | `c27274f063ed3519f91c93406490fa4f292c813ea2bd344cdbf8ab35542dce08` |
