# Dev288 | M07 tank orders, base defense audio and multiplayer spawn readiness

M07.ldd has two light tanks with slots 101097,0,0 and three with no location target. The six-second callback could pick zero. Both initial and repeat orders now resolve all three slots, retry missing targets and preserve direct combat priority. No new target coordinates or save fields.

Skirmish00.ldd binds the Nod turret and C&C Obelisk. Failed token creation now leaves a known zero ID. Both campaign and C&C Obelisk scripts retain horizontal targeting limits while positioning the sound 20 units below the weapon. Previously flattening Z for the range test moved every sound to world Z = -20.

Initial LAN and direct client waits now require the same bidirectional player, body and control-owner links as gameplay. A LAN host can have other players at startup. Round loading reacquires the local player and respects the direct client's original active and in-game requirements. No packet layout or spawn authority changes.

Fresh ASan host build completed 683 steps. Both M13 and M01 intro diagnostics passed two in-process cycles with leak detection. The client wait probe exercised 128 combinations without a live server. The retail chain passed 36 entries. Static coverage found 7,677 authored bindings, 23 blocker findings and ten unselected original network factory owners. This count alone does not prove runtime omissions.

## Validation

46 focused checks, 20 host self-tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified the install without launch. No hardware result. The canonical suite retained the dev211 integrated log and dev258 TTFS probe. The package manifest matched all 18 entries and the diagnostic archive matched all 16 files. Evidence is local under build/dev288-ci/.

- VPK SHA-256 440588ee26ed76c7f15a6f1e98d0aaeb2519e88589ec01f1972014a82310b42d
- SELF SHA-256 bc4937272d9b4e428997991b1f19e14a0d8b9893226160b7f2e6a816492f3a2a

Verify M07 tank targeting, Skirmish defenses, LAN hosting and TT round changes on hardware. The script audit still has 21 unresolved bindings. Save and reload coverage is incomplete.
