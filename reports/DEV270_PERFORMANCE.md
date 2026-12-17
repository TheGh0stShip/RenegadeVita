# Dev270 retail reads and menu logo

## Physical evidence from dev269

The player loaded M01 quicksave A on the paired Vita. The executable matched
dev269. Across the first 14,520 consecutive frames, 120-frame intervals fell
as low as 14.75 FPS starting at frame 12,961. This interval included 21
texture uploads, with 30.10 ms median simulation and 29.24 ms median render
time. The two medians describe separate distributions. Engine timestamps
include time between frames.

Frame 1 took 1,143.78 ms with 771.12 ms in the WWAudio update. Frame 122
took 336.15 ms with 224.75 ms in SoundBufferClass::Load_From_File.
Frame 8,125 took 326.10 ms with C4_Think and Add_Sound in the profile.
At frame 13,080 the recorder showed playback at 111/127 for the stream with
the music track length. This is consistent with the player's 0.88 music
setting. No loudness comparison is available.

The first 14,593 recorded rows had 172 frames over 100 ms. Simulation time
exceeded render time on 156. Of 56 slow frames matched by duration to a
retained worst-frame profile, 47 named audio or sound work. These inclusive,
sampled scopes can overlap and can overestimate individual timings.
They do not account for every spike. The device reported 52 silent blocks
by frame 14,640. No output failures appeared in the captured frame rows.

## Read path

Dev269 logged RVIO1 mask 0. Dev270 defaults to mask 3. The existing
[retail I/O implementation](tutorial/TUT_R1_LOAD_TIME_IO.md) removes the
second layer of buffering below BufferedFileClass and reuses archive sizes
measured by RawFileClass for immutable paths. This covers original sound,
animation, mesh and texture loading. No new asset cache is required.
RVIO1 0 restores the reference path. Loading presentation cadence stays
unchanged. A change to a retail archive during a session can invalidate
cached sizes. Writable paths and mods retain their prior behavior.

The new native host fixture reads three different unaligned members of
one archive, checking bytes, short reads, EOF and seeks. The original
file classes issued six opens in reference mode and four in mode 3.
One size probe served the two following members.

The newlib model replayed all 114 matching members in the two-cycle dev269
M01 host intro trace, with 19,736,068 identical bytes. Modeled reads fell
from 19,608 to 114 and opens from 228 to 115. This trace includes 90 menu
navigation sounds. These counts describe modeled calls, not measured
storage latency or gameplay speed. See build/dev270-ci/trace.log locally.

## Menu rendering

The dev269 player reported a missing logo. Original IF_RENLOGO.PLANE05
was the first cached draw and returned without GL error. Dev270 routes
only that four-vertex, two-triangle mesh through per-corner submission,
retaining the original texture, shader, transform and scene ownership.
The fixture compares the two-triangle stream with reference output and
checks that another menu plane still uses arrays. This isolates an
observed rendering difference for device testing. The cause and resulting
pixels remain unverified.

All 17 focused file and 10 renderer tests passed, including ASan and
UBSan runs. No changes were made to the running dev269 executable.

The canonical build completed all 697 ARM steps and 583 checks. It retained
the dev211 integrated host log. All 18 manifest and 16 diagnostic entries
verified. Vita3K installed the matching package without launch.

- VPK SHA-256 `d51249afecbc0863c69d6280db1ee10e9ab425ffa82088faf0c4417ef5a7c095`
- SELF SHA-256 `2356177b6c823797be43f634bfc87efa013a6574d8e1be18d6dbe8b329b3cfe7`
