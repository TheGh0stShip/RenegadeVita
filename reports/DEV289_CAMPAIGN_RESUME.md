# Dev289 | Campaign save restoration and alarm targeting

The engine restores parameters before loading active observers and skips Created. In M06–M09, 26 Load overrides now recover authored patrol routes, unit assignments, difficulty defaults and related settings before applying saved values. No spawn or dialogue callbacks run in those overrides.

M04–M06, M08, M09 and MX0 retain 15 additional fields including artillery positions, surviving switches, engineer targets and trooper IDs. Fixed ID tables exist before load. M06 alarm searches discard dead targets and handle a soldier standing directly at a switch. M10 initializes all three flyover history slots.

The fresh 683-step host engine enumerated 1,636 factories and 2,329 fields under AddressSanitizer. All 15 new field round trips and 23 existing enum cases passed. Focused probes exercised the staged Load methods and nearest-switch selection. The static audit still flags some assignments restored from parameters and callback scratch variables. M11 had no flagged variables in this scan, which does not establish mission completion.

## Validation

48 focused checks, 20 host self-tests, 583 canonical checks and 697 ARM steps passed. Vita3K verified the install without launch. No hardware result. The canonical suite retained the dev211 integrated log and dev288 TTFS probe. The package manifest matched all 18 entries and the diagnostic archive matched all 16 files. Evidence is local under build/dev289-ci/.

- VPK SHA-256 d31fa09676cdc375edfa034524ea5c193df59cfbdfc7023cd43e629e1dc110a3
- SELF SHA-256 ebd693947e7ebee69643878cf56dc46dff054b6e7620bcb0845769b01953997f

Full save reloads, audio callbacks, AI behavior in later missions, Practice and live TT compatibility remain unverified. Old saves cannot reconstruct dynamic state they never recorded.
