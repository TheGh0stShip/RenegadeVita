# Handheld USB capture and the M13 route

December 31, 2026 · Internal development builds

## What the recordings show

The handheld sends video and stereo to the PC over VitaStream. The
[receiver instructions](../docs/DEMO_CAPTURE.md) include a quiet recording
command and a separate opt-in preview. A headset or speakers on the PC are
only needed for monitoring. The FPS number in the game counts completed
gameplay frames over real elapsed time. An FFmpeg input rate describes
the USB feed. A repeated picture still occupies a USB frame.

On dev523 the handheld opened the original menu and loaded an M05 save.
The 86-second menu and gameplay recording contained 5,151 pictures at
864 × 488. A 25-second capture at 960 × 544 had 1,432 pictures. Both
decoded with 48 kHz stereo. The owner heard the live Windows preview.
The title exited through the menu. The prior executable and 29 tracked
files matched the preflight hashes after restoration.

On dev524 the pilot started M13 without inventory, position or health
overrides. Original Combat recorded success at frame 15,076. The score
screen, movie and M01 load followed. The first 402 seconds of the
background recording decoded to 24,092 pictures and stereo AAC. The last
audio and video timestamps were 0.5 ms apart. This measures stream timing,
not perceptual synchronization. The display showed 44.5 and 57.1 FPS in
two opening shots while the USB stream averaged 59.939 frames/s.

The first take failed visual review. At the canyon bend the pilot tracked
a distant enemy from behind a rock. Between game times 93.66 and 122.40
it repeatedly stepped sideways without making progress. At the repair
stop it left the crew for an optional pickup and then tried to reach a
ledge six units above it. Later the tank backed up twice between the same
two triggers. The obstacle records name a rock and a destroyed turret.
The rejected take is archived separately from finished videos.

## Route changes in dev525

The first eleven goals keep Havoc on the route. During the repair wait
the camera returns to the crew between visible threats. Other unassisted
goals allow at most 0.65 seconds of evasive sidestepping in a three-second
window. Switching targets cannot extend it. The stick response builds
over about 80 ms. A visible target within 0.1 radians of the current
view gets an 8% gain on the final correction. Normal player input is
unchanged.

The tank crosses two wide trigger volumes seven world units off centre.
Both still require original player overlap. The reference points for
the two turret bases were (45.2, 21.9) and (50.2, 5.8) on the map.

| Host simulation step | Canyon waypoint | Second trigger position | M13 outcome |
| --- | ---: | --- | --- |
| 16 ms | 4.8 s | 41.3, 14.2 | Won |
| 33 ms | 4.9 s | 41.3, 14.2 | Won |
| 50 ms | 4.9 s | 41.4, 14.2 | Won |

The previous 33 ms host run took 44.8 seconds at the canyon waypoint.
No revised M13 run reported a stuck recovery at the turrets. These runs
use different simulation steps to test the route. Their durations do
not measure hardware performance. A separate 33 ms campaign rehearsal
lost M01 after four restarts. An M13 win does not establish a full
campaign playthrough.

## Evidence boundaries

The canonical builds reuse the archived dev318 host-validation log and
run current contract checks. The controller and HUD probes run separately
with address and undefined behavior sanitizers. Vita3K installation
verification is separate from testing on the physical Vita. Private
packages, game files, saves and raw footage stay outside the repository.

Dev524 was stopped after the M01 autosave finished. Its original executable
and all 29 tracked files were restored and their hashes verified. This was
a controlled stop, so the run provides no clean-exit result.

Dev525 passed 192 focused checks. The build ran 609 current checks with
one skip and verified 20 identity checks. Its ELF linked 1,637 campaign
script factories. Vita3K verified nine installed files without launching.
The [build state](BUILD_STATE.json) records the ELF, SELF and VPK hashes.
