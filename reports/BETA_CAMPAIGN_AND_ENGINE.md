# Campaign and engine changes after dev500

**Internal alpha · December 29, 2026.** [Dev500](DEV500_ENGINE_AND_CAMPAIGN.md)
remains the last packaged build. The source in this revision passed a
native ARM link. No new VPK, emulator install, physical run or public
release was made. The [campaign beta gates](campaign/BETA_READINESS.md)
remain open.

## What changed

| Path | Failure found | Change and evidence |
| --- | --- | --- |
| Shared dialogue | An ordinary conversation could take a speaker before being refused and silence an active key conversation. A finished key could suppress the next line from its end callback. | The manager ignores finished keys and retires superseded lines before the survivor claims a shared actor. Cleanup applies only to the current owner. A script stop releases its lookup reference. Tests exercise the original start, stop, tick, handoff and remark callbacks, including nested stops. |
| [M03 keycard](campaign/M03_READINESS.md) | An early grant could skip the briefing that normally adds 1007, leaving EVA without the completed entry. | The grant adds the authored row silently if needed and credits it once. Both M03 steps recorded status 1. The regression also covers a later briefing. |
| [M08 lab](campaign/M08_READINESS.md) | The 805 HUD entry lacked a target. Removing it could hide 806. The victory path left 805 pending, and the old host probe expected that result. | The delayed event carries the live actor, with its authored spawn as fallback for an absent or legacy player sender. Entries 805–807 remove their own icons. The native landing callback credits only pending 805 before the original victory call. Three host cases verify the state change. |
| [M10 radar](campaign/M10_READINESS.md) | The two zones refer to an M03-only announcement. The similarly numbered M10 record is unrelated. | The named conversation still takes precedence. On lookup failure the original dialogue engine resolves the single localized line, subject to key priority. Tests cover both zones, both prerequisites, ordinary and missing lookups, priority and radar restoration. |
| [M11 escort](campaign/M11_READINESS.md) | A refused or interrupted warning could leave the entire sequence busy. | All three monitors register before playback. A failed warning can retry on later damage while Sydney is alive. The original death, timing and victory rules are unchanged. |
| [Texture and sound memory](PERFORMANCE_HYPOTHESIS_LEDGER.md#texture-decoding-and-audio-pressure-after-dev500) | Tightly packed surfaces needed a second image. Unused sound images could occupy heap when play needed it. | Direct decoding saved a 128 KiB temporary in the 256 × 256 fixture. A 24 MiB pressure case released 12 MiB in 24 steps. These measurements cover host fixtures. |

The [conversation test](../tools/test_conversation_ownership.py) checks
that refusal reports INTERRUPTED while the manager ends a displaced
line with ENDED. A stopped replacement must not orphan a still-playing
speaker. The [M11 test](../tools/test_m11_escort_warnings.py) includes
six original negative controls and 12 interruption and retry cases.

## What the authored data establishes

- **M08.** Controller 100002 receives event 805/3 after two seconds. The
  sender is a remapped object reference. No new save field is needed.
  The script that could send 805/1 on death has no identified binding
  on this preset or in the level. Calling it as well as the native landing
  would duplicate the mission-end request. The correction uses the
  existing objective manager at the native decision point.
- **M10.** Zones 1110022 and 1100160 share the original once-only flag.
  The M03 level record at byte 686058 contains a single non-key remark
  with text ID 3765. The M10 level and global conversation tables lack
  that name. M10CON068 refers to text ID 2549. The fallback calls
  `SoldierGameObj::Say_Dynamic_Dialogue` with the matching string ID so
  the installed language database supplies text and sound. No speech,
  dialogue text or retail assets are embedded in the port. Both zones
  were present in the host survey. Audible delivery remains unverified.
- **Coverage.** The [static dialogue scan](campaign/CONVERSATION_GATED_OBJECTIVES.md)
  found 292 cases, including two requiring review and three missing names.
  The M10 lookup remains a real name miss. A shared numeric action ID
  accounts for the M08 warden review, as detailed in the mission report.
  The [binding scan](campaign/SCRIPT_BINDING_CLOSURE.md) found 19 unmatched
  references among 7,663. Absence from both registries does not settle the
  gameplay impact. The [asset audit](campaign/ASSET_CLOSURE.md) still has
  178 unresolved name and category pairs. The full retail sequence
  catalogue and its admission checks are incomplete.

## Host evidence

The M08 probe ran the final host runtime at a fixed 16 ms step for 9,000
frames. At frame 7,200, all three cases had completed objectives 801–803
and a pending 805. At 7,500 all four were complete.

| Case | State exercised | Victory frame | Result |
| --- | --- | ---: | --- |
| Handoff | End M08 and load M09 | 7,254 | Passed |
| Mid-scene reload | Frame 3,500 with control suspended | 7,214 | Passed |
| Lab reload | Frame 6,600 with the same actor ID and health on both sides | 7,224 | Passed |

These are scripted host probes. The following routes used the existing
assisted runner with zero restarts. Restored health and armor are summed
over each run. Simulation steps describe the host clock. They do not
measure rendering speed.

| Runtime | Start | Step | Consecutive wins | Outcome | Restored | Teleports |
| --- | --- | ---: | --- | --- | ---: | ---: |
| First integration | M03 | 16 ms | M03–M11 | Finished | 36,381 | 0 |
| First integration | M03 | 33 ms | M03–M10 | M11 failed at 51/60 | 34,318 | 0 |
| Revised handoff and M08 | M03 | 16 ms | M03–M06 | M07 failed at 17/34 | 8,430 | 1 |
| Revised handoff and M08 | M03 | 33 ms | M03–M10 | M11 failed at 51/60 | 36,528 | 0 |
| Final host | M08 | 16 ms | M08–M10 | M11 failed at 49/60 | 18,189 | 0 |
| Final host | M08 | 33 ms | M08–M11 | Finished | 32,518 | 0 |

None of the six routes skipped goals. The earlier M03 victory predates
the final changes. The M07 failure arrived after the original one-second
delay, before 701 completed. In the final 16 ms run, injury messages were
recorded before Sydney died at the first silo lift. The 33 ms run passed
the same area. These observations support keeping the failure rules and
investigating ordinary escort play. They cannot establish unassisted
progression, rendered HUD accuracy or native playback quality.

## Verification and identity

- Parent commit `48bf7ecd99484b5b0d7a79a0eabf47e78895a082`.
- 879 ordered staging patches, SHA-256
  `ff5eaddcaca4abcc4a1c3d64429d9004fe9f01c0e7072d01394f768b46a6e485`.
- Final host SHA-256
  `868ff8ce78ed92ae5df52788be05e92838e187b8e26c973280aeacc4c8bdb047`.
- 144 focused tests and 1,433 pure tests passed. The fast build's
  separate 593-test suite, 32 DDS alias checks and 13 render-state
  checks also passed. These suites overlap. The focused tests include
  address, undefined behavior and thread sanitizers.
- ARM ELF32, little-endian EABI5, hard-float. All seven compile artifact
  checksums matched. The script link audit found 1,637 registrations.
  The CI fixture label `A3.5-dev209` applies only to the compile check.
  The final native ELF SHA-256 is
  `25f086ec26467d769506d41f8daef00b03db60c16c4dbc3d2cfcac91ced1162e`.
- Local logs and artifacts are under `build/beta-ci/next-beta`.
  The two earlier host binaries begin with hashes `e853a01ca819`
  and `48afeefe22c6`. The final evidence is in `native-final`,
  `m08-exact-*` and `integrated`. Only code, tests and summaries
  belong in the public repository.
