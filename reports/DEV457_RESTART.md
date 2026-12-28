# Dev457 · Restart and campaign navigation

December 28, 2026 · Internal alpha · [Campaign beta checklist](campaign/BETA_READINESS.md)

## What Restart loaded

On dev456 the PSTV started a saved M07 game with three objectives.
After the original mission failure at frame 7,075, dialog 197 opened
on Restart. One 125 ms Cross press on ready control 1226 resumed the
original owner. The direct loader opened `M07.MIX` and `M07.ldd` in the
same process. The second world returned control at the same frame
number with one pending objective, 709. EVA confirmed that row. The
player had 100 health at frame 7,080. The game quit cleanly after
7,229 frames. The previous [Load Game test](DEV456_LOAD_REQUEST.md)
restored the slot and all three objectives.

On dev457, a saved M03 game started with three objectives. The
player died at frame 372. The game opened dialog 196 at frame 536,
and one 125 ms Cross press selected ready control 1224. The direct
loader opened `M03.MIX` and `M03.ldd` in the same process. Control
returned at frame 536 with zero objectives. At frame 600 the new
player had 100 health. The first objective appeared at frame 1,346.
EVA showed primary 1000 pending.

Both tests used an otherwise vacant slot 02. Each run had one
initial save selection, one mission restart, no game save writes,
one clean exit and a verified idle title. After the temporary copy
was removed, both original saves and three configuration files
matched their backups. No handheld was accessed.

The [report tool](../tools/restart_memory_report.py) now distinguishes
death dialog 196 from failure dialog 197. It checks the initial slot
against both direct loader records, then the requested archive against
the actual mission and dynamic data files. Control can return after
the reload frame. The activation and control frames must agree, with
ordinary input selected. Each new world starts its own displacement
measurement. The tool rejected the M07 Restart trace as a player death
and rejected the explicit reload trace as a Restart.

### When the metadata read fails

The [original loader](../staging/combat/combat.cpp) starts with the
selected filename in both name buffers. A separate metadata read
normally replaces one with the level name. A missed read can leave
the slot there even when the subsequent full load succeeds.
[Core_Restart](../staging/commando/combatgmode.cpp) later uses this
retained name after destroying the old level.

The [native load boundary](../port/platform/vita/a31_vita_runtime.cpp)
now verifies the decoded level against the selected archive before
post-load processing. It repairs the retained name only when it still
equals the exact selected slot. A different mission, a different slot
or invalid level data follows the existing failed-load cleanup path.
The [regression](../tools/test_fail_and_retry_flow.py) also covers
tutorial names, case differences and unrelated fallback paths.

A private host build omitted only the preload metadata query,
then ran the original full load and the native binding function.
The M02, M03 and M07 controls began with the correct name.
All three simulated misses left the slot as the restart name before
the correction. The check rejected a mismatched M09 archive in all
six runs. The correct archive then matched the retained level and
each save passed 120 cold frames with identical input bytes. The
miss was simulated only on the host. No fault injection or test
counter is present in the VPK.

## Pilot navigation

The [pilot](../port/developer/campaign_pilot.cpp) asks the original
pathfinder to solve for the current body's shape and turning radius.
After losing a vehicle it could still follow a route computed for
that vehicle. In nine unassisted tests, all five sampled path
evaluations on foot in every run carried the vehicle flag. Changing
bodies now releases the path, returns both outstanding path requests
and clears the previous retry delay. Staying in the same vehicle
preserves the route.

| Host run from three occupied M02 checkpoints at three frame intervals | First five walking samples using a vehicle path | Reached 400187 and survived a 120-frame cold reload |
| --- | --- | --- |
| Before, with test counters | 45 of 45 | 3 of 9 |
| With the correction and counters | 0 of 45 | 4 of 9 |
| Rebuilt dev457 host | Counters removed | 4 of 9 |

Both corrected runs reached the checkpoint on the same four pairs of
save and playback timing. Two previously successful pairs stopped
earlier. The sample demonstrates correct path ownership. It cannot
establish a higher completion rate. No mission route, original
pathfinder, player controls or player-build assistance changed.

## A fresh profile across saved games

One unassisted campaign carried M13 rank 4 and M01 rank 3 into M02.
The original player ID and both ranks survived each checkpoint below.
The first three saves used the dev456 host. The last three used dev457.
Each row passed the full state comparison and 120 frames in a new
process with the pilot off. The two final saves came from separate
replays of the same goal 23 checkpoint.

| M02 route goal | Interval | Saved state | Private save SHA-256 |
| --- | --- | --- | --- |
| 11 | 33 ms | Occupied driver seat, 11 objectives | `ccc5f15a31151ff7df7056ba890bffeb001a7ac3c94ee21b8997b386afb13b2b` |
| 13 | 33 ms | 400187, secondary 211 pending | `7db7fc5637190e47fbee0a462c6310d3f7b9e7a77f0faf92d319f2735df3f8ef` |
| 18 | 50 ms | 401982, 211 complete, 203 pending | `ce43002b308f40fd36825ecbbc74ee7112d9f545e23ab518d8d9366d2711a25b` |
| 23 | 33 ms | All 18 objectives retained, no keys | `ee442be71d20a4bd8c193a7637877956ae07f4a49fa971ae4ee99643f37d2367` |
| 25 | 16 ms | Primary 203 complete, key 6 present | `0a86ece559ca5e46a69864a73e48251a0d8bffb82381c4fe58e0f4b557c5b605` |
| 27 | 16 ms | 405117, same key and objectives | `d4345c3e471ff67fd865779427a031e20089c9046ce18f766f018903db4f1622` |

The [paired save check](../tools/check_m02_dam.py) verified that
only primary 203 and key 6 changed among the checked player, key and
objective fields from goals 23 to 25. Goal 23 also reloaded at 16 and
50 ms. Eight of nine initial continuations stopped at the next goal.
The ninth reached 405117 and died before 400192. All ten subsequent
attempts from goals 25 and 27 stopped before 400192. Six used fixed
steps and four used repeating intervals.

## Four fresh campaigns on dev457

All four unassisted host runs used the original campaign order with
up to ten restarts per mission and no saved start. Each finished M13
with rank 4 and carried its M01 rank into M02. The 32 M02 attempts
include ordinary restarts within each of the four processes.

| Step | M01 restarts | M01 rank | M02 attempts | Furthest completed M02 route goal |
| --- | --- | --- | --- | --- |
| 16 ms | 1 | 3 | 11 | 27 on attempt 2 |
| 33 ms | 1 | 2 | 11 | 27 on attempt 5 |
| 50 ms | 1 | 2 | 2 | 23 |
| 35, 33, 37, 36 ms repeating | 3 | 3 | 8 | 23 |

The 16 and 33 ms runs completed 203 and reached 405117. Both
ended that attempt before 400192 and later exhausted retries.
The 50 ms and uneven runs stopped at route goal 24. No profile
reached M03. These are host pilot outcomes. They leave ordinary
player completion open.

## The M03 comparison follows the file

Five standalone dev455 saves were each loaded on the dev456 host at
16, 33 and 50 ms. Each trial used an isolated profile and the original
comparison file. The input save hashes were unchanged.

| Interval when saved | Files | 16 ms reload | 33 ms reload | 50 ms reload |
| --- | --- | --- | --- | --- |
| 16 ms | 1 | Pass | Pass | Pass |
| 33 ms | 3 | 3 failures | 3 failures | 3 failures |
| 50 ms | 1 | Pass | Pass | Pass |

The mismatch occurred before the first simulation frame. Player ID,
key mask, health, objectives, observers, world objects, static objects
and conversations matched. One inventory value changed from 0 to 12.
The strict comparison remains in place. The matrix isolates the failed
files and leaves [retail behavior](campaign/M03_READINESS.md) open.

## Build and hardware evidence

The 347 focused tests passed. The restart and pilot C++ regressions
ran under ASan and UBSan. The failure suite now runs in the sanitizer
group. All 1,428 tests in the 190 selected Python-only modules passed.
The [canonical build](../tools/build.sh) reused the dev318 integrated
host log. Current test groups passed with 588, 5, 32, 1 and 1 tests.
The build verified 833 ordered patches and completed 711 ARM steps.
All 18 checksums matched. The seven VPK entries comprised the
executable and standard title metadata and artwork. The installed
Vita3K SELF matched. The emulator stayed closed.

| Item | SHA-256 |
| --- | --- |
| Host | `7927aa528678349d05440cfbd8e2ec1539121206370d10664537af1b7f58300a` |
| ELF | `263ad5441825150ee1d3313bcb481b10082e1a13545684d2447b97de157dbdb8` |
| SELF | `09e016ab4cee8084e8b333f4ccb0222fc809ebfede94a5518dacbadee5914bdd` |
| VPK | `fc0118159dfb5421b628899de92709fc7eaa591e874b73a231def5faf71da87c` |
| Dev456 M07 Restart receipt | `100e00bec08acbdc4c5821265d746fa54eb3b4c861e4b4465e31b5529a2ceba5` |
| Dev456 M07 Restart session | `021d2c72dc336d6954dc85364a393609eb9602e50ce3a682e4a4f4045448a41c` |
| Dev457 M03 Restart receipt | `cb1cf1ed032d75ee0d79358cf431a9cb8d4b34ecde44618904c8380a2d53374d` |
| Dev457 M03 Restart session | `0d4acfe2b82f3f91314825a9b109cec6775c3094033df11834fe22a44cedea1b` |

Private saves, logs and diagnostic binaries stay outside GitHub.
The handheld, visible presentation, audio and sustained play remain
unverified for this candidate. Public downloads are unchanged.
