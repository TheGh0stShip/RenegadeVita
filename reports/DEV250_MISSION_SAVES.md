# Mission state in A3.5-dev250

Built on 2026-12-16 from main fd10e66b0e87a08f51a1cd85b5aa136326767bce
and the changes recorded here. The upstream revision remains
3e00c3a1b97381bb28be89a35b856375e0629a08.

## Save and restore

The original mission scripts register each field by numeric ID and byte size.
The ARM compiler had reduced 23 saved enums to a byte. This included M01's
building states and player location. The original PC records use four bytes.

Twenty local enum declarations now explicitly use a 32-bit signed int. The
script registration macro detects enums and dispatches just those fields to
a Combat reader. It accepts PC-width records and sign extends one-byte records
from earlier Vita builds. This preserves M11's undefined location (-1).
The reader reports bad lengths and leaves the destination untouched.
No new ScriptCommands slots or global compiler flag changes were needed.
The internal list uses byte-sized IDs and lengths within its existing limits.
The original engine still owns the chunks, factories, callbacks and field IDs.

## Evidence

- A read-only comparison with the stock Steam Scripts.dll (SHA-256
  `2c7c08525af4446ca3f5d851d12027ab885928d61a7806e827cdb8987517ef0f`)
  found 1,636 names. Of those, 783 register saved fields. Eight duplicate IDs
  among 2,240 registrations leave 2,232 effective fields under the original
  first-registration rule. The host factory walk found matching widths for all
  2,232 and 82 additional fields. Widths cannot establish the meaning of a
  reused ID. The normalized PC and host field lists have respective SHA-256
  digests `6fb8cdcf79e67b1076bb216f797a9e884e5d12e75a6d126ea618b28ee5b033ec`
  and `98d232953614d4f1d78084ce2bd7fae69974d3e2e4ad9f740dd5eeb63010770a`.
  The local comparison inputs and script stay in `build/dev250-ci`.
- Comparing ARM object debug data with dev249 matched 2,255 named members
  across 44 objects. Exactly 23 changed width, each from 1 to 4 bytes.
  This comparison excludes array expressions and four unresolved expressions
  in Test_BMG/GTH. The separate host walk includes the registered arrays.
- The retail-free `--script-autosave-selftest` drives the original factories
  and WWLib in-memory streams. It covers both encodings on all 23 fields,
  adjacent data, rejected lengths 0, 2, 3 and 5, and a subsequent valid load.
  The first version accepted malformed lengths. See the before and after logs
  `asan/autosaves-133948.log` and `asan/autosaves-134117.log`.
- All 66 focused ASan/UBSan probes, 22 focused checks and 26 staging tests
  passed. The canonical build ran 582 checks and completed 697 ARM steps.
  The integrated host log is retained from dev211. No new gameplay run.
- The ARM target selects 685 inputs including 635 original units. All staged
  inputs map to known sources. The integration inventory now includes 38
  previously omitted building and economy units already compiled by CMake.
  The ELF contains 1,636 linked script factories, 38 owner initializers,
  40,900 callback slots and 5,112 overrides. The script link receipt now
  travels in the diagnostic ZIP. The package and per-input hashes are in
  BUILD_STATE.json, the dist manifest and `local-builder/logs/dev250-inputs.json`.
- All 18 dist hashes and the 16 diagnostic payloads matched. The seven-member
  package installed only RNEGA3101 in Vita3K. The installed SELF matched the
  VPK byte for byte. All 49 source data files matched the emulator copy,
  with four additional files preserved. The emulator was left closed.

## Limits

The save test does not establish whole-save interoperability, callback
semantics, a completed mission, or physical acceptance. Mixed enum and
wchar_t linker warnings remain under review. A3.1.4 remains the accepted
physical M00 baseline. The later dev197 PSTV freeze remains open.
The 21 authored and two literal attachments still require investigation.
No TT patch, launcher, retail files or user saves were modified.
