# Install Renegade Vita on PS Vita or PSTV

[Download A3.5-dev419](https://github.com/TheGh0stShip/RenegadeVita/releases/download/A3.5-dev419/RenegadeVita-A3.5-dev419.vpk) · [Release notes](releases/A3.5-dev419.md)

The **[dev433 prerelease](releases/A3.5-dev433.md)** is available for playtesting. [Download dev433](https://github.com/TheGh0stShip/RenegadeVita/releases/download/A3.5-dev433/RenegadeVita-A3.5-dev433.vpk) and use its own checksum. The [browser checker](https://thegh0stship.github.io/RenegadeVita/#install) recognises either VPK. The table below applies to dev419.

**The shaders are already inside the VPK.** Dev419 includes 18 starter programs. Dev433 includes 1,386 precompiled programs. Leave your existing cache alone. No separate ZIP is needed to play on Vita or PSTV. Keep the compiler module installed. [Shader details](SHADERS.md)

This experimental build requires the full retail game. The
[tutorial demo](https://github.com/TheGh0stShip/Renegade-Vita-Demo)
has separate instructions. Keep your original game files and saves.

| File | SHA-256 |
| --- | --- |
| RenegadeVita-A3.5-dev419.vpk | `df064075743681c1718083cec72a644cd15eeabc58f06bdd6a7fa837a876a24f` |
| eboot.bin inside the VPK | `18e4fd6642f7912d064f1f5ef9bceadfd9f53b9d5975b0acf981f089b3966503` |

On Windows, run `Get-FileHash .\RenegadeVita-A3.5-dev419.vpk -Algorithm SHA256`
in PowerShell from your download folder. On Linux, run
`sha256sum RenegadeVita-A3.5-dev419.vpk`. Compare the full VPK digest
before installation. The title ID is `RNEGA3101`.

[Check the VPK locally in your browser](https://thegh0stship.github.io/RenegadeVita/#install) or [download the checksum file](https://github.com/TheGh0stShip/RenegadeVita/releases/download/A3.5-dev419/RenegadeVita-A3.5-dev419.vpk.sha256).

## Installation checklist

1. Back up your working package and all of `ux0:data/renegade/user/`, especially `save/`. Keep the backup off the Vita.
2. Confirm `ur0:/data/libshacccg.suprx` is available. Copy your game files as shown below. Check for an accidental second `Data/Data/` folder.
3. Install the verified VPK using [VitaShell](#manual-vitashell-installation). Keep installed game data and writable saves separate.
4. On first launch, allow startup to finish. Open Single Player. See [controls](CONTROLS.md) and [troubleshooting](TROUBLESHOOTING.md).

[Report a gameplay problem](https://github.com/TheGh0stShip/RenegadeVita/issues/new?template=physical-test-report.yml) or [tell me if the game never starts](https://github.com/TheGh0stShip/RenegadeVita/issues/new?template=01-startup.yml). One occurrence is enough.

## Filesystem boundary

Copy your complete retail `Data/` directory unchanged to the path below. Stock Steam data was used for host testing. You do not need a TT patch or W3DHub launcher for this setup.

```text
ux0:data/renegade/retail/Data/
```

**Public dev419 and dev433 downloads** require both loose retail fonts one level above `Data/`. Find them in the PC installation folder beside `Data/`.

```text
ux0:data/renegade/retail/54251___.TTF
ux0:data/renegade/retail/ARI_____.TTF
```

**Local builds with [bundled retail fonts](BUILDING.md#retail-fonts-in-local-builds)** read both TTFs from the installed application first. Install the whole VPK so both files are present. You can skip the separate font copy. The complete retail `Data/` directory is still required.

Required loose configuration files belong in `Data/`, alongside `always.dat`,
`always.dbs`, `Always2.dat`, and all original mission archives:

```text
ux0:data/renegade/retail/Data/stylemgr.ini
ux0:data/renegade/retail/Data/WWAudio.ini
```

The verified Steam SHA-256 for `always.dat` is
`f1fa13ed10d0b09fea999660cff71dc784a01a22cdc3e4f0041720ca67dfa29a`.
That hash is for the verified Steam file, not a claim that every retail edition
is identical. An unpatched CD installation without `Always2.dat` cannot satisfy
this build. A CD tester in [issue #1](https://github.com/TheGh0stShip/RenegadeVita/issues/1)
obtained the file with the Renegade 1.037 English patch and copied BIK files from
disc 2 to `Movies`. Those are user-reported setup steps, not campaign acceptance.

Preserve the installation's movies at `ux0:data/renegade/retail/Data/Movies/`.
The original PC demo and the Vita tutorial-demo subset are not full-port data.
Do not rename missions, edit retail archives, or supply third-party game downloads.

Saves, settings, and logs belong below:

```text
ux0:data/renegade/user/
```

Do not copy generated caches, logs, saves, or modified data into `retail/`.
Experimental multiplayer also downloads server-provided assets into the separate
`ux0:data/renegade/cache/ttfs/` directory. See [Multiplayer](MULTIPLAYER.md) for
private identity, trust-bundle, and one-shot launch setup.

## Manual VitaShell installation

For an update, back up your saves and close Renegade first. Install the
full VPK over the existing title to refresh the Home screen icon, LiveArea
artwork and version label. Replacing only `eboot.bin` leaves the old title
metadata in place. Keep your existing retail data and saves.

1. Copy the selected `RenegadeVita-<candidate>.vpk` to a VitaShell-visible location, for example `ux0:data/renegade/user/`.
2. Select the VPK in VitaShell and confirm installation.
3. If checking the installed executable, compare it to the **eboot.bin** hash above.
4. Launch the title and preserve its matching runtime log if you encounter a problem.

## Optional FTP upload

The helper uploads only the VPK you name; it does not install, launch, alter retail data, or collect personal media.

```bash
bash ./tools/upload_vpk_ftp.sh <vita-ip> dist/RenegadeVita-<candidate>.vpk
```

The default destination is:

```text
ux0:/data/renegade/user/<vpk-file-name>
```

## Evidence after a test

Keep each item bound to the exact candidate hash:

- runtime log under `ux0:data/renegade/user/logs/`;
- for Dev419, `a35-dev419-runtime.log` and matching startup diagnostics from
  that directory (use the matching label for other candidates);
- title-owned captures under `ux0:data/renegade/user/captures/`;
- a PSP2 dump if a crash occurred; and
- a finalized recorder MP4 only when its own file/hash can be established.

Never commit retail data, raw dumps, arbitrary personal media, pairing material, or private device configuration. See [Evidence and capture policy](EVIDENCE.md).
