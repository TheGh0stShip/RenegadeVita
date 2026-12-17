# A3.5-dev274 | WWAudio stream open ownership

## Failure and fix

WWAudio obtains a FileClass before it knows whether Open succeeds. A failed
open left the object without an owner. The Miles reader receives no handle
on failure, so it cannot invoke the close callback. Return the unclaimed
file through WWAudio's existing Return_File path. Successful opens still
transfer ownership to the close callback. A missing object needs no return.

The host fixture replays the staged original callbacks. Before the change
a simulated open failure left an extra live object on the next success.
After the fix the fixture verified 1,000 missing objects, 1,000 open failures
and 1,000 successful opens. All 2,000 acquired objects were returned once.
Both focused ASan/UBSan tests passed. A separate instrumented M01 host run
linked the new WWAudio.cpp and passed two in-process cycles. Both released
the original audio handles. See `build/dev274-ci/{old.log,fixed2.log,mix/run.log}`.

There were no stream open failures in the dev269 M01 and first M02 flight
rows. The fix addresses resource loss on a failure path. It does not
explain the measured frame spikes and has no claimed performance gain.

## Physical timing follow-up

On dev269 the M02 quicksave B reload took 1,333.345 ms on its first frame.
WWAudio update accounted for 850.554 ms. M01 quicksave A also had a long
initial audio update. WWAudio runs once after render, so this appears
inside the renderer timing column. Early playback includes a large music
stream. These measurements do not isolate the cost of opening the stream.

The M01 trace had 786 of 789 inter-frame gaps over 5 ms outside measured
frame work on one 30-frame phase. First M02 had 869 of 872, excluding a
known EVA pause. The phase follows the process-wide diagnostic sampler
across loads. Both the memory and audio samplers run then. Review duplicate
VitaGL allocator walks and verify on hardware before attributing the
whole phase cost to a particular function.

No changes were made to the running dev269 executable.

The canonical build completed all 697 ARM steps and 583 checks. It retained
the dev211 integrated host log. All 18 manifest and 16 diagnostic entries
verified. Vita3K installed the matching package without launch.

- VPK SHA-256 `22818504119f1fe7279626c8184c61ea6c4c465957c0b5cc33d8c8cc2b1af521`
- SELF SHA-256 `351fb3099e921b93abb0be55858f46ec0b7fb8de2e96ec9fd6c914c4d6b03999`
