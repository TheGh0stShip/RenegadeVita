# Dev305 and dev306 live campaign navigation

## Selecting a paired PSTV or handheld explicitly

With a development build running in campaign gameplay, use the same
device, profile and executable identity as the frame collector. Set the
variables below from the local bridge installation and matching build
receipt. Keep the profile private. Omit `--execute` to prepare files locally.

```sh
python3 -B tools/vita_debug_navigator.py --mission M13 --device pstv \
  --vdb-src "$VDB_SRC" --profile "$PSTV_PROFILE" --candidate "$CANDIDATE" \
  --expected-eboot-sha256 "$SELF_SHA256" --execute
```

All five target options must be supplied together. The navigator checks
the model, installed executable digest and live Renegade target before
writing files. The candidate label describes the expected build. Confirm
it in the returned runtime log. Omitting all five retains the original
handheld wrapper. Do not run the legacy command for a PSTV test.

On PSTV, process-status and app status returned a negative result while
debug targets listed Renegade and its log was advancing. Check debug
targets before replacing a build or assuming a crash. The dev398 replay
consumed the request and recorded seven new shader keys during renderer
shutdown. The navigator enable flag persists until removed. Remove only
a matching flag created for the current test, after request consumption.
Save and verify the prior executable and saves before testing.

## Selecting a destination on dev306 and dev326

The original **Load Game** screen lists readable saves and ranked campaign
replays. There is no standalone debug menu. The paired diagnostic helper can
also select an unranked mission. Choose `M00_Tutorial`, `M13`, or `M01`
through `M11`. A checkpoint must already exist as a save. There is no
arbitrary mid-mission chapter selector. Save first if progress matters.

Use a development build with checkpoint support enabled. During
active campaign gameplay, send one of these commands through the paired bridge.
Use an existing save name for the checkpoint command.

```sh
python3 tools/vita_debug_navigator.py --mission M11 --local-input --execute
python3 tools/vita_debug_navigator.py --checkpoint quicksaveB.sav --local-input --execute
```

Omit `--execute` for a local dry run. Back up saves before testing. The helper
writes only diagnostic configuration files. The engine retains its usual
autosave behavior. A jump leaves unsaved progress behind.

Dev304 shared its live queue with startup and sent both weapon triggers.
Dev305 reserves a single `debug-navigator-request-v1.txt` under user/config
for live requests. The exact Select+Start chord avoids the triggers and the
runtime checks mission mode before reading files. Practice and multiplayer
cannot consume the request. The original startup files remain independent.
The helper refuses to overwrite pending requests, including startup requests.

On dev306 the paired bridge taps Start for 180 ms. If the input misses,
release the buttons and press Start alone
during gameplay. A pending request survives restart but cannot launch on boot.
Check the runtime log for `A4 debug navigator: accepted`, orderly teardown
and a successful load of the intended destination. A delivery receipt alone
does not establish that the game loaded. Mission replay does not prove normal
campaign progression.

## Host evidence

Twelve focused tests passed, including simulated VDB delivery and refusal to
overwrite each busy queue. The traced run failed under LeakSanitizer. The
untraced canonical retry used the dev211 retained integrated host log and
`RENEGADE_HOST_CURL_INCLUDE=$PWD/build/host-deps/usr/include/x86_64-linux-gnu`.
It passed 566 of 567 primary tests and all 31 supplemental checks. The skipped
TTFS archive test rejected the initial M01-only probe's command line and then
passed separately using `build/dev258-ci/asan/a31_m00_interactive_runtime`.
This covers offline archive handling only.

## Physical dev305

All 697 ARM steps and Vita3K installation passed. The installed Vita SELF
matched `4b87e0effa9416d1740737e9c9835d392886678ff5c21715a6c15b7a143a9373`.
QuickSave B restored M02 and rendered after 34,764 ms. At frame 2,040 the
audio counters showed one silent block and two recoveries. The bridge accepted
the files but rejected the combo because it lacked input.sequence.v1.
The title was stopped via VDB. All three save hashes matched before and after.
Evidence lives in `build/device-evidence/dev305-084313`. Dev306 uses the
supported input.button.v1 operation. While the marker and a valid pending
request exist, Start during campaign play consumes the request instead of
opening EVA. The device reports file state under the CLI's result field.

## Physical dev306

Before launching for an authorized test, place exactly `RVDEV1` and a newline
in `ux0:/data/renegade/user/config/dev-input-enable.flag`. Remove the temporary
flag after the session. Direct VDB taps at 180 and 650 ms returned success but
never reached gameplay. Use `--local-input` for the tested title-local path.

Canonical validation passed 567 primary tests, 31 supplemental checks, 697 ARM
steps and Vita3K install readback. The helper's local input and marker reuse
were added during hardware testing. Thirteen focused checks cover the final helper.
VPK SHA-256 `3ba99c1c0cf173afadd4878ee525962ca95fb91990de6c4406c7d4dd8704175b`.
Installed SELF SHA-256 `f79e8269043db50378bc284bd087aa4d4d2dc1c0cd21e6bd9ed7326999a44617`.

QuickSave B loaded M02 with M03 still queued. The title-local Start tap
entered M03 replay (28,645 ms to first frame). The next request loaded
QuickSave B (35,252 ms), restored the player, camera and 22 objectives and
continued through frame 253. Both handoffs used original session cleanup.
VDB stopped the title. All three saves matched their original hashes.
Evidence lives in `build/device-evidence/dev306-085004/final.log`.
