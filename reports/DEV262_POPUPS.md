# Dev262 original Quit and campaign popups

## Cause and changes

The final dev259 recorder tail places the original player death at M01
frame 20309. The popup already existed when the menu changed from
960×544 to logical 800×600. WWUI builds control rectangles and button
renderers during dialog creation. It builds sentence renderers on first
draw. Mixing these resolutions moves text to the right and upwards.
Dev262 uses the menu's logical Render2D coordinates while cGod opens
death and failure dialogs, including the fallback calls. The scope restores
the previous value without touching the viewport or device. Original
button sizes, positions, focus, and restart/load/quit behavior remain intact.

The main-menu factory created QuitVerificationDialogClass but the campaign
template selection skipped IDD_QUIT_TO_DESKTOP (129). The original chat.rc
defines the prompt, IDC_QUIT and IDC_BACK. Dev262 includes that resource
and checks both commands. The menu still owns confirmation and dispatch.

## Evidence

- 48 focused tests passed. The generated controls match the original
  resource compiler across 59 dialogs and 731 controls. An isolated
  sanitizer fixture checked nested scope restoration 100 times.
- A private host harness called the original menu command, verified the
  active dialog ID and three controls, focused each button and pumped
  Enter down/up through WWUI. Back restored the previous dialog count
  with no exit request. Quit set the original exit request. The fixture
  then cleared its host trace to continue. Both cycles ran the M01 intro
  for 1800 frames each with ASan, UBSan and leak detection enabled.
  See `build/dev262-ci/popup/run.log`. No physical button or exit proof.
- The ARM resource audit found the Quit template. Unselected advanced
  movement, miscellaneous, advanced controls and multiplayer options
  templates remain separate coverage questions. The audit counts IDs,
  not reachable features.

## Physical performance follow-up

The separate dev259 log tail retained windows 218–253 after the main
log cap. Audio reported 1353 cumulative lock-starved buffers and zero
recorded output failures at session end. A sound-buffer load reached an
estimated 100.37 ms in window 221. Window 231's 262.46 ms frame included
about 232.15 ms in dynamic object rendering. Timing estimates are sampled
and inclusive. Do not sum nested scopes. First compare cold and warm
original sound-buffer loads and dynamic object submissions at identical
camera and input. Do not change mix levels or reduce effects on these data.

The profiler missed 157065 scope entries across the last 4200 frames of
that tail. A private synthetic host fixture using 320 distinct labels over
120 frames after normal fixture traffic dropped 9000 entries at 256 slots
and zero at 512. Larger tables cost memory and scanning time. The production
setting is unchanged pending repeatable timing. Receipts are under
`build/dev262-ci/` in profile.log, saturation3.log and physical.sha256.
See [the physical review](DEV261_CAMPAIGN_REVIEW.md) for frame percentiles
and remaining audio and visual defects.

## Next physical run

Test main-menu Quit → Back, death and failure button alignment, M01
quicksave and reload, subsequent transition to M02, and final Quit →
confirmation → LiveArea. Compare sound balance, stutters, hints, the
waterfall and vehicle destruction. Keep the backed-up M01 autosave.

## Package

The 74 ASan/UBSan probes with leak detection, 1,690 Python contracts
and 583 canonical tests passed. All 697 ARM steps completed. The build
mapped 685 inputs including 635 original units with zero unmapped staged
inputs. The 18 manifest entries and 16 diagnostic files verified. The
installed Vita3K SELF matched the VPK. No launch or physical deployment.
The integrated host log is retained from dev211.
