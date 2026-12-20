# Power plant panels and lift · dev359

## Which door the campaign uses

The [dev358 sample](M02_MIXED_GLASS.md) measured PWR_RND_DOOR.
Both names occur in mission archives. The loaded static and static
animation lists establish that the actual door at the power plant is
PWR_GLASS_DOOR. It has two animated children, DOOR_GLASS03 and
DOOR_GLASS02, each with four glass and fourteen metal triangles.
The previous 216 samples cannot establish how this pair renders.

| Host scene | Power plant door | Open lift | Obelisk catwalk |
| --- | ---: | ---: | ---: |
| M02 | 154199 | 154138 | 153969 |
| M07 | | | 1452111 |
| M10 | 1286185 | 1286124 | 1285454 |

Dev358 sorted each child independently. When the near panel went
first, solid metal on the far panel could erase its glass. WW3D's
original sorting path uses view-space bounding centers and triangle
depths. The Vita path now orders adjacent eligible rigid children
by their bounding sphere centers, far to near. Ties retain authored
order. Other children are barriers. Runs over 32 retain their original
order. This is a local correction for independent immediate draws.
It does not recreate a global intersecting-triangle sorting pool.

For eligible single-pass meshes of up to 256 triangles, finish solids
before blending glass. Require LEQUAL, color writes, no alpha test and
either depth-writing opaque or depth-read-only standard source alpha
on every face. Retain WW3D depth order within each layer. Mixed states
outside that contract keep dev358 order. Neither operation changes
collision, world data, bone attachment, or animation order.

## Reproduction and cost

Original-engine host diagnostics selected the placed objects and
rendered their current poses from 72 views spaced five degrees apart.
The orbit radius was nine units. The door used zero elevation offset
and the platform used five units above its center. The first lift
attempt aimed at the shaft center 12.4 units above the platform and
missed the floor. The corrected comparison uses the moving child.

The returned door permutations were checked against a 0.05-unit
orthographic coverage grid with the loaded child transforms. Each
mission had 1,272 samples where front-facing glass and metal overlapped.
The dev358 order lost 636 glass contributions per mission. The candidate
lost zero in either mission. The grid checks depth and coverage only.
It cannot certify displayed pixels, alternate poses or perspective.

Each side uses 576 measured calls per model after excluding two logging
passes. The remaining eight passes alternated in paired orders on the
sanitized host. The timer surrounds model rendering and includes the
diagnostic shader-run counter. Times are microseconds.

| Model | Order | Shader runs per view | Median | p95 | p99 | Worst |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| Door | Prior | 8–16 | 6.12 | 7.68 | 9.13 | 37.459 |
| Door | Candidate | 4 | 6.00 | 6.30 | 7.87 | 32.679 |
| Platform | Prior | 3–13 | 5.54 | 7.21 | 7.50 | 21.889 |
| Platform | Candidate | 2 | 5.65 | 7.35 | 14.07 | 45.580 |

Retain for corrected coverage and fewer shader changes. The lift's
host tail worsened. No frame-rate gain is established. The child
index and depth arrays use 256 bytes on ILP32 and the face scratch
uses 256 bytes. Neither allocates heap memory. Physical high-water,
GPU time and visual comparison remain open. Check the rotating door
while moving through it in both directions and the grating while
riding the elevator. Preserve the original collision checks.

Local managed logs include dev359-scene-214652, dev359-door-214748,
dev359-matrix-214858, dev359-probe-215254 and dev359-lift-215420.
The final coverage counts are in build/dev359-ci/placed.log.

## Full scene visibility

The private host camera test held each of eight azimuths for eight
frames in each of two cycles per map. Under normal visibility each
door child, the catwalk and the rider-height platform reached the
renderer on all 128 target frames per object in each mission. The
rider probe looked down from 0.30 units off axis and 0.95 above the
platform model center. The wider probe at radius 2 and height 1.4
submitted the platform in only four directions in both missions.

Disabling scene visibility in the diagnostic restored all four missing
wide directions in both missions. The wider cameras may cross walls.
Keep retail visibility enabled. These stationary views leave travel,
depth testing, texture sampling and displayed pixels unverified.
All eight ob_vent01.dds and seven ref_glass.dds mip levels contained
nonzero alpha in the host decode. Local logs are dev359-view-215712,
dev359-held-215929, dev359-visoff-220018 and build/dev359-ci/mip.log.
Some diagnostic stdout records interleave with stderr in the control.

Dev359 passed 32 focused checks and the twelve-map sanitizer reload
run in dev359-campaign-215451. The native build completed 699 steps.
Vita3K verified the installed SELF without launching the emulator.
