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

## Live USB capture on Windows

A handheld running the optional [VitaStream 2.5 webcam plugin](https://github.com/devnoname120/vitastream/releases/tag/v2.5)
can send the display and final stereo mix over USB. Windows receives raw
NV12 video and 48 kHz, 16-bit stereo. The PC encodes H.264 and AAC. This
path creates no recording on the Vita and needs no network connection.

VitaStream is a system-wide kernel plugin. It is separate from the game
and stays active after reboot. Back up the plugin configuration before
installing it. Use the upstream webcam build with its stock settings.
On the test handheld, `serial=off` stopped initialization with
`0x80243004`. Restoring the default `serial=on` brought up both USB
devices. The receiver leaves the serial port alone.

Unlock the handheld and connect a data cable. A file-transfer device
alone cannot provide a stream. Close other camera viewers first. On the
PC use Python 3, Windows FFmpeg with DirectShow, libx264 and AAC, and
VLC 3 for live playback. From the project root in Windows, run any of
these commands. Use a new file name for each recording.

```powershell
python tools/capture_vita_usb.py --probe
python tools/capture_vita_usb.py --measure --seconds 8
python tools/capture_vita_usb.py --live --seconds 60
python tools/capture_vita_usb.py --record C:\temp\M05.mp4 --seconds 1800
python tools/capture_vita_usb.py --check C:\temp\M05.mp4
```

- Use `--ffmpeg` or `--vlc` for a different executable location. From WSL,
  pass paths to the Windows programs under `/mnt/c/` and write the clip
  to a Windows drive, for example `/mnt/c/temp/M05.mp4`.
- The receiver requires exactly one VitaStream camera and one VitaStream
  audio endpoint. It never falls back to the PC's webcam or microphone.
  It retries once if the two streams fail to start together.
- `--live` sends picture and sound to VLC without saving a movie.
  `--preview` also plays through the Windows audio output during a recording.
  With just `--record`, FFmpeg receives both USB endpoints in the background.
  It does not open a player, record the desktop or need keyboard focus.
  Check clips before sharing. The plugin sees the Vita display and mix
  even when you leave Renegade.
- `--record` and `--live` accept 2 to 3,600 seconds. Leave space on the
  PC for the recording and let FFmpeg finish before disconnecting USB.
  Recording ends at the chosen duration even if you leave the game.
- `--measure` samples the incoming picture and audio for 2 to 300 seconds
  without saving media. Look under `audio_channels` for the left and right
  peak and RMS levels in dBFS. A null level means digital silence.
  `--record` and `--check` flag the clip if either channel peaks at or
  below −65 dBFS. This checks for a missing channel over the whole clip.
- `--measure`, `--record` and `--check` report a warning and exit with an
  error if the audio and video start or end timestamps differ by more
  than 200 ms. They also report gaps over 200 ms within either track.
  Look in `capture_warnings` for the time just before the largest gap.
  For a timed measurement or recording, the receiver also flags a track
  that falls more than 200 ms short of the requested length.
  These checks detect missing samples. Listen for shorter dropouts,
  silence encoded as valid audio and dialogue that sounds out of sync.
- `--record` compares incoming and decoded frame counts and checks for
  changes before compression. One still USB
  image produced 50 distinct decoded checksums in a seven-second test.
  A later `--check` can verify the file but cannot recover the input
  checksums. Check motion separately.

### Which frame rate is which?

The default is `--size 864x488 --rate 60`. Use `--size 960x544` to read
small text. The eight-second measurements below used a stationary lock
screen on one handheld. These rates count USB deliveries of a repeated
picture. They say nothing about how quickly a mission renders.

| USB mode | Received frames | Mean frames/s | Longest interval |
| --- | ---: | ---: | ---: |
| 480 × 272 at 60 | 477 | 59.94 | 19 ms |
| 864 × 488 at 60 | 476 | 59.94 | 18 ms |
| 896 × 504 at 60 | 468 | 58.91 | 18 ms |
| 960 × 544 at 60 | 405 | 50.94 | 21 ms |
| 960 × 544 at 30 | 238 | 29.97 | 34 ms |

### On-screen gameplay FPS

Starting with the internal dev523 build, put one line with a final newline
in `ux0:data/renegade/user/config/fps-display-v1.flag` before launch.
Choose one of these settings and restart. Removing the flag restores the
default diagnostics and hides the counter. Older releases ignore the flag.

| Setting | In-game counter | Diagnostics | First internal build |
| --- | --- | --- | --- |
| `RVFPS1 1` | On | Normal | dev523 |
| `RVFPS1 2` | On | Reduced | dev523 |
| `RVFPS1 3` | Off | Reduced | dev525 |

If an external performance overlay supplies the FPS number, check that it
appears in a recorded gameplay frame before choosing mode 3. Some overlays
may be visible only on the handheld. The game reads this setting once at
startup. It does not change any plugin settings.

The number uses elapsed time between completed gameplay frames, including
stalls. Dev526 moves it to the upper right to leave room for a system
overlay. It refreshes at the first frame after each quarter-second mark
and combines the two most recent intervals, about half a second in total.
A long stall is shown separately. A pause or resume resets the window.
From dev528 a live mission restart or round change also clears the
counter before the loading screen gives way to play. The first visible
frame starts a new sample. Earlier builds could include the loading
interval in the first reading after a restart.
Earlier builds updated once per second in the upper left. From dev524
the counter moves down when a mission message is visible. Dev527 also
reserves space for the objective icon and distance after the message
clears. During in-engine cinematics the number can use the top margin.

On the test handheld, the small PSVshellPlus number appeared during
startup but was absent from the recorded M13 gameplay. Use mode 2 for
recordings in that setup. Mode 3 leaves the game HUD counter off.

Both reduced modes skip the GPU
timing worker, the frame profiler, periodic statistics reports and ordinary
per-frame flight data. Explicit diagnostic captures can still request
history. Startup, lifecycle, mission events and error reporting remain.
The counter itself adds drawing work. Neither the overlay nor USB capture
is a measurement of a completely uninstrumented build.

## How much data would a network feed send?

The game-owned recorder writes to local files. A separate network
receiver could take the existing 480 × 272 JPEG frames and timestamped
stereo samples. Sending that data as it arrives would require the
following payload rates for three short PSTV gameplay samples.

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
| VitaStream USB | Optional handheld plugin | System display and stereo mix, with live playback and optional PC recording. |
| Game-owned diagnostic capture | Present in historical candidates | An engine-frame diagnostic; it can be too early to represent the visible panel. |
| Title-scoped MP4 recorder | Installed optional helper | A local video recording when it finalizes successfully. The red `R` means recording has started, not that an MP4 is recoverable. |
| VDB framebuffer capture | **Not installed on the current Vita** | The intended exact-title post-render logical framebuffer route, independent of game capture timing. |

## Current VDB capture limitation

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
