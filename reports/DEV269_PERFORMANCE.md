# Dev269 save and audio timing

The [dev265 physical run](DEV265_PHYSICAL_CAMPAIGN.md) recorded a 341 ms
quicksave session, upstream simulation spikes and intermittent silent output.
Dev269 includes the [dev268 changes](DEV268_PERFORMANCE.md). The following
measurements isolate two additional sources of work on the host.

## Saving

The original ChunkSaveClass replay wrote 864,437 bytes to a rooted save per
iteration across 128 deterministic seeds. Each variant ran twice in reverse
order with 10 warmups and 100 measured iterations per run. Logical writes,
including backpatches, totaled 10,907,160 calls and 112,329,910 bytes in
each run including warmups. The table excludes opening and closing the file.

| Serialization ms | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: |
| Dev268 | 1.534 | 1.773 | 1.872 | 1.947 |
| Batch counters alone | 1.524 | 1.787 | 1.854 | 1.915 |
| Batch and specialize small copies | 1.439 | 1.651 | 1.710 | 1.757 |

The candidate uses constant-size memcpy for 1, 2, 4 and 8 bytes, including
unaligned offsets. Staged traffic counters become visible at flush, including
fallback. Direct write counters are unchanged. The original save still closes
and replaces synchronously. New log fields split open and write time from
flush and close, then replacement or cleanup. If staged=0, direct I/O may
already have occurred before close. Retail save slots and the serialized
format are unchanged. Card latency can still dominate.

## Music playback

A 60-second stereo 44.1 kHz sine MP3 ran through the production decoder in
both orders, 12 passes per variant. The host probe requested 1,024 source
frames at a time. All passes produced the same rolling PCM checksum. Each
variant supplied 31,008 timing samples.

| PCM access in microseconds | Median | p95 | p99 | Worst | Mean |
| --- | ---: | ---: | ---: | ---: | ---: |
| Dev268 | 8.98 | 53.90 | 62.76 | 202.30 | 19.36 |
| Dev269 | 20.25 | 21.56 | 34.23 | 81.37 | 19.55 |

Reducing refills to at most 1,152 frames per channel reduces long bursts
under the mixer lock. The median rose and mean cost was similar. Window
storage fell from 16,388 to 4,612 bytes per playback. This test excludes
opening, seeking, hardware output and game simulation. The MPEG open-time
regression in the dev268 comparison remains unresolved.

An instrumented host M01 replay with mpg123 completed two intro cycles.
Both starts of 01-command&conquer.mp3 advanced from zero to 127 while
playing at the host settings. Dev265 hardware logged 0.88 music and 0.37
effects. Neither result establishes perceived balance. No unverified gain
change was made. The 108 WAV opens included 90 interface_mainmove.wav
opens. Intro cache gains should not be extrapolated to new dialogue.

## Validation

All 25 focused save, checkpoint and audio tests passed with leak detection
available outside the traced runner. The traced runner had failed to start
LeakSanitizer on three earlier tests. Local logs are under build/dev269-ci.
The canonical build uses the retained dev211 integrated host log.
System and GPU high-water marks, visual parity, save latency, simulation
tails, actual output deadlines and the music mix need device comparison.

All 697 ARM steps and 583 canonical checks passed. All 18 manifest
entries and 16 diagnostic files verified. Vita3K installed the title
without launch. The device executable matched the package after VDB
replacement. Dev265 and all three saves have verified local backups.

- VPK SHA-256 `a33ffb682d030b88d37025bc3343298a8dad0f8cc104c2d18ef3121d1c939dbe`
- SELF SHA-256 `143aad21e736f24f3f18bb6d080ddacb561b99da5b42c2dac8b482ab6069828b`

## Physical observations

VDB confirmed launch. The tester reported a missing main menu logo.
The runtime opened IF_RENLOGO.W3D, constructed LogoModel, cached
IF_RENLOGO.PLANE05 with four vertices and six indices and loaded the
512 by 128 DDS for if_renlogo.tga with six mip levels. This establishes
asset availability only. Physical acceptance is pending.
