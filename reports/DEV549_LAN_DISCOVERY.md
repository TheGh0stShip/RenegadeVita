# Dev549 · LAN discovery and leaving a match

January 1, 2027. Internal build. [Dev541](../docs/releases/A3.5-dev541.md)
remains the public alpha. This build has no verified two-player match.

## Physical tests

On dev548 the handheld could not select its network adapter. The PSTV
started C&C Field, then crashed while leaving. The matching ELF and
dump located a null game mode in shutdown. The native runtime had
already removed the LAN mode before the original shutdown looked it up.

On dev549 both consoles entered the original LAN screen and received
one another's announcements. The PSTV hosted Field. The handheld
displayed the map with one of two slots filled. Selecting Join did
not get the handheld into play. The host stayed in the pending state
with its two-minute clock stopped. Leaving the match returned the
PSTV to the browser and opened a new discovery socket. Both titles
exited cleanly. The original executables and all 29 handheld and
23 PSTV tracked files passed restoration checks.

The isolated retail PC 1.037 process exited at startup. It supplied
no multiplayer evidence. Previous Internet client tests on other builds
also leave the six physical LAN pairings unverified.

## Changes

- Accept a valid terminated address from NetCtl even when its buffer
  has nonzero trailing bytes. Leave an unavailable adapter unavailable.
- Keep the original LAN mode running in gameplay and in the C&C
  reference screen. Close the session before removing the mode.
- Ignore our own announcements and settle simultaneous name conflicts.
  Each lobby suggests an editable name of up to nine characters using
  letters and digits from the console name with a short local network
  suffix. The suffix can change on another network. It cannot ensure
  uniqueness between unrelated networks.
- Record adapter, presence and navigation events on diagnostic builds.
  The new events omit player names and typed text.

The next test checks whether the original client connection receives
service while the LAN menu is waiting for game options. Require shared
play, replicated movement and score, a second map and a rejoin before
counting any [pairing](campaign/BETA_READINESS.md).

## Validation

All 970 staging patches applied. All 464 host modules passed, running
2,507 tests. The sanitizer jobs passed 84 address and undefined-behavior
probes and five thread probes. The ARM package passed 19 identity checks
and seven Vita3K installation checks. Vita3K stayed closed. The
6,966,481-byte VPK excludes retail data and fonts.

| Artifact | SHA-256 |
| --- | --- |
| ARM ELF | `773e80cd67384d1560dbe3d0483f6f1d664e766536bc0f607ceb59355d8edc79` |
| SELF | `4af158327d7f28b4fbc7d91f7cd5bc691ba546c4f9b915428a141c7b3dca0ba3` |
| VPK | `587f8cde52035ee6159e8713b46c5fe8cfc3d182af5cb648b994f54f454203d6` |
| Shader pack | `1d20b9cfa160b77377b5e8c516c57cbdd7f90e6df9bfce8952be982780450903` |
