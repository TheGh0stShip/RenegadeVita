# Dev260 | Keep renderer diagnostics usable across the campaign

## Dev259 physical run

The user authorized physical campaign play and controlled the Vita.
The paired VDB profile identified PS Vita hardware. The prior executable,
both quicksaves and the input configuration were pulled and SHA-256
verified before the executable was replaced. The installed executable
matched the SELF in the dev259 VPK. No synthetic input was sent.
Basic process status incorrectly reported stopped. The authenticated
target list showed the launch PID and the runtime log kept growing.

The frontend selected M13 from the campaign without a save. Level load
to first frame took 33,138 ms. The flight recorder showed player control,
position changes and Area 4 conversation activity. The tester reported
seeing the cinematic before M01. The main log reached its cap after the
5,880-frame performance sample. The independent frame file continued
through frame 10,200. Frame 10,049 in the summary was the last mission
state change, not the last simulation frame.

Local evidence is in `build/device-evidence/dev259-20261216-202029/`.
The 4,887 contiguous M13 frame rows from 4,133 through 9,019 in
`202824-frames.csv` had median / p95 / p99 / worst frame times of
24.545 / 53.650 / 110.662 / 703.931 ms. The last 240 frames had a
48.347 ms median. Of the 703.931 ms frame, simulation took 671.546 ms.
These are observations during live play with diagnostic collection.
They do not establish a particular cause or a performance improvement.

## Diagnostic change

In `202713.log`, 29,005 redundant first-use lines accounted for
3,410,837 of 4,194,272 bytes. Switching render targets resets native
GL state. This also rearmed five diagnostic flags, so repeated frames
could describe the same operation as its first occurrence. Dev260 moves
the flag resets to the existing gameplay statistics reset. It preserves
shader, sampler, viewport and texture cache invalidations, frame timing,
the logging limit and critical-line reserve. The risk is losing a
repeated diagnostic after a target switch. Per-window first use is the
intended scope. The effect on physical log lifetime is unverified.

## M13 to M01 on the same Vita

The first session ended with 10,218 frames in the lifecycle line
preserved in `203251.log`. The campaign film was reported by the tester.
The flight recorder reset to M01. The original application process
remained present. No direct level entry, manual load or relaunch was
used. The capped log does not establish individual score, rank-write
or cinematic substeps. The combined evidence establishes M01 entry.

M01 reached level post-processing and recorded 591 consecutive frames
from frame 1 in `203357-frames.csv`. The first frame took 2,261.318 ms.
Frame 7 took 262.628 ms, with 248.082 ms in simulation. The old freeze
at the end of frame 6 did not recur in this run. The median / p95 / p99
over the 591 frames were 39.365 / 127.062 / 237.293 ms. The recorded
backend error, missing texture, stream open failure, audio output write
failure and incomplete render counters stayed zero in this sample.
These counters cannot verify appearance or sound quality.

The recorder showed player control at frame 164, a new objective by
frame 452 and changed player positions. The autosave appeared after
the M01 load. Its 863,983 bytes were backed up privately and verified
against the device hash. No reload was attempted during play. The
paired crash snapshot command rejected a missing identity in its
client response. No crash-free claim relies on that command.

This is evidence of progression, not release acceptance. Do not replace
the live executable or send input while the tester is playing.

## Dev260 validation

Eight focused renderer tests passed outside the tracing sandbox.
The 74 ASan/UBSan probes with leak detection, 1,690 Python contracts
and 583 canonical tests passed. All 697 ARM steps completed. The build
mapped 685 inputs including 635 original units with zero unmapped staged
inputs. The 18 manifest entries and 16 diagnostic files verified. The
installed Vita3K SELF matched the VPK. No launch or physical deployment.
The integrated host log is retained from dev211.
