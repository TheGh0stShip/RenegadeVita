# Tiberian Technologies patch integration

## January 2, 2027 · Scripts 4.8 Update 4 on dev560

The port can join some TT sessions. A server can run scripts that never execute on a connecting Vita. Hosting that map locally is a separate test.

### What the native build supports

* **Multiplayer Practice** and **Multiplay LAN** use the same match AI. The host assigns roles, buys upgrades through the original purchase system, coordinates repairs and responds to team radio. Map authors can use `MS_AI_Rally_Point` and `MS_AI_Patrol_Point` to guide groups. Host tests supply those points because the 27 maps we checked have none. The remaining MS_AI controller and objective scripts still need work.
* The original provider recognizes 101 additional JFW event scripts and `JFW_Cinematic`. Host tests call the event handlers through a recording command table. The original cinematic player resumes a paused scene and accepts one start signal after reload. Rendered scenes, audio delivery to other clients and complete behavior on custom maps require more testing.
* Dev560 adds 12 startup and message handlers and 11 selectable triggers for objectives, map reveal, HUD text, radar and mission results. The [host fixture](../tools/host_a30_definitions/tt_objective_events_probe.h) checks their commands and saved timer fields. A local `JFW_Start_Timer` event carries its settings only through the original synchronous callback. A delayed or remote event cannot recreate those settings. Custom-map behavior on consoles remains unverified.
* The client accepts TT team visibility values 0, 1 and 2. We inferred the team rule from TT's public enum. Team hiding stays independent of animation and script visibility. Unknown visibility values still fail preflight. Radar shapes 5 through 12 use the stationary marker until matching artwork is available.
* TTFS mounts the winning copy of a repeated archive once. A nested MIX member can use a relative folder. The loose cache remains flat. Retail mount order stays intact. Bad member ranges are rejected. Tests cover seek, priority, remount, malformed records and the aggregate index limit.

Tiberian Technologies publishes [Scripts 4.8 Update 4, revision 9000](https://www.tiberiantechnologies.org/Downloads). [Scripts 4.7](https://w3dhub.com/forum/topic/421406-scripts-47-is-now-available/) introduced Moonsense715’s smart bots. The author describes [bot setup and objectives](https://w3dhub.com/forum/topic/416719-ai-bots-advanced-1/) and [coordinated attacks and rally points](https://w3dhub.com/forum/topic/416724-ai-bots-advanced-2/). The [native event handlers](../port/platform/renegade_tt_events.cpp) implement Jonathan Wilson’s JFW map interfaces using the EA engine. The VPK contains no Windows TT binaries or retail data.

### What the counts measure

| Check | Before dev556 | Dev556 | Dev560 |
| --- | ---: | ---: | ---: |
| Names in the linked host script provider | 1,637 | 1,718 | 1,741 |
| Unique names also registered by the TT core project | 13 | 94 | 117 |
| Identical parameter descriptions | 9 | 90 | 113 |
| Differences limited to separator spacing | 2 | 2 | 2 |
| Other parameter differences | 2 | 2 | 2 |
| Unique TT core names without a local match | 2,077 | 1,996 | 1,973 |

The two unresolved parameter differences are `M00_Advanced_Guard_Tower` and `M00_Nod_Obelisk_CnC`. A shared name may still hide a difference in gameplay. Names absent from the registry include scripts for other game modes and custom maps.

The audit reads the 118 C++ units selected by the TT Scripts Release Win32 project. There are 2,091 declarations and 2,090 distinct names. One declaration appears twice. The 17 optional plugin names and 35 inactive names are tracked separately. All 607 archive entries were inventoried. The review left 71 as metadata and covered 179 through mechanical comparisons alone. Missing engine method bodies remain unverified.

The installed-data scan found 8,304 serialized references to 1,007 names across 27 maps. Of these references, 1,405 use 11 names shared with TT and 8,301 resolve locally. Three [M11 spawner references](campaign/SCRIPT_BINDING_CLOSURE.md) have no matching factory in either registry. The installed M09 differs from the earlier retail sweep. All maps have outstanding structural findings, including missing definition IDs. Neither a high binding count nor a TT join proves campaign completeness.

### Repeat the inventory

Use a local copy of the [official source archive](https://www.tiberiantechnologies.org/files/source-4.8.4.zip) with SHA-256 `8d3c2df2af0b2a7bb49b4e1a0353947b49fc2b228f849024e1a7bf18a0fddfcd`. From the repository root, with the host interactive runtime built, run

```sh
build/host-a30-definitions/a31_m00_interactive_runtime --script-registry > build/tt-registry.txt
python3 tools/audit_tt_script_registry.py --archive /path/to/source-4.8.4.zip \
  --registry build/tt-registry.txt --output build/tt-audit.json
build/host-a30-definitions/a31_m00_interactive_runtime --script-autosave-selftest
```

Priorities for live testing include late joins, seat ownership, reconnects, map rotation, announcements and incoming team visibility changes. Keep separate evidence for stock retail PC games, TT PC games and matches between the two consoles.

## Dev348 · 2026-12-19

The original message window already displays incoming chat by default.
The client previously required a named recipient for every broadcast.
Resolve the sender and require a recipient name only for private text.
Keep the existing language preferences and reject incomplete events.
Development builds sample up to 48 incoming events with message type,
window availability and whether its entry count rose. No message body
or player name is included in that measurement.

Hold Select alone for 500 ms and release for public chat. A short tap
cycles the player list. Select plus Triangle and Select plus Circle
remain public and team shortcuts. The original popup opens the system
keyboard. Confirm the draft, then press Square to send.

The original loopback client received all three test messages in both
purchase runs. This verifies insertion into the message log on host.
Live TT delivery and visible Vita text require a device test.

## Dev347 · 2026-12-19

A validated win with the next round identity can precede the client
soldier. Preserve the intermission scoreboard and network updates until
the original restart. Require actual player binding after load.

On dev346 the Iceberg session accepted two matching TT options updates.
At 608,252 ms contact age was 63 ms. Four active records cannot establish
spawned bodies. The tester saw empty health bars while aiming at buildings.
Dev347 samples remote bodies and defense state alongside the original HUD
fill width without modifying health. Synthetic defense vectors passed.
The early scoreboard and the target display need physical verification.

### Dev346 Iceberg exit and performance

The last playing sample was at 708,578 ms with four player records and
32 ms since contact. A pause exit followed with successful teardown and
no render error. The client averaged 37.574 FPS over 26,327 frames,
including 538 over 50 ms. Mean simulation and render time were 9.389
and 17.222 ms. The last 120 frames had a median of 30.889 ms, p95 of
34.459 ms and p99 of 34.766 ms. These percentiles cover only that window.

The worst frame took 437.241 ms in profiler window 190. WeaponView
accounted for an estimated 368.434 ms alongside timed C4 animation
lookups. Window 175 peaked at 364.331 ms during Post_Think and window
202 at 303.998 ms during network processing. Scopes are sampled and
inclusive. Audio reported 39,514 writes, zero failures and three
starvation events including one at initialization.

The campaign loader prepares weapon models before play. On a direct
join, level preparation runs before the soldier and inventory arrive.
Evaluate preparation after binding with a fixed inventory and repeated
weapon switches. Measure network service gaps, memory and first control
latency before enabling it. This run is an observation only.

## Dev346 · 2026-12-19

### Dev344 physical crash on Uphill RxD

Six files verified in 172,398 ms. World loading recorded 204 service
passes with a longest gap of 4,262 ms. The last binding sample was
waiting, zero players, contact age 120 ms. The log ended during setup
of dialog 248. This is separate from dev343's Missing map report.

The complete device dump matched the VDB hash recorded in BUILD_STATE.
The generic note parser does not support this thread schema. VDB's
source-derived thread and register PCs agreed at 0x811f41c4 with a
data abort. The module segment starts at 0x81004000 and dev344 ELF
text at 0x81000000. Applying that relocation gives 0x811f01c4 in
cTeamManager::Get_Team_Name, teammanager.cpp line 282. The instruction
reads from r2 plus 1716 after the null branch sets r2 to zero. LR maps
to cWinEvent::Act at winevent.cpp line 116. These are derived locations,
not an independently verified full stack.

Dev346 resolves missing team names from the same translation IDs as
cTeam initialization. Unknown teams return empty text. The win event
passes string buffers to the variadic formatter. Six scoreboard sites
now leave an absent score blank and refresh from live teams every 200 ms.
No team, winner or score is synthesized. The isolated sanitizer test
covers absent teams, each team arriving and disappearing and invalid IDs.
Hardware acceptance requires a join during intermission and a subsequent
round with replicated player control.

## Dev344 · 2026-12-19

The original tier-one options importer clears the map name if the stock
catalogue cannot resolve the CRC. The original event then looked in the
same catalogue again, even after TTFS had mounted a custom level. The
initial admission handler only claimed that error during WaitingOptions.

Dev344 restores a matching mounted name after the tier import. It checks
the active session, map, mod, hosted game, provider and package group.
Pending round selection stays with the original win event and the round
resource checks. An unrelated identity fails closed. The limited
A4 TT options v1 event reports matching state without any private data.

The isolated modern-refresh case uses a synthetic custom level with no
world load. After mounting it sends a second event to the local importer.
Dev343 with the added probe exited on signal 11. Dev344 preserved the
provider, map validity and hosted game and applied 123 seconds remaining.
This does not independently establish the cause of the Vita dialog.

## Dev343 · 2026-12-19

Remote TT clients now advertise at most 256,000 bits/s. Loopback
inspection verified that budget and the original 2,000,000 bits/s for
the ordinary direct client. The remote server chooses its actual rate.
On long frames, a second read after simulation acknowledges and queues
packets without dispatching the world twice. Its soft limit of 128
messages or 6 ms finishes the current datagram. Traffic counters include
bytes, datagrams, acknowledgements and additional read work every five
seconds. Connection termination rules are unchanged.

Physical Vita verified six packages in 86,076 ms. On Hourglass Flying,
the observed inbound rate for the first 30.442 seconds was 486 kbit/s
(1,847,620 bytes). The advertised rate is not a measured throughput cap.
The first 120 frames averaged 5.879 FPS with 29 initial players. Median,
p95, p99 and worst were 142.584, 249.394, 381.671 and 1022.013 ms.
Physics averaged 74.111 ms and network update 44.331 ms. The different
population and simulation workload preclude an isolated speedup claim.
At 65.755 s there were 26 players, contact age 24 ms, 96 ACKs since join,
zero pending sends and 20 queued receives starting at the expected ID.
The tester saw Missing map. The runtime exited at frame 451 in state 5
with no round restart. No timeout was logged. Investigate repeated
options and the mounted map before attributing the disconnect to a cause.

## Physical dev342 · 2026-12-19

The first attempt included sleep and a menu return. The separately
approved retry ran on the same verified executable with no gameplay
input from the operator. On C&C_Hourglass_Flying_RK.mix, all six packages
verified in 158,940 ms. The loader serviced WWNet 269 times with a 4,285 ms
maximum gap. Player 23 bound among 33 players. Reliable 306 advanced to
1228 with no queue at 5.019 seconds. At 10.121 seconds the client needed
1324 with 1326 at the head. By 25.372 seconds it needed 1346 with 1361
at the head and 2,256 queued. Contact ceased near 21.569 seconds. The
original broken-connection exit returned to menu after 326 frames.

The maximum datagram was 543 bytes, with zero oversized records, decode
rejections and send errors recorded. The socket reported 250,000 bytes.
969 repeats were filtered. The first 120 frames included 93 receive
yields. Mean 4.591 FPS, frame median/p95/p99/worst 198.679/285.019/
337.509/1678.071 ms. Physics averaged 101.504 ms inclusive, vehicle
stepping 66.187 ms, networking 40.697 ms. No sustained play acceptance.

Evidence under build/device-evidence/dev342-175940-marathon. The retry
log appends the second process starting at line 671.
First game-181330.log SHA-256 8715b7a4a5e81222a1842d2c7e784875126f88af1b5d6cf0789bd148547f97ec.
Retry retry/game-181818.log SHA-256 3418e54a197dd3b38cc1c6c11d7a4d345699926dc96c7c6e514ecac0c60d4425.

## Dev342 · 2026-12-19

On loopback the frozen dev341 host failed to mount a synthetic package
after one byte of an existing payload changed. The dev341 physical log
cannot establish whether this caused the live failure. The original
engine now requests a separate .recovered copy for a missing, truncated
or mismatched cached payload when a repository is configured. The
original committed directory stays intact. Recovery uses the same
package ID, remaining limits, deadline, offer checks and validation
before the pending index can become visible. Offline mounts retain the
original error. A replacement failing validation is never mounted.

Final host evidence in logs/dev342-replays-175900 used executable
50086fb6f4954fb9106a05f048da3dd8acfecc6d87a2d9c94c96eff637ed5d73.
All 23 resource cases passed, including reuse, bad replacement rejection
and an offer removed during transfer. The 37 focused tests passed with
TTFS sanitizer and factory probes enabled. Two original client/server
purchase runs passed, one with a loading delay and one with 3,600 verified
frames. Reliable sequence samples every 600 frames were 530, 577, 622,
667, 715 and 778. Unreliable samples advanced from 1080 to 5360.
These were isolated local sessions.

For device evidence inspect A4 TT files v1 for the fixed result label,
stage, package ordinal and progress. If the join succeeds, compare
A4 TT transport v1 with A4 direct stream v1 and the player's experience.
No evidence yet of sustained control on Marathon.

## Physical dev341 · 2026-12-18

The installed executable matched the package. The approved Marathon
join stopped in ResourceFailed (13) after 45,526 ms of preparation.
The tester saw Checking files before the generic server file error.
No gameplay frames ran. All six existing package directories contained
manifests. The metadata listing cannot verify the payloads. There is
no evidence yet of a particular damaged file, successful delivery of
sequence 1450 in a live match, or sustained play.

Local build/device-evidence/dev341-221743-marathon/game-222525.log
SHA-256 86268320262db879fe3ccd3e14b3f069a0a5df699291a3c28123e2c782505383.

## Dev341 · packed delivery · 2026-12-18

The original Get_Packet read a full UDP datagram directly into one
548-byte game packet. A local 1,070-byte WWNet datagram carrying the
missing reliable record and 60 repeats prevented dev340 from finishing
resource admission. Separate the receive buffer from the caller's output.
Keep the 540-byte logical payload bound, record count, wrapper checksum,
address, ordered dispatch and individual packet checks. Reject datagrams
over 1,500 bytes. No changes to timeouts or wire format.

On TT acceptance request additional receive space if needed, with smaller
fallbacks and socket readback. Send ACKs even for repeats, flush before
world processing and suppress exact repeats of queued reliable and
resource records. Different IDs sharing a cache slot use ordinary queueing.
The 4,096 tags cost 16 KiB per connection. Five-second development samples
report receive capacity, expected and queued range, duplicate count and
process-wide wire counters. Zero socket readback can mean unavailable.

Host evidence in logs/dev341-replays-221728 includes both packed cases.
In each the original client mounted the two packages, counted 60 duplicate
records and shut down cleanly. Only packed-retry rejected one datagram
before receiving the intact copy. The other 17 resource cases, 21 focused
checks and both two-process purchase runs (including delayed load) passed.
Dev340 comparison in logs/dev340-replays-215843/packed-gap.log.
The physical dev340 log lacks datagram sizes and duplicate counts.
This test establishes a client defect without establishing its prevalence
on Marathon. Compare continued bidirectional progress past the previous
loss of contact, queue drainage and actual control in a new match.

The host-only extension to tools/test_remote_world.py adds --purchases
--soak for the original server and client on loopback. In soak-222256
both processes exited cleanly after 3,600 verified Skirmish00 frames.
Every 600 frames the unreliable sequence advanced through 1214, 2404,
3465, 4482, 5468 and 6320. Reliable sequence samples were 534, 585,
630, 676, 726 and 815. This uses the local original server, without TT
server extensions or a live public match.

## Physical dev340 · 2026-12-18

After one successful Configuration visit the tester selected minimum
detail and manually joined Marathon on C&C_Complex.mix. Static and
dynamic detail read back as 0, texture reduction as 2. Player 26 loaded
after 77,178 ms of preparation with 155 service calls and a maximum
4,255 ms interval. Initial contact age was 830 ms. The first 120 frames
averaged 6.126 FPS, 133.789 ms simulation including 100.874 ms combat
(74.766 ms physics) and 32.622 ms network, plus 29.426 ms rendering.

| Elapsed seconds | Next reliable | Queued | Latest unreliable | Contact age ms |
| --- | --- | --- | --- | --- |
| 25.511 | 1450 | 8103 | 30399 | 139 |
| 30.577 | 1450 | 8451 | 32164 | 3464 |
| 65.932 | 1450 | 8451 | 32164 | 38819 |

The first five-second sample already showed 1450 with 1,005 queued.
Traffic continued until about 27.1 seconds. The client returned to menu
after 539 frames with a broken connection. Neither a server kick nor
a Wi-Fi failure is established. The queue stalled before contact stopped.
Local evidence in build/device-evidence/dev340-215904-configuration/game-221004.log
has SHA-256 30ab148292f3acaee5acdf062f489214d56aaced98510ca271b505796128f31f.

## Physical dev339 · 2026-12-18

Backed up dev338 and verified three unchanged saves after executable
replacement. The Vita retained its previous retail data. Only the PC
and emulator data changed. The tester controlled Marathon player 27 on
C&C_Complex.mix. No synthetic input. Preparation took 75865 ms. Loading
serviced WWNet 158 times with a longest interval of 4209 ms. First contact
age at player assignment wait was 340 ms.

| Same map, different live match conditions | Dev338 | Dev339 |
| --- | ---: | ---: |
| FPS through frame 360 | 3.190 | 6.211 |
| Frames 241–360 median / p95 / p99 ms | 257.69 / 620.82 / 683.03 | 151.49 / 215.37 / 233.16 |
| Worst frame through frame 360, ms | 29549.78 | 405.93 |
| Frame 360 heap in use, bytes | 84638024 | 62186368 |
| Total frames before exit | 491 | 402 |

The receive loop yielded 122 times by frame 120 and 132 by frames 240
and 360. Peak 294 logical packets and 30 ms per receive pass. These
counts alone cannot identify the last server update. During frames
241–360 combat averaged 107.38 ms including 84.73 ms of physics. WW3D
rendering averaged 41.03 ms. The long stall did not recur in this sample.
The session still ended with the engine's broken-connection exit at
6.129 average FPS, then clean teardown. Live traffic, positions and
the pause differ. No controlled FPS gain or sustained play acceptance.
Dev340 samples contact age and reliable queue counts every five seconds
in gameplay for the development checkpoint only.

Local evidence build/device-evidence/dev339-213903-marathon/game-215227.log
SHA-256 9b92ea63866cc5021eba6279855a8c58fa63f958dd687b3ebba2b62d828450f0.
Backup build/device-backups/dev339-214814.

## Retail data change · 2026-12-18

The tester installed TT on Steam after the physical dev338 join. The
dev339 canonical build packaged successfully but initially stopped at
Vita3K coverage. All 14 mismatched archives matched the earlier Steam
backup on the emulator side. The prior 49-file source digest was reproduced
locally. With approval, backed up and verified 13 multiplayer MIX files
and M09.mix before replacing only those emulator copies. All 14 new hashes
and indexes verified. The canonical installer retry verified the same VPK,
51 matching source files and two preserved extras, without launch.
Local receipts under build/dev339-ci and build/vita3k-backups. The physical
Vita data was untouched. Installing TT on Windows supplies comparison data.
Its Windows binaries are outside the native ARM implementation.

## Dev339 · TT receive service · 2026-12-18

The physical dev338 stall coincided with 33.86 s of inclusive packet
receipt over a 120-frame window. This is an aggregate, not a per-frame
packet trace. A permanently busy socket could previously hold the receive
loop indefinitely. Sorted insertion also walked every older entry for
each new arrival. These are demonstrated costs and a possible explanation
for the stall. The broken connection's server-side cause is unknown.

The staged cRemoteHost now appends arrivals at or above the current tail
directly. The original search remains for older IDs. The TT client checks
for a yield at 16 ms or 256 logical packets, finishing the current packed
datagram first. Unread datagrams remain on the socket. Server and standard
client service still run to empty. No changes to ACK, player creation,
physics, packet encoding or replication ownership. This is a soft limit.
Backlog can raise latency or overflow socket queues. A single slow call
or expensive dispatch can still stall. The sampled A4 TT receive v1 line
reports cumulative yields, peak packet count and longest receive time.

The host fixture extracts original and staged insertion bodies, using a
stand-in linked list and counted packet ID reads. Both receive queues
matched on ordered, reordered and equal IDs. At 4096 ordered arrivals
ID reads fell from 16777216 to 12286. The synthetic service test covers
continued reads, a packed boundary, clock wrap and unaffected roles.
For 100 alternating paired host trials after warmup, insertion time in
microseconds was as follows.

| Method | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Original | 9523.707 | 9836.562 | 10025.701 | 10312.165 |
| Tail shortcut | 51.979 | 54.119 | 63.749 | 64.680 |

The isolated host replay directory logs/dev339-replays-213855 contains
bench, 17 TT resource scenarios, 14 offline checks and normal and delayed
loopback purchases. All passed. The delayed join serviced 897 times with
a 21 ms maximum gap. These tests cannot establish live server throughput.
The physical comparison above is observational. A controlled benchmark
and live stability, visual and control-latency checks remain open.

## RenCorner Marathon · 2026-12-18

**Compatibility target** [TT 4.8 Update 4, revision 9000](https://www.tiberiantechnologies.org/downloads).
The released scripts and update diff are a reference for the native port.
They do not deliver a complete portable TT client. The native implementation
uses the original engine, WWNet, Commando, WWUI and MIX factories. Known
gaps include non-unit soldier model scaling, unsupported weapon hold styles,
live server feature coverage, and Vita verification of TTFS progress. Directory
membership and resource delivery cannot establish player control.

**Physical dev334** Two approved attempts as PS Vita selected RenCorner
Marathon, distinct from Timed AOW and Test Euro Marathon. The first installed
six TTFS packages totalling 369,300,744 bytes including manifests. The second
used the populated cache. Both prepared C&C_Autumn_Valley.mix and timed out
after 60 seconds in WaitingPlayer with no cancellation and zero gameplay
frames. The cached retry also spent about three minutes in preparation.
Logs are local under build/device-evidence/dev334-201032/marathon
(game-205756 and retry-210451). No private configuration or server content
belongs in release artifacts.

**Dev337** Initial and round-change preparation build a private pending
index from each verified package, eliminating the duplicate payload read.
Commit still requires the full ordered set and the original MIX checks.
Standalone mounts still validate independently. Player binding samples
report contact age, player count and ownership conditions every five
seconds in development builds. The download loop services the Vita power
timer and retains Start cancellation.

**Host** 17 focused TTFS and UI tests, 17 separate resource scenarios,
14 replication and platform checks, plus the two-process Skirmish00
loopback purchase test passed. Logs are in build/dev337-ci and the
D-backed builder logs/dev337-replays-210622. These are offline tests.
The canonical checkpoint retained the dev318 integrated log.

**Physical dev337** Verified executable and three unchanged saves.
Resource preparation reached Ready in 90449 ms. World preparation took
13877948 microseconds. At entry to WaitingPlayer contact age was 18227 ms.
The first simulation step refreshed contact, then age grew with elapsed
time through 55053 ms with zero players at every sample. Timed out at 60 s
with no cancellation, clean teardown and zero gameplay frames. Review
build/device-evidence/dev337-210507-marathon/game-211451.log. The Vita
WW3D frame path drops the supplied network callback. The server's reason
for ceasing updates is unknown.

**Dev338** While the original client loads a world or a new round, Vita
loading presentation points service WWNet reads and sends at most once
per 20 ms, recording service count and longest interval. The original
simulation resumes ownership while waiting for the server's player.
TTFS preparation separately paces redundant network flushes during file
reads. Initial joins use a WWUI popup for package ordinal, per-file
progress and archive mounting. Release and press Circle to cancel during
preparation. Failed joins can now explain the failure at the main menu.
The earlier Start advice was incorrect for physical input.

**Local comparison** Skirmish00 UDP loopback, two original engine processes,
same client executable (SHA-256
`619dfd7d5d8673d73b17f7f7ce975b8e17cf2e2ceea2d43461fa2854562f3f44`).
The normal purchase run passed. Suspending the test client at combat
postload for 18.25 seconds left both ends without a player and zero verified
frames. With A31_HOST_REMOTE_LOADING_HOLD=1 the client waited 18.25 seconds
just before completing world load, serviced WWNet 897 times (24 ms maximum
gap), replicated a player, purchased successfully and verified 60 frames.
Suspension also stops other processing and the hold points differ slightly.
This supports the loading hypothesis without establishing Marathon's cause.
Use tools.test_remote_world with --purchases for the serviced replay.
Logs are in builder logs/dev338-replays-212303 under control, delay and
world. The 17 resource scenarios and 14 TT checks passed there. Another
17 focused TTFS and popup tests passed in build/dev338-ci/tt-fixtures.log.

**Physical dev338** Backed up dev337 and verified all three saves unchanged
after VDB installation (build/device-backups/dev338-213044). One approved
Marathon join loaded C&C_Complex.mix. Resource preparation took 75931 ms
on a different map from dev337. Loading serviced WWNet 156 times, longest
gap 4115 ms. Initial contact age was 492 ms. Replicated player 29 spawned
as a Nod minigunner. The tester confirmed play. Stick input, position
changes and 24 rifle shots were recorded. The VDB analog attempt was
rejected before delivery. No synthetic input was responsible for movement.

The session averaged 3.835 FPS over 491 frames. Frame 358 took 29549783 us,
including 29497053 us in simulation and 52728 us in rendering. Over frames
241–360 the inclusive receive scope averaged 282176 us, client reads
369265 us, combat 114911 us and WW3D rendering 46869 us. Scopes overlap.
The tester saw a freeze, Gameplay Pending and a return to menu. The engine
reported a broken connection and completed teardown. No server-side cause
is established. Progress screen visuals and sustained TT play remain open.
Local evidence build/device-evidence/dev338-212455-marathon/game-213536.log
SHA-256 e1debcb2e2c02702748b31453c81b00d17a47ac71626db086ae3bd4bd95b1118.

## 2026-09-24 multiplayer reference update

Continuation: the pinned PackageEditor now runs on self-created MIX fixtures
through `tools/run_ttfs_reference_fixture.ps1`. Byte-identical repeated output
enabled an independent native TTFS parser, bounded HTTP(S) downloader and
original file-factory adapter; 11 host/sanitizer tests pass. No TT binary code
or retail asset is imported. Details, format limits and native TLS deployment
gate are in `MULTIPLAYER_COMPATIBILITY.md`. The initial static-only inventory
below is historical; the fixture executions are authorized reference tooling.

The user's four official 4.8.4 downloads were verified. Source/diff pins below
are unchanged. Additional archives remain outside the repository at
`/tmp/renegade-vita-tt-reference/4.8.4-r9000`:

| Archive | Published MD5, verified | Observed SHA-256 |
|---|---|---|
| [server-4.8.4.zip](https://www.tiberiantechnologies.org/files/server-4.8.4.zip) | `87639ef6bd7a57e39a643eb40cb34eb0` | `375b6bd8c58019d53cddf0633ad0b9d7386c0180fb8028f67777d0f0646b38f0` |
| [tools-4.8.4.zip](https://www.tiberiantechnologies.org/files/tools-4.8.4.zip) | `8acdc28e531557d516a39b2eff984a9c` | `00b5d686b58f98e8544ff24f669ad9de1a01f8392009016818b7e7ee9b392968` |

Server has 78 entries, including Windows binaries, `PackageEditor.exe`,
`tt.cfg`, and bundled game data. Its `ttversion.txt` identifies b9000,
commit `6c9dba44ee3fb7114d83549e6277768235d8588d`, built 2025-02-25.
Tools has 14 entries, Windows executables/libraries and `perfdocs.rtf`.
Neither supplemental archive contains C/C++ sources. The LGPL notice in the
Server ZIP does not establish a blanket license for every bundled component.
Nothing was extracted into the port, executed, packaged or redistributed.

PackageEditor binary strings expose `download <packageId> <repositoryUrl>`,
`packages.dat`, and `packages/%08x.tpi`. These are concrete interface leads,
not a complete TTFS format or network negotiation specification. The example
`tt.cfg` repository is not evidence of RenCorner's current repository. A
bounded editor-generated package comparison is the next useful TTFS
experiment. Do not fabricate admission/integrity checks or download Windows
DLLs as executable Vita content.

Tools' performance notes discuss draw calls, material passes, skin uploads
and VIS. Those are profiling leads, not measured Vita wins; no retail mesh
edits or renderer rewrites were justified by this document alone.

The existing audit now accepts optional binary archives, verifies both digest
classes, inventories members and retains selected interface metadata without
extracting files. Reproduce after fetching the pinned archives:

```sh
cache=/tmp/renegade-vita-tt-reference/4.8.4-r9000
python3 tools/audit_tt_reference.py --archive "$cache/source-4.8.4.zip" --diff "$cache/source-diff-4.8.4.diff" --server-archive "$cache/server-4.8.4.zip" --tools-archive "$cache/tools-4.8.4.zip" --output "$cache/TT-4.8.4-r9000-ALL-ARCHIVES-AUDIT.json"
python3 -m unittest tools.test_audit_tt_reference -v
```

All-archive audit and three audit tests pass. Original offline skirmish and
packet fixes implemented this session, with host/ARM/sanitizer evidence, are
documented in `MULTIPLAYER_COMPATIBILITY.md`. Full TT/TTFS integration and
RenCorner connectivity are not implemented or verified.

## Earlier integration record

Date: 2026-08-24

Reference: Tiberian Technologies 4.8 Update 4, revision 9000

Status: audited; toolkit and compatible runtime boundary integrated; no TT source import

## Pinned public source

- Official source: `https://www.tiberiantechnologies.org/files/source-4.8.4.zip`
- Published/source-verified MD5: `5bf9acce0663514ea5e84ff5e0c16fb1`
- Observed SHA-256: `8d3c2df2af0b2a7bb49b4e1a0353947b49fc2b228f849024e1a7bf18a0fddfcd`
- Official update diff: `https://www.tiberiantechnologies.org/files/source-diff-4.8.4.diff`
- Published/source-verified MD5: `c746d12f7bbe06b99e3a15b6856ab3f4`
- Observed SHA-256: `6a73ca645b1591b3c0456bb34c859d8b4644a64401503ae0f30a8ee68d1e314b`
- License observed in `source/scripts/COPYING` and file notices: GPL-2.0-or-later with TT's runtime-linking exception.

The release is a 607-file `scripts.dll` source archive. Its nine-file 4.8.4 diff is relative to the previous TT source release; it is not a cumulative patch against EA's complete Renegade source.

The active-blocker inventory finds only engine-facing headers for audio,
cinematics/conversation, lighting/materials, and render objects. It finds no
portable WWAudio device, controller, sky/background renderer, or conversation
runtime implementation, and none of the nine 4.8.4 diff files touches those
surfaces. Changelog-only binary fixes therefore remain provenance leads, not
source patches that can be safely interpolated.

## Adopted development support

`tools/fetch_tt_484_reference.sh` fetches only the pinned official archive and diff to a temporary or explicitly selected external cache, validates both published MD5 values and the observed SHA-256 values, and runs `tools/audit_tt_reference.py`. The audit independently repeats both digest classes, rejects unsafe ZIP paths, verifies the source notice, inventories the delta, and compares known portable semantics with the EA source used by this port. It never imports the TT tree into staging or the VPK.

The canonical build's host contract now runs the audit-tool unit test. Network retrieval is deliberately not part of the canonical build, so an unavailable third-party site cannot make a Vita candidate non-reproducible.

## Adopted runtime integration

TT's public interfaces and retained sound-definition/callback semantics were
used as a compatibility cross-check, not as a source donor. The Vita target now
links 15 original EA/Westwood WWAudio translation units so playlists, sound
definitions, callbacks, priorities, transforms, looping, and scene ownership
remain in the original engine. A locally implemented Miles-compatible boundary
provides bounded RIFF PCM, Microsoft IMA ADPCM, and Microsoft ADPCM decode,
software rate conversion/mixing, 2D pan, 3D distance/pan, encoded-byte timing,
and a blocking `sceAudioOutOutput` worker. It uses original file callbacks for
stream access and links `SceAudio` without importing TT code or Windows Miles
binaries. A3.5-dev16 additionally restores the authoritative EA application
lifecycle inside the direct runtime: install the rooted retail/MIX chain,
attach Renegade's basename-stripping audio factory, construct and initialize
non-lite `WWAudioClass` before engine/world setup, require the original
scene/2D/3D drivers, call `On_Frame_Update` once per active or suspended frame,
and destroy audio before renderer/factory teardown. TT corroborates those
interface names but does not publish their implementations.

Whole-track stream decode is intentionally bounded at 64 MiB and is a v3.6
resource-memory measurement item; it is not represented as a completed
incremental streaming implementation. Physical Vita output and retail M00
format coverage remain unaccepted until matching hardware evidence returns.

## Source decisions

| TT item | Local result | Decision |
|---|---|---|
| `ChunkLoadClass::Close_Micro_Chunk` residual seek and parent position accounting | The same semantics are already in EA `wwlib/chunkio.cpp`; the M00 host path exercises the loader | Already present; no duplicate patch |
| `LineSegClass::Set` transformed endpoints, direction, delta, and length | EA `WWMath/lineseg.cpp` already has the same behavior | Already present; no duplicate patch |
| `SysTimeClass::Get` relative clock and wrap behavior | EA `wwlib/systimer.h` has equivalent unsigned wrap semantics | Equivalent implementation retained |
| `AudioCallbackListClass` add/get/remove behavior | EA `AudioEvents.h` has the same behavior plus the explicit `this->` qualification required by GCC's dependent-base lookup | Existing ARM/GCC-compatible implementation retained; TT header not copied |
| `AudibleSoundDefinitionClass` chunk and micro-chunk schema | EA `AudibleSound.cpp` preserves TT's `0x100`/`0x200` chunks and fields 3 through 22 used by unchanged retail sound definitions | Original EA schema retained as the input side of the current Vita audio provider |
| 4.8.4 preliminary PC controller support | No portable implementation appears in the public delta; Vita input is already owned by the native SceCtrl boundary | Platform mismatch; not imported |
| 4.8.2 Communications Center campaign crash fix | The official changelog names the fix, but the public 4.8.2 `scripts.dll` diff does not contain the engine implementation | Study-only until source/provenance exists |
| TT audio initialization/looping fixes | The public archive declares `WWAudioClass(bool lite=false)` and `On_Frame_Update` but contains no constructor, frame-update, main-loop, conversation, or usable output-device implementation; none of the nine 4.8.4 delta files touches those paths | No TT code imported. Dev16 restores the original EA construction/init/frame-service lifecycle above the locally implemented Vita Miles ABI/provider; bounded format/timing/mixer tests and `SceAudio` ARM linkage pass |
| TT lighting/DirectX renderer improvements | No portable Vita renderer implementation is published in the archive | Do not substitute for WW3D/VitaGL work |
| `HashTemplateClass` copy operations | This port's EA template intentionally forbids copying and no active call site requires it | Not adopted without a demonstrated owner/call-site need |

## Validation

- Official 4.8.4 archive/diff checksum verification: passed.
- Archive safety, license, inventory, and semantic audit: passed.
- Portable patterns already/equivalently present: 5/5, including the callback list and complete retail audible-definition schema.
- Audit and wrapper tests: 2 test methods; passed.
- Audio provider contract: PCM8/16, mono/stereo IMA ADPCM, mono/stereo
  Microsoft ADPCM, bounded/truncated WAVE inspection, encoded-byte 3D seek,
  mixer pan/volume, and 3D distance tests passed.
- Audio provider ASan/UBSan and Vita ARM `-Werror` checks: passed.
- Canonical Python contract suite after dev16 staging: 42 tests passed; the
  focused lifecycle/provider/TT/runner subset passes 14/14 and post-build full
  discovery passes 90/90.
- Dev16 lifecycle contract verifies retail/MIX and path-stripping-factory
  ordering, non-lite construction and initialization before engine/world setup,
  absence of the lite construction, driver gates, updates in both active and
  suspended frame paths, and audio teardown before renderer/factory teardown.
- Canonical A3.5-dev16: fresh D:-retail M00/M01/City host routes, ASan,
  LeakSanitizer, targeted UBSan, all 482 ARM/packaging actions, identity 15/15,
  required symbols, compressed-data validation, manifest, diagnostics bundle,
  and retail-exclusion gates passed. SELF/VPK SHA-256 are
  `4dd1f7fd4a10ee26605986c58c1aad9e63986fbbf5c91e48326c9d4a0c81169f`
  and `fa7903ba94442c7f18b554dd986d868bd90fe4dedfbcbcfc732b9f506e741a63`.

This evidence proves the required original lifecycle is present and ARM-linked;
it does not prove physical audio or that the Logan conversation defect is fixed.

No TT binaries, external source tree, proprietary SDK material, or retail assets are included in this project or its packages.
