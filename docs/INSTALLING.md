# Installing on Vita

[Download A3.5-dev265](https://github.com/TheGh0stShip/RenegadeVita/releases/download/A3.5-dev265/RenegadeVita-A3.5-dev265.vpk) · [Release notes](releases/A3.5-dev265.md)

This experimental build requires the full retail game. The
[tutorial demo](https://github.com/TheGh0stShip/Renegade-Vita-Demo)
has separate instructions. Keep your original game files and saves.

| File | SHA-256 |
| --- | --- |
| RenegadeVita-A3.5-dev265.vpk | `b7f947aabf12cc55456c6080e816b7b52d0fc5a026572559f8b1e8af2f65434e` |
| eboot.bin inside the VPK | `20c2611973cd41601d99dc3dbb9ddc066af924af1cb5d7d7f1a1f9b5cb491243` |

On Windows, run `Get-FileHash .\RenegadeVita-A3.5-dev265.vpk -Algorithm SHA256`
in PowerShell from your download folder. On Linux, run
`sha256sum RenegadeVita-A3.5-dev265.vpk`. Compare the full VPK digest
before installation. The title ID is `RNEGA3101`.

## Filesystem boundary

Copy your complete retail `Data/` directory unchanged to the path below. Stock Steam data was used for host testing. You do not need a TT patch or W3DHub launcher for this setup.

```text
ux0:data/renegade/retail/Data/
```

Also retain the loose retail fonts at the retail root:

```text
ux0:data/renegade/retail/54251___.TTF
ux0:data/renegade/retail/ARI_____.TTF
```

Required loose configuration files belong in `Data/`, alongside `always.dat`,
`always.dbs`, `Always2.dat`, and all original mission archives:

```text
ux0:data/renegade/retail/Data/stylemgr.ini
ux0:data/renegade/retail/Data/WWAudio.ini
```

The Dev134 startup probes open both `.ini` files before the menu. The original
eight-file public setup list omitted them, and its `always.dat` SHA-256 omitted
the final `a`. The verified Steam digest is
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

## Before installation

1. Back up the installed title and the entire `ux0:data/renegade/user/` directory, including saves. Keep a known working package for rollback.
2. Verify the VPK hash above and check the [known limitations](CURRENT_STATUS.md).
3. Confirm the retail files, fonts and shader compiler are in place.

## Manual VitaShell installation

1. Copy the selected `RenegadeVita-<candidate>.vpk` to a VitaShell-visible location, for example `ux0:data/renegade/user/`.
2. Install it in VitaShell.
3. Confirm `ur0:/data/libshacccg.suprx` is available before launch.
4. Verify the installed executable hash against the candidate's packaged SELF.
5. Launch the title and preserve its matching runtime log if you encounter a problem.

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
- for Dev265, `a35-dev265-runtime.log` and matching startup diagnostics from
  that directory (use the matching label for other candidates);
- title-owned captures under `ux0:data/renegade/user/captures/`;
- a PSP2 dump if a crash occurred; and
- a finalized recorder MP4 only when its own file/hash can be established.

Never commit retail data, raw dumps, arbitrary personal media, pairing material, or private device configuration. See [Evidence and capture policy](EVIDENCE.md).
