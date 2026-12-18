# Dev303 M11 campaign finale evidence

Dev303 adds a host-only diagnostic for the original terminal campaign path. It
does not replace campaign progression, decode movies on behalf of the engine or
add a Vita gameplay shortcut.

## Result

- M11 ran for 600 frames through the original scene, player and script owners.
- `CampaignManager::Continue()` created the real `IDD_SCORE_SCREEN` dialog and
  the harness closed it through `ScoreScreenDialogClass::End_Dialog()`.
- The original movie owner requested exactly `Data\Movies\R_Finale.bik`.
- The host has no Bink decoder provider, so the existing fail-closed movie
  boundary recorded one skip and continued through `Movie_Done()` semantics.
- The terminal callback returned to the original main menu with Movie, Score
  and Combat inactive, no autosave request and no nonexistent M12 transition.
- Serialized terminal campaign state was 20 bytes and matched a freshly reset
  `CampaignManager` state byte for byte.
- AddressSanitizer reported no fault. Sixty-eight focused campaign, save,
  completion, frontend, load-failure, control and flight-bundle tests passed.

Accepted host evidence and hashes are retained in
`build/dev303-ci/finale-host-final.log`,
`build/dev303-ci/focused-tests.log` and
`build/dev303-ci/accepted-host-evidence.sha256`.

## Canonical package

- 555 primary tests and 31 supplemental checks passed.
- All 697 ARM build steps passed for the native Cortex-A9 target.
- VPK SHA-256 `17b35d7d36c7324f26b07d32edf370bfb2b0ff5232261c90b3374d9f6254c324`.
- ELF SHA-256 `509f3cc90c2880d98db0b62e2c420416a94b6bace58d32330e4036e714c4a443`.
- Map SHA-256 `319e4aa8fab5346f071e661be18560cc3e12bce723e099f10380ed953ae882cc`.
- Installed Vita3K SELF SHA-256
  `ce5ac3b13c6c62abcf3f6509d6ca6560c2d4185a9809968f9af08b2c418aadc9`.
- Vita3K installed and hash-verified the title-scoped package without launch.

## Evidence boundary

This proves the original host-side M11 intermission and terminal catalog
lifecycle. It does not prove finale video/audio playback, visual parity,
physical frame pacing, save durability or full M11 gameplay on Vita. The
latest physical campaign session remains dev285; no physical Vita filesystem
was accessed for dev303.
