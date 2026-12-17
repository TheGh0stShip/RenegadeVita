# Dev286 | Campaign weapon preparation and moving surfaces

## Dev285 physical evidence

The tester saw the restored logo. Paired VDB verified the executable and three saves after deployment. The M02 QuickSave B run reached 25,920 frames with engine average 37.394 FPS, 369 frames over 50 ms, 20 silent audio blocks and no failed output writes. This is a partial observation. Frame one took 552 ms including 348 ms in WWAudio update. At frame 4321 a 273 ms hitch included 179 ms in weapon view and 176 ms in WW3D asset loading. Inclusive scopes overlap. Local evidence is under build/device-evidence/dev285-20261217-131144/live.

## Changes and limitations

Prepare first-person assets through the tutorial helper from the campaign player's existing inventory, selected slot first. Stop at eight attempts, the memory floor or 1.5 seconds between groups. This may increase load time and residency. Compare the same save and weapon sequence on hardware before judging frame timing. First-frame audio, projectile and impact spikes remain under investigation.

The tester saw reverse-side glass vanish while decals remained and rode an invisible open lift in the power plant. Vita submits these meshes immediately. A bounded late pass preserves visible door and elevator references through solid draws and uses the original lighting and submission path. Overflow draws inline. No collision or asset changes. The sort fixture initially matched the new lambda's else branch. Anchoring it to the debug conditional restored the intended check.

Static Obelisk catwalks are a separate draw path. Physical comparison remains pending.

## Package validation

33 focused checks and 583 canonical checks passed with the retained dev258 archive probe. All 697 ARM steps passed. Vita3K installed the hash-matched SELF without launch.
The integrated host gameplay log was retained from dev211. The package manifest verified all 18 entries and the diagnostic archive matched 16 candidate files.

- VPK SHA-256 484e1e7901b74d50e9d92c37118942f88ff39f2bf299406a589ae90658ddb3e1
- SELF SHA-256 488cb6b4e49516d72efee574bfb5ca73a1f9a36d0d2dad3eb003ab5a20cce694
