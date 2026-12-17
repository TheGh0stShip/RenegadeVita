# Dev258 | Retail M13 and M01 host startup

## Reproduction and fixes

The diagnostic uses the unmodified Steam Data directory and isolated
user, cache and mods roots. No TT patch or W3DHub installation is needed
for this result. Both dev257 runs lost StaticAudio and Combat on load.
Cleanup then passed a missing soldier physics object into the scene list.

The host requested eight bytes for four-byte PC fields. The host-only
microchunk readers now widen signed and unsigned long values according to
the stored length. The original remap system still resolves references.
Audio identity and soldier observer fields use its existing pointer reader.
Vehicle seats widen one retail token per seat and retain the host-width
path. Native Vita still uses its ILP32 layout. Soldier cleanup skips an
unbound physics object on both platforms.

Once the chunks loaded, host level data was incorrectly treated as a player
save. This discarded post-load registrations and left the human animation
state unbound. Host now uses the Vita file classification. The historical
load regression replays the campaign patch in reverse order as well as
combat patches and retains both original preimage hashes.

Two more failures appeared during execution. Reverse speech lookup could
form a pointer before the viseme table. Indexing only nonempty ranges
preserves longest-match priority. The options dropdown divided by zero
when the headless font measurement returned zero. Clamp the cell height
and visible row count to at least one. The settings fixture creates its
scratch directory under the working directory.

## Fresh Steam diagnostics

Each map ran twice in its own process with the same process reused for
the second cycle. Each cycle included a fresh level load, original engine
simulation, settings, teardown and audio handle release. The fixed host
clock values exercise simulation and say nothing about Vita performance.

| Mission | Step | Frames per cycle | Observed in both cycles |
| --- | --- | --- | --- |
| M13 | 33 ms | 5,000 | Camera release, rappel progress, both engineers, finite physics |
| M01 | 200 ms | 1,800 | Duncan created, zero-distance jump check, finite physics |

Both runs exited zero with ASan, UBSan and leak checks enabled. The
mixer produced nonzero output with no reported decode failures. The
host reports unsupported decal rendering. No visual or listening claim.

Local evidence under `build/dev258-ci/` includes the original failures
in `m13-33` and `m01-200`, the field trace in `trace-m01`, isolation
runs `try1` through `try6` and the clean binaries' results in
`final-M13` and `final-M01`. Each final folder contains the binary
hash, times, run log and exit status.

M01 also passed twice at 33 ms per step in `fine-M01`.

## Follow-up required before play

A separate host handoff exposed reentrant score dialog destruction.
The isolated correction reached M01 and stopped on logical sound ID
400004. Neither correction is in dev258. No natural mission win, save
round trip, physical freeze resolution or additional script closure.
Only M13 and M01 host diagnostics are authorized.

## Candidate

The 74 ASan/UBSan probes with leak detection, 1,690 Python contracts
and 583 canonical tests passed. All 697 ARM steps completed. The build
mapped 685 inputs including 635 original units with zero unmapped staged
inputs. The 18 manifest entries and 16 diagnostic files verified. The
installed Vita3K SELF matched the VPK. No launch or physical deployment.
The integrated host log is retained from dev211.
