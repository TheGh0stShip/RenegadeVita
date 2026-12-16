# Dev252 mission startup and saved state

## Packaged candidate

The native build completed 697 steps with 685 selected inputs, including
635 original units and zero unmapped staged sources. All 18 manifest hashes,
16 diagnostic payloads and the seven-entry VPK matched. The installed
Vita3K SELF matched the package. The emulator was never launched. The
paired VDB preflight returned no route to the device. No deployment.
A3.1.4 remains the accepted physical tutorial baseline.

Hashes are in BUILD_STATE.json. The retained inputs are under
local-builder/logs/dev252-inputs.json and the candidate logs under
build/dev252-ci/canonical-151909.log and verification-152748.log.
The installation receipt is under build/vita3k-backups/
A3.5-dev252-setup-20261216T212736590648Z.

## Host validation

All 72 ASan/UBSan probes passed with leak detection enabled, including
the original WWAudio configuration required by the vehicle fixture.
All 1,689 Python tests passed after moving the editor patch ahead of the
optional tutorial instrumentation and checking its input at that position.
The earlier staging-order failures are retained locally. See
build/dev252-ci/asan-probes-151802.log and python-151835.json.

A traced environment prevented leak checking at process exit in the first
build. Running the unchanged suite outside that environment resolved it.
The 582 canonical tests passed. Integrated play remains held and the
build retains dev211's integrated host log.

## Why the tutorial could open without its scripts

LevelEdit writes a first-load CombatManager block without the game-only
history field. The port required it before publishing IsFirstLoad. The retail
loader tolerated the subsystem failure and could continue with the old
flag. ScriptableGameObj then missed the instruction to start its observers.

Every one of the 27 unpatched Steam LDD files carries the five editor
fields. The fix accepts those fields with or without history on first load.
Resumed games still require all eight fields. A malformed or duplicate
history entry still fails. Difficulty remains the player's selection on a
fresh level. Reload count and history reset as in the original engine.

The local host experiment supplied just the retail combat records, including
the camera, to the actual CombatManager loader. With the first-load flag
initially clear, zero of 27 records loaded before the fix. All 27 loaded
after it. A test observer attached to a real script zone received Created
on the first Think and stayed at one call after the second. The tutorial
start script changed from a four-character sentinel to 20 characters.
See build/dev253-ci/levels/{before-144855,after-144955}.log. The scratch
directory predates the decision to include this change in dev252.

The retained startup test also exercises 26 synthetic records, covering
both first-load formats, all three difficulty choices, player resumes,
missing fields, wrong sizes and duplicates. A separate round trip exposed
a second defect. The first-person view writer stores an int and the reader
expected a bool. Both view states now survive save, load and a byte-for-byte
second save. Short fields fail. See build/dev252-ci/view-151705.log and
asan/probe-logs/probe-028.log under the same candidate directory.

## Vehicle animation restoration

A saved physics reference becomes usable only after remapping. The staged
model check previously ran during simple controller construction. The loader
now creates that controller directly and keeps the soldier's original
virtual call. Live animation requests retain their model checks. A discarded
vehicle with no resolved physics object skips model-dependent bone cleanup.

The retail scan found 2,969 human controller records and six simple vehicle
controller records. Two boats in M01 and M03 and four helicopters in M05,
M07 and M08 matched the expected animation and loop mode. Each of the six
advanced through 12 updates with its WW3D model. The isolated test omitted
the world and disposed of scene callbacks. Missing world references are
expected in this setup. See build/dev253-ci/vehicles/fixtures-145926.*.log,
real-150002.log and models-150206.log. These results cannot establish the
cause of the old PSTV freeze.

## Dialogue, controls and outcomes

- A synchronous conversation reset during Action_Complete invalidates the
  old priority walk. Stop walking it after releasing the local reference.
  The replacement survives for both key and ordinary dialogue. All eight
  reset and chaining cases pass. M00's instructor uses this callback pattern.
- Flush remembers buffered keys that are down until their sampled release.
  Other keys and joystick polling remain independent. The button-state
  executable covers 18 checks including repeated flush and a new press.
- The full frontend accepts mission completion only in mission mode, matching
  CombatGameMiscHandlerClass. Success and failure in each of the four modes
  give eight passing cases. Practice and multiplayer keep their own outcomes.

Local logs are in build/dev252-ci/dialog, modes and asan/probe-logs.
No complete campaign, save migration, visuals or device play is established
by these isolated tests. The 23 open script items remain under review.
