# Evidence capture

## Menu and gameplay recording on PSTV

The [dev483 diagnostic build](../reports/DEV483_PSTV_VIDEO.md)
can record the game's own picture and stereo output. This option
is absent from player and tutorial demo builds. It needs no system
plugin. A one-shot request at
`ux0:data/renegade/user/config/run-recorder-v1.txt` contains one line
with a final newline.

```text
RVEV1 stills=0 video=60 audio=1
```

The recorder consumes the request on startup. At 60 it attempts one
copy per presented menu or gameplay frame. Hardware rates can be lower.
The original timestamps are in each JPEG comment. The 480 × 272
pictures come from the 960 × 544 front buffer. The recorder writes
segments below `user/captures/run-*`. A full queue drops a picture.
Capture can affect performance.

The optional audio setting excludes WWAudio music for that process.
It preserves the submitted effects and dialogue. The output thread
buffers successful 1,024-frame blocks. After play the encoder writes them
to `stereo.rvpcm` during the first session, up to 80 seconds of sound.
Each block contains a little-endian 64-bit microsecond timestamp
relative to the same origin as video, then 48 kHz signed 16-bit
interleaved left and right samples. Gaps can occur during loading.
Movie audio and microphone input are outside this path. Omitting
`audio=1` leaves existing silent video requests unchanged.

## How much data would a live feed send?

Dev522 records to local files. A future PC receiver could take the existing
480 × 272 JPEG frames and timestamped stereo samples, show them live and
encode H.264 video and AAC audio on the PC. Sending the files' contents as
they arrive would require the following payload rates for three short PSTV
gameplay samples.

| Recording | Pictures | Duration | Mean | Busiest second |
| --- | ---: | ---: | ---: | ---: |
| [Dev501 M03](../reports/DEV501_HARDWARE.md) | 198 | 7.34 s | 6.55 Mbps | 7.95 Mbps |
| [Dev502 M03](../reports/DEV502_HARDWARE.md) | 202 | 6.46 s | 7.29 Mbps | 8.10 Mbps |
| [Dev505 M10](../reports/DEV505_HARDWARE.md) | 670 | 21.68 s | 6.61 Mbps | 8.36 Mbps |

The counts come from the original hash-verified recordings. The mean uses
all JPEG and stereo block bytes from the first mission picture up to the
timestamp of the last, excluding that last picture. The peak uses a sliding
one-second window. Both exclude menus, network overhead and pictures the
recorder dropped. Faster capture or more detailed scenes can need more
bandwidth.

Before using a live feed for test evidence, check audio sync and count
dropped and delayed pictures on each device. A slow connection should
drop video frames without blocking the game or the audio mixer. Keep
native 960 × 544 stills for checking small text.

## Other capture methods

| Mechanism | Current status | What it captures |
| --- | --- | --- |
| Game-owned diagnostic capture | Present in historical candidates | An engine-frame diagnostic; it can be too early to represent the visible panel. |
| Title-scoped MP4 recorder | Installed optional helper | A local video recording when it finalizes successfully. The red `R` means recording has started, not that an MP4 is recoverable. |
| VDB framebuffer capture | **Not installed on the current Vita** | The intended exact-title post-render logical framebuffer route, independent of game capture timing. |

## Current capture limitation

The paired Vita advertises VitaCompanion `screen.v1`, which controls panel power with `screen on|off`. It is not VDB screenshot capture. The VDB client supports `capture.screen.v1`, but that requires its separately authenticated exact-title gateway and target-local agent; neither is active on this device.

Do not describe a panel wake command, an early engine capture, or a recorder overlay as a verified VDB screenshot.

## Optional MP4 recorder

The recorder helper is built from the pinned GPL-3.0 Vita-MP4-Recorder source and is scoped only to `RNEGA3101`. It starts with the title, writes under `ux0:/video` (`ux0:video` in VitaDevBridge-style path output), and remains outside the Renegade VPK.

USB capture is not the default. PSTV capture may be useful for an external operator, but project evidence should prefer exact-title VDB framebuffer capture when that provider exists, or a title-scoped MP4 recorder when a finalized file is available. VitaShell FTP is only a read-only transfer route for finalized recordings or screenshots that already exist on the device.

The recorder starts recording when the Renegade process loads. To finalize the MP4, use L+Start to finalize the MP4; Plain Start
remains available to Renegade and must not be stolen by the recorder. A recorder output is supporting media, not physical acceptance. Known limitations include audio availability/desync, 30 FPS slowdown, and failure to finalize if the game crashes first.

Source provenance: https://github.com/Rinnegatamante/Vita-MP4-Recorder

```bash
bash ./tools/build_renegade_demo_recorder_plugin.sh
```

Install only the generated title-scoped configuration:

```text
*KERNEL
ur0:tai/RenegadeDemoRecorder-<candidate>.skprx
*RNEGA3101
ur0:tai/RenegadeDemoRecorder-<candidate>.suprx
```

Never place it under `*ALL`.

The intended explicit finalize control is L+Start; module stop is a fallback. A crash can interrupt either path, leaving no usable MP4. In particular, do not use the recorder as a workaround for a candidate with an unresolved Start crash without a safe, approved route.

The first Dev87 search under `ux0:/video` found no finalized MP4. The [historical archive](https://thegh0stship.github.io/RenegadeVita/#footage) now includes the recovered handheld clip. The newer PSTV recording uses the game’s own capture path.

## Future VDB capture route

The VDB provider must be built and validated separately, first against its disposable probe target, then as an exact `RNEGA3101` agent bound to the current executable SHA-256. It must capture through `sceDisplayGetFrameBuf` in the target process, authenticated mailbox IPC, bounded buffers, and exact title/PID/build verification. It must not use `*ALL`, SceShell/private framebuffer hooks, FTP fallback, or game-source timing changes.

When available, use it for labelled post-render comparison frames; retain its metadata and hashes with the candidate. The raw frame remains local evidence. Only reviewed, non-retail PNG derivatives belong in the GitHub gallery.

See [Evidence and capture policy](EVIDENCE.md) and the [historical screenshot timeline](HISTORICAL_SCREENSHOT_TIMELINE.md).
