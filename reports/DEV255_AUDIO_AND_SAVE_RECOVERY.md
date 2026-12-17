# Dev255 audio and save recovery

## Package evidence

All 697 ARM build steps, 583 canonical tests and 1,690 Python tests
passed. The build mapped 685 inputs to 635 original units and platform
code with zero unmapped staged inputs. The little-endian ELF32 ARM
hard-float executable links the original WWAudio volume reader. The
replacement helper calls sceIoRename directly at four sites.

All 18 manifest entries and 16 diagnostic files verified. The installed
Vita3K SELF matched the seven-entry VPK byte for byte at eboot.bin.
No launch or hardware deployment. The paired VDB check recovered at
00:39 UTC on December 17 with the title stopped. A3.1.4 remains the
accepted physical M00 baseline.

## Audio at first launch

With no saved Audio section, the platform now asks the original
WWAudioClass::Load_Default_Volume for its four percentages and applies
them through the existing mixer controls. The rooted factory is available
before settings are applied. The unpatched Steam WWAudio.ini specifies
31% music, 43% effects, 50% dialogue and 100% cinematics. Dev254 left
all four at 100% in the host reproduction.

The retail-free host probe uses separate temporary roots so that it never
changes an already indexed retail directory. It exercises the original
reader with those four values, a second set of 9/27/78/66 with only
performance settings saved, and a saved profile with 15/37/0/95 and
music disabled. All three passed. No listening test was performed.

## Replacing files and rotating quicksaves

The dev254 ARM implementation of newlib _rename_r removed the destination
before calling sceIoRename. That bypassed the platform's backup sequence.
The Vita factory now calls sceIoRename directly and checks that an existing
destination is a regular file before recycling its backup. A failed move
with only a .previous copy must leave that copy recoverable.

When the slot preference is missing or malformed, the timestamp lookup
now performs the same interrupted replacement recovery as file opening.
The host test restores a newer A and writes B. A valid preference still
takes priority. A failed load does not establish corruption, so it does
not authorize overwriting that slot.

A forced second move failure in a host model of the observed Vita call
order left the dev254 slot missing and restored the old contents with
dev255. The real rooted host tests also exercise rollback. These tests
cannot establish power-loss durability or resolve the reported physical
freeze. A rejected preference write may still leave stale metadata.

## Host evidence

The audio position stress test now synchronizes the first real publication
while the mixer lock is held, then continues the randomized workload.
Single-CPU runs failed five times before the test change. Five optimized
and five sanitized pinned runs passed afterward. Game thread scheduling
is unchanged.

Both leak-enabled ASan/UBSan runs passed 74 probes. The integrated host
log used by packaging is retained from dev211. Candidate evidence under
`build/dev255-ci/` includes `asan/probe-logs/probe-047.log`,
`focused-182335.log`, `dev254-rename.log`, `replacement-comparison.log`
and the pinned test logs.

## Conversation timing follow-up outside this package

A new completion callback can create the next dialogue. The original
manager decrements its frame count after removal. Dev255 recomputes
the count and processes the addition immediately. A host fixture using
the original manager and observer dispatch measured states 1, 2, 3
at creation, frame end and the next frame. The isolated correction
measured 1, 1, 2. All ten cases passed with the correction, including a
simultaneous reset. Dev255 failed only the ordinary completion case.

One authored example is the missionIntro completion branch in upstream
`Code/Scripts/Mission01.cpp` near line 11565. It adds the prisoner
objective and starts M01_Press_ESC_For_Objectives_Conversation. This
is a source example only. The probe uses synthetic dialogue definitions.

The isolated change has no ARM or physical evidence. See
`build/dev255-ci/conversation-followup.md` and `next/` under that
directory for the inputs and logs.
