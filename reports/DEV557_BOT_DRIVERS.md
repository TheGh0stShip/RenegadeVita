# Dev557 · Bot drivers, classes and refinery traffic

January 2, 2027 · Internal development build · [Player setup](../docs/MULTIPLAYER.md)

A player reported rifle-heavy teams, a Nod soldier loitering at the refinery and drivers who piled into harvesters and never fired. In a replay of the older build, **none of 60 driver and vehicle pairs fired**. The same 24 test rounds on Practice, City and Field recorded **54 of 103 pairs and 4,348 shots** with the new behavior. The change affects the shared host AI for Practice and LAN. Server scripts still own scripted units.

## What changed

* Drivers keep a target while following a path. Combat still selects the actual gunner, tests line of sight and runs the original vehicle actions. A seat change cancels only a move issued by this bot. Human control, passengers and server-managed vehicles keep their existing rules.
* Two of every seven team roles can drive. Drivers can order at another terminal if their factory has no counter. They give the factory time to finish its first harvester and keep a slot available for a human order. Other roles try more of the classes they can afford.
* Guards use exterior positions when no patrol is available. A second bot can cover a repair. Engineers try the sides of a blocked panel. Drivers test the space their vehicle needs before passing a friendly harvester and can back out on a slope. Stalled infantry can retrace recent steps.

## LAN on Field and Walls

The PS TV hosted. The Vita joined from the LAN browser. The host selected eight extra bots on the Host Game screen, leaving four normal player slots. Both devices showed two people and four bots per team during Field and after loading Walls. Both tests used the original match timer. Frame profiling and automatic screenshots were off.

The first run started at zero credits. Two bots drove at the same time. The session ended early, before the host recorded any vehicle shots. For the repeat, a temporary four-minute preset gave players 400 starting credits to allow earlier purchases. The VitaStream picture showed the live Field client, the result screen with GDI winning 304 to 203, and the new world after the map change.

| Host observation | Nod shots | GDI shots | Windows with both teams firing |
| --- | ---: | ---: | ---: |
| Field | 217 | 181 | 4 |
| Walls | 155 | 191 | 3 |

These counts come from consecutive observations of the same bot driving the same vehicle, sampled every 300 game frames. The Walls total includes the remainder of the round after the Vita left. The host then cycled back to Field.

**Rejoining failed.** The Vita chose Quit in the C&C menu on Walls and returned to the LAN browser. When the PS TV was back on Field, the server refused the Vita with “game is full.” It still had eight bots and just one human. The server had announced 12 total slots at startup and saved four human slots in the preset. In a two-process reproduction, the server had eight bots, four peer slots and 12 total player slots after the client left. Calling the original round-end handler reloaded the four-minute game length from the saved file. The peer count stayed at four and the player limit dropped to four, leaving no room for a human. The eight bots remained active. Track this as a [multiplayer beta blocker](campaign/BETA_READINESS.md).

Both games exited through Quit. The handheld monitor stopped early. A direct paired restore on Vita and the host restore on PS TV verified the original executables, all 29 and 23 tracked files respectively and all 70 button releases. The 39 Vita and 40 PS TV shader cache windows recorded no new compiles, link failures or missed events.

[Dev541](DEV541_PLAYER.md) remains the public alpha. The separate [TT inventory](TT_PATCH_INTEGRATION.md) has 94 matching names out of 2,090. Proposed additions need individual behavior checks.

## On the consoles

Both consoles went through Multiplayer Practice from the main menu at 24, zero and eight extras, in that order. A VitaStream view confirmed the team screen and entry into the game on the handheld. A few remote handheld button taps did not advance the menu. The counts below come from the game. An extra player slot here means one additional bot. At zero the map still had about 14 awake soldiers on average.

The profiled windows cover frames 1,801–3,600 after loading. Each p50, p95 and p99 is the median of 15 consecutive 120-frame percentiles in milliseconds. Worst is the single slowest frame. Misses count p95 windows over 33.33 ms. The test used the spawn view. The handheld faced the Hand of Nod for all three tests. PS TV spawned on GDI at zero and Nod with added players. Spawn, traffic and the time spent choosing a team can differ. These samples describe player cost under profiling. They cannot isolate the speed impact of this change.

| Device | Extras | FPS | p50 | p95 | p99 | Worst | Misses |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Vita | 24 | 22.34 | 44.49 | 52.79 | 54.63 | 97.79 | 15 |
| Vita | 0 | 37.64 | 26.89 | 32.15 | 32.98 | 39.31 | 2 |
| Vita | 8 | 31.50 | 30.39 | 36.28 | 37.97 | 50.55 | 15 |
| PS TV | 24 | 19.26 | 50.75 | 62.29 | 64.97 | 84.49 | 15 |
| PS TV | 0 | 35.05 | 28.07 | 33.53 | 35.09 | 39.72 | 8 |
| PS TV | 8 | 27.29 | 37.15 | 43.35 | 44.52 | 51.97 | 15 |

The game also sampled each extra player every 300 frames for the whole round. The next table counts distinct character classes on foot and active drivers across both teams. The peaks can occur at different times. The shot counts are lower bounds.

| Device | Extras | Samples | Peak classes | Peak drivers | Nod shots | GDI shots |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Vita | 24 | 18 | 11 | 4 | 204 | 604 |
| Vita | 8 | 23 | 8 | 2 | 280 | 157 |
| PS TV | 24 | 17 | 13 | 5 | 282 | 465 |
| PS TV | 8 | 22 | 8 | 2 | 269 | 150 |

The slow frames were CPU-bound. With 24 extras, median CPU time in the frame-load windows was 45.70 ms on Vita and 52.62 ms on PS TV. GPU time was 6.76 and 6.77 ms. Across the two views the physics update averaged about 9.3 ms per frame, up from 2.9 ms at zero. Submitting meshes took about 13.2 ms at 24 and 12.1 ms at zero. Physics and draw submission are the next targets. The measured heap in use peaked at 76.98 MiB on Vita and 81.44 MiB on PS TV in the 24-bot windows.

Both consoles returned through Quit after all three rounds. The two local monitoring processes ended early. The titles kept running. Direct, paired restoration verified all 29 handheld and 23 PS TV files, including the executables and saves. There were no new shader compiles or link errors in 32 handheld and 27 PS TV cache windows.

## Host evidence

The host used the original game with local retail data. It ran ten cases on each of 14 maps for two rounds per case, then repeated them with the human on the opposite team. All 280 cases passed after repeating the full swapped set. The first swapped run passed 139 of 140. In the second round on Volcano the large HUD font loaded, but the comparison surface returned a zero size. The isolated repeat and another 80,000 reopens on Practice and Volcano passed. The cause remains unknown.

| Test | Rounds | Both teams fired | Mean total peak drivers per round |
| --- | ---: | ---: | ---: |
| Eight extras, ordinary income, 15,000 frames | 56 | 56 | 2.00 |
| 24 extras, team exercise, 7,200 frames | 56 | 56 | 5.54 |
| 12 extras, zero starting credits, 15,000 frames | 56 | 54 | 3.89 |
| Eight extras, short team exercise, 3,600 frames | 56 | 32 | 2.00 |

The host samples every 30 frames. A shot counts only when the same driver is also the gunner and the same vehicle and selected item show an increase in rounds fired between successive samples. Swaps, exits and resets can hide shots. The driver column sums each team's peak, which can occur at different times. The longer ordinary Practice runs saw four distinct classes on each team. A short match can end before a vehicle reaches the opposing team.

On Practice with eight extras, the longest slow spell within eight game units of a friendly harvester lasted two sample intervals, about 0.96 seconds at the fixture's 16 ms step. In the exercise with 24 added players the initial Mesa blockage fell from 65 to 11 intervals after changing the slope check. On Field a zero-credit match still recorded 33 intervals. Proximity and slow movement can include intentional stops. The test does not establish that all traffic clears on every map.

## Validation

* The strict host run passed 2,541 tests in 466 modules. All 84 ASan/UBSan probes, five TSan probes and nine two-round ASan/UBSan cases passed. The latter cover four, eight and 24 extras on Practice, Mesa and Complex. The two menu layouts each passed two sanitizer cycles. The script check exercised 1,718 factories with 2,393 saved fields.
* Two separate host processes played Field with 12 extras starting at zero credits and with 24 extras. The longest observed driver update gaps were 60 and 30 simulation frames respectively.
* The packaged ARM executable passed the callback check for 41,175 slots, 19 identity checks and a comparison of seven installed Vita3K files. The emulator stayed closed. The canonical build retained the historical dev318 host log. The host results above come from fresh runs against this revision.
* The private development VPK is 7,039,117 bytes and excludes retail fonts and data. It includes the same 1,386 shader binaries as dev556. No public package was changed.

| Artifact | SHA-256 |
| --- | --- |
| Matrix host | `15892021aa5e74e33ef6edbdab030ede11edd1fd3ce892cb2fbc9343003b11e8` |
| Patch registry, 997 entries | `afceaadfb61bda831b89407f24c625c99d4c2b8eb85a198c8d0117bd849d8f62` |
| ARM ELF | `7f0ab5d8b2de0cae560d4a4264252a833427679a8f71702b15835edb211efc75` |
| Installed SELF | `c4240d806eb98fe0d43402f6ab3cc2976ddacae143f2665d199412452e2c655a` |
| VPK | `c6e53ae366ef6abb14afc4b34ae22c5afd63f8c294d4b086010189bc85b9227e` |
