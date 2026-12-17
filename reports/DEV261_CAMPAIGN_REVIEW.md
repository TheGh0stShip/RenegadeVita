# Dev259 physical campaign review and dev261 changes

The tester drove New Campaign through M13, its cinematic and loading into M01.
Session 2 recorded 20,309 frames. On death the tester quit to the main
menu. M01 shutdown was recorded before the main-menu Quit attempt.
The process remained present with a blank screen and dot, then disappeared
after manual LiveArea closure. No clean application exit or M02 acceptance.
The protected local evidence directory is
`build/device-evidence/dev259-20261216-202029`. The installed SELF SHA-256
was `456f91c30d91fe9f8c50f2a09271548b0ba99f22bfa0fbcca7b6b4afaea78821`.

## Timing on real hardware

CSV snapshots through 20:45:59 were deduplicated by mission and frame.
M13 covers 4133–10200. M01 covers 1–591, 4115–10320 and 12345–20280.
Use the previous mission control event, require a player, closed complete
render and preceding sample, skip the first 60 frames and exclude intervals
differing from measured frame work by more than 5 ms to reduce menu and
out-of-frame gaps. These are selected gameplay samples. They do not
measure whole-session FPS or distinguish GPU time from CPU render work.

| Mission | Samples | Frame median / p95 / p99 / worst ms | Render median / p95 ms | Simulation median / p95 ms | >50 ms | Minimum reported vitaGL free MiB |
| --- | ---: | --- | --- | --- | ---: | ---: |
| M13 | 5,626 | 26.15 / 59.91 / 135.94 / 703.93 | 18.00 / 32.54 | 8.06 / 27.71 | 573 | 70.43 |
| M01 | 14,229 | 28.50 / 42.20 / 74.12 / 397.52 | 17.04 / 26.27 | 10.99 / 16.89 | 362 | 55.66 |

M13 frame 8999 spent 671.55 ms in simulation. M01 frame 15062 spent
382.08 ms rendering and frame 9072 spent 286.34 ms in simulation.
On M01 frames above 50 ms, simulation averaged 49.66 ms and rendering
38.79 ms. Frames with texture decodes averaged 44.43 ms versus 30.06 ms
without, but only 256 frames decoded textures and the worst render stall
had none. Measure simulation work and render submission separately with
a fixed replay before adopting changes. Preserve AI and visual fidelity.
No before/after performance claim. Private analysis is in
`build/dev261-ci/filtered.txt`.

## Audio and controls

By M13 frame 5880 the mixer had recorded 539 silent fallback buffers
due to lock misses. The late M01 music cursor advanced and looped, with
a stream length of 175046 ms. This cannot establish audible balance.
Dev261 checks for at least 768 queued samples at 48 kHz before each of
up to three 300 microsecond delay requests after contention. Delay errors,
query failures, low queues and persistent contention retain the silence
fallback. Compare recovered and silent buffers, actual slider values and
track on hardware. Listen for environmental masking. No volume defaults
changed. The prior log hit its cap, so timestamp correlation is incomplete.

29 additional English hints cover quicksave, POW, mainframe, gate,
vehicles, M04 actions, loading screens and training. View switching also
names PSTV R3 and Select + Circle. Retail voice lines, non-English text,
input bindings and retail files remain unchanged. Check residual PC prompts
in play, especially after a map change.

## Unresolved visual and lifecycle findings

- Dialog 129 was absent from the generated resources. The original Quit
  factory needs IDC_QUIT and IDC_BACK. Verify both routes and process exit.
- Death dialog text appeared high and right of the boxes. Check popup
  creation in native gameplay coordinates against the 800×600 menu pump.
- The player reached the waterfall bounds. M01 mesh
  `LVL_01_EXT011.AR3-WTRFALL` uses UPerSec=.3 and source-alpha blending.
  Both 256×256 DXT1 images resolve in retail data, including L05_creek
  and the mission lightmap. Check mesh submission, opacity, sorting,
  texture stages and visibility at the same camera before changing assets.
- Tanks disappeared with little particle feedback. Verify the original
  killed-explosion preset, animation recycler and particle submissions
  against retail. No synthetic wreckage or substitute effects.

## Dev261 validation

The 74 ASan/UBSan probes with leak detection, 1,690 Python contracts
and 583 canonical tests passed. All 697 ARM steps completed. The build
mapped 685 inputs including 635 original units with zero unmapped staged
inputs. The 18 manifest entries and 16 diagnostic files verified. The
installed Vita3K SELF matched the VPK. No launch or physical deployment.
The integrated host log is retained from dev211.
