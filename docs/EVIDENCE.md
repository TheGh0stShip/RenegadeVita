# Evidence and capture policy

A Renegade Vita claim is only as strong as the evidence class behind it.

## Evidence classes

| Evidence | Can establish | Cannot establish |
| --- | --- | --- |
| Source review / focused tests | Intended ownership, logic, and regression contracts | Vita panel output, controls, audio, pacing, or lifecycle |
| Canonical ARM build | Candidate identity, package closure, artifact contents, and retail exclusion | Hardware behavior |
| Vita3K | Fast-path iteration signals | Physical Vita acceptance |
| Physical Vita with matching artifacts | Controls, visual output, audio behavior, pacing, storage, and lifecycle for the observed scope | Unobserved scenes or later candidates |
| Screenshot / VDB frame | The recorded frame and its labelled visual state | General gameplay acceptance by itself |
| Recorder MP4 | A finalized recorded sequence | Hardware acceptance by itself, especially after a fault |

## Candidate custody

Every hardware observation must bind to the exact candidate:

1. VPK and packaged SELF SHA-256;
2. matching ELF, map, symbols, and source/patch identity;
3. runtime log and any crash dump;
4. labelled screenshots, VDB metadata, or finalized recorder MP4 when available;
5. a concise physical observation that says what was actually seen.

Do not use an older ELF to symbolicate a newer dump. Do not relabel a loading or
black frame as gameplay.

## Screenshot policy

The [timeline](HISTORICAL_SCREENSHOT_TIMELINE.md) combines the original
[September inventory](history/screenshot-coverage.json) with a separate
[catalog of later captures](history/campaign-captures/catalog.json).
For those entries, `sha256` identifies the displayed PNG. The
`source_sha256` identifies the source still or recording. For a frame
from an MJPEG stream it identifies the individual JPEG. For an existing
published PNG it matches the PNG itself. Recording times use the start of
the named source. The PS Vita USB captures are 864 × 488, and the PSTV
recorder includes both 480 × 272 video frames and 960 × 544 stills.

After adding reviewed images to the catalog, run
`python3 tools/generate_historical_screenshot_timeline.py` and
`python3 -m unittest tools.test_historical_screenshot_timeline`.
The generator checks dimensions, hashes and build labels before writing.

A publishable gallery image must be a reviewed, non-retail derivative with:

- candidate label and capture reason;
- known evidence source and SHA-256;
- an honest label such as gameplay, loading diagnostic, or failed frame;
- no credentials, personal media, save data, raw dump, or retail asset bundle.

The historical gallery is not presently a controlled same-camera comparison.
Earlier engine-timed captures could occur before the panel settled. The intended
replacement is the exact-title VDB post-render framebuffer provider, which is
not yet installed on the active device. Its protocol endpoint is
`capture.screen.v1`; it is intended to complement, not replace, observed
physical Vita evidence.

## Video policy

Keep raw framebuffer captures and audio blocks private. The owner
authorized a new native gameplay video for GitHub and the site. Publish
the reviewed MP4 and poster with the build, console, capture method,
audio source, editing and timing limits. Keep the executable, logs,
settings, saves and source media out of the public video directory.

The [project site](https://thegh0stship.github.io/RenegadeVita/#pstv)
uses the dedicated `gh-pages` branch. Its archive includes the earlier
owner-authorized dev87 handheld recording, SHA-256
`e6f10ac1add71090bfa83246f4829b668d2d7629f25e5c0f3dfd1eb09ea44aaf`,
and the silent dev202 emulator clip. The dev87 recording preserves a
failed run. The red recorder indicator alone does not establish that
a recording finalized or that playback succeeded.

## Repository exclusions

Never commit or upload:

- retail game assets or altered retail files;
- VPK/ELF/SELF build products, raw logs, raw captures, raw video, or PSP2 dumps,
  except the existing owner-authorized dev87 recording on the site branch,
- saves, pairing material, credentials, device configuration, or arbitrary personal media;
- memory content beyond deliberately sanitized crash metadata.

See [Current status](CURRENT_STATUS.md), [Evidence capture](DEMO_CAPTURE.md), and the [historical screenshot timeline](HISTORICAL_SCREENSHOT_TIMELINE.md).
