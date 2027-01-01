# Dev552 · LAN doors, terminals and round results

January 1, 2027. Development build. [Dev541](../docs/releases/A3.5-dev541.md) remains the public alpha.

## Walking through the door

The server simulated the door, but the port skipped the original network object update that tells clients about state changes. The player could cross while the joining console still drew closed panels. In the same Field replay on the old code, door 1560503 moved only on the server. Restoring `NetworkObjectMgrClass::Think()` after the simulation and dialog steps lets the original static network objects publish changes. Collision, animation, packet layout and authority stay with the engine.

| Test | What we saw |
| --- | --- |
| Dev551, PS Vita hosting Field | The PS TV client saw the Airstrip door split, open before crossing, and remain open looking back from outside. The client later left and rejoined on Walls. |
| Dev552, PS TV hosting Field | The handheld's USB video shows the two leaves separating and revealing the exterior. Both devices recorded the same transition for 1560912. This take stops inside. |
| Dev552, PS TV hosting Walls | The host walked through the refinery exit, moved away until the door shut and went back in. The handheld imported all five recorded changes for 1556231. |
| Dev552, both maps | Eleven exported door transitions matched eleven successful client imports in order. Neither device compiled a new shader in the observed windows. |
| Two-process host replay | On Field, Walls and City the server and client saw the door move, open fully and close. The replay also exercises the original announcement path. |

Only the PS TV has a visually confirmed traversal. The handheld's temporary control profile assigned secondary directions to the D-pad for the test. Several remote taps did not produce movement. The PS TV host left first at the end of Walls. The handheld handled the lost connection and both returned to the LAN list.

The original applications exited cleanly. The local supervisor stopped during handheld restoration. Resuming the verified restore completed successfully. The original executables, 29 tracked files on the handheld and 23 on the PS TV matched after each trial. Temporary profiles, server settings and test files were removed. The private USB clip of the handheld door opening contains 660 video frames and stereo audio over 11.5 seconds. Capture timing measures the stream. Game frame timing requires separate instrumentation.

## Graphics and audio

- Nine stock purchase terminal names and three door texture names keep the top DDS level. The handheld selected level zero on the 256 × 256 door and three tested terminal surfaces even with a two-level reduction elsewhere. Native detail still depends on the source image. Check other terminal types and viewing distances.
- The results banner uses the original vertical field of view on its own camera. The outcome, reason and next map use the center of the result area. The full Nod banner and bottom controls fit the screen on both devices. The GDI result still needs a visual check.
- A first hit can now trigger an announcement immediately. A building and the harvester have independent cooldowns. A joining client ignores initial health and later forwards a replicated drop in harvester health or shield strength to the original refinery. The server retains its harvesting AI.
- The host replay saw one factory warning and one harvester warning on the affected team. Repeated hits and healing did not add warnings. Hardware created voices for reports 1474 and 1572. These do not establish that a player heard the two attack warnings. Retain a live damage test with game audio.

## Validation and limits

- All 974 staging patches applied. Five network probes and 72 focused tests passed, including the four checkpoint checks. The clean suite passed 2,510 tests across 464 modules. The separate sanitizer runs passed 84 address/undefined behavior probes and five thread probes.
- Dev551's first suite flagged missing development definitions for two diagnostic sources. Dev552 corrects both and the device logs contain the new events.
- The standard build reused the pinned historical compatibility log. Current source checks, the independent clean run, the tutorial audit and artifact checks ran separately. All 19 identity checks and seven Vita3K install checks passed. The emulator was not launched.
- A TT 4.8 PC joined [dev550](DEV550_LAN_JOIN.md). A separate unmodified Windows 1.037 launch failed at startup even without arguments. Both directions with a stock PC, the remaining multiplayer checks and campaign beta gates are open. This build adds no co-op campaign or configurable bots.

| Artifact | SHA-256 |
| --- | --- |
| ARM ELF | `762a8188b213f45b8ebc4bf7311a36a873c9b66bba9f0837b137bd385a919a19` |
| SELF | `7b67c79fa09f3ca9c60d7f87c875df31203250f422c4b031b9769dfdca810ac0` |
| VPK | `762e3aef41651103353cbfe02055def995c62f26fc885c2286b2cc7fae5a588f` |
| Shader pack | `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903` |
