# Dev265 medium tank materials, destruction effects and frame timing

## Medium tank

The tester saw the middle of the gun go black and then recover when
approaching the camera. Both stock Steam archives, always.dat and
Always2.dat, contain the same V_GDI_MEDTNK.V_GUN1 material pass.
Its SHA-256 is fc541d391cf5fe91d47885557e802d565c31e843c43c66ba005cb100942f4fdd.
The near V_GUN0 and distant V_GUN2 meshes both use the opaque tank
atlas. In the intermediate mesh the first 16 faces use that atlas, 56
use the GDI logo and six use the basket. The logo group contains the
central sleeve spanning model X 1.63 to 2.64. The latter 62 faces also
select a blended shader, making the whole mesh subject to sorting.

The WW3D load correction requires the model name, counts, single pass,
texture identities, blend types and complete per-face assignment. It
reuses the shaft's texture and opaque shader for those 62 triangles,
clears the inferred sort flag and leaves UVs, normals, transforms, LOD
thresholds, retail files and other models alone. A mod reusing every
checked field with changed geometry or replacement texture bytes would
also match. A focused test exercises stock and six mismatch cases.

An isolated original M01 host run explicitly requested the medium tank
and logged the selected material after installation. Both cycles passed
with leak detection. The stock pattern matched 66 times and the middle
face sampled by the probe selected v_gdi_medtnk.tga with sorting off.
This verifies material selection only. Check transitions in both directions
on a Vita, including oblique views and the muzzle.

## Tank explosions

Original physics resolves a W3D filename to a prototype name. Timed
decoration definitions instead reached the recycler with a directory
and extension. Removing the extension alone still failed. Both preload
and spawn now derive the leaf prototype only for W3D files. Definitions,
other names, timing and original ExplosionManager selection remain intact.

A private sanitized host fixture fired the original Nod light and GDI
medium tank explosion definitions at frames 1500 and 1650 of an M01
intro. The step was 33 ms, camera (9.845,313.539,6.639) aimed at the
trigger (19,313,8). The baseline and extension-only cases each submitted
zero matching meshes. With filename resolution the scene held each
effect for 61 frame indices and submitted meshes on 55. The light
effect submitted 17 distinct pieces and the medium four. These are
controlled triggers, not evidence of a naturally destroyed vehicle
or proof of visible pixels. Compare natural kills on hardware.

## Frame timing

Dev259 recorded overflow after the campaign transition. The profiling
table retains names across missions and refused new names after 248.
Double the capacity to 512 and fold higher address bits into the slot
index to reduce clustering. The token index has 16 bits. Extra storage
is 256 slots plus 256 touched indices and a further 256 bytes in the
temporary report bitmap. No change to the sampling rate or game logic.

For a fixed sequence of 320 distinct 64-byte-spaced name addresses
over 120 frames, a simulation of the two lookup algorithms yielded
the following probe counts. The host harness also exercises real scope
entry and exit in both thread-detection modes.

| Table | Dropped | Median | p95 | p99 | Worst |
| --- | ---: | ---: | ---: | ---: | ---: |
| Original | 8640 | 10 | 80 | 144 | 144 |
| Revised | 0 | 1 | 1 | 1 | 1 |

This is an aligned synthetic case. Real name layouts differ. Recording
previously lost scopes may add work. No Vita speedup or memory high-water
claim. Repeat the dev259 route and compare the physical timing distribution,
overflow, memory, silent buffers, sound balance and visible output against
[the campaign review](DEV261_CAMPAIGN_REVIEW.md). The game thread still
waits for synchronous storage. The audio change is described in
[the mixer report](DEV264_AUDIO_EFFECTS.md).

A second host microbenchmark ran the actual profile implementation with
mock kernel clocks and 2560 scope calls per frame for 12000 frames per
case. Thread CPU times in microseconds include report generation. At 160
labels median/p95/p99/worst changed from 17.83/18.26/28.49/50.37 to
10.83/11.04/20.61/77.55. At 320 labels the same values changed from
39.12/41.53/58.96/250.09 to 12.23/12.57/23.06/37.82. The 160-label
worst case regressed in this run. Retain the fix for overflow and
recheck actual hardware costs. The private bench and logs are in
build/dev265-ci.

## Validation

The final staged engine reproduced the fixed camera counts above. Production
host runs passed two 1800-frame M01 and two 5000-frame M13 intro cycles.
These were separate loads. No handoff, visual or natural kill claim.

The 74 ASan/UBSan probes with leak detection, 1,693 Python contracts
and 583 canonical tests passed. All 697 ARM steps completed. The build
mapped 685 inputs including 635 original units with zero unmapped staged
inputs. The 18 manifest entries and 16 diagnostic files verified. The
installed Vita3K SELF matched the VPK. No launch or physical deployment.
The integrated host log is retained from dev211.
