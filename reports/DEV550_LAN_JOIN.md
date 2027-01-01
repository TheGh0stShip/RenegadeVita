# Dev550 · First shared LAN rounds

January 1, 2027. Internal checkpoint. [Dev541](../docs/releases/A3.5-dev541.md)
remains the public alpha.

## What worked on hardware

A PS TV hosted C&C Field and a handheld joined from the in-game LAN
browser. The two consoles displayed the same 28–0 result. Both loaded
the next map and bound a player after each of six map changes between
Field and Walls. The temporary match settings allowed four players and
used short rounds.

A Windows PC running the TT 4.8 installation joined a running round on
Walls. All three screens showed the same three players. PC and handheld
views showed the other player inside the same building. A later PC view
showed gameplay pending. We still need to confirm that the PC stays in
the match across map changes.

The handheld returned to the LAN browser. The test supervisor stopped
the titles at the time limit. Both original executables and all 29
handheld and 23 PS TV tracked files passed restoration checks. This
run provides no clean title exit result.

## What changed

The original LAN menu can now service the client's pending WWNet
connection while it waits for game options. The Direct IP menu shares
that packet service. The frontend handles refusal, cancellation and a
30-second timeout outside the connection callbacks. World simulation
still waits for the level to load.

## What failed or remains open

- A handheld player crossed a door that looked closed in the USB
  recording. Check server state changes, client animation and collision
  together. Preserve the original door physics.
- The purchase terminal and door surfaces lost fine detail. Compare the
  same textures and view with saved texture reduction enabled.
- Both consoles cropped the winner banner at the top. Verify the title,
  scores and next map inside the 960 × 544 display.
- Players reported missing base and harvester warnings. Establish the
  damage, recipient and sound path before counting any warning as fixed.
- Neither a complete rejoin nor the other host direction was verified.
  TT 4.8 and stock retail 1.037 have separate test results. All six
  [pairings](campaign/BETA_READINESS.md) remain open.

## Validation

All 971 staging patches applied. The 464 host modules passed 2,508
tests. The sanitizer runs passed 84 address and undefined-behavior
probes and five thread probes. The 6,966,392-byte VPK passed 19 identity
checks and seven Vita3K installation checks. Vita3K stayed closed.
The package excludes retail content and fonts. The original shader
pack covered the observed variants. Across 53 handheld and 51 PS TV
sample windows the traces recorded no compiles, link failures or lost
events.

| Artifact | SHA-256 |
| --- | --- |
| ARM ELF | `3750180a72a76ebbc73bbea61fd04bc3fc4fe9320d1d898f433ee31feaa0d597` |
| SELF | `4842f6087549ec22f9ac96ab43f504d76ec851c3d9b4220028520fe1d27c8656` |
| VPK | `d07ada4df4df8550184e0e333a35e8caa78325aec8b3ad8741861bbbe9cb5707` |
| Shader pack | `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903` |
