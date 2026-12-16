# Dev253 audio loop timing and pooled voices

## Packaged candidate

All 73 ASan/UBSan probes passed with leak detection, alongside 1,689 Python
tests and 582 canonical host checks. The integrated host log was retained
from dev211 while integrated play remains held. Local logs are under
build/dev253-ci in asan-probes-154053.log and python-154247.json, with the
canonical run in build/dev253-complete.log.

The 697-step native build produced an ELF32 little-endian ARM hard-float
executable. Both changed audio units are among 685 configured inputs,
635 original units and zero unmapped staged files. See the input hashes
in local-builder/logs/dev253-inputs.json and build/dev253-ci/verification-155231.log.
All 18 manifest entries, 16 diagnostic payloads and the seven-entry VPK
verified. The installed Vita3K SELF matched the package. No emulator launch.
The paired VDB status check failed before deployment. No physical acceptance
or evidence of a fix for the historical dev197 M01 freeze.

## WWAudio duration on failed replacement

Clearing the old voice exposed a second problem. The original 3D handle
calculated elapsed and total time from playable bytes. With a valid buffer
header and a failed replacement, the total became zero. The staged handle
now uses the buffer's duration when no usable image length is available.
Missing metadata yields zero. A loaded voice still uses its sample length.

The host regression runs the same pooled handle through valid, truncated
and valid input. Its first run returned 10, 0, 10 ms. After rebuilding
WWAudio it returned 10 ms each time, with 960, 0, 960 playable bytes and
position zero throughout. The middle step retains timing without replaying
the old audio. Compare probe-048.log under build/dev253-ci/previous-probes-154053
and build/dev253-ci/asan/probe-logs. The seven mixer tests passed separately
in build/dev253-ci/mixer-reuse.log.

## M01 ambient playback

The mixer previously restarted at source frame zero when an output step
crossed a loop boundary. A non-integral step must carry its unused fraction
into the next pass. This affected both audible and silent voices. A
two-frame sample at 36 kHz repeated ten times took 30 output frames at
48 kHz. Its duration calls for 27.

The provider now subtracts the consumed length on a normal wrap and handles
steps spanning more than one short pass. Finite voices stop after their
configured repeat count. The scalar test applies each wrap individually.
The regression also checks 11,025 Hz and 22,050 Hz content across buffers.

A private host test read all 49 looped files referenced by 222 of M01's
224 static sound placements from the unchanged Steam archive. It used the
actual provider, compared the source position after three passes plus 17
output frames with the arithmetic result, and allowed 0.001 source frame
of error. Zero files passed before the change. All 49 passed afterward.
The largest error fell from 1.340625 to 0.000006998 source frames.
The integrated provider also passed 251- and 512-frame audible mixes and
127- and 509-frame silent mixes. Local evidence in build/dev253-ci/audio
includes loops-before.log, loops-after.log and blocks-integrated-*.log.

## Reusing a 3D voice

Sound3DHandleClass reuses spatial handles without a 2D sample reset.
When a replacement file failed to decode, the old image remained playable.
The provider now drops the preceding PCM or MPEG image and playback state
under the provider lock. The spatial settings, user data and volume remain
owned by the pooled handle. The separate 2D replacement behavior is unchanged.

The reproduction failed on the original retained PCM in reuse-before.log.
The mixer suite exercises empty and short inputs, recovery, a released MPEG
image, and independent scalar and optimized output. The experiment uses
local data only and cannot establish the audible mix on physical hardware.
