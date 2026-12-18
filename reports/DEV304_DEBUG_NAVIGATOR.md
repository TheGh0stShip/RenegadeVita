# Dev304 remote campaign navigator

Dev304 adds an opt-in diagnostic handoff for jumping from a live campaign
session to an original mission replay or an existing original save. It never
loads another world over the active one and never fabricates campaign state.

## Operation

- The native path exists only when `RENEGADE_DEVELOPMENT_CHECKPOINT=1`.
- `ux0:data/renegade/user/config/debug-navigator-v1.flag` must contain exactly
  `RVNAV1` followed by a newline.
- Exactly one existing request must be queued: `RVMS1 <mission>.mix` in
  `dev-mission-launch-v1.txt`, or `RVCP1 <slot>.sav` in
  `dev-checkpoint-launch-v1.txt`.
- VDB or a physical controller injects `L+R+Select+Start`. A validated request
  is consumed once; malformed, ambiguous or missing requests fall through to
  the ordinary EVA pause path.
- The active session tears down normally. Mission requests then enter through
  `CampaignManager::Replay_Level`; checkpoint requests enter through the
  original `SaveGameManager`/`GameInitMgrClass` load route.

`tools/vita_debug_navigator.py` prepares a bounded request and, only with
`--execute`, uses the existing paired VDB wrapper to push it and send the
180 ms chord. It refuses to replace either kind of pending remote request and
retains a candidate-scoped receipt without credentials or save contents.

## Evidence

- Eleven focused parser, path, lifecycle and helper tests pass.
- A development-enabled ARM build completed all 690 compile/link steps.
- The initial SELF conversion exposed a 4,188-byte segment-layout overrun.
  Cold development/frontend routines were size-optimized locally; gameplay,
  renderer, audio, AI, physics and serialization optimization were unchanged.
- The corrected nine-step ELF/SELF/VPK package completed and candidate identity
  passed. The seven-file VPK contains no retail data.
- VPK SHA-256:
  `1b91374ca16dbf71b6cfa252ed2fd9347962c924a93998b05b1d189e35764cde`.
- ELF SHA-256:
  `38bc34f9a2ce8848c05c795cc74d6de7cf92d9b288c973faddeb2f47e73e2d23`.
- SELF SHA-256:
  `b53fa5468734ae4feca23f5f1aa5451f870b5e681dc0fbe437da3b1a7c995601`.
- MAP SHA-256:
  `4dd97d30cbe36ae82bc15a8b016b2104ec180b99f06e0b2e5c1924ed8f38436a`.
- Vita3K installed the title-scoped VPK and read back the matching SELF without
  launch. Receipt:
  `build/vita3k-backups/A3.5-dev304-setup-20261218T142918345293Z/setup-receipt.json`.

## Canonical and physical boundary

The canonical runner stopped before ARM configuration: its traced execution
wrapper prevented LeakSanitizer subprocesses from starting (the previously
reproduced `ptrace` limitation), and the host TTFS probe lacked system curl
headers. It reported 10 failures and 32 errors across 549 tests; this is not a
canonical pass. The independent focused tests and development-enabled ARM,
package, identity and Vita3K gates above passed.

No physical Vita file was accessed or modified and the chord has not been
exercised on hardware. Mission jumps are standalone replay diagnostics and
cannot count as normal campaign progression evidence.
