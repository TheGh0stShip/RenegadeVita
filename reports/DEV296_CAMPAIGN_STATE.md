# Dev296 campaign state and M09 keycard checks

An old two-second distance timer could repeat the M09 door check if the
player left the zone and returned with Mobius already within 15 units.
The staged callback fixture failed on the second check before the fix.
The zone now records success in its existing saved fired_off flag before
dispatch. A new entry resets the flag. Missing actors retry on the existing
timer instead of using a cached distance or a position at the origin.

The focused test exercises the production callbacks with recorded commands,
including the exact threshold, stale timer, missing actor, retry and a new
visit. The separate original provider test checked all 1,636 factories,
2,329 fields, 18 selected campaign field round trips including keycard
fields 3–5, and 23 enum cases. The fixture copies zone state between
callbacks. Only the provider test exercises serialization of those flags.

The host CAMPAIGN_RESUME check captures values before saving and compares
them immediately after post-load processing. It checks health, shields,
selected weapon, ordered weapon IDs, loaded and reserve rounds, objective
IDs, types, statuses and description IDs. It also compares each observer's
owner ID, slot, ID and name after sorting by owner. This checks bindings,
not every private script field, callback or timer.

The initial 16 ms route passed all twelve maps. Additional 100 ms step
diagnostics exposed unattended deaths. In a repeat with lifecycle logging,
M03 reached zero health at frame 295 after reload. M05, M08 and M11 died
before saving at frames 181, 475 and 254 respectively. Each player was
removed 40 frames later. All four longer routes remain failed survival
tests. There was no state mismatch at any completed comparison. The
diagnostics did not change native timing, grant invulnerability or drive
objectives. Evidence is under build/dev296-ci/late and build/dev296-ci/vitals.

The final 16 ms replay after the M09 change passed 12 of 12 routes with
ASan and LeakSanitizer. All 5,678 observer bindings matched within their
respective save and reload pairs. The aggregate can vary between runs.
Each route rendered 600 host frames before saving and 600 after loading.
Logs are under build/dev296-ci/final/<mission>/evidence/host.log. The
executable retained as build/dev296-ci/a31_m00_interactive_runtime has
SHA-256 d6d5fd4e1bf398a1b46856551155cddd1fb363bbb0905146eb2dfa14c0be6b7c.
