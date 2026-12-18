# Dev300 first-use sound reads

Physical dev285 on M02 logged 37 sound references and 1,837,510 bytes read
in the PCM preparation pass. The provider retained decoded audio by content.
WWAudio still needed to open and read the source by name before the first
3D sample could use that decoded data. The earlier physical profiles included
sound loading in slow frames but did not identify those individual effects.

The loader now offers eligible images to the original WWAudio filename
cache before freeing the temporary image. The resident copy requires
successful PCM preparation, a plain filename and a size within both original
2D and 3D limits. Existing entries win. The loader retains at most 256 KiB
of additional source data in a pass, subject to the existing 24 MiB memory
floor. The original level unload flushes this cache. The existing RVPL1
sound switch controls both preparations. No new disk format or playback
object is involved.

## Host measurements

The host diagnostic walks the same sound references, isolates eligible
files and measures the first 3D buffer request. It compares every returned
byte with the retail image and counts calls to the original factory adapter.
It does not render the Vita loading screen or reproduce its elapsed budget.
Eight paired M02 runs alternated control and treatment order. Four files
per arm per run gave 32 observations per arm. The source images totalled
37,508 bytes per run. First-use factory requests fell from 32 to zero.

| ASan host time, microseconds | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Ordinary first lookup | 2544.294 | 2824.440 | 3060.857 | 3060.857 |
| Prepared first lookup | 0.310 | 0.439 | 0.510 | 0.510 |
| Added preparation at load | 11.625 | 22.460 | 150.858 | 150.858 |

The tail statistics use nearest rank. The p99 is the maximum with this
sample size. Measurements include host filesystem overhead. No Vita FPS,
audio underrun or visual improvement is inferred.

A separate paired pass across M01–M11 and M13 matched 36 effect requests
and 346,092 source bytes in total. The largest source payload was 52,496
bytes on M07. Skirmish00 matched two sounds and rotated to City twice.
The offline TT vehicle probe passed. Twelve audio self-tests and 32 focused
checks passed, including streaming boundaries, case-insensitive reuse,
cache flush and replacement. Logs are under build/dev300-ci in bench1–8,
M01–M11, M13, practice and tt directories and test-*.log. Host binary SHA-256
ba1ce8985bc16f0b5924d33478543e583008140a87693afdbfbb12da7baddef9.

Retain for hardware comparison. Check the resident wave byte log, first
weapon and explosion timings, load duration, memory high-water and sound
fidelity. Large sounds and streaming still follow their existing routes.
