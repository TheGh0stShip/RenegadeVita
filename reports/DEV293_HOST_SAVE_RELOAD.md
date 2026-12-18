# Dev293 host campaign save/reload

## Result

The original engine's full host runtime now writes and reloads fresh player saves for every retail campaign entry while preserving the retail/Vita four-byte pointer-token format.

This is host diagnostic evidence, not physical Vita acceptance. The Vita remains on the last authorized physical candidate and was not touched.

## Cause and correction

The 64-bit host previously mixed eight-byte process pointers with readers and factories that correctly consume four-byte retail tokens. Naively truncating host pointers fixed the record width but was not a valid identity scheme: ASan allocation regions can contain distinct 64-bit addresses with the same low 32 bits.

Dev293 keeps the retail width and assigns a deterministic per-save `uint32` token to each distinct host pointer. Every original identity writer uses that registry: microchunks, simple persist factories, physics identities, reference lists, paths, portals, rigid-body ODE identities and vehicle seats. `LOAD_MICRO_CHUNK` now uses the same width-aware host reader as `READ_MICRO_CHUNK`. Non-pointer fields retain their original sizes. The code is conditional at the host ABI boundary; native Vita serialization remains four-byte pointer identity.

The staging script also normalizes generated C/C++ inputs to mode 0644. This removes filesystem-migration noise without changing source bytes.

## Evidence

- Ordered staging: 666 patches, PASS; inventory SHA-256 `fe18b71979a375cf7f95d74e33bf569d11603d735300be6912add81b86f5eead`.
- Focused checks: 66 passed under ASan with leak detection disabled only because the Daybreak wrapper is traced.
- Campaign matrix: M01, M02, M03, M04, M05, M06, M07, M08, M09, M10, M11 and M13 each passed two in-process cycles.
- Each cycle pair performed 600 fresh frames, save, teardown, reload, validated player restoration, 600 resumed frames and teardown.
- Matrix results: `build/dev293-ci/full-matrix-fixed/results`.
- Focused log: `build/dev293-ci/focused-asan.log`.
- Host rebuild log: `build/dev293-ci/host-rebuild-token-registry.log`.
- Canonical validation: 555 primary checks and 26 supplemental checks passed.
- Native build/package: all 697 ARM steps passed; the 18-entry artifact
  manifest verified.
- Vita3K: installed SELF SHA-256
  `31b0973dc1c8ad3c6d4db181dd177f9d8dbaf0d91e9d4227d5e9f511180a545e`
  verified without launch.
- VPK SHA-256
  `ae659a85923182537c382afa450b1057af9d75e856e9f39de3d1970a4d46674f`;
  ELF SHA-256
  `f42685e46264dc84b19b7f4689b12ebbb4b1c7a2939f08423cadcb0870d6ef51`.
- LeakSanitizer under Daybreak terminated after otherwise successful runs with its documented traced-process error. This is not counted as LSan acceptance; rerun under Astra.

## Remaining gates

Leak-enabled sanitizer acceptance remains required under Astra. No physical
deployment is authorized or claimed. Full campaign gameplay, objective
progression, presentation fidelity, Practice soak and live TT interoperability
remain separate open evidence gates.
