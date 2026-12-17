# Dev284 | Mendoza, Raveshaw and WW3D attachment safety

## Engine behavior

Mendoza's M06 punch state tested animation thresholds in ascending order
and kept the earliest strike when several passed together. A jump from
frame 20 to 31 selected the right hand instead of the left. Choose the
most recent crossed strike in the existing attack window. Keep one sound
and one collision opportunity per update. Do not replay historical damage.

Raveshaw's M08 grab begins at half speed. On a jump from 24 to 38 the
old branch threw Havoc but skipped the speed restoration at 25.
Process the speed change before the throw at 37. The body slam now
processes jump at 37 and the explosion at 90 independently. An absent
model cannot supply an explosion position. Completion transitions still
take priority when the animation has already ended.

Both melee paths require a live player model and an actual attack bone.
HTreeClass::Get_Bone_Index returns root zero for unknown names. A missing
hand, foot or pelvis must not turn into a hit at the root. After damage,
check the same player still has physics before applying knockback.
Raveshaw also rechecks after contact before the upward impulse.

An object attached to a model can retain a numeric bone index when the
host changes model. HTreeClass::Get_Transform relies on assertions before
indexing its pivots. For an invalid index the animated object now uses its
own validated transform. Blended evaluation can also encounter a missing
hierarchy. No asset, save field, damage value or state ID changed.

## Evidence and limits

The five probes failed against 26339d9 and passed against the staged
methods under ASan and UBSan. They cover 1,035 punch frame pairs, 100
step sizes each for grab and slam, live and missing collision participants,
loss of the player during damage or contact, and stale or absent pivots.
The tests use controlled inputs for engine dependencies. The real collision
geometry, animation cadence, boss deaths and subsequent travel still need
physical evidence. The extreme frame jumps are stress inputs.

The focused run passed 44 checks including M03, M04, M08, M09 and M10.
A separate 154 checks covered campaign discovery, event and voice routing,
mission completion and teardown. The expanded collision probe also passed.
Logs are under build/dev284-ci. The dev283 Steam scan is unchanged.
The dev269 recording had 494 frames over 100 ms. No new frame times were collected.

Verify both boss encounters on hardware before accepting gameplay.

## Package validation

198 focused checks and 583 canonical checks passed with the retained dev258 archive probe. All 697 ARM steps passed. Vita3K installed the hash-matched SELF without launch.
The integrated host gameplay log was retained from dev211. The package manifest verified all 18 entries and the diagnostic archive matched 16 candidate files.

- VPK SHA-256 58c1bf829028d2269be6392839493f085d8f1abfaf3d5bbe9e044db6e59d42c1
- SELF SHA-256 e3d8de781c25aeb5fc2b7a2ff3f0bca3394d18b36f650eab1806189329411557

## Physical startup and Quit

Backed up and verified dev282 and all three saves. VDB replaced the
title executable and verified the new hash before launch and after Quit.
Early process status was negative. The live target list and advancing
runtime log confirmed execution. EA_WW uploaded 230 frames in 15,353 ms
with zero drops. R_INTRO uploaded 474 in 31,645 ms with one drop.
Neither movie recorded an audio wait. WWAudio logged one silent block
at initialization. The tester confirmed the main menu logo was absent
despite the texture load and mesh submission. The dev270 submission
change did not resolve the reported symptom.

Circle opened dialog 129. Cross confirmed Quit. Exit code 0, complete
teardown, clean lifecycle end, title absent and three unchanged save
hashes were verified. No level loaded. Evidence and backups remain private
in build/device-evidence and build/device-backups under dev284-20261217-130530.
