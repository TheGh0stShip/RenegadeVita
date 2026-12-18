# Dev291 | Recover delayed TT vehicle occupants

The b9000 vehicle importer used to discard a positive seat ID if the soldier had yet to arrive. Vehicles now retain unresolved IDs until the client finishes importing a matching creation packet. New snapshots, assignment elsewhere, deletion and vehicle destruction clear pending claims. The released Add_Occupant path still owns entry. A newer frequent update keeps its engine and gunner settings. No per-frame scan was added.

The isolated sanitizer fixture exercised delayed arrival, reassignment, repeated notification, a duplicate claim, cancellation, occupied soldiers and teardown. Both production compilation units were built for ARM independently. The first staging attempt failed because the patch preceded the retail seat-width adaptation. Applying it afterward produced all three tested files byte for byte.

The 683-step host build passed two loaded TT vehicle cycles and all seven retail control vectors in each. The previous dev290 host passed M02 and M04–M11 twice for 120 frames per cycle and all 17 loopback resource preparation cases. The host omits decal draws in M10 and M11. The Vita path still requires visual inspection. No mission was played to completion in these runs.

## Validation

64 focused checks, 20 host self-tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified the install without launch. No hardware result. The canonical suite retained the dev211 integrated log and dev290 TTFS probe. The package manifest matched all 18 entries and the diagnostic archive matched all 16 files. Evidence is local under build/dev291-ci/.

- VPK SHA-256 7c1f4a70f1cf33599c68189dcee0095d285456029d021f8abbe28df0c2b2263b
- SELF SHA-256 6bf6ff861c59fd2312d43aebb0b2bfb237664b8c3a27d71fcc7b37e637f8fb1f

TT seat order is covered by isolated tests. Cross-round ownership and late arrivals in a live TT session remain unverified. Dev290 host runs exposed M03 weapon leaks and missing host WWUI setup in Practice and purchase tests.
