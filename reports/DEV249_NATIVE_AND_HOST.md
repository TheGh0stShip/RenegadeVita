# A3.5-dev249 engineering record

## Evidence on 2026-12-16

The recovered dev247 tree led to dev248 on main. This iteration uses main
c7379425da9827bf4ecb7a9c5a2468fe79ebafc1 plus the reviewed changes. The
upstream baseline remains EA 3e00c3a1b97381bb28be89a35b856375e0629a08.
No upstream editing or new retail distribution. Physical A3.1.4 M00 remains
accepted. The later dev197 PSTV M01 intro freeze is unresolved. The paired
VDB handshake reported VDB 1.1, broker ABI 1.6 and the title stopped.
No physical file access, deployment, launch or integrated play test.

| Evidence | Result and boundary |
| --- | --- |
| Canonical build | `bash ./tools/build.sh` completed 697 steps. The four test runs passed 554, 25, 1 and 1. The integrated host log was retained from dev211. |
| Current host | 1,688 Python tests across 299 modules, no skips. Fresh retail-free 65 ASan/UBSan probes and five TSan probes passed. The four additional excluded sources compiled separately. |
| Source coverage | Compile database selected 685 target inputs including 635 mapped originals and one derived staging input. No unmapped staged input. The static 597 count in the generator covers only the older world manifest. |
| ARM | ELF32 little-endian ARM EABI5 hard-float. The engine objects use short enums and two-byte wchar_t. The mixed-library ABI warning remains under review. |
| Package | All 18 manifest entries independently verified. Seven VPK entries restricted to the title. The build ZIP has 15 matching candidate files and an empty device return directory. The link receipt is alongside the ZIP. |
| Emulator storage | RNEGA3101 installed with backup. Installed SELF matched VPK bytes. All 49 Steam inputs matched, with four extras. No launch or gameplay validation. |

Use [BUILD_STATE.json](BUILD_STATE.json) for exact hashes. Retain
`local-builder/dist/A3.5-dev249-SHA256SUMS.txt`, `local-builder/logs/dev249-inputs.json`,
`build/dev249-complete.log`, and `build/dev249-ci` with the Python,
compiler, script comparison and sanitizer evidence. The Steam source is
unpatched. No TT or launcher assumption enters the baseline.

## Engine findings and checks

* The original LAN frontend had outgrown the sanitizer host target. The
  host now includes its original owners, shared logging and scene boundary.
  A real Direct-IP session and a LAN client can both be client-only.
  Start routing now checks the pending matched Direct-IP request. Loopback
  and host-only cases do not establish online interoperability.
* The EVA map kept a borrowed objective address in a 32-bit value. It now
  resolves the original objective ID against current ownership and checks
  marker indices. The player marker has an explicit index even after a
  hidden or failed insertion. The extracted callback test exercises these
  cases under sanitizers. No claim about the actual display.
* The persistent observer test was expecting acceptance of corrupt input.
  It now walks a real nonempty load and checks rejection and recovery for
  unknown, null, duplicate and truncated records. The production rejection
  remains intact. The loader contract passed 51 checks.
* [M01 reinforcement evidence](campaign/M01_READINESS.md) distinguishes
  the working registered callbacks from the three unresolved evacuation
  attachments. Content admission remains 6/10 with 21 authored bindings
  and two literal source attachments open across missions.

## Branching evidence

### Does a compiled campaign retain the stock dispatch surface?

The initial query compared Scripts.dsp entries and registration declarations.
Source selection alone could conceal discarded constructors, a base callback
or a missing linked factory. Follow-up queries compared Steam Scripts.dll
registrations, parameter descriptors and virtual callback slots with the
pinned source and then the actual linked ARM bytes. The Steam binary hash
and normalized registration digest are in `A3.5-dev249-SCRIPT-LINK.json`.
The receipt contains no retail bytes. In particular, three same-name
two-argument methods dispatch to the original base slots. Adding overrides
from names alone would change behavior.

The native check verifies 44 selected source files, 38 registration unit
initializers, 1,636 distinct factory records with Create dispatch and all
40,900 callback slots. It preserves Thumb function addresses. Steam and
pinned source agree on 5,086 overrides. The 5,112 staged overrides include
26 additions in 18 scripts. Review those changes and actual map bindings
separately. The link check cannot prove runtime attachment or completion.

### Can a handheld load an original mission state field?

The initial lead was SAVE_VARIABLE using sizeof. Comparing actual dev249 ARM
debug records against ScriptImpClass::Save and Load identified 23 one-byte
enum fields among 2,255 matched plain member registrations. Four additional
unmatched records in the two test sources declare int, float and Vector3.
The combat reader rejects an over-capacity record. M11 Petrova uses a signed
negative location sentinel, a counterexample to zero extension. Next verify
the reference width, old one-byte loads and unchanged adjacent fields with
the registered owners. Leave non-serialized command enums at their native ABI.
