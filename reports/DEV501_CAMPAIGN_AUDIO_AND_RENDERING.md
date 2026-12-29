# Dev501 · Campaign animation, EVA, audio and graphics

**December 29, 2026 · Internal diagnostic alpha**

This full campaign build combines the [post-dev500 engine changes](BETA_CAMPAIGN_AND_ENGINE.md),
[scoring, texture and movie fixes](BETA_TEXTURES_AND_PLAYBACK.md) and the work below.
The public downloads are unchanged. [Campaign beta readiness](campaign/BETA_READINESS.md)
still requires normal play, retail coverage and sustained hardware evidence.

## What changes in play

- **M06** now starts the fifth floor effect on its own W3D hierarchy when
  the player enters the armed collapse zone. The authored track has 61
  frames at 30 fps. A second entry does not restart the effect.
- **M11** now pairs the four animations for Sydney's attachment point with
  her body movements. The supplied W3D headers agree at 6, 31, 61 and 84
  frames, all at 30 fps. The previous attachment requests omitted part
  of each animation name. The original timing, actor callbacks, rescue
  conditions and escort failure rules remain intact.
- One of Petrova's M11 lines exists in the audio archive without a matching
  preset in the supplied definitions. The original preset gets the first
  attempt. Only a zero ID on that entry permits playback of the same
  named WAV through the existing 3D sound API. This uses default distance
  settings. The intended attenuation and audibility still need review.
- **EVA** builds and sorts the encyclopedia lists as before. Opening
  Objectives no longer constructs models on four hidden pages. This
  avoids creating a temporary vehicle in the world for a hidden preview.
  A visible tab loads its selected row before the camera and lighting
  update. Visible vehicle previews still use the original object path.

The staged callback tests cover late, duplicate and ignored triggers,
paired animation events, selection while hidden, first display, tab
return, empty lists and the audio fallback. A separate local test reads
the original W3D headers. These tests establish bindings and callback
order. They cannot establish the final appearance.

## Memory and timing

The old stream provider expanded long IMA ADPCM sounds to full PCM on
open. The new path keeps an owned compressed image, one block of 1,017
decoded frames and one frame of lookahead. It reads the next predictor
directly for interpolation. The existing block decoder handles short
final groups. Mono padding and shorter declared lengths follow the full
decoder. Mixing requires no file access or allocation.

Only privately owned streams over 256 KiB with validated 512-byte blocks
per channel, a declared length and a net memory saving qualify. Borrowed
WWAudio images, slab buffers and unsupported layouts keep the full decoder.
Cache admission still limits large entries using the decoded size. The
live byte counter includes the adopted file and window. Cached readers
share one window under the existing mixer lock. Widely separated playback
positions can require additional decodes.

The local archive contains 8,915 IMA WAV entries. All 26 above 256 KiB
matched the full decoder at every frame and the following interpolation
sample, including the M05 short block and padded tail. The 17,083,611
frames would occupy 42,396,732 bytes across independent full images and
10,790,194 bytes across windowed images in this host test. This sum is
not a simultaneous heap measurement. The M03 example fell from 1,871,392
to 475,380 bytes, a reduction of 1,396,012 bytes for one active stream.

The following host timings are in microseconds, in median / p95 / p99 /
worst order. The test alternates full and windowed paths on a fixed
471,100-byte stereo fixture shaped like the M03 effect. It times 100
loader preparations after copying the input and 1,000 mixes of 1,024
frames with varied cursors, rates, gains, silence and loops.
The texture test alternates 100 batches of 16 images at 256 × 256.

| Work | Original | New |
| --- | ---: | ---: |
| Prepare stereo stream | 1084.96 / 1135.40 / 1237.25 / 1286.81 | 76.63 / 85.79 / 88.62 / 94.86 |
| Mix stereo buffer | 3.02 / 3.70 / 3.85 / 44.81 | 7.60 / 10.96 / 11.44 / 32.38 |
| Optional packed texture upload, host copy | 947.70 / 1026.63 / 1047.27 / 1080.78 | 1013.96 / 1092.61 / 1120.77 / 1141.68 |

Windowing moves work from the loader to the mixer. Host output, loop
state, cursors and stream summaries matched at the tested positions.
The opt-in 16-bit texture route removes 131,072 temporary bytes per image
at about 7% higher median host CPU time. It restores the source on both
success and failure. All 65,536 input words round-tripped. RGBA remains
the default because the native 5-bit channel conversion can differ from
the legacy expansion. GPU mocks cover silent allocation loss, an explicit
GL error, preserving a packed image during failed writable expansion
and a successful retry after losing ordinary RGBA storage.

## Build and host evidence

The canonical build enabled the internal checkpoint and recorder options.
The recorder requires a separate one-shot request. All 890 ordered
patches applied without fuzz. The build retained the earlier dev318
integrated host log. Current checks ran separately, including 275 focused
tests, 1,423 pure host tests, the 601-case build suite with one skip and
additional groups of 5, 32, 1 and 1. The retained DDS test originally
extracted an adjacent linear upload function into a mock without its
native API. The corrected test isolates the DDS function and passed
1,200 chain layouts and eight ownership cases. The separate linear
upload fixture covers the additional native call.

The final host executable was
`400de387710e6f438c95fa23952ae8835180059de9f604ab69f155dcf668e20d`.
At a 33 ms simulation step the assisted M03 start completed nine missions
through M11. All eight inventory handoffs ran. No objective was skipped
and no teleport was recorded. It still recorded 37,855 assistance
restorations. At 16 ms Sydney died at M06 step 12 of 25 after three wins,
one teleport and 7,429 restorations. These counts are from the final
binary only. Neither result establishes normal play or a device frame rate.

The ARM package passed 19 identity checks and 18 artifact checksum
checks. The VPK contains only the executable and six application metadata
or presentation files. All seven installed Vita3K files matched the VPK
on readback. The emulator stayed closed.

| Artifact | SHA-256 |
| --- | --- |
| ELF | `523b5f5ca029bea82e57cb6e7ec75c74cc9cc3421da30bc481ab71e181623690` |
| SELF | `3d0222c0ad94f84725d7a190d513ebb6bcc99b0ca978ab2606effbab9a863175` |
| VPK | `c74a52ef49b969da8882af00afd5e7d1f326c772b6f6b869ba1f3a8cd5a9f18d` |

## Hardware checks

[Dev501 hardware tests](DEV501_HARDWARE.md) confirmed movement and an EVA exit on the M03 beach on both devices. PSTV also resumed M10 conversation M10CON064 and showed objective 1003 in EVA. The stationary M08 test reached 10,800 frames with 12.14 MB of video memory free. These are checkpoint tests. Beta readiness remains open.
