# Dev287 | Obelisk walkways

## Physical dev285 M02 observation

The tester could stand on the invisible Obelisk gantries and could not shoot through them. The open power plant lift carried the tester with its floor invisible. The rotating door glass disappeared when leaving the reactor room while bullet holes remained visible. Preserve original collision and mover logic.

Read-only VDB snapshots under build/device-evidence/dev285-20261217-131144/live cover 39,574 consecutive frames. See stalls.tsv and summary.txt locally. The engine averaged 36.320 FPS through frame 39,480 with 26 silent blocks, 57 recoveries and zero output write failures. Across the CSV, median/p95/p99/worst frame work was 26.57/40.62/52.64/552.43 ms. 545 frames exceeded 50 ms and 31 exceeded 100 ms, including 29 dominated by simulation. Pauses affect elapsed time. Minimum reported VitaGL free space was 53,388,528 bytes. Zero missing texture, backend error or incomplete render counters cannot establish visibility.

- Two successful staged quicksave writes took 193 and 132 ms in the windows containing frames 19004 and 36727. Reload remains untested.
- Among sampled window peaks over 50 ms, 46 included sound file loading, 15 included WW3D asset loading and six included weapon view work. Scopes overlap and can be extrapolated. No individual sound name was established.
- PCM preparation cached 31 sounds and found one present. It releases the source image. WWAudio can still read the archive on its first filename cache miss. Preserve streaming decisions and measure file identities and memory before retaining more audio. C4 and impact spikes remain open.

## Retail and host evidence

Stock M02, M07 and M10 reference OBL_INT_LM003.OBL#CAT. Its 116 triangles share Ob_vent01.tga with the open lift floor. The base DXT5 image has 11,636 opaque and 4,748 transparent pixels. Both prelit variants use one shader with source alpha, inverse source alpha and disabled depth writes. OBL#ALPHA_GRT01 instead uses a depth-writing cutout.

On the immediate Vita path an opaque draw behind a blended catwalk can overwrite it. Defer qualifying single-shader static meshes in both visible lists until solids have drawn. Preserve encounter order and original lighting. The 64-entry queue draws overflow immediately and releases every retained object. Cutouts, mixed shaders, multiple passes and debug views retain their paths. This does not sort intersecting translucent surfaces by distance.

The 35 focused checks include two read-only Steam data tests. Check the gantries from both elevations, other glass overlaps, the lift, both door directions and the same weapon sequence on a future approved hardware run. No hardware visual or speed result for dev287.

## Package validation

35 focused checks and 583 canonical checks passed with the retained dev258 archive probe. All 697 ARM steps passed. Vita3K installed the hash-matched SELF without launch.
The integrated host gameplay log was retained from dev211. The package manifest verified all 18 entries and the diagnostic archive matched 16 candidate files.

- VPK SHA-256 d0e6af0f310da1aef914ad2b27a01175c75b229ae39fcac65e4e17250e63e04c
- SELF SHA-256 4c231b84bca68f0c2b54e8700b16f63348a11cf1a8dd385a5dcc7db5aab3084c
