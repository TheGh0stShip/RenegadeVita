# Dev290 | Campaign, Practice and multiplayer shortcut releases

Select shortcuts now keep the buttons they used until physical release. Releasing Select before Square or Circle no longer turns a campaign quicksave or camera toggle into reload or crouch. Changing a radio page consumes the old command key and releasing Select first suppresses held fire buttons. Dialog transitions and input flushes also suppress consumed presses. Recording and button telemetry retain the sampled input.

The production input helper was exercised under sanitizers for repeated samples, opposite release orders, page changes, dialog transitions, unrelated Start input and fresh presses. The fresh 683-step host build passed all 20 self-tests. Controller bindings are in [Controls](../docs/CONTROLS.md).

## Validation

63 focused checks, 20 host self-tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified the install without launch. No hardware result. The canonical suite retained the dev211 integrated log and dev289 TTFS probe. The package manifest matched all 18 entries and the diagnostic archive matched all 16 files. Evidence is local under build/dev290-ci/.

- VPK SHA-256 ae8e1b9dbf1bff9a6a1e878c6c442f8ce45557fb71d3a056110d484c6bc83338
- SELF SHA-256 f0e08762ff21b4c485895346b3cce6f4e5988b314db91d13e034f14772ac019c

Physical controller timing, PSTV, live TT chat and radio delivery remain unverified. Later missions and full Practice matches still require integrated testing.
