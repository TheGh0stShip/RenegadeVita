# Dev285 | Main menu logo draw order

The tester confirmed the logo remained missing on dev284. The log
showed IF_RENLOGO.PLANE05 was the first mesh submission and back.tga
loaded later. The dev270 per-corner path alone did not resolve visibility.

## Retail and engine evidence

The unpatched Steam always.dat contains IF_RENLOGO, IF_BACK01 and
IF_TITLETRANS. The 512 by 128 DXT5 logo base level has 28,623 transparent,
5,879 partially transparent and 31,034 opaque texels. The plane sits at
Z 0 and the backdrop at Z −2325 with the camera near Z 776.
The logo uses source alpha and inverse source alpha with depth writes
disabled. Its authored sort level is zero. IF_BACKIMAGE uses opaque
replacement, writes depth and has sort level five. Circles use level
four, scanlines and title elements three.

DialogMgrClass enables WW3D static sort lists. MeshClass submits
level zero immediately on Vita. WW3D then flushes positive levels from
high to low. A later full background draw can replace the logo color
without failing depth because the logo never wrote depth.

At main menu construction select the original logo plane by its full
name and assign level one only if it has no explicit level. Release the
lookup reference immediately. MeshClass writes this to the shared logo
model. Re-entering the menu preserves the level. WW3D owns submission,
visibility, materials and transforms. No extra texture or overlay is used.

A metadata scan of 34 IF_ models in always.dat and Always2.dat found
51 matching shader and level combinations among 165 meshes, including
the logo. Shared settings alone do not prove another overlap. Preserve
all other draw orders.

## Reproduction

The host test compiles the staged queue branch and WW3D flush with a
recording renderer. The dev284 order placed the logo before the background.
The patched order was background, circles, scanlines, logo across three
flushes. Test missing objects, repeated setup, retained references and
explicit nonzero levels. Host sanitizer and regression output, plus the
local retail metadata summary, are in build/dev285-ci.

The physical display is authoritative for visibility.

## Package validation

53 focused checks and 583 canonical checks passed with the retained dev258 archive probe. All 697 ARM steps passed. Vita3K installed the hash-matched SELF without launch.
The integrated host gameplay log was retained from dev211. The package manifest verified all 18 entries and the diagnostic archive matched 16 candidate files.

- VPK SHA-256 0f4eac874e6ca12b6dcd75636bfe08abca2885e4a97a99c421947e9398579cb2
- SELF SHA-256 45c2124c470bb2add1728341a2c8dfca2fd654be9240a8b4608ed0c801506d9c

## Physical result

The tester confirmed the logo was visible on dev285. The paired Vita
reported sort level 1. Texture load sequence changed from logo 174 and
background 182 on dev284 to background 076 and logo 084 on dev285.
The logo checksum remained 8E5EF9A1. This closes the main menu startup
defect. Menu returns after a mission have not been assessed.

VDB verified private backups of dev284 and three saves, installed the
matching dev285 executable and verified its SHA-256 again after launch.
The list and all three save hashes matched at the follow-up check.
Evidence and backups are under build/device-evidence and build/device-backups
in dev285-20261217-131144. No controller input or Quit was sent.

The startup log showed two skipped movies and a selection of QuickSave B
after menu activation. No campaign result was evaluated. WWAudio logged
one silent block at initialization. The startup conditions differed from
dev284, so this comparison establishes no FPS or audio improvement.
