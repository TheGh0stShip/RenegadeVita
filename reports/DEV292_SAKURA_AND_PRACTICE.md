# Dev292 | Release Sakura’s weapons and restore Practice dialog input on the host

Sakura's helicopter allocates three weapons separately from its vehicle weapon bag. The original destructor released only its path. Two host M03 cycles leaked 1,746,870 bytes including indirectly retained allocations. The boss now deletes all three weapons before replacement and destruction. The fresh M03 run completed both cycles with leak detection enabled.

The host multiplayer session now initializes the original dialog manager before the first network tick, confirms the Practice team selection through the dialog and releases the UI once. Both Practice cycles counted 14 MSK_Soldier observers. Both teams passed the purchase probe, including paid and free characters, insufficient funds, refill and vehicle checks. Separate stock loopback processes passed world entry and purchases.

The fresh 683-step host engine ran M02–M11 twice each for 120 frames per cycle. TT soldier and vehicle state and the harvester lifetime tests passed. These are startup and short simulation checks. Host rendering omits decals in M10 and M11. No public server or physical device was used.

## Validation

64 focused checks, 20 host self-tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified the install without launch. No hardware result. The canonical suite retained the dev211 integrated log and dev291 TTFS probe. The package manifest matched all 18 entries and the diagnostic archive matched all 16 files. Evidence is local under build/dev292-ci/.

- VPK SHA-256 df7d24ab9a8879d7fbdd0140ec17b6f7babd031e4cd805120320926c7d73c612
- SELF SHA-256 222ec223e77210f16fbaf885b1f8dd857112bb734133c7e8f8cb0b69faf80963

New host saves in the experimental dev293 M02 and M03 reload probe still fail during restoration. Full campaign progression, extended Practice matches, physical performance and live TT play remain open.
