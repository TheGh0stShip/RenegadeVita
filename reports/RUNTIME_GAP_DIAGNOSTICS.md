# Runtime gap diagnostics

2026-10-03: [script lookup diagnostics](SCRIPT_LOOKUP_DIAGNOSTICS.md) now have
source hooks for factory, object, conversation-name and text-file availability
observations during original threaded loading and gameplay. Opt-in bounded
collection and a load-only analyzer are implemented but uncompiled; neither
lookup success nor absence proves a complete route. Native gates remain open.

These tools pair source/data coverage reports with bounded original-runtime
evidence. They report which route milestones the retained evidence proves and
which it does not observe. “Not observed” means evidence is absent for that
session; it does not mean the retail content or implementation is missing.

## Commands

### Paired device frame retrieval

From dev368, ordinary loads and exits skip diagnostic screenshots.
Select capture, input recording and route replay retain automatic
level-ready and clean-exit capture. Benchmark captures are independent.
The ordinary flight recorder still runs. Use the exact bundle basename
from a successful runtime capture line.
The automatic level-ready frame is separate from gameplay. For a gameplay
frame on a diagnostic run, opt in with input-capture-select.flag under
the title's user/config directory before input initialization. Wait for
the runtime to report SELECT diagnostic enabled=1 and player control.
Use one bounded VDB debug input select pulse. Remove only a marker that
the test created after checking its hash. The next input initialization
then restores objective cycling.

```sh
python3 tools/collect_device_frame.py --device pstv \
  --profile "$PROFILE" --vdb-src "$VDB_SRC" --candidate "$BUILD" \
  --expected-eboot-sha256 "$SELF_SHA256" --bundle "$BUNDLE" \
  --output-dir "build/device-evidence/$BUILD/$BUNDLE"
```

Use ps_vita for the handheld. The output directory must be new. The
collector verifies the model, installed executable, remote hashes, frame
number, process clock, event and BMP layout. It preserves the clean
frame.bmp, frames.csv, state.json and a transfer manifest. Missing
manifest means incomplete collection. Pair with the runtime log for map
identity and build receipts for source identity. Do not infer a match
from the currently installed executable alone.

Two archived dev197 PSTV transfers exercised this distinction. The M13
loading image showed The Scorpion Hunters. The pre-exit image at frame
249 was uniformly black. Its history ended before the exit snapshot.
Both transferred intact. Uniform images cannot demonstrate scene content.
The capture stall belongs to the diagnostic path and should be reported
separately from normal combat timing.

### Live single frame or sparse sequence

With the same Select opt-in on a running campaign mission, use a new
private evidence directory. This sends one 180 ms Select pulse per sample.
The command checks the device, executable, current session, mission,
control handoff, capture opt-in and advancing performance windows.
Close any menus before running it. Keep other input sources idle.

```sh
python3 tools/record_device_sequence.py --device pstv \
  --profile "$PROFILE" --vdb-src "$VDB_SRC" --candidate "$BUILD" \
  --expected-eboot-sha256 "$SELF_SHA256" --commit "$BUILD_COMMIT" \
  --mission M13.mix --scenario m13_spawn_stationary --count 3 \
  --output-dir "build/device-evidence/$BUILD/m13-spawn-01"
```

Use count 1 for a single BMP. Counts 2 through 8 use host Pillow to
encode a lossless animated PNG and decode each frame for comparison.
Time between samples comes from the device process clock. Retain the
original files, manifest and log locally. This is an intermittent visual
sample with synchronous I/O and no audio. Never use it as continuous
video, evidence of intervening events or a performance benchmark.

### Local scene comparison

Run tools/compare_scene_frames.py with two lossless screenshots. Preserve
each source, original size and build receipt. Match the mission, difficulty,
camera, timing, objective and HUD state before interpreting any score.
For PC evidence record the executable and relevant archive hashes first.
Keep unmodified PC, patched PC, desktop port, Vita3K, handheld and PSTV
labels distinct. A TT installation alone cannot qualify a retail scene.

```sh
python3 tools/compare_scene_frames.py "$BEFORE" "$AFTER" \
  --reference-rect 117 0 842 544 --labels PSTV-dev197 PSTV-dev367 \
  --scenario M13_level_ready --output-dir build/comparison-m13-loading
```

This example crops the older PSTV framebuffer using its state.json
presentation rectangle. Both rectangle options take left, top, exclusive
right and exclusive bottom. Omit rectangles for whole-frame comparison.
The optional host Pillow dependency supports side-by-side, blend and
absolute difference output. The manifest reports per-channel mean absolute
error and luminance SSIM averaged over disjoint 8×8 blocks. The two
physical loading images scored 0.897 after normalization. Dev197 centered
725 pixels of artwork while dev367 covered 960. The comparison establishes
a presentation change between two ports. Neither input is a PC screenshot.

Pull the current Renegade log and flight sidecars from a paired PSTV using
authenticated VDB1. The collector reads the device model, verifies the
installed `RNEGA3101` executable hash supplied for the candidate, then pulls
only that candidate’s runtime log and the four bounded flight-recorder
sidecars. Each file is checked against its device-side SHA-256. It does not
launch the game or change device state.

```sh
python3 tools/collect_pstv_runtime_log.py \
  --vdb-src /path/to/VitaDevBridge/src \
  --profile /path/to/paired-pstv-profile.toml \
  --candidate A3.5-dev197 \
  --expected-eboot-sha256 4d81003ab8fcf4dbe8a958623e83600ce4b8ac468f22971e907b65a723bde831 \
  --output-dir build/device-evidence/dev197-pstv-return
```

Pair a returned sidecar bundle with a named route definition and optional
candidate runtime log:

```sh
python3 tools/analyze_runtime_gaps.py \
  build/device-evidence/dev197-pstv-return \
  --candidate A3.5-dev197 --archive M01.mix \
  --runtime-log build/device-evidence/dev197-pstv-return/a35-dev197-runtime.log \
  --output build/device-evidence/dev197-pstv-return/m01-gap-analysis.json
```

The M13 route definition is `tools/m13_reference_coverage.json`. Other maps or
routes can use the same `segments` schema: each segment has an `id`, a behavior
description, and optional original source `owners`. A runtime segment becomes
observed only when its flight events contain an explicit `category=route`
event whose `name` equals the segment ID. The current recorder does not emit
those semantic route markers yet, so its reports conservatively show mission
state, checkpoint/frame scope, conversations and explicit completion markers
without inferring whole sequences from file presence or actor inventory.

## Dev197 PSTV exercise, 2026-10-03

The connected unit reported model `pstv`, firmware 3.74. The installed SELF
SHA-256 matched the requested Dev197 identity:
`4d81003ab8fcf4dbe8a958623e83600ce4b8ac468f22971e907b65a723bde831`.
The VDB collector retrieved the candidate runtime log and all four flight
sidecars. Device and local hashes match. The retained receipt and returned
files are in the ignored `build/device-evidence/dev197-pstv-gap-tooling-20261002/tool-sidecars/`
directory; no save, screenshot or retail asset was transferred, and no
executable bytes or device files were modified by this collection. The
installed executable was checked by SHA-256 only.

The live flight sidecars identify `M01.mix`, contain six frames and eight
events, and reach the original `M01_Press_F1_Conversation`. They show no
objectives and no explicit later route marker. The analyzer therefore reports
the opening conversation observed and subsequent M01 campaign route
unobserved. It does not infer mission failure from the short recorder window.

The persistent runtime log is longer and includes several sessions. It has an
M13 completion marker at frame 249, while the retained M13 sidecar bundle is a
separate 15-frame pre-Ion save-reload session. The tool reports candidate-log
markers separately and does not merge them into that short sidecar session.
For the M13 reference route, none of the seven named sequences is proven by
the 15-frame sidecars. The later completion marker does not by itself prove
intro, rescue, repair/handoff, Tiberium, base/SAM, Ion-strike or ending visual
correctness. The separately retained report makes this session boundary
explicit instead of presenting mixed evidence as one playthrough.

## Limits and next diagnostic step

The current flight recorder observes lifecycle, mission-state deltas, frame
timing, resource counters and a bounded log tail. It does not yet record
semantic markers at original mission trigger/objective transitions. Add those
markers at the original owners after mapping each route segment to its actual
callback; do not infer progress from elapsed time, loaded presets or cinematic
file preparation. Preserve candidate, archive and session identity on every
marker. Until then, this tooling can expose evidence gaps and separate static
source/data findings from runtime proof, but cannot declare an unobserved
segment to be a missing game feature.
