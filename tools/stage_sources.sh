#!/usr/bin/env bash
set -Eeuo pipefail

rv_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
rv_upstream="$rv_root/upstream/CnC_Renegade"
rv_stage_target="$rv_root/staging"
rv_stage="$rv_stage_target"
python3 "$rv_root/tools/renegade_patch_inventory.py" --root "$rv_root" --count > /dev/null
rv_incremental_stage=${RENEGADE_INCREMENTAL_STAGE:-0}
case "$rv_incremental_stage" in 0|1) ;; *) echo "Invalid RENEGADE_INCREMENTAL_STAGE: $rv_incremental_stage" >&2; exit 2 ;; esac
# Opt-in skip: only when the inputs (script, ordered patches, named upstream and
# helper files, tool versions) and every staged byte still match the stamp that
# the last successful run recorded. The canonical default always restages.
rv_stage_if_changed=${RENEGADE_STAGE_IF_CHANGED:-0}
case "$rv_stage_if_changed" in 0|1) ;; *) echo "Invalid RENEGADE_STAGE_IF_CHANGED: $rv_stage_if_changed" >&2; exit 2 ;; esac
if [[ "$rv_stage_if_changed" == "1" ]] && \
	python3 "$rv_root/tools/staging_fingerprint.py" --root "$rv_root" check; then
	echo "Staging skipped: inputs and staged outputs match the last successful staging."
	exit 0
fi
python3 "$rv_root/tools/staging_fingerprint.py" --root "$rv_root" begin || \
	echo "Staging fingerprint unavailable; fast builds will restage until one is recorded." >&2

rv_managed_stage_dirs=(
	wwbitpack wwutil wwdebug wwlib wwmath wwsaveload ww3d2 wwphys combat
	commando wwaudio wwnet wwtranslatedb wwui scripts binkmovie
)

if [[ "$rv_incremental_stage" == "1" ]]; then
	mkdir -p "$rv_root/build"
	rv_stage=$(mktemp -d "$rv_root/build/staging-incremental.XXXXXX")
	rv_incremental_temp="$rv_stage"
	cleanup_incremental_stage() {
		rm -rf -- "$rv_incremental_temp"
	}
	trap cleanup_incremental_stage EXIT
	echo "Incremental staging enabled: unchanged files in $rv_stage_target will keep their mtimes."
fi

case "$rv_stage" in
	"$rv_stage_target"|"$rv_root"/build/staging-incremental.*) ;;
	*)
	echo "Refusing to clean an unexpected staging path: $rv_stage" >&2
	exit 2
		;;
esac
for rv_dir in "${rv_managed_stage_dirs[@]}"; do
	rm -rf -- "$rv_stage/$rv_dir"
	mkdir -p "$rv_stage/$rv_dir"
done

for rv_file in BitPacker.cpp BitPacker.h bitstream.cpp bitstream.h encoderlist.cpp encoderlist.h encodertypeentry.cpp encodertypeentry.h bitpackids.h; do
	cp "$rv_upstream/Code/wwbitpack/$rv_file" "$rv_stage/wwbitpack/$rv_file"
done
cp "$rv_upstream/Code/wwutil/mathutil.cpp" "$rv_stage/wwutil/mathutil.cpp"
find "$rv_upstream/Code/wwdebug" -maxdepth 1 -type f \
	\( -iname '*.cpp' -o -iname '*.h' \) -exec cp -t "$rv_stage/wwdebug/" -- {} +

# Stage the complete source/header pools for the coherent WW3D dependency
# slice, while omitting headers deliberately supplied by the centralized
# portability boundary. CMake still lists every translation unit explicitly;
# staging a pool does not silently compile an upstream module.
find "$rv_upstream/Code/wwlib" -maxdepth 1 -type f \
	\( -iname '*.cpp' -o -name '*.h' \) \
	! -name 'bittype.h' ! -name 'mutex.h' ! -name 'osdep.h' \
	! -name 'win.h' -exec cp -t "$rv_stage/wwlib/" -- {} +
# The original uppercase Targa header carries on-disk structure declarations.
cp "$rv_upstream/Code/wwlib/TARGA.H" "$rv_stage/wwlib/TARGA.H"
find "$rv_upstream/Code/WWMath" -maxdepth 1 -type f \
	\( -iname '*.cpp' -o -name '*.h' \) -exec cp -t "$rv_stage/wwmath/" -- {} +
find "$rv_upstream/Code/wwsaveload" -maxdepth 1 -type f \
	\( -iname '*.cpp' -o -name '*.h' \) -exec cp -t "$rv_stage/wwsaveload/" -- {} +
find "$rv_upstream/Code/ww3d2" -maxdepth 1 -type f \
	\( -iname '*.cpp' -o -name '*.h' \) -exec cp -t "$rv_stage/ww3d2/" -- {} +
# Stage the complete original WWPhys source/header pool. The A3.0 manifest is
# intentionally derived from the original wwphys.dsp runtime source list and
# excludes only its editor-only PathfindSectorBuilder.cpp translation unit.
find "$rv_upstream/Code/wwphys" -maxdepth 1 -type f \
	\( -iname '*.cpp' -o -name '*.h' \) -exec cp -t "$rv_stage/wwphys/" -- {} +
# Stage the coherent Combat/Commando declaration and first-world factory pool.
# CMake remains authoritative: staging a complete source pool never causes it
# to be compiled implicitly. WWAudio and WWNet are present here so the original
# Combat headers reach their real subsystem boundaries; behavior remains
# excluded until explicit original translation units are selected.
find "$rv_upstream/Code/Combat" -maxdepth 1 -type f \
	\( -iname '*.cpp' -o -iname '*.h' \) -exec cp -t "$rv_stage/combat/" -- {} +
find "$rv_upstream/Code/Commando" -maxdepth 1 -type f \
	\( -iname '*.cpp' -o -iname '*.h' \) -exec cp -t "$rv_stage/commando/" -- {} +
cp "$rv_upstream/Code/WWOnline/WOLLangCodes.h" "$rv_stage/commando/wollangcodes.h"
# Keep the three released subtitle owners; the proprietary BINK SDK caller
# remains replaced by the FFmpeg platform boundary, not staged or linked.
for rv_file in subtitle.cpp subtitle.h subtitleparser.cpp subtitleparser.h subtitlemanager.cpp subtitlemanager.h; do
	cp "$rv_upstream/Code/BinkMovie/$rv_file" "$rv_stage/binkmovie/$rv_file"
done
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/binkmovie" -p1 < "$rv_root/port/patches/binkmovie-a4-subtitle-parser-portability.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/binkmovie" -p1 < "$rv_root/port/patches/binkmovie-a4-subtitle-manager-boundary.patch"
find "$rv_upstream/Code/WWAudio" -maxdepth 1 -type f \
	\( -iname '*.cpp' -o -iname '*.h' \) -exec cp -t "$rv_stage/wwaudio/" -- {} +
find "$rv_upstream/Code/wwnet" -maxdepth 1 -type f \
	\( -iname '*.cpp' -o -iname '*.h' \) -exec cp -t "$rv_stage/wwnet/" -- {} +
find "$rv_upstream/Code/wwtranslatedb" -maxdepth 1 -type f \
	\( -iname '*.cpp' -o -iname '*.h' \) -exec cp -t "$rv_stage/wwtranslatedb/" -- {} +
# The A4 frontend must use the original WWUI stack.  Keep its source pool
# deterministic and separate from the selected runtime manifest until the
# DirectInput/message bridge is deliberately closed.
find "$rv_upstream/Code/wwui" -maxdepth 1 -type f \
	\( -iname '*.cpp' -o -iname '*.h' \) -exec cp -t "$rv_stage/wwui/" -- {} +
# Stage the official mission-script source pool so the selected provider can
# receive deterministic portability fixes without modifying upstream.
find "$rv_upstream/Code/Scripts" -maxdepth 1 -type f \
	\( -iname '*.cpp' -o -iname '*.h' \) -exec cp -t "$rv_stage/scripts/" -- {} +

# Transfer/Windows-backed migrations can surface every upstream source as
# executable.  Staged C/C++ inputs are data, so normalize their mode to keep
# the generated tree deterministic across filesystems.
for rv_dir in "${rv_managed_stage_dirs[@]}"; do
	find "$rv_stage/$rv_dir" -type f -exec chmod 0644 -- {} +
done

patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwbitpack" -p1 < "$rv_root/port/patches/wwbitpack-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwbitpack" -p1 < "$rv_root/port/patches/wwbitpack-a31-utf16-get.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwdebug" -p1 < "$rv_root/port/patches/wwdebug-a36-vita-frame-profile.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwdebug" -p1 < "$rv_root/port/patches/wwdebug-a36-frame-profile-tu-opt-out.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a21-posix.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a22-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a30-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a31-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a31-thread-posix.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a31-notify-typename.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a31-wide-abi.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a31-short-wchar-host.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a31-trim-overlap.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a31-buffer-array-delete.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a31-host-pointer-token-read.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a35-chunkio-open-chunk-breadcrumbs.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a35-buffered-relative-seek.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwmath" -p1 < "$rv_root/port/patches/wwmath-a22-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwmath" -p1 < "$rv_root/port/patches/wwmath-a30-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwmath" -p1 < "$rv_root/port/patches/wwmath-a4-fastcall-vita.patch"
test "$(sha256sum "$rv_stage/wwmath/wwmath.h" | cut -d' ' -f1)" = \
	"031b73ee3f4f202c274dc5860c9745520dfe4892d34dec62c41de69860775fb8"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwmath" -p1 < "$rv_root/port/patches/wwmath-a35-valid-float-layout.patch"
test "$(sha256sum "$rv_stage/wwmath/wwmath.h" | cut -d' ' -f1)" = \
	"6f9d2deef7687cd7e0423d0e0dbfc2739fd0c99b52511a985a0e82d38b81fec5"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwmath" -p1 < "$rv_root/port/patches/wwmath-a35-portable-int-conversion.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a30-abi.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwtranslatedb" -p1 < "$rv_root/port/patches/wwtranslatedb-a31-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwtranslatedb" -p1 < "$rv_root/port/patches/wwtranslatedb-a35-empty-string-wide-abi.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwtranslatedb" -p1 < "$rv_root/port/patches/wwtranslatedb-a36-load-admission.patch"
# The wording of the device answers before the string of the database.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwtranslatedb-a45-device-text.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a22-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a22-vita-boundaries.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-animated-sound-restore.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a315-texture-lifecycle.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a32-texture-apply-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a4-font3d-vita.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a4-render2d-runtime-init.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-render2d-dynamic-fvf-init.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-render2d-viewport-restore.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a4-freetype-fonts.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-freetype-glyph-raster-safety.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-render2d-text-atlas-vita-diagnostics.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-render2d-text-atlas-uv.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a315-dds-vita.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a30-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-particle-size-keyframe-guard.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-hanim-combo-null-motion-guard.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a30-vita-buffers.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a30-camera-apply.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-vita-scene-state.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a4-aggregate-vita-factory-lookup.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a30-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a30-pointer-tokens.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a35-static-object-load-diagnostics.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a35-vita-durable-static-trace.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a36-path-timeslice-underflow.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a36-grid-texture-release.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a36-scene-cast-counters.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a30-pointer-tokens.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a30-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a31-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a31-assetdep-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a31-script-dll-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a31-spawn-loop-scope.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a31-weather-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a31-backgroundmgr-gcc15.patch"
# Lightning and war blitz flashes have seven phases; an eighth was looked up.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a39-lightning-phase-range.patch"
# The branches of a lightning bolt come from new [].
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a39-lightning-branch-delete.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a31-hud-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a31-conversation-loop-scope.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a31-mapmgr-const.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a31-combatsound-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a31-scriptcommands-utf16.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-vita-tutorial-help.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-objective-message-varargs.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a31-ccamera-silent-listener.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a31-encyclopedia-zero-read.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-humanstate-weapon-style-table.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-loiter-animation-queries.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-observer-load-diagnostics.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-vita-main-thread-level-load.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-vita-durable-loader-trace.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-vita-loading-progress-callback.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-teardown-lifecycle.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-conversation-diagnostics.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-conversation-reentrant-think.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-transition-action-diagnostics.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-logan-path-diagnostics.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-vehicle-proximity-diagnostics.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-weaponview-reload-latch.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-m00-ui-hud-subtitles.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-vita-hud-presentation-boundary.patch"
	patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
		-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-target-box-diagnostics.patch"
	patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
		-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-vita-hud-think-presentation.patch"
	patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
		-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-vita-messagewindow-presentation.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-weaponview-animation-varargs.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-menu-clear-color.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a31-dx8-mesh-cache-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a31-wide-abi.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-vita-renderobj-load-trace.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a30-datasafe-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a30-optional-services.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a30-datasafe-definitions-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a30-datasafe-ilp32.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-datasafe-invalid-handle-guard.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a31-gamedata-headless-ui.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a31-session-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a31-gdcnc-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a31-winevent-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-direct-client-round-identity.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a31-messages-headless-ui.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-frontend-include-case.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-singleplayer-frontend-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-singleplayer-frontend-routes.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-dialog-factory-reentry.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-frontend-console-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-mainmenu-singleplayer-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-mainmenu-version-abi.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-mainmenu-instance-lifecycle.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-cnetwork-crc-file-lifetime.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-campaign-catalog-lifetime.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-dialogtests-singleplayer-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-loadsp-vita-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-textdisplay-vector-include.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-consolemode-add-message-return.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-gamemode-console-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-gamemenu-wol-include-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-gameinitmgr-wol-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-gameinitmgr-online-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-gameinitmgr-skirmish-boundary.patch"
	patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
		-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-gameinitmgr-lan-start-boundary.patch"
	patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
		-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-gameinitmgr-frontend-start-latch.patch"
	patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
		-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-movie-vita-provider-boundary.patch"
	patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
		-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-combatgmode-wol-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-announceevent-include-case.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-combatgmode-include-case.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-event-gamespy-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-event-portability.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-shared-loadingscreen-owner.patch"
	patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
		-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-combatgmode-vita-load-finalization.patch"
	patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
		-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a4-combatgmode-singleplayer-runtime.patch"
	patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
		-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-loading-status-text.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-loading-status-render.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a30-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a31-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a31-audio-lifecycle-breadcrumb.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a35-posix-runtime.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a35-original-runtime-correctness.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a35-user-data-pointer-width.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a35-event-pointer-width.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a35-file-pointer-width.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a35-release-lock-order.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a35-sample-pointer-width.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a35-logical-removal-lifetime.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a35-audible-removal-lifetime.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a35-completed-sound-uniqueness.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a35-flush-enqueue-order.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a36-completed-sounds-retain.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwnet" -p1 < "$rv_root/port/patches/wwnet-a30-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwnet" -p1 < "$rv_root/port/patches/wwnet-a31-transport-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwnet" -p1 < "$rv_root/port/patches/wwnet-a31-packetmgr-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a4-stylemgr-font-provider.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a35-vita-cursor-clamp.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a4-ime-vita-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a4-ime-include-case.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a4-dialogparser-lp64-alignment.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a35-dialog-template-vita-diagnostics.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a35-dialogparser-utf16.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a4-listctrl-modern-scope.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a4-dialogbase-modern-scope.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a4-buttonctrl-modern-scope.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a4-imagectrl-border-precedence.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a4-textmarquee-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a4-multilinetext-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a4-editctrl-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a4-treectrl-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-parameter-array-delete.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a37-mx0-default-arguments.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a45-m13-intro-camera-trace.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a37-script-factory-value-init.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/a4-post-movie-mainmenu-hardening.patch"

patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwbitpack" -p1 < "$rv_root/port/patches/wwbitpack-a35-read-position.patch"

# Original source projects were authored on case-insensitive filesystems. The
# staged copy is native ext4, so generate lower-case header aliases here.
# Refresh headers patched later before the final sync. This is a filesystem
# source rewrite; manifests retain their original canonical filenames.
while IFS= read -r -d '' rv_header; do
	# Parameter expansion instead of dirname/basename/tr subprocesses for each
	# of ~1,000 headers; it lower-cases ASCII names identically, and any
	# non-ASCII name keeps the original tr mapping.
	rv_header_dir=${rv_header%/*}
	rv_header_name=${rv_header##*/}
	if [[ "$rv_header_name" == *[![:ascii:]]* ]]; then
		rv_header_lower=$(printf '%s' "$rv_header_name" | tr '[:upper:]' '[:lower:]')
	else
		rv_header_lower=${rv_header_name,,}
	fi
	if [[ "$rv_header_name" != "$rv_header_lower" && ! -e "$rv_header_dir/$rv_header_lower" ]]; then
		cp -- "$rv_header" "$rv_header_dir/$rv_header_lower"
	fi
done < <(find "$rv_stage" -type f -name '*.h' -print0)

# Explicit mixed-case aliases required by the current A3.1 source closure.
cp -- "$rv_stage/ww3d2/dx8wrapper.h" "$rv_stage/ww3d2/Dx8Wrapper.h"
cp -- "$rv_stage/wwphys/PathfindSector.h" "$rv_stage/wwphys/pathfindsector.h"
cp -- "$rv_stage/wwphys/PathfindPortal.h" "$rv_stage/wwphys/pathfindportal.h"
cp -- "$rv_stage/wwlib/vector.h" "$rv_stage/wwaudio/Vector.H"
cp -- "$rv_stage/wwmath/vector3.h" "$rv_stage/wwaudio/Vector3.H"
cp -- "$rv_root/port/compatibility/include/bittype.h" "$rv_stage/wwaudio/BitType.H"
cp -- "$rv_stage/wwaudio/SoundScene.h" "$rv_stage/wwaudio/SoundScene.H"
cp -- "$rv_stage/wwaudio/SoundSceneObj.h" "$rv_stage/wwaudio/SoundSceneObj.H"
cp -- "$rv_stage/wwaudio/WWAudio.h" "$rv_stage/wwaudio/WWAudio.H"
cp -- "$rv_stage/wwaudio/sound3d.h" "$rv_stage/wwaudio/Sound3D.H"
cp -- "$rv_stage/wwmath/matrix3d.h" "$rv_stage/wwaudio/Matrix3D.H"
cp -- "$rv_stage/wwmath/matrix3d.h" "$rv_stage/combat/matrix3D.h"
cp -- "$rv_stage/combat/messagewindow.h" "$rv_stage/combat/MessageWindow.h"
cp -- "$rv_stage/wwlib/always.h" "$rv_stage/wwlib/Always.h"
cp -- "$rv_stage/wwsaveload/definition.h" "$rv_stage/wwsaveload/Definition.h"
cp -- "$rv_stage/wwsaveload/persistfactory.h" "$rv_stage/wwsaveload/PersistFactory.h"
cp -- "$rv_stage/wwsaveload/definitionfactory.h" "$rv_stage/wwsaveload/DefinitionFactory.h"
cp -- "$rv_stage/wwsaveload/simpledefinitionfactory.h" "$rv_stage/wwsaveload/SimpleDefinitionFactory.h"
cp -- "$rv_stage/combat/combatchunkid.h" "$rv_stage/combat/CombatChunkID.h"
cp -- "$rv_stage/combat/playertype.h" "$rv_stage/combat/PlayerType.h"
cp -- "$rv_stage/combat/debug.h" "$rv_stage/combat/Debug.h"
cp -- "$rv_stage/combat/viseme.h" "$rv_stage/combat/Viseme.h"
cp -- "$rv_stage/wwtranslatedb/translateobj.h" "$rv_stage/wwtranslatedb/TranslateObj.h"
cp -- "$rv_stage/wwtranslatedb/translatedb.h" "$rv_stage/wwtranslatedb/TranslateDB.h"
for rv_audio_header in "$rv_stage/wwaudio"/*.h; do
	rv_audio_base=${rv_audio_header##*/}
	rv_audio_base=${rv_audio_base%.h}
	cp -- "$rv_audio_header" "$rv_stage/wwaudio/$rv_audio_base.H"
done
touch "$rv_stage/wwbitpack"/* "$rv_stage/wwutil/mathutil.cpp" "$rv_stage/wwdebug"/* \
	"$rv_stage/wwlib"/* "$rv_stage/wwmath"/* "$rv_stage/wwsaveload"/* \
	"$rv_stage/ww3d2"/* "$rv_stage/wwphys"/* "$rv_stage/combat"/* \
	"$rv_stage/commando"/* "$rv_stage/wwaudio"/* "$rv_stage/wwnet"/* \
	"$rv_stage/wwtranslatedb"/* "$rv_stage/scripts"/*

echo "Staged complete dependency pools; build manifests select translation units explicitly."
echo "Applied: port/patches/wwbitpack-gcc15.patch"
echo "Applied: port/patches/wwbitpack-a31-utf16-get.patch"
echo "Applied: port/patches/wwlib-a21-posix.patch"
echo "Applied: port/patches/wwlib-a22-gcc15.patch"
echo "Applied: port/patches/wwlib-a30-gcc15.patch"
echo "Applied: port/patches/wwlib-a31-gcc15.patch"
echo "Applied: port/patches/wwlib-a31-thread-posix.patch"
echo "Applied: port/patches/wwlib-a31-notify-typename.patch"
echo "Applied: port/patches/wwlib-a31-wide-abi.patch"
echo "Applied: port/patches/wwlib-a31-short-wchar-host.patch"
echo "Applied: port/patches/wwlib-a31-trim-overlap.patch"
echo "Applied: port/patches/wwlib-a31-buffer-array-delete.patch"
echo "Applied: port/patches/wwlib-a31-host-pointer-token-read.patch"
echo "Applied: port/patches/wwlib-a35-chunkio-open-chunk-breadcrumbs.patch"
echo "Applied: port/patches/wwlib-a35-buffered-relative-seek.patch"
echo "Applied: port/patches/scripts-a35-parameter-array-delete.patch"
echo "Applied: port/patches/wwmath-a22-gcc15.patch"
echo "Applied: port/patches/wwmath-a30-gcc15.patch"
echo "Applied: port/patches/wwmath-a4-fastcall-vita.patch"
echo "Applied: port/patches/wwmath-a35-valid-float-layout.patch"
echo "Applied: port/patches/wwsaveload-a30-abi.patch"
echo "Applied: port/patches/wwtranslatedb-a31-gcc15.patch"
echo "Applied: port/patches/wwtranslatedb-a35-empty-string-wide-abi.patch"
echo "Applied: port/patches/wwtranslatedb-a36-load-admission.patch"
echo "Applied: port/patches/ww3d2-a22-gcc15.patch"
echo "Applied: port/patches/ww3d2-a22-vita-boundaries.patch"
echo "Applied: port/patches/ww3d2-a315-texture-lifecycle.patch"
echo "Applied: port/patches/ww3d2-a32-texture-apply-boundary.patch"
echo "Applied: port/patches/ww3d2-a4-font3d-vita.patch"
echo "Applied: port/patches/ww3d2-a4-render2d-runtime-init.patch"
echo "Applied: port/patches/ww3d2-a35-render2d-dynamic-fvf-init.patch"
echo "Applied: port/patches/ww3d2-a35-render2d-viewport-restore.patch"
echo "Applied: port/patches/ww3d2-a4-freetype-fonts.patch"
echo "Applied: port/patches/ww3d2-a35-freetype-glyph-raster-safety.patch"
echo "Applied: port/patches/ww3d2-a35-render2d-text-atlas-vita-diagnostics.patch"
echo "Applied: port/patches/ww3d2-a35-render2d-text-atlas-uv.patch"
echo "Applied: port/patches/ww3d2-a315-dds-vita.patch"
echo "Applied: port/patches/ww3d2-a30-gcc15.patch"
echo "Applied: port/patches/ww3d2-a30-vita-buffers.patch"
echo "Applied: port/patches/ww3d2-a30-camera-apply.patch"
echo "Applied: port/patches/ww3d2-a35-vita-scene-state.patch"
echo "Applied: port/patches/wwphys-a30-gcc15.patch"
echo "Applied: port/patches/wwphys-a30-pointer-tokens.patch"
echo "Applied: port/patches/wwphys-a35-static-object-load-diagnostics.patch"
echo "Applied: port/patches/wwphys-a35-vita-durable-static-trace.patch"
echo "Applied: port/patches/wwphys-a36-path-timeslice-underflow.patch"
echo "Applied: port/patches/wwphys-a36-grid-texture-release.patch"
echo "Applied: port/patches/wwphys-a36-scene-cast-counters.patch"
echo "Applied: port/patches/combat-a30-pointer-tokens.patch"
echo "Applied: port/patches/combat-a30-gcc15.patch"
echo "Applied: port/patches/combat-a31-gcc15.patch"
echo "Applied: port/patches/combat-a31-assetdep-gcc15.patch"
echo "Applied: port/patches/combat-a31-script-dll-boundary.patch"
echo "Applied: port/patches/combat-a31-spawn-loop-scope.patch"
echo "Applied: port/patches/combat-a31-weather-gcc15.patch"
echo "Applied: port/patches/combat-a31-backgroundmgr-gcc15.patch"
echo "Applied: port/patches/combat-a31-hud-gcc15.patch"
echo "Applied: port/patches/combat-a31-conversation-loop-scope.patch"
echo "Applied: port/patches/combat-a31-mapmgr-const.patch"
echo "Applied: port/patches/combat-a31-combatsound-gcc15.patch"
echo "Applied: port/patches/combat-a31-scriptcommands-utf16.patch"
echo "Applied: port/patches/combat-a35-vita-tutorial-help.patch"
echo "Applied: port/patches/combat-a35-objective-message-varargs.patch"
echo "Applied: port/patches/combat-a31-ccamera-silent-listener.patch"
echo "Applied: port/patches/combat-a31-encyclopedia-zero-read.patch"
echo "Applied: port/patches/combat-a35-humanstate-weapon-style-table.patch"
echo "Applied: port/patches/combat-a35-loiter-animation-queries.patch"
echo "Applied: port/patches/combat-a35-observer-load-diagnostics.patch"
echo "Applied: port/patches/combat-a35-vita-main-thread-level-load.patch"
echo "Applied: port/patches/combat-a35-vita-durable-loader-trace.patch"
echo "Applied: port/patches/combat-a35-vita-loading-progress-callback.patch"
echo "Applied: port/patches/combat-a35-teardown-lifecycle.patch"
echo "Applied: port/patches/combat-a35-conversation-diagnostics.patch"
echo "Applied: port/patches/combat-a35-conversation-reentrant-think.patch"
echo "Applied: port/patches/combat-a35-transition-action-diagnostics.patch"
echo "Applied: port/patches/combat-a35-vehicle-proximity-diagnostics.patch"
echo "Applied: port/patches/combat-a35-weaponview-reload-latch.patch"
echo "Applied: port/patches/combat-a35-target-box-diagnostics.patch"
echo "Applied: port/patches/combat-a35-vita-hud-think-presentation.patch"
echo "Applied: port/patches/combat-a35-vita-messagewindow-presentation.patch"
echo "Applied: port/patches/combat-a35-weaponview-animation-varargs.patch"
echo "Applied: port/patches/commando-a35-menu-clear-color.patch"
echo "Applied: port/patches/ww3d2-a31-dx8-mesh-cache-boundary.patch"
echo "Applied: port/patches/ww3d2-a31-wide-abi.patch"
echo "Applied: port/patches/ww3d2-a35-vita-renderobj-load-trace.patch"
echo "Applied: port/patches/commando-a30-datasafe-gcc15.patch"
echo "Applied: port/patches/commando-a30-optional-services.patch"
echo "Applied: port/patches/commando-a30-datasafe-definitions-gcc15.patch"
echo "Applied: port/patches/commando-a30-datasafe-ilp32.patch"
echo "Applied: port/patches/commando-a31-gamedata-headless-ui.patch"
echo "Applied: port/patches/commando-a31-session-gcc15.patch"
echo "Applied: port/patches/commando-a31-gdcnc-gcc15.patch"
echo "Applied: port/patches/commando-a31-winevent-gcc15.patch"
echo "Applied: port/patches/commando-a36-direct-client-round-identity.patch"
echo "Applied: port/patches/commando-a4-frontend-include-case.patch"
echo "Applied: port/patches/commando-a4-singleplayer-frontend-boundary.patch"
echo "Applied: port/patches/commando-a4-singleplayer-frontend-routes.patch"
echo "Applied: port/patches/commando-a4-frontend-console-boundary.patch"
echo "Applied: port/patches/commando-a4-mainmenu-singleplayer-boundary.patch"
echo "Applied: port/patches/commando-a4-mainmenu-version-abi.patch"
echo "Applied: port/patches/commando-a4-mainmenu-instance-lifecycle.patch"
echo "Applied: port/patches/commando-a4-cnetwork-crc-file-lifetime.patch"
echo "Applied: port/patches/commando-a4-campaign-catalog-lifetime.patch"
echo "Applied: port/patches/commando-a4-dialogtests-singleplayer-boundary.patch"
echo "Applied: port/patches/commando-a4-loadsp-vita-boundary.patch"
echo "Applied: port/patches/commando-a4-textdisplay-vector-include.patch"
echo "Applied: port/patches/commando-a35-consolemode-add-message-return.patch"
echo "Applied: port/patches/commando-a4-gamemode-console-boundary.patch"
echo "Applied: port/patches/commando-a4-gamemenu-wol-include-boundary.patch"
echo "Applied: port/patches/commando-a4-gameinitmgr-wol-boundary.patch"
echo "Applied: port/patches/commando-a4-gameinitmgr-online-boundary.patch"
echo "Applied: port/patches/commando-a4-gameinitmgr-skirmish-boundary.patch"
echo "Applied: port/patches/commando-a4-gameinitmgr-lan-start-boundary.patch"
echo "Applied: port/patches/commando-a4-gameinitmgr-frontend-start-latch.patch"
echo "Applied: port/patches/commando-a4-movie-vita-provider-boundary.patch"
echo "Applied: port/patches/commando-a4-combatgmode-wol-boundary.patch"
echo "Applied: port/patches/commando-a4-announceevent-include-case.patch"
echo "Applied: port/patches/commando-a4-combatgmode-include-case.patch"
echo "Applied: port/patches/commando-a4-event-gamespy-boundary.patch"
echo "Applied: port/patches/commando-a4-event-portability.patch"
echo "Applied: port/patches/commando-a35-shared-loadingscreen-owner.patch"
echo "Applied: port/patches/commando-a35-combatgmode-vita-load-finalization.patch"
echo "Applied: port/patches/commando-a4-combatgmode-singleplayer-runtime.patch"
echo "Applied: port/patches/commando-a35-loading-status-text.patch"
echo "Applied: port/patches/commando-a35-loading-status-render.patch"
echo "Applied: port/patches/wwaudio-a30-gcc15.patch"
echo "Applied: port/patches/wwaudio-a31-gcc15.patch"
echo "Applied: port/patches/wwaudio-a31-audio-lifecycle-breadcrumb.patch"
echo "Applied: port/patches/wwaudio-a35-posix-runtime.patch"
echo "Applied: port/patches/wwaudio-a35-original-runtime-correctness.patch"
echo "Applied: port/patches/wwnet-a30-gcc15.patch"
echo "Applied: port/patches/wwui-a4-stylemgr-font-provider.patch"
echo "Applied: port/patches/wwui-a35-vita-cursor-clamp.patch"
echo "Applied: port/patches/wwui-a4-ime-vita-boundary.patch"
echo "Applied: port/patches/wwui-a4-ime-include-case.patch"
echo "Applied: port/patches/wwui-a4-dialogparser-lp64-alignment.patch"
echo "Applied: port/patches/wwui-a35-dialog-template-vita-diagnostics.patch"
echo "Applied: port/patches/wwui-a35-dialogparser-utf16.patch"
echo "Applied: port/patches/wwui-a4-listctrl-modern-scope.patch"
echo "Applied: port/patches/wwui-a4-dialogbase-modern-scope.patch"
echo "Applied: port/patches/wwui-a4-buttonctrl-modern-scope.patch"
echo "Applied: port/patches/wwui-a4-imagectrl-border-precedence.patch"
echo "Applied: port/patches/wwui-a4-textmarquee-gcc15.patch"
echo "Applied: port/patches/wwui-a4-multilinetext-gcc15.patch"
echo "Applied: port/patches/wwui-a4-editctrl-gcc15.patch"
echo "Applied: port/patches/wwui-a4-treectrl-gcc15.patch"
echo "Applied: port/patches/a4-post-movie-mainmenu-hardening.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-render2d-texture-readiness.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-map-texture-readiness.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a35-map-texture-readiness.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-unavailable-text-row.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-dds-disk-width.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-pause-save-help.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a35-loading-animation-evidence.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-demo-disabled-menu-options.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a35-disabled-menu-navigation.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-loading-presentation-clock.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-campaign-retail-loading.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-campaign-catalog-readiness.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-demo-singleplayer-options.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-eva-optional-network-modes.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-eva-native-dependencies.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-pause-save-help-entry.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-pause-deferred-load.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-eva-viewer-audit.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-pause-native-options.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-pause-save-controller.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-pause-options-persistence.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-frontend-performance-scene.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a35-controller-button-focus.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a35-native-text-entry.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-render2d-direct-atlas-upload.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a35-mix-index-allocation-bounds.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-dds-block-palette-precompute.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-dynamic-buffer-growth.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-texture-wrapper-surface-release.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a35-mix-failure-file-release.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a35-targa-fixed-width.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a36-targa-rle-bound.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-format-table-init.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a35-loading-animation-varargs.patch"
echo "Applied: port/patches/commando-a35-loading-animation-varargs.patch"
rv_gameobjmanager_sha=$(sha256sum "$rv_stage/combat/gameobjmanager.cpp" | cut -d' ' -f1)
if [[ "$rv_gameobjmanager_sha" != "6519ba7668825baf9f5821253b7d033cd4b1790af2898f062deeaf6cfac06ece" ]]; then
	echo "Refusing unanchored PostThink timing patch: gameobjmanager.cpp changed ($rv_gameobjmanager_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-postthink-owner-timing.patch"
echo "Applied: port/patches/combat-a35-postthink-owner-timing.patch"
rv_hud_target_sha=$(sha256sum "$rv_stage/combat/hud.cpp" | cut -d' ' -f1)
if [[ "$rv_hud_target_sha" != "01cfa037602fc74edb7812af8fa1776ba567fbc17dee1d496dfcf2d7f1ecf1d9" ]]; then
	echo "Refusing unanchored HUD target-box patch: hud.cpp changed ($rv_hud_target_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-hud-target-box-nan-guard.patch"
echo "Applied: port/patches/combat-a35-hud-target-box-nan-guard.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-hud-readout-x87-rounding.patch"
echo "Applied: port/patches/combat-a35-hud-readout-x87-rounding.patch"
rv_scriptable_post_sha=$(sha256sum "$rv_stage/combat/scriptablegameobj.cpp" | cut -d' ' -f1)
if [[ "$rv_scriptable_post_sha" != "995ab56c511d88b940ff8f55630f8b7bc02ee393b3e9ee75f9de33460635016d" ]]; then
	echo "Refusing unanchored script timer timing patch: scriptablegameobj.cpp changed ($rv_scriptable_post_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-script-timer-timing.patch"
echo "Applied: port/patches/combat-a35-script-timer-timing.patch"
rv_cinematic_command_sha=$(sha256sum "$rv_stage/scripts/Test_Cinematic.cpp" | cut -d' ' -f1)
if [[ "$rv_cinematic_command_sha" != "40750609e4be927c4ceceb36fc291395c023662c8ad69ce34d185f95d6eb050d" ]]; then
	echo "Refusing unanchored cinematic command timing patch: Test_Cinematic.cpp changed ($rv_cinematic_command_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-cinematic-command-timing.patch"
echo "Applied: port/patches/scripts-a35-cinematic-command-timing.patch"
rv_slot19_sha=$(sha256sum "$rv_stage/scripts/Test_Cinematic.cpp" | cut -d' ' -f1)
if [[ "$rv_slot19_sha" != "457f4d2053a3e16a4b8c1526cafbc8e4907356f3906267efa8e87c557bb6091e" ]]; then
	echo "Refusing unanchored M13 slot19 timing patch: Test_Cinematic.cpp changed ($rv_slot19_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-m13-slot19-phases.patch"
echo "Applied: port/patches/scripts-a35-m13-slot19-phases.patch"
rv_m01_duncan_beacon_sha=$(sha256sum "$rv_stage/scripts/Mission01.cpp" | cut -d' ' -f1)
if [[ "$rv_m01_duncan_beacon_sha" != "ebc0373a57ecf2b751fd3e8b009a6d51892b6a162b9f59fdc7033a215cfabd56" ]]; then
	echo "Refusing unanchored M01 Duncan beacon handoff patch: Mission01.cpp changed ($rv_m01_duncan_beacon_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-m01-duncan-beacon-handoff.patch"
echo "Applied: port/patches/scripts-a35-m01-duncan-beacon-handoff.patch"
rv_m01_save_ids_sha=$(sha256sum "$rv_stage/scripts/Mission01.cpp" | cut -d' ' -f1)
if [[ "$rv_m01_save_ids_sha" != "9c28882b6476c6631c3eec5fadeb8383af46e668c9fc1b198c017d4b474cb901" ]]; then
	echo "Refusing unanchored M01 save-variable ID patch: Mission01.cpp changed ($rv_m01_save_ids_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m01-save-variable-ids.patch"
echo "Applied: port/patches/scripts-a36-m01-save-variable-ids.patch"
rv_model_install_sha=$(sha256sum "$rv_stage/wwphys/phys.cpp" | cut -d' ' -f1)
if [[ "$rv_model_install_sha" != "820e2552cb29ee7dba38ae1c37017043acb98a16dd6bed9263ec34e29fb571da" ]]; then
	echo "Refusing unanchored model install timing patch: phys.cpp changed ($rv_model_install_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a35-model-install-timing.patch"
echo "Applied: port/patches/wwphys-a35-model-install-timing.patch"
rv_prepared_render_obj_sha=$(sha256sum "$rv_stage/wwphys/phys.cpp" | cut -d' ' -f1)
if [[ "$rv_prepared_render_obj_sha" != "202bd6f57a0aeda46ee020bd566cb7b03ff87a799c4a9c6c444cccb50d2e63b9" ]]; then
	echo "Refusing unanchored prepared render object patch: phys.cpp changed ($rv_prepared_render_obj_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a35-prepared-render-object-cache.patch"
echo "Applied: port/patches/wwphys-a35-prepared-render-object-cache.patch"
rv_trackedvehicle_sha=$(sha256sum "$rv_stage/wwphys/trackedvehicle.cpp" | cut -d' ' -f1)
if [[ "$rv_trackedvehicle_sha" != "c414a11697da26a7e21fc2e481cf59383c065473481642f19a921b20765d962a" ]]; then
	echo "Refusing unanchored tracked vehicle mesh-name patch: trackedvehicle.cpp changed ($rv_trackedvehicle_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a35-trackedvehicle-mesh-names.patch"
echo "Applied: port/patches/wwphys-a35-trackedvehicle-mesh-names.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a35-trackedvehicle-delta-time.patch"
echo "Applied: port/patches/wwphys-a35-trackedvehicle-delta-time.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a35-trackedvehicle-repeat-render.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a35-human-jump-finite.patch"
echo "Applied: port/patches/wwphys-a35-human-jump-finite.patch"
rv_path_sha=$(sha256sum "$rv_stage/wwphys/Path.cpp" | cut -d' ' -f1)
if [[ "$rv_path_sha" != "7c8d88c83db6401010274eb8cc53493ef8f832de4fb1cfa056936239351e6184" ]]; then
	echo "Refusing unanchored zero-length path patch: Path.cpp changed ($rv_path_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a35-zero-length-path.patch"
echo "Applied: port/patches/wwphys-a35-zero-length-path.patch"
rv_prev_animation_sha=$(sha256sum "$rv_stage/wwphys/animcollisionmanager.cpp" | cut -d' ' -f1)
if [[ "$rv_prev_animation_sha" != "1087c76adabc61910a94841f4c44806adee8d577ba39d08bd6d221a7c6d49595" ]]; then
	echo "Refusing unanchored previous-animation ref patch: animcollisionmanager.cpp changed ($rv_prev_animation_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a35-prev-animation-load-ref.patch"
echo "Applied: port/patches/wwphys-a35-prev-animation-load-ref.patch"
rv_raw_animation_sha=$(sha256sum "$rv_stage/ww3d2/hrawanim.cpp" | cut -d' ' -f1)
if [[ "$rv_raw_animation_sha" != "8e86f98902adc33842c01b83af7155b3b84e62a25c09b13d08df6f70a28b26a0" ]]; then
	echo "Refusing unanchored raw-animation frame patch: hrawanim.cpp changed ($rv_raw_animation_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d-a35-raw-animation-frame-floor.patch"
echo "Applied: port/patches/ww3d-a35-raw-animation-frame-floor.patch"
rv_pathaction_sha=$(sha256sum "$rv_stage/combat/pathaction.cpp" | cut -d' ' -f1)
if [[ "$rv_pathaction_sha" != "239633e2c55ed42f7d15b27419de92443b359379915ae16eb9128a9f47443263" ]]; then
	echo "Refusing unanchored borrowed path-action remap patch: pathaction.cpp changed ($rv_pathaction_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-pathaction-borrowed-remap.patch"
echo "Applied: port/patches/combat-a35-pathaction-borrowed-remap.patch"
rv_vehicledriver_sha=$(sha256sum "$rv_stage/combat/vehicledriver.cpp" | cut -d' ' -f1)
if [[ "$rv_vehicledriver_sha" != "31f65d6648671fa7d959f36b6fa4a44b627cfbaa8f0fe634229677cf27d79fc1" ]]; then
	echo "Refusing unanchored vehicle-driver remap patch: vehicledriver.cpp changed ($rv_vehicledriver_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-vehicledriver-borrowed-remap.patch"
echo "Applied: port/patches/combat-a35-vehicledriver-borrowed-remap.patch"
rv_decalmesh_sha=$(sha256sum "$rv_stage/ww3d2/decalmsh.cpp" | cut -d' ' -f1)
if [[ "$rv_decalmesh_sha" != "aaa99b948b868ee3b52fc1b75e0bfd139ae1e31379559f28b89ffa15383c7785" ]]; then
	echo "Refusing unanchored decal release-range patch: decalmsh.cpp changed ($rv_decalmesh_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d-a35-decal-release-range.patch"
echo "Applied: port/patches/ww3d-a35-decal-release-range.patch"
rv_ww3d_create_sha=$(sha256sum "$rv_stage/ww3d2/assetmgr.cpp" | cut -d' ' -f1)
if [[ "$rv_ww3d_create_sha" != "290ac62041c1de14327cfb10fa6cfe14a6b55c544c9b9d0c237ac2f60fb43b93" ]]; then
	echo "Refusing unanchored WW3D create timing patch: assetmgr.cpp changed ($rv_ww3d_create_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-create-depth-timing.patch"
echo "Applied: port/patches/ww3d2-a35-create-depth-timing.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-m13-aggregate-template.patch"
echo "Applied: port/patches/ww3d2-a35-m13-aggregate-template.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-m13-effect-template.patch"
echo "Applied: port/patches/ww3d2-a35-m13-effect-template.patch"
rv_m13_hlod_template_sha=$(sha256sum "$rv_stage/ww3d2/hlod.cpp" | cut -d' ' -f1)
if [[ "$rv_m13_hlod_template_sha" != "bdd059fb9826b20f01a1cefba306807e0a9900415732e7e6d3ff3fab6ba419b7" ]]; then
	echo "Refusing unanchored M13 HLOD template patch: hlod.cpp changed ($rv_m13_hlod_template_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-m13-hlod-template.patch"
echo "Applied: port/patches/ww3d2-a35-m13-hlod-template.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage" -p1 < "$rv_root/port/patches/dev168-m13-loader-summary.patch"
echo "Applied: port/patches/dev168-m13-loader-summary.patch"
python3 - "$rv_stage/combat/objlibrary.cpp" "$rv_stage/scripts/Test_Cinematic.cpp" "$rv_stage/ww3d2/agg_def.cpp" "$rv_stage/wwphys/trackedvehicle.cpp" <<'PY'
from pathlib import Path
import sys

for name in sys.argv[1:]:
	path = Path(name)
	data = path.read_bytes()
	while data.endswith(b"\n\n"):
		data = data[:-1]
	path.write_bytes(data)
PY
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage" -p1 < "$rv_root/port/patches/a35-dev190-staging-preserve.patch"
echo "Applied: port/patches/a35-dev190-staging-preserve.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch -d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-action-stall-logical-time.patch"
echo "Applied: port/patches/combat-a36-action-stall-logical-time.patch"
rv_gameobjmanager_preserved_sha=$(sha256sum "$rv_stage/combat/gameobjmanager.cpp" | cut -d' ' -f1)
if [[ "$rv_gameobjmanager_preserved_sha" != "eeba783cab1f52778dcc98e0287d39ab1ee956999041a29eb06373bcab600d91" ]]; then
	echo "Refusing unanchored PostThink sampler restoration: gameobjmanager.cpp changed ($rv_gameobjmanager_preserved_sha)" >&2
	exit 1
fi
python3 "$rv_root/tools/restore_postthink_sampler.py" "$rv_stage/combat/gameobjmanager.cpp"
echo "Restored sampled PostThink timing in staged GameObjManager::Post_Think"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-detailed-timing-opt-in.patch"
echo "Applied: port/patches/combat-a36-detailed-timing-opt-in.patch"
test "$(sha256sum "$rv_stage/ww3d2/assetmgr.cpp" | cut -d' ' -f1)" = \
	"67a92432c2a58e5206b2e421097c79febd6dfdbf07db93d34ca5dcd8df4a26a6"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-unresolved-prototype-reload-cache.patch"
echo "Applied: port/patches/ww3d2-a35-unresolved-prototype-reload-cache.patch"
test "$(sha256sum "$rv_stage/ww3d2/agg_def.cpp" | cut -d' ' -f1)" = \
	"627e337408e733890a219a86363a412dfd7dc705efb425cc23b6d7ee7d4fecf9"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-aggregate-duplicate-load.patch"
echo "Applied: port/patches/ww3d2-a35-aggregate-duplicate-load.patch"
test "$(sha256sum "$rv_stage/wwsaveload/twiddler.h" | cut -d' ' -f1)" = \
	"5e2ae5e16dcc11bc1ee6bd74a09454c20b4ab1024a7b123298fb4b5d87220af7"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a35-twiddler-preparation-access.patch"
echo "Applied: port/patches/wwsaveload-a35-twiddler-preparation-access.patch"
test "$(sha256sum "$rv_stage/combat/physicalgameobj.h" | cut -d' ' -f1)" = \
	"b7bc5f686cdda28fb7a59243a630ed79f7a3d07b22885d0e3fb02acd4de56cd9"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-killed-explosion-query.patch"
echo "Applied: port/patches/combat-a35-killed-explosion-query.patch"
test "$(sha256sum "$rv_stage/combat/scriptcommands.cpp" | cut -d' ' -f1)" = \
	"8f11e19303092b71f9af7b773c08b01d4788bb8137bf8dcf8918ab4f083029ca"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-host-script-file-handles.patch"
echo "Applied: port/patches/combat-a35-host-script-file-handles.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-skirmish-unused-hud-include.patch"
echo "Applied: port/patches/commando-a35-skirmish-unused-hud-include.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-server-config-root.patch"
echo "Applied: port/patches/commando-a35-server-config-root.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-player-heading-optional-wol.patch"
echo "Applied: port/patches/commando-a35-player-heading-optional-wol.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwnet" -p1 < "$rv_root/port/patches/wwnet-a35-fixed-packet-words.patch"
echo "Applied: port/patches/wwnet-a35-fixed-packet-words.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwnet" -p1 < "$rv_root/port/patches/wwnet-a35-receive-bounds.patch"
echo "Applied: port/patches/wwnet-a35-receive-bounds.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-optional-network-modes.patch"
echo "Applied: port/patches/commando-a35-optional-network-modes.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-client-options-handoff.patch"
echo "Applied: port/patches/commando-a35-client-options-handoff.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-direct-ip-session.patch"
echo "Applied: port/patches/commando-a35-direct-ip-session.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwnet" -p1 < "$rv_root/port/patches/wwnet-a35-timeout-host-lifetime.patch"
echo "Applied: port/patches/wwnet-a35-timeout-host-lifetime.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-client-world-lifetime.patch"
echo "Applied: port/patches/commando-a35-client-world-lifetime.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-conversation-guard-release.patch"
echo "Applied: port/patches/combat-a35-conversation-guard-release.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwnet" -p1 < "$rv_root/port/patches/wwnet-a35-vita-libc-receive.patch"
echo "Applied: port/patches/wwnet-a35-vita-libc-receive.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-client-protocol-failure.patch"
echo "Applied: port/patches/commando-a35-client-protocol-failure.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a35-md5-word-width.patch"
echo "Applied: port/patches/wwlib-a35-md5-word-width.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-client-identity.patch"
echo "Applied: port/patches/commando-a35-client-identity.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-client-admission-message.patch"
echo "Applied: port/patches/commando-a35-client-admission-message.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-multiplayer-utf16-format.patch"
echo "Applied: port/patches/commando-a35-multiplayer-utf16-format.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-multihud-static-owner.patch"
echo "Applied: port/patches/commando-a35-multihud-static-owner.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a35-crc-word-width.patch"
echo "Applied: port/patches/wwlib-a35-crc-word-width.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-network-compatibility-key.patch"
echo "Applied: port/patches/commando-a35-network-compatibility-key.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwnet" -p1 < "$rv_root/port/patches/wwnet-a35-client-preflight-abort.patch"
echo "Applied: port/patches/wwnet-a35-client-preflight-abort.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwnet" -p1 < "$rv_root/port/patches/wwnet-a35-tt-server-info.patch"
echo "Applied: port/patches/wwnet-a35-tt-server-info.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-network-preset-validation.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-network-object-failure.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-network-announcements.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-cinematic-control-lifetime.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-harvester-observer-lifetime.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-purchase-runtime.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-purchase-ui-provider.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a35-purchase-bounds.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwui-a35-chat-utf16-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwnet" -p1 < "$rv_root/port/patches/wwnet-a35-tt-resource-queue.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a35-tt-resource-world.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-direct-client-round-validity.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-tt-client-greeting.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwnet" -p1 < "$rv_root/port/patches/wwnet-a35-tt-client-profile.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-tt-options-layout.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a35-tt-camera-shake.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwbitpack" -p1 < "$rv_root/port/patches/wwbitpack-a35-bounded-reads.patch"
cp -- "$rv_stage/wwbitpack/BitPacker.h" "$rv_stage/wwbitpack/bitpacker.h"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-network-weapon-validation.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-packet-decode-failure.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-tt-physical-rare.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-tt-physical-creation.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-tt-weapon-list.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-tt-soldier-state.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-tt-shared-frequent.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwbitpack" -p1 < "$rv_root/port/patches/wwbitpack-a35-tt-defense-precision.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-tt-occasional-state.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-datasafe-long-conversion.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a35-tt-soldier-network-state.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-tt-soldier-frequent.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-tt-vehicle-state.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a35-network-history-lifetime.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a35-tt-mix-index-order.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-tt-soldier-occasional-selection.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-tt-purchase-catalog.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-tt-purchase-catalog.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwnet" -p1 < "$rv_root/port/patches/wwnet-a35-tt-purchase-catalog.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwnet" -p1 < "$rv_root/port/patches/wwnet-a35-tt-receive-service.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwnet" -p1 < "$rv_root/port/patches/wwnet-a35-tt-packed-delivery.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-tt-c4-state.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-original-owner-cpp.patch"
rv_cinematic_budget_sha=$(sha256sum "$rv_stage/scripts/Test_Cinematic.cpp" | cut -d' ' -f1)
if [[ "$rv_cinematic_budget_sha" != "6ea137fedd3a31409a5615a924ccf3776efec5a5727b88a68979ee359a76b10d" ]]; then
	echo "Refusing unanchored cinematic time-budget patch: Test_Cinematic.cpp changed ($rv_cinematic_budget_sha)" >&2
	exit 1
fi
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-cinematic-time-budget-only.patch"
test "$(sha256sum "$rv_stage/scripts/Test_Cinematic.cpp" | cut -d' ' -f1)" = \
	"f422957863652a66c89b13c23c1458992615ae441ed6f23d9b99a80645463174"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-cinematic-camera-save.patch"
test "$(sha256sum "$rv_stage/ww3d2/sortingrenderer.cpp" | cut -d' ' -f1)" = \
	"b4687cdd516789a73ae2b99d7c80486c476a6a6613fd2cffbd275fe60363a609"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d-a35-original-sorting-port.patch"
test "$(sha256sum "$rv_stage/ww3d2/ww3d.cpp" | cut -d' ' -f1)" = \
	"8057238f6948b90f3790e30e3c263ad1b48ca62f5f5e1415c411fd0345973575"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d-a35-original-sorting-lifecycle.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-script-lookup-telemetry.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a35-thread-completion-acquire.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d-a35-texture-worker-cancellation.patch"
test "$(sha256sum "$rv_stage/wwaudio/sound3dhandle.cpp" | cut -d' ' -f1)" = \
	"11b6c2b0edc90c897083bd8241b08264dd9b8cbf9375171b53af2ce79720df97"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a35-bounded-3d-sample.patch"
test "$(sha256sum "$rv_stage/combat/activeconversation.cpp" | cut -d' ' -f1)" = \
	"2d6b71e85dff3fb3b49be20e4749915143e2dabe74f3f9291f2008e0fc872704"
test "$(sha256sum "$rv_stage/combat/activeconversation.h" | cut -d' ' -f1)" = \
	"c8d0c60aa32eaa222d6a584dae8ddc6a5a99102401ea81c1c4e8fdf007788938"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-conversation-transition-telemetry.patch"
test "$(sha256sum "$rv_stage/scripts/scripts.cpp" | cut -d' ' -f1)" = \
	"ac9ffd308e636f6d715bedf20c34daccc113d0982eed31beda5dfc6cb496eca7"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-vector-parameter-initialization.patch"
test "$(sha256sum "$rv_stage/combat/scriptablegameobj.cpp" | cut -d' ' -f1)" = \
	"9503f9408bcc5941a624b13e0523e432ba3a4b04efb7b1c79ef31f5b170c0388"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-observer-timer-miss-telemetry.patch"
test "$(sha256sum "$rv_stage/combat/action.cpp" | cut -d' ' -f1)" = \
	"9e630666e9b1c2a2e6a960225d9e18c6c784794cb03d2d602e3781479563295e"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-action-observer-miss-telemetry.patch"
test "$(sha256sum "$rv_stage/combat/savegame.cpp" | cut -d' ' -f1)" = \
	"8589a02e13ce7de0c505f0d4d0250c82233160b92524e54e59849f8be0726564"
test "$(sha256sum "$rv_stage/combat/savegame.h" | cut -d' ' -f1)" = \
	"a380d7e66a3f000c03a7bb2db2019cbaa659f25ee868efb84d02d3cf37f23e07"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-required-level-load-failure.patch"
test "$(sha256sum "$rv_stage/scripts/Test_Cinematic.cpp" | cut -d' ' -f1)" = \
	"32e962cf48da38f2c37afb05129fea3a9608e84ddd27bf037c7f2ad7d576b008"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-cinematic-filename-diagnostics.patch"
# Compare final patched contents, never an intermediate source revision.
test "$(sha256sum "$rv_stage/combat/scriptcommands.cpp" | cut -d' ' -f1)" = \
	"6cfd546a6b22eea05940a5e084301722a2ac877f25b13fb2943d44feae0f96fc"
test "$(sha256sum "$rv_stage/combat/smartgameobj.cpp" | cut -d' ' -f1)" = \
	"56b807fe528a576e72274f78660f5eade8c6260611a4b71772197daa87f38dbd"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-logical-stimulus-telemetry.patch"
test "$(sha256sum "$rv_stage/scripts/Test_Cinematic.cpp" | cut -d' ' -f1)" = \
	"4196cdbae396e06dd4a5e1d5946509be01191f75735274763c223aea50c64d97"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-cinematic-primary-id-buffer.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-script-load-capacity.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-cinematic-command-load-bounds.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-host-m03-pointer-exchange.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-m09-camera-bounds.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-apache-controller-bounds.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m08-mobile-vehicle-attack-slot.patch"
# M08 objective gates 802/803/804/806: register the conversation monitor before
# Start_Conversation (the M10 key-preemption pattern; no M08 conversation is
# key, so defensive) and send each objective once.  After the mobile-vehicle
# slot patch, the last earlier mission08.cpp patch.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m08-objective-conversation-monitor-first.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-rmv-engineer-dead-pointer-roundtrip.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m13-finale-delivery-trace.patch"
test "$(sha256sum "$rv_stage/scripts/Test_DLS.cpp" | cut -d' ' -f1)" = \
	"357ac12b67ff3060f20cd0854e2fb60e9926e9fcf86b5f07530d68978263caab"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a37-mx0-area4-controller-id-init.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m13-area4-star-area-monotonic.patch"
test "$(sha256sum "$rv_stage/scripts/Test_RAD.cpp" | cut -d' ' -f1)" = \
	"5699f1fc5df5441cc33b9ccc50b09d9017068bff776b2a99e98912bf4c87753a"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m13-firehole-engineer-register.patch"
test "$(sha256sum "$rv_stage/ww3d2/dazzle.cpp" | cut -d' ' -f1)" = \
	"2bbcba91d75327b7fa35b4c1f50718ab05d3b252a687a78d0b3c62a90dfefd58"
test "$(sha256sum "$rv_stage/ww3d2/ww3d.cpp" | cut -d' ' -f1)" = \
	"e213b455754c3580ab82412c682044e2bfb9c210c6f8f1143ecc3eac8e3a95c3"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d-a35-original-dazzle-lifecycle.patch"
test "$(sha256sum "$rv_stage/ww3d2/ww3d.cpp" | cut -d' ' -f1)" = \
	"3ce7b24a1e3075414c22b9b2a6ae7d8ef8de23c35534ba366f3e81bccbe09322"
test "$(sha256sum "$rv_stage/ww3d2/decalmsh.cpp" | cut -d' ' -f1)" = \
	"a235a5a53c279f59d92099b1efb7ccaa039ba83cec176b9162ede5c7e1d64d4b"
test "$(sha256sum "$rv_stage/ww3d2/mesh.cpp" | cut -d' ' -f1)" = \
	"628232c017e9ffe25ec68d4732e133b31f13094c2653322c95a5e06319d137ca"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d-a35-original-decal-submission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a37-prim-anim-sphere-gcc15.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a37-prim-anim-set-time-return.patch"
test "$(sha256sum "$rv_stage/ww3d2/dx8renderer.cpp" | cut -d' ' -f1)" = \
	"7fb5704ac01edc93f00129b17b25335b6bf9b4a3e05d8d9ed3a26ac66195ae57"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-dx8renderer-gcc-syntax.patch"
test "$(sha256sum "$rv_stage/ww3d2/ww3d.cpp" | cut -d' ' -f1)" = \
	"9a21216f71e413e0a8d364cc65b22075cad98c7e8a46b5ce4ed6be4cbeb86e1b"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d-a35-original-statistics-lifecycle.patch"
test "$(sha256sum "$rv_stage/commando/dialogtests.cpp" | cut -d' ' -f1)" = \
	"6addde867fc812575af68d3afd5ecf2bc407abad3fcd20a0880f963d453d5acc"
test "$(sha256sum "$rv_stage/commando/dialogtests.h" | cut -d' ' -f1)" = \
	"55cd200d7bda5d0adc422df3cd2db9d44baca690464fa4c2da386aa2279bce67"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-options-staging-closure.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-trim-overlap.patch"
test "$(sha256sum "$rv_stage/ww3d2/ww3d.cpp" | cut -d' ' -f1)" = \
	"01c3bb2704d463da88f3358f25edfa08ef74e9d4b3b76e8fea82edfa1ba801f1"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d-a35-pointgroup-lifecycle.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-suspend-viewer-lifecycle.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a35-cinematic-original-dispatch.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m09-keycard-mobius-refetch.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m10-gate-check-save-flags.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m10-stealth-attack-loc-bounds.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m10-objective-conversation-resend.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m06-conversation-preempt-rearm.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m10-ne-gate-briefing-monitor-first.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m10-attack-target-save-ids.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m10-paradrop-param-buffer.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m10-primary-add-before-accomplish.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m05-dead6-help-failed-text-save.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m05-apc-deploy-param-buffer.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m09-objective-controller-objective-save.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m02-objective-controller-speech-save.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m02-respawn-area-bounds.patch"
# M02 follow-up: latch the midtro zone 400193 once, drop Mendoza's extra
# never-started taunt conversation that piled up in the active list every 7 s,
# and save the Obelisk/Power Plant one-time repair-announcement latches.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m02-followup-midtro-mendoza-repair-latch.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-mx0-save-variable-ids.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m03-save-variable-ids.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m03-paradrop-param-buffer.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m03-keycard-objective-late-add.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m03-mainframe-objective-late-add.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m03-shore-sam-objective-late-add.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m03-village-sam-objective-late-add.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m03-village-sam-report-fallback.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m03-gunboat-any-killer-outcome.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m03-comm-center-located-at-terminal.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m03-escape-objective-at-exit.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m04-save-variable-ids.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m04-torpedo-objective-race.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m04-missile-briefing-drop.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m04-conversation-gate-preempt.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m05-save-variable-ids.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m05-resistance-poke-index-hang.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m05-fire-loc-save.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m05-deadeye-poke-rearm.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m05-gunner-poke-rearm.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m05-townsquare-count-robust.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m05-blackhand-redrop-on-loss.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m05-escapee-babushka-poke-rearm.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m11-save-variable-ids.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m11-conversation-id-init.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m11-end-conversation-replay.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m11-sydney-route-monotonic.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m11-cryo-spawn-recursion-bound.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m11-objective-conversation-preemption.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m11-rally-leg-retry.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m11-rally-zone-recheck.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m07-evac-param-id-buffer.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m07-vehicle-drop-zone-bounds.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m07-hotwire-sam-conversation-fallback.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m07-hotwire-path-failure-fallback.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m07-followup-climb-briefing-evac-paradrop.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-save-phase-diagnostics.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-static-mesh-cache-lifetime.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwmath" -p1 < "$rv_root/port/patches/wwmath-a36-fabs-vabs.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwmath" -p1 < "$rv_root/port/patches/wwmath-a36-arm-int-floor-helpers.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwmath" -p1 < "$rv_root/port/patches/wwmath-a36-quat-matrix-single-precision.patch"
# Bone interpolation skips range checks that cannot fail; same bits.
test "$(sha256sum "$rv_stage/wwmath/quat.cpp" | cut -d' ' -f1)" = \
	"ddcf626da2431b05000c9a3cbe15dedc4d23515eec31c24e51405b37f543c6e9"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwmath-a39-slerp-short-path.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-sorting-depth-sort-and-runs.patch"
test "$(sha256sum "$rv_stage/ww3d2/sortingrenderer.cpp" | cut -d' ' -f1)" = \
	"5a2678b852261deb2452ce1a0512d656b5a2e6383bb87a1b14427c65d20f34da"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-rigid-face-order.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-raw-anim-sampler-inline.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-powerup-text-once.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a36-write-failure-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-save-write-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-save-metadata-open-failure.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-beacon-armed-sound-postload.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-beacon-save-state.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-quicksave-write-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-original-radio-route.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-radio-input-owner.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-chat-input-owner.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a36-native-text-submit.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-autosave-owner.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-core-restart-owner.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-pending-exit-owner.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-required-reload-failure.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-original-win-screen.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-score-forced-teardown.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-original-death-flow.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-original-replay-flow.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-load-failure-unwind.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-manual-save-write-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-save-state-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-campaign-state-validation.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-load-menu-save-validation.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-original-credits-route.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-original-movies-route.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-movie-audio-teardown.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-movie-skip-edge-lifetime.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-audio-service-yield.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-vita-control-profile-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-level-cinematic-camera-release.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-input-config-user-root.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-input-config-lifecycle.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-input-config-record-bounds.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-original-controls-route.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-reload-loading-presentation.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-original-overlay-owner.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-player-list-input-owner.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-multihud-optional-network-mode.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-cnc-reference-exit-owner.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-multiplayer-info-dialogs.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-multiplayer-info-input-owner.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-lan-channel-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-lan-service-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-lan-list-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-lan-host-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-lan-nic-boundary.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-lan-network-callbacks.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-lan-frontend-route.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-lan-launch-classification.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-native-material-pass-queue.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a36-required-player-save-subsystems.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-required-save-state.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-required-player-save-subsystems.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-campaign-level-start-origin.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-required-network-player-state.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-required-playerdata-state.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-required-player-record.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-required-world-save-subsystems.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a36-required-dynamic-save-subsystem.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a36-required-dynamic-save-subsystem.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-required-inner-save-state.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a36-required-inner-dynamic-state.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-required-manager-save-state.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a36-required-inner-dynamic-state.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a36-rejected-load-postload-discard.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-rejected-load-postload-order.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-required-map-values.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-player-save-envelope-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-campaign-save-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a36-chunk-structural-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a36-chunk-error-propagation.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-chunk-error-propagation.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a36-dynamic-scene-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-gameobj-save-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-encyclopedia-size-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-conversation-object-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a36-physics-path-load-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-script-manager-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a36-logical-write-abort.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-logical-save-abort.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-save-envelope-preflight.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-radar-load-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-objective-load-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-objective-field-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-objective-semantic-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-spawner-load-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-spawner-field-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-spawn-creation-failure.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-gameobj-observer-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-weapon-view-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-armed-def-weapon-id.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-bullet-load-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-persistent-observer-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-hud-load-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-hud-text-build-once.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-screen-fade-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-background-dynamic-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-weather-dynamic-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-cover-load-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-combat-manager-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-active-conversation-monitor-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a36-unresolved-remap-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-script-timer-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-gameobj-reference-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a36-persist-factory-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-scriptable-object-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-playerdata-field-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-player-field-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a36-chunk-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a36-persist-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-custom-persist-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-child-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-child-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a36-child-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-script-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-boss-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-god-save-state-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a36-chunk-load-status-report.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a36-chunk-string-termination.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-script-load-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-core-shutdown-idempotence.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-campaign-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-gameplay-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-gameobj-hierarchy-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-special-gameobj-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-building-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-mission-combat-save-status.patch"
test "$(sha256sum "$rv_stage/combat/soldierobserver.cpp" | cut -d' ' -f1)" = \
	149f60c05d26a2f62e01043696d01d827b6e893afcce0ec0f40deb76448eff5f
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-innate-live-target.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a36-interactive-world-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a36-physical-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a36-moving-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a36-scene-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a36-load-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-mission-manager-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a36-world-state-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-damage-owner-save-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-action-weapon-load-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-gameobj-load-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-building-load-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-special-object-load-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-boss-load-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a36-base-load-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a36-derived-load-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a36-definition-load-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-definition-load-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-corrupt-ddb-rejects-level-data.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a36-definition-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-definition-hierarchy-load-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-definition-child-load-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-defense-definition-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a36-definition-catalog-transaction.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a36-definition-rejection-hook.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-eva-settings-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-global-definition-rollback.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-purchase-definition-transaction.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-campaign-catalog-reinit.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-asset-load-status.patch"
test "$(sha256sum "$rv_stage/ww3d2/assetmgr.cpp" | cut -d' ' -f1)" = \
	"ec194e5b225961ac5cc9220ed5e4eed0f1ab8caf7e4a185bf85301d3e35860ff"
test "$(sha256sum "$rv_stage/ww3d2/assetmgr.h" | cut -d' ' -f1)" = \
	"1eb29c09c3de730c32f911daeeda23d0217b6ac7fed9f1a0b0ae39bf0fe346a1"
test "$(sha256sum "$rv_stage/ww3d2/hlod.cpp" | cut -d' ' -f1)" = \
	"7111f65623d13b37fc319065019bcb64f33bd08e38aa36a729dc248e5f3c6747"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-hlod-sibling-load.patch"
echo "Applied: port/patches/ww3d2-a35-hlod-sibling-load.patch"
test "$(sha256sum "$rv_stage/ww3d2/hlod.cpp" | cut -d' ' -f1)" = \
	"726975c40516c787a00e00d2ea58f0546e515c02628ecfe7681d960e83547111"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-panel-order.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-dazzle-load-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-fixed-prototype-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-primitive-animation-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-dds-short-file.patch"
# particle-cost-v1 (RVPE1): exact decimation-aware particle visual state, the
# clone lowest-LOD visual-state switch and bounded telemetry. Applies to the
# final part_buf.cpp (after ww3d2-a35-particle-size-keyframe-guard).
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-tut1-particle-cost.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-lan-browser-factory.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-campaign-state-source-binding.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-asset-dependency-admission.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-asset-dependency-close-status.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-load-inventory-commit.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-campaign-backdrop-selection.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwlib-a36-registry-checked-string-write.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a36-save-campaign-source-binding.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a36-direct-ip-frontend-dialog.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-lan-team-selection.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-lan-server-presets.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-multiplayer-pause-route.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-lan-connect-refusal.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a36-multiplayer-frontend-gcc15.patch"
# The LAN frontend patches above modify these mixed-case headers after the
# lowercase alias pass, so refresh the aliases that quoted lowercase includes
# select; otherwise they would see the unpatched (WWOnline/WinBase) text.
for rv_h in DlgMPConnect DlgMPConnectionRefused DlgMPTeamSelect DlgPasswordPrompt; do
	cp -- "$rv_stage/commando/$rv_h.h" \
		"$rv_stage/commando/$(printf '%s' "$rv_h" | tr '[:upper:]' '[:lower:]').h"
done
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-credits-short-read.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-raveshaw-arc-effect-null-guards.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a47-ccamera-cinematic-sniper-handoff.patch"
# WWASSERT is compiled out of release builds, so the boss waypath lookups on
# the mission-completion paths (Mendoza death camera, Raveshaw death facing and
# catwalk pursuit) would dereference NULL if retail data ever lacked the
# waypath. Apply after the boss Save/Load status patches that share these files.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-boss-waypath-release-guard.patch"
# M06 Mendoza fight: Sydney's bolt (5 m) and Mendoza's chase (2 m) end-position
# waits gate the only death path; give each a bounded sim-time fallback on
# Vita. Applied after the waypath guard, the last mendozabossgameobj.cpp patch.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a38-mendoza-end-position-timeout.patch"
# M08 Raveshaw boss fight: the lightning-rod strike roll is a modulo by zero
# when the player stands within 1 m of TIBERIUM_POS, and the "Raveshaw Boss
# Fodder" create was only WWASSERTed.  Both run in release builds on the path
# to the boss class's Mission_Complete (true).  Apply after the waypath guard.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-raveshaw-star-dist-modulo-guard.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-raveshaw-stealth-soldier-create-guard.patch"
# M08 Raveshaw soft-lock: JUMP_STATE_JUMPING only ends on a descending think
# within 2 m of the ground.  A frame longer than the 1/15 s physics substep can
# land and settle him (velocity.Z == 0) between thinks, freezing JumpState and
# with it the catwalk retreat that the death sequence requires.  Applied after
# the stealth-soldier guard, the last earlier raveshawbossgameobj.cpp patch.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a38-raveshaw-jump-grounded-landing.patch"
# M08 Raveshaw: ThrownObject is a raw pointer with no liveness check.  Track it
# with a GameObjReference and drop it when the object is destroyed elsewhere
# (walk-to falls back to CHASE_STAR).  Touches raveshawbossgameobj.h too.
# Applied after the grounded-landing patch.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a38-raveshaw-thrown-object-liveness.patch"
# VehicleGameObj::Think calls Apply_Control unconditionally, so the original
# control-disabled branch dereferenced a NULL weapon for weaponless vehicles.
# Applied after every other smartgameobj.cpp patch so no anchor moves.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-smart-control-disabled-weapon-guard.patch"
# M01 intro hang locator: bounded begin/end records for X1* cinematic
# commands. Anchored to the final Test_Cinematic.cpp so no earlier anchor moves.
test "$(sha256sum "$rv_stage/scripts/Test_Cinematic.cpp" | cut -d' ' -f1)" = \
	"196adffdf51980d92b3029d5ecd8f3d1a68f45214af3dd42df9ad72aaa96dfc8"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m01-intro-command-breadcrumbs.patch"
# ScriptCommands NULL/model/animation guards: mission scripts pass unchecked
# Find_Object / Get_A_Star / Create_Object results into commands that would
# data-abort on ARM.  Anchored to the final scriptcommands.cpp produced by all
# earlier patches so no earlier anchor moves.
test "$(sha256sum "$rv_stage/combat/scriptcommands.cpp" | cut -d' ' -f1)" = \
	"1466877658628e8020c65c4bb222fee7d399c68c57ec82f40fccedb3a7e8a69f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-scriptcommands-null-guards.patch"
test "$(sha256sum "$rv_stage/combat/scriptcommands.cpp" | cut -d' ' -f1)" = \
	"c6c127c54ac6689703f62612206935da98bd870866148587e2e818a032f61985"
# M09 full audit: bound the evac gunner id buffer (dynamic ids are ten digits).
# The scripted-lift last-frame guard lives in combat-a36-scriptcommands-null-guards.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m09-evac-gunner-param-buffer.patch"
# M01 save/load: the artillery controller's locs[] and the pen civilians'
# wanderSpot[] are unregistered constant tables that Created() fills; a loaded
# script never re-runs Created(), so rebuild them before indexing. Then start
# the mission controller's late-assigned conversation/sound/object IDs at 0.
# Anchored to the final Mission01.cpp so no earlier anchor moves.
test "$(sha256sum "$rv_stage/scripts/Mission01.cpp" | cut -d' ' -f1)" = \
	"3e873be055b6ccb438755563571a9315745fb59784e2a7cf2a9722781790dba1"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m01-load-position-tables.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a36-m01-controller-id-init.patch"
# M01 soft-lock hunt: the one-shot PCT poke unlocks the pen only through five
# chained SOUND_ENDED events, which a save/load (dynamic sounds are not saved)
# or a sound that never ends can break; a 30 s watchdog finishes the chain once.
# The non-key "Remove_Unlock_Gate_Objective" conversation is stopped before its
# monitor exists while a key conversation plays, so the "Open the gate"
# objective gets a 30 s fallback. Both are no-ops on the normal path.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m01-pct-unlock-watchdog.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m01-open-gate-objective-fallback.patch"
# M01 follow-up: save the turret-beach engineer's last_health and the medium
# tank reminder's conversation ID (both read after a load), and give the non-key
# "Add_Turrets_Objective" conversation the same 30 s fallback, latched once.
# Anchored to the final Mission01.cpp so no earlier anchor moves.
test "$(sha256sum "$rv_stage/scripts/Mission01.cpp" | cut -d' ' -f1)" = \
	"c05156b10f2437d81df908bf70659d96666a740e9d926850a01ef906a558fff5"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m01-followup-save-and-turrets-fallback.patch"
# Script-supplied overlay opacity was the only unclamped overlay target; clamp
# it like the color setters (retail scripts only use 0 and 1).
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a37-screen-overlay-opacity-clamp.patch"
# Escort robustness: the original AI elevator ENTERING state has no timeout
# (EXITING and doors use 5 s). After 5 s of sim time a rider standing inside
# the inside zone is treated as arrived and requests the lift. Vita-guarded,
# bounded breadcrumb. Anchored to the final pathaction.{h,cpp}.
test "$(sha256sum "$rv_stage/combat/pathaction.cpp" | cut -d' ' -f1)" = \
	"f114e3922cff9102c217a0258b996f5a83a9f7c6c334b5e7af612537b7eaab80"
test "$(sha256sum "$rv_stage/combat/pathaction.h" | cut -d' ' -f1)" = \
	"41e30f7a78e5b0d206a638d62aef0c7b795737589f9d6f27867ad8b79431cb9d"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a37-pathaction-elevator-entry-timeout.patch"
test "$(sha256sum "$rv_stage/combat/pathaction.cpp" | cut -d' ' -f1)" = \
	"aef6e04af1d4ef8099a84e75ac72642f3eb0e1e68856dddcf7548efa3ac1c99f"
test "$(sha256sum "$rv_stage/combat/pathaction.h" | cut -d' ' -f1)" = \
	"3b994bd202bec41945900168ceff9f588eaf699bed808a5b43d2874aef09d044"
# Script zones sample star positions once per Think; at Vita frame rates a
# star (or star vehicle) can cross a zone thinner than one frame's move without
# a sample inside.  Fire Entered for a straight crossing between consecutive
# Thinks only when the move exceeds the zone's thinnest side (unchanged at high
# frame rates).  See reports/campaign/SCRIPT_ZONE_TUNNELLING.md.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a37-scriptzone-swept-entry.patch"
test "$(sha256sum "$rv_stage/combat/scriptzone.cpp" | cut -d' ' -f1)" = \
	"e5124eaa729ea17443f236da408fd6e094d5968a616e430a06061992d703940e"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a47-pilot-zone-entry.patch"
# M09 soft-lock hunt: re-measure Mobius in the keycard-door wait loop, and
# resume the D07/P01 escort hand-off when an intro conversation ends
# INTERRUPTED. Anchored to the final Mission09.cpp so no earlier anchor moves.
test "$(sha256sum "$rv_stage/scripts/Mission09.cpp" | cut -d' ' -f1)" = \
	"3674367e03284d91c79a6fb49ebae3a567c68308fed10c673e81f567c83af36a"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m09-keycard-zone-distance-recheck.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-m09-intro-conversation-resume.patch"
# M09 escort follow-ups: recover a Mobius stranded at the origin of a one-way
# lift, restart the catch-up loop on NO_FOLLOW OFF, and repeat the midtro 8888
# reposition when the cinematic never sends it. See M09_READINESS.md.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a39-m09-one-way-lift-mobius-recovery.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a39-m09-catchup-timer-restart.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a39-m09-midtro-reposition-fallback.patch"
# Objective/HUD lifecycle: the HUD pog index could outlive the pending HUD
# objectives (completed last pog, restart) and index a stale list slot, and a
# save wrote the encyclopedia bit arrays without flushing BooleanVectorClass's
# one-bit write-back cache.  Both apply to the final hud.cpp/encyclopediamgr.cpp.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a37-hud-objective-index-bounds.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a45-hud-objective-stack.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a37-encyclopedia-save-bit-cache-flush.patch"
# The radar takes its 2D coordinate range from the resolution the HUD is built
# with, not from the loading screen a restart initializes it under.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a37-radar-hud-coordinate-range.patch"
# Objective completion before activation: remember an accomplished/failed status
# set on a not-yet-added objective ID and replay it when the ID is added as
# pending (bounded, cleared by Reset, saved as an optional micro-chunk).  See
# reports/campaign/OBJECTIVE_EARLY_STATUS.md.  Applies to the final objectives.cpp.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a38-objective-early-status.patch"
# Selecting the retail default input profile from any route (Save/Load page,
# deleting the current custom profile) reloads the keyboard/mouse
# DEFAULT_INPUT.CFG; reapply the Vita controller bindings on every such load.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a37-default-input-profile-vita-mapping.patch"
# gamedata.h reaches 63 Commando/runtime TUs; its MSVC <WWLib\Notify.h> and
# <WWLib\Signaler.h> spellings resolve through literal-backslash shim headers
# that only include "notify.h"/"signaler.h", and ccache cannot stat those
# depfile paths, so every includer compiled uncached. Same headers, direct name.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-tut1-gamedata-include-spelling.patch"
# FaceLocation actions store an absolute TimeManager::Get_Seconds() end stamp
# (a per-process clock) in saves; bound a restored stamp to the authored
# duration so a load in a fresh session cannot hold the action for the old
# session's uptime. Anchored to the final action.cpp so no earlier anchor moves.
test "$(sha256sum "$rv_stage/combat/action.cpp" | cut -d' ' -f1)" = \
	"f90761922d80e0795ed3d99f9ce7545561f144d3dbfc52c735c1d1eb4f46edbb"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a37-face-action-stale-end-time-clamp.patch"
# Session-chain memory: PointerRemapClass::Reset used Delete_All, which
# reallocates the old capacity, so the largest .lsd load's remap tables stayed
# allocated for the rest of the process. AssetStatusClass name tables are read
# only by the WWDEBUG report, so release builds skip collecting them. Both are
# anchored to the final staged files so no earlier anchor moves.
test "$(sha256sum "$rv_stage/wwsaveload/pointerremap.cpp" | cut -d' ' -f1)" = \
	"8ea7f3ad73b7949942956dcf2599307ab7934128a705752912720e83d38ef335"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a37-pointer-remap-release-capacity.patch"
test "$(sha256sum "$rv_stage/ww3d2/assetstatus.cpp" | cut -d' ' -f1)" = \
	"a9ce9600b8f24589eb029554951d40cb8f08d4f5c762ca11d4b7323ce1e535d1"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a37-asset-status-release-elision.patch"
# Model-less objects: retail cinematics Create_Object 13 models that exist in
# no archive.  A failed Set_Model_By_Name keeps the current model (the builtin
# "null" for Generic_Cinematic) instead of leaving Model NULL for the
# DecorationPhysClass transform/bounds/collision and animation paths, and
# PhysicalGameObj::Set_Animation{,_Frame} skip a model-less object.  Anchored
# to the final phys.cpp/physicalgameobj.cpp so no earlier anchor moves.
test "$(sha256sum "$rv_stage/wwphys/phys.cpp" | cut -d' ' -f1)" = \
	"3c7b92743af398ceeff3b2a672d98f9edb2ed277d38e3d6e407131b136a0d6f2"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a38-missing-model-keeps-current.patch"
test "$(sha256sum "$rv_stage/wwphys/phys.cpp" | cut -d' ' -f1)" = \
	"5c83199af37bce1b0fc3e37d5d54326842a739cc6fab2e4981bdc44527ae4aa4"
test "$(sha256sum "$rv_stage/combat/physicalgameobj.cpp" | cut -d' ' -f1)" = \
	"6fbbc0883b9afd30dd809e989dfce6ca4b9c529cbd39acfb1cb8f95a3725b3dd"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a38-modelless-animation-guard.patch"
test "$(sha256sum "$rv_stage/combat/physicalgameobj.cpp" | cut -d' ' -f1)" = \
	"ef50f3295e1fb74fe71f9a46f3502cfcdab4d611813314cfd40ad366d43fc5ad"
# Vita suspend/resume: cap the first real frame step after an observed power
# resume at the original 200 ms simulated limit (port hook in
# a31_vita_runtime.cpp).  No earlier patch touches timemgr.cpp.
test "$(sha256sum "$rv_stage/combat/timemgr.cpp" | cut -d' ' -f1)" = \
	"16db8b1e46f04ad76863e8a14bd0d3fde31046e7d90e0c87ddaa7db787cdfbc8"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a38-timemgr-resume-real-step-cap.patch"
# The slow cinematic command record read the control-line text after
# dispatch; a re-entrant primary kill frees that line first.  Copy it before
# dispatch.  Anchored to the final Test_Cinematic.cpp so no earlier anchor moves.
test "$(sha256sum "$rv_stage/scripts/Test_Cinematic.cpp" | cut -d' ' -f1)" = \
	"b7a05ce28d3b0e812b593075ef079f3c3c220e6d4b853e2f7c5516d0ddf39214"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a38-cinematic-slow-command-text-copy.patch"
# A rejected load remaps pointers but discards post-load linking. Give each
# registered object an On_Post_Load_Discarded hook so referencers, NULL script
# observers and rider->carrier links that only On_Post_Load would link are
# dropped before the partial state is destroyed (OBJECTIVE_STATE_LIFECYCLE F4).
# Applied after every scriptablegameobj.cpp anchor so no anchor moves.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a37-rejected-load-discard-hook.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a37-rejected-load-discard-unlink.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a37-rejected-load-carrier-discard.patch"
# A38 patch interplay QA follow-ups, generated against the final staged files.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a39-m03-speaker9-save-id.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a39-m05-deadeye-rearm-alive-only.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a39-m09-keycard-single-dist-loop.patch"
# The PC autosave table stores mission enums as 32-bit ints. Check each
# complete preimage before changing the 20 private enum declarations and
# their registration path. Earlier one-byte Vita saves still load.
test "$(sha256sum "$rv_stage/scripts/Mission01.cpp" | cut -d' ' -f1)" = \
	"c492bcb4b802f1f24a14fc30af467672c940d69c62351c81274225ce599cf11a"
test "$(sha256sum "$rv_stage/scripts/Mission03.cpp" | cut -d' ' -f1)" = \
	"2674488facb5844ca7182f2c09ff3573ebf312e3e4de76a25485d90bb84d87c1"
test "$(sha256sum "$rv_stage/scripts/Mission04.cpp" | cut -d' ' -f1)" = \
	"2e7bfadc6664b0c48614ba1e68ca51b1153cead0b7b0bef4ab96275ad4659cc0"
test "$(sha256sum "$rv_stage/scripts/Mission11.cpp" | cut -d' ' -f1)" = \
	"3572d6b803b933dc476cfb66d5755d2e0ae5ace3767cb9a2b37e039daa8475bc"
test "$(sha256sum "$rv_stage/scripts/Toolkit_Triggers.cpp" | cut -d' ' -f1)" = \
	"8afbd8dcf80298b796f29fed691b035fca6337b42e24b89982d35f31825582bb"
test "$(sha256sum "$rv_stage/scripts/scripts.cpp" | cut -d' ' -f1)" = \
	"22558a594370767c103e90490d1ec9c9c174e8371c8e4d958af402ee4cf398b0"
test "$(sha256sum "$rv_stage/scripts/scripts.h" | cut -d' ' -f1)" = \
	"21c9bd302689f4ed88941384f3986fbe669547aa50b93c0d7d329280c5024e9b"
test "$(sha256sum "$rv_stage/combat/scriptcommands.cpp" | cut -d' ' -f1)" = \
	"c6c127c54ac6689703f62612206935da98bd870866148587e2e818a032f61985"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a39-autosave-enum-width.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a39-autosave-enum-dispatch.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a39-autosave-enum-reader.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a39-m03-gunboat-orders.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a39-m03-gunboat-navigation.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a39-m03-gunboat-withdrawal.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a39-m03-gunboat-radio.patch"
# Position WWAudio emitters before collection and restore the original
# camera listener on targets that link the live audio engine.
test "$(sha256sum "$rv_stage/wwaudio/SoundScene.cpp" | cut -d' ' -f1)" = \
	"106dc3c1d92d043a24fd16bf0c4d9d94fc67c6a38c3ffd49f931b8bb8d56e277"
test "$(sha256sum "$rv_stage/wwaudio/Sound3D.cpp" | cut -d' ' -f1)" = \
	"afba2c06a887e323ef71155fa37b308eacd7a2608a3acf138420875940059193"
test "$(sha256sum "$rv_stage/wwaudio/SoundPseudo3D.cpp" | cut -d' ' -f1)" = \
	"e9c2084b301286efc35b31199b1900a3b6bce009e546196756ada7dc1d833a19"
test "$(sha256sum "$rv_stage/combat/ccamera.cpp" | cut -d' ' -f1)" = \
	"4030b722d86b681cd77c60c09d23ea84a1f1a3a366e071d4652bef0f09144b65"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a39-moving-listeners.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a39-camera-listener.patch"
# A synchronous script reset replaces the active conversation list.
test "$(sha256sum "$rv_stage/combat/conversationmgr.cpp" | cut -d' ' -f1)" = \
	"37633aaf125dc82fe92ea4adddfc5dc62729a931f88ca7f683c74f6129d4eb33"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a39-conversation-preemption.patch"
# Vehicle animation state loads before physics pointer remapping. Discarded vehicles may have no resolved model.
test "$(sha256sum "$rv_stage/combat/physicalgameobj.cpp" | cut -d' ' -f1)" = \
	"ef50f3295e1fb74fe71f9a46f3502cfcdab4d611813314cfd40ad366d43fc5ad"
test "$(sha256sum "$rv_stage/combat/vehicle.cpp" | cut -d' ' -f1)" = \
	"0f7119b519bf8ac32a4dd2432ff2299f8d818fb4bd3d16dd9cf223a5c80c3625"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a39-vehicle-animation-load-order.patch"
# Read the original four-byte first-person view state in player saves.
test "$(sha256sum "$rv_stage/combat/weaponview.cpp" | cut -d' ' -f1)" = \
	"533aeb7df120e97f9667a74ff6351062bbefa860a637e2907b593e9c3740f437"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a39-player-view-save.patch"
# Keep the WWAudio timer alive if a spatial sample cannot be decoded.
test "$(sha256sum "$rv_stage/wwaudio/sound3dhandle.cpp" | cut -d' ' -f1)" = \
	"84e330adeb814f38bf709e60563e0a1565ac53e9867719ec3bf99f27cb4c9bb0"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a39-spatial-duration.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a36-mixer-file-reads.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwaudio" -p1 < "$rv_root/port/patches/wwaudio-a39-reject-incomplete-reads.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a39-partial-archive-reads.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-effect-release.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-medium-gun.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-effect-prototype-name.patch"
# render-sort-v1 (RVSO1, default off): open the Vita renderer's pass-major
# replay window around the world-space-mesh loop of Render_Objects only.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-tut1-render-sort.patch"
# Peek_Next_Chunk is speculative (upstream never set Error there). The
# structural-admission patch made an implausible peeked header poison the
# whole load, so ConversationMgr's legacy one-byte category probe rejected the
# retail CONV10.CDB and the runtime stopped before the frontend. Anchored to
# the final staged chunkio.cpp so no earlier anchor moves.
test "$(sha256sum "$rv_stage/wwlib/chunkio.cpp" | cut -d' ' -f1)" = \
	"f46db2e3834aa7db01b6dcb7573bf63f0de26e80c3ee41021daf994460a610ae"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a39-peek-next-chunk-speculative.patch"
# ChunkLoadClass on an unopened file: the structural-admission patch calls
# Tell/Size at the top level, which seeks a closed handle (host fseek(NULL)).
# The original read simply returned no chunk; restore that.
test "$(sha256sum "$rv_stage/wwlib/chunkio.cpp" | cut -d' ' -f1)" = \
	"7cbe13e4bb106cbe60a91c6b2c1935ec3ef10940228b0d0163c5e0aa197d1070"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a39-chunk-unopened-file.patch"
# DefinitionMgr::Load_Objects: skip records whose factory is not registered,
# as the original loader does. Retail objects.ddb contains level-editor-only
# definitions (Commando editor chunk range); treating them as corruption made
# every retail level load fail at "Load definition databases".
test "$(sha256sum "$rv_stage/wwsaveload/definitionmgr.cpp" | cut -d' ' -f1)" = \
	"a4edc83c5654b7c3c38d8c3023c0754af862f15381c40ee9de35089c90c5ecf0"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a39-skip-unregistered-definition-factories.patch"
# Pointer remap misses follow the original release path again (NULL, warn,
# continue) instead of failing every retail level load; SaveLoadSystem logs
# the subsystem/check that rejects a load (weak Vita log hook, inert on host).
test "$(sha256sum "$rv_stage/wwsaveload/pointerremap.cpp" | cut -d' ' -f1)" = \
	"3f87df033a61ba5d9acb587eb883e20239f01a64ca0e3c0c74c05253e0628d09"
test "$(sha256sum "$rv_stage/wwsaveload/saveload.cpp" | cut -d' ' -f1)" = \
	"84701cc49320050f6d83587f1d1fb4f0db522cc7780ed9e2eee78402182f7479"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a39-remap-miss-continue-and-load-diagnostics.patch"
# Retail level/definition loads follow the original release: A36 admission
# results are player-save rules, advisory (logged) for shipped data, and
# post-load callbacks register unconditionally (a rejected load discards them).
# Without this every retail mission returned to the menu (code=13).
test "$(sha256sum "$rv_stage/wwphys/pathsolve.cpp" | cut -d' ' -f1)" = \
	"489e7b797925cdece0955e1f942d30360dc789df14d815e2c2b814c97ce9b40f"
test "$(sha256sum "$rv_stage/wwphys/physdynamicsavesystem.cpp" | cut -d' ' -f1)" = \
	"409af792f65436ab9b4a5f4a9c8d3dbc6610c57523f997d17296bc7a3309d95f"
test "$(sha256sum "$rv_stage/combat/scriptablegameobj.cpp" | cut -d' ' -f1)" = \
	"7841b28875c61057141826e1e4609b353ce863857779332322ea31910a712740"
test "$(sha256sum "$rv_stage/combat/combatsaveload.cpp" | cut -d' ' -f1)" = \
	"960f98d9a5bea2ff12d1629d11945444296e9ba45d80a6d4d02a272b7d99ec3e"
test "$(sha256sum "$rv_stage/combat/bullet.cpp" | cut -d' ' -f1)" = \
	"592f7f3d5cbc72a0a518faf1687ccba2845ad9a6ffb578364cb751626f87f105"
test "$(sha256sum "$rv_stage/combat/evasettings.cpp" | cut -d' ' -f1)" = \
	"0f4d41155a5ca60e7fcbe5b6575ecb3b3720d249fc3b7986d46130ff10d4671f"
test "$(sha256sum "$rv_stage/wwsaveload/saveload.cpp" | cut -d' ' -f1)" = \
	"c56918299201a21de5709e2914b999900f482931b528d20dff0f8bce2ba1e8fc"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a39-retail-load-original-semantics.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a39-retail-load-original-semantics.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwsaveload" -p1 < "$rv_root/port/patches/wwsaveload-a39-retail-load-original-semantics.patch"
# Load_Game reads retail .ldd and player .sav alike; only .sav uses the
# player-save admission mode.
test "$(sha256sum "$rv_stage/combat/savegame.cpp" | cut -d' ' -f1)" = \
	"c19cc7fbee0086e43d59fb222f309f71908530c18a2d8641fba390218ee3113a"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a39-level-data-not-player-save.patch"
# WideStringClass retains the original UTF-16 ABI on every target.  Avoid the
# host libc's four-byte wchar_t search when inspecting save descriptions.
test "$(sha256sum "$rv_stage/combat/savegame.cpp" | cut -d' ' -f1)" = \
	"87225531aaabf08e0b5813829e2c21041a5503aafbfa525980130652c903ded3"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-save-description-utf16-boundary.patch"
# LevelEdit omits the game-only history field on first load.
test "$(sha256sum "$rv_stage/combat/combat.cpp" | cut -d' ' -f1)" = \
	"9f696bec2a459d5da7ddd4e2dab196f453f40edb1b450086e59adea5769f5e3f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a39-editor-startup.patch"
test "$(sha256sum "$rv_stage/combat/weaponview.cpp" | cut -d' ' -f1)" = "6a5cbdbb4f10743a0b0b7f2d8f75504b956c06c38e1f3f25f191217a21469e46"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-weapon-bob-name.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a35-turret-camera-setting.patch"
# Tutorial: captions for the lessons that retail only speaks, help texts that
# stay as long as an instruction takes to read, hints that follow the player,
# and the pad on the EVA Help screen.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a45-tutorial-captions.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a45-help-text-reading-time.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a45-tutorial-lessons.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a45-tutorial-final-objective.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a45-help-screen-pad-controls.patch"
# A sentence of 127 letters or more that ends in a vowel read past its copy.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a45-viseme-sentence-end.patch"
# Keep optional tutorial instrumentation after all Combat correctness patches.
# RVPF1 (pathfind-cost-v1.flag) bit 0: skip SoldierGameObj's per-frame
# personal-space probe while the soldier is not ghosted, where the original
# Enable_Ghost_Collision(false) would discard its answer. Vita-only.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-tut1-pathfind-cost.patch"
# Weather Render: profile scope around the drawing of rain, snow and ash.
test "$(sha256sum "$rv_stage/combat/WeatherMgr.cpp" | cut -d' ' -f1)" = \
	"7e901797e53456e15132ccc9bd7ef1695642995049bbc0d5748e602abbc05bcf"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-a36-weather-draw-timing.patch"
# TUT-R1-03 script-cost attribution: RVSC1-gated profile scopes around the
# script-driven once-per-frame calls in CombatManager::Think that had none
# (ObjectiveManager::Update, ConversationMgrClass::Think, SpawnManager::Update).
# Diagnostics only; off unless script-cost-v1.flag = "RVSC1 1".
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-tut1-script-cost-scopes.patch"
# Message window text: a height measurement builds every row right before the
# view update that rebuilds the same rows; hud-cost-v1.flag ("RVHD1 1") keeps
# the measured build when nothing it depends on changed. Default off.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-tut1-textwindow-measured-build.patch"
# The HUD target-name comparison copy runs every frame the target box shows a
# named object; RVAL1 bit 1 passes the original WideStringClass temp hint.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-tut1-hud-target-name-temp.patch"
# Dev-only tutorial benchmark (tutorial-bench-v1.flag, RVTB1): after the
# original CCameraClass::Update, an armed fixed viewpoint replaces the camera
# transform through CameraClass::Set_Transform. Inert unless the native loop
# arms it for one simulation frame.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/combat" -p1 < "$rv_root/port/patches/combat-tut1-bench-camera.patch"
# Redirect active squad orders and release cover when movement fails.
test "$(sha256sum "$rv_stage/combat/action.cpp" | cut -d' ' -f1)" = "0ab24f9cbf53bceeef0e26b6cc0ca1e5cbb975c5f36ef1caacf27529ef586338"
test "$(sha256sum "$rv_stage/combat/cover.cpp" | cut -d' ' -f1)" = "e78d1905229551d27384cd55e2782c682f3715a583041796508663a9d427eaac"
test "$(sha256sum "$rv_stage/combat/soldierobserver.cpp" | cut -d' ' -f1)" = "387618f023461b8c032fb410346c47ffebea19b78218b8f225dd28f6b61bed68"
test "$(sha256sum "$rv_stage/scripts/Mission02.cpp" | cut -d' ' -f1)" = "27eb945f0079a77719c2fef8750287a9c501b2a8dfa963f5bf14fec3e8686293"
test "$(sha256sum "$rv_stage/scripts/MissionDemo.cpp" | cut -d' ' -f1)" = "49f218e09c014e7752fd36d5c8bba17e4c246600248cfce61f36486e8e3fff04"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/campaign-a35-squad-movement.patch"
# M10 soldier dialogue and bounded Mammoth selection.
test "$(sha256sum "$rv_stage/scripts/Mission10.cpp" | cut -d' ' -f1)" = "8119cb4052ea92c266a6a3ece56fdd567742e7f8d3a933201b6def2eb57bc5f8"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/campaign-a35-m10-selection.patch"
# Preserve boss frame events and reject missing or stale collision bones.
test "$(sha256sum "$rv_stage/combat/mendozabossgameobj.cpp" | cut -d' ' -f1)" = "0ceea7de5d4d3d5b389e1fa2f414cfc7ce60f320b6f81ae7d01c2f84fe80b748"
test "$(sha256sum "$rv_stage/combat/raveshawbossgameobj.cpp" | cut -d' ' -f1)" = "305198e750cfa1360f158fcba6bfbc5dd9f0699c5c1d2d0e181d0ec3952a9898"
test "$(sha256sum "$rv_stage/ww3d2/animobj.cpp" | cut -d' ' -f1)" = "ca2946098c9e09939ecaa7299dc4a62ef755b5e5766e3cb14d9473aa2702d7c8"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/campaign-a35-boss-animation.patch"
# Queue the transparent menu logo after the opaque background.
test "$(sha256sum "$rv_stage/commando/dlgmainmenu.cpp" | cut -d' ' -f1)" = "22832e764fd0df692e62b01172831c8cd27e8a22f90e7b05c4dd2ae739c1b1fc"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a35-menu-logo-sort.patch"
# Keep the original visible door and elevator owners through their late draw.
test "$(sha256sum "$rv_stage/wwphys/pscene.cpp" | cut -d' ' -f1)" = "d04c7e4d04e748c3973fae9237dc02fb41a1167bf15720b0c5b8397d30fb9dd4"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a35-translucent-movers.patch"
# Defer single-pass depth-read-only alpha surfaces in both static lists.
test "$(sha256sum "$rv_stage/wwphys/pscene.cpp" | cut -d' ' -f1)" = "aa2abfe0027e76c38b5f2f7dde236b8b22698157293cf45e301b244f4e7bb165"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a35-grates.patch"
# M07 tank targeting and shared base defense callbacks.
test "$(sha256sum "$rv_stage/scripts/Mission07.cpp" | cut -d' ' -f1)" = "40e237dd90006bab4589a3a5caa6f3fbb50ed8b46feb5d3e63559fad44502d42"
test "$(sha256sum "$rv_stage/scripts/Toolkit.cpp" | cut -d' ' -f1)" = "5dae4242f086d558623a9f6423770e7181eb1366057b40036c00c2e30335946b"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a35-tank-and-base-defenses.patch"
test "$(sha256sum "$rv_stage/scripts/Toolkit.cpp" | cut -d' ' -f1)" = "0fe82bbb43269ce2dfb3281e29d5e6b1cc9db416ff17fe9c23f0f28f1fd35750"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a35-obelisk-charge.patch"
# Restore mission script state across save reloads without replaying Created.
test "$(sha256sum "$rv_stage/scripts/Mission04.cpp" | cut -d' ' -f1)" = "4edbc31da1f19e589e2a9404dc203545871dc2e6de4f855392cb02fa6e8075ef"
test "$(sha256sum "$rv_stage/scripts/Mission05.cpp" | cut -d' ' -f1)" = "62caeeeb9a2ba3c4fe136dc35252eee6da72c73384a57f3cce1969d36db9cd80"
test "$(sha256sum "$rv_stage/scripts/Mission06.cpp" | cut -d' ' -f1)" = "e8ccbd5e261b5aa2412437b846093ac3f741e89805765245e3771c56bafb4413"
test "$(sha256sum "$rv_stage/scripts/Mission07.cpp" | cut -d' ' -f1)" = "830be681dbae1eb003751e63d2af3ec08bbd2d339dfa9a8122394259a17654df"
test "$(sha256sum "$rv_stage/scripts/mission08.cpp" | cut -d' ' -f1)" = "220e19bbff03fec3655ff28450392157bc40049a83f3de14261ef7265c1c9bd4"
test "$(sha256sum "$rv_stage/scripts/Mission09.cpp" | cut -d' ' -f1)" = "57ec150308f4e2e8121f4665bf7a1b20eb28473561c1ca8c8797e8c7042668f4"
test "$(sha256sum "$rv_stage/scripts/MissionX0.cpp" | cut -d' ' -f1)" = "64160c1b53d50e087c44daea411636fe0c91a6ec7301ee811a3808c92b35c3d9"
test "$(sha256sum "$rv_stage/scripts/Mission10.cpp" | cut -d' ' -f1)" = "16d927944b69a65432a0e4ec0b65287193bc3d42578ff474640011b059ac238b"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a35-campaign-resume.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a39-m04-prisoner-rally.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-a39-m11-first-floor-ambience.patch"
# Release the private helicopter weapon instances before replacement and teardown.
test "$(sha256sum "$rv_stage/combat/sakurabossgameobj.cpp" | cut -d' ' -f1)" = "18768cfc68b2e9c726dc0fc3c87a860a54c856208a547b5379208056d78e019b"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a35-sakura-weapon-lifetime.patch"
# EVA markers carry stable mission objective IDs on both ILP32 and LP64.
test "$(sha256sum "$rv_stage/wwui/mapctrl.h" | cut -d' ' -f1)" = \
	"3a0c6f7a94b7ab6edaab13cf776daa4fe8cb8fc32be91b318cb478d9a408bae9"
test "$(sha256sum "$rv_stage/wwui/mapctrl.cpp" | cut -d' ' -f1)" = \
	"2901ae7d37d64fc187eab82dc056526f2cf21acbfacc074a8224900a2c8aa3bb"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a39-map-marker-bounds.patch"
test "$(sha256sum "$rv_stage/commando/dlgevamaptab.h" | cut -d' ' -f1)" = \
	"2a12deec61a839d6fc260d08a08cb69cc539a9ef07b3d477f239d2814311f77c"
test "$(sha256sum "$rv_stage/commando/dlgevamaptab.cpp" | cut -d' ' -f1)" = \
	"9371c4532b762a0190fcef559d894decb56aab1f69b973433788385593064618"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a39-eva-map-objective-id.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/campaign-a35-retail-load-widths.patch"
# Reconcile unresolved TT occupants after complete soldier creation packets.
test "$(sha256sum "$rv_stage/combat/vehicle.h" | cut -d' ' -f1)" = "a955bba0e2b0a82078f6b5a3d477175e352aef17c13c793e6cff21a43771a8c5"
test "$(sha256sum "$rv_stage/combat/vehicle.cpp" | cut -d' ' -f1)" = "dc47d61e7297d882e48348745d89fea9541a1ba36ffdf73e25a7b84fe8a4fc0b"
test "$(sha256sum "$rv_stage/commando/pkthandlers.cpp" | cut -d' ' -f1)" = "99a748625796993b94cd358299f7bd6afd9f263724eec3c9cd746cbb67368aec"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a35-tt-delayed-seats.patch"
# Match host pointer writes to the original factory ID width.
test "$(sha256sum "$rv_stage/wwlib/chunkio.h" | cut -d' ' -f1)" = "6e8e53187477a29d9d3f513c14d4e0d3ca4da68f0bc087010940d48021d7d134"
test "$(sha256sum "$rv_stage/combat/vehicle.cpp" | cut -d' ' -f1)" = "3b22a02d6cd8b4253c15ec7ab0b9be52d4b95594e7e7fcd4c681334ca33e265a"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwlib-a35-host-save-tokens.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwlib-a35-host-enum-load.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a35-viseme-range.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwui-a35-dropdown-cell-height.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a35-score-advance-after-close.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/campaign-a35-logical-sound-id.patch"
# Scoreboard placeholders are UTF-16 arguments to WideStringClass::Format.
test "$(sha256sum "$rv_stage/commando/player.cpp" | cut -d' ' -f1)" = "2a8a5d34dad0039f15675c301300d4914d9529a26a03fbafdbc623200ea3a6de"
test "$(sha256sum "$rv_stage/commando/team.cpp" | cut -d' ' -f1)" = "c7eba4e0e728f17ed16201934e354544aea7132417c24a7dd79f69941f4bcd4b"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a35-wide-scoreboard-literals.patch"
test "$(sha256sum "$rv_stage/combat/action.cpp" | cut -d' ' -f1)" = "d0c94967a1800ccc49cb448fdda72c96a0afcb080f53106fbd8d3892901764a5"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a35-borrowed-path-solver.patch"
test "$(sha256sum "$rv_stage/scripts/Mission09.cpp" | cut -d' ' -f1)" = "a108b1228a8f9e1138d17c8724b93ec2e2085fea9e10fc08ff4944eabc9678e9"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a35-m09-keycard-reentry.patch"
test "$(sha256sum "$rv_stage/combat/vehicle.cpp" | cut -d' ' -f1)" = "43330539c8962a86d4428530624616eb5effeb959a1edd655b919b19238fa34c"
test "$(sha256sum "$rv_stage/combat/vehicle.h" | cut -d' ' -f1)" = "a120d79f224ff2b1b6d263e75873efdabf6209196add3074ed8545a73173bec8"
test "$(sha256sum "$rv_stage/commando/pkthandlers.cpp" | cut -d' ' -f1)" = "90bb6c5604941a982b9843ff74b44789b33244b3e4410b4fb34cf297d1d9a02d"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a35-delayed-vehicle-owners.patch"
test "$(sha256sum "$rv_stage/combat/inventory.cpp" | cut -d' ' -f1)" = "3982f79b809360486a549f4d6419b9d93f0c329a38ddf8dd685c373bf7988078"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a35-inventory-restore-missing-weapon.patch"
test "$(sha256sum "$rv_stage/combat/combat.cpp" | cut -d' ' -f1)" = "afb8c26602cf2331777ef99e950c40a5f8f704b2d89a5a20728a3dc5b02a35b4"
test "$(sha256sum "$rv_stage/combat/spawn.h" | cut -d' ' -f1)" = "d2f18ac79026a9f0f670d03e683d3ecab9747dc8aa9f30849f6fb47107870a30"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a35-release-level-spawners.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a39-host-campaign-snapshots.patch"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.h" | cut -d' ' -f1)" = "6689a3f8cc1b824ae1e9a3aadc1af3c9457b568e194d30c0ac262362dfe70a42"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.cpp" | cut -d' ' -f1)" = "e7e10ee7eb0f545ec4eef5be7fa978b4175c200fd7c998dd31e8d3dc1d4369a1"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-a35-cache-entry-lifetime.patch"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.h" | cut -d' ' -f1)" = "5c68832659569e4f87d75c398bfafe63d37fe526a4d4040f2cfb9bc375ea6783"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.cpp" | cut -d' ' -f1)" = "1ba654202dcd08d266c01a7c34310fc2b97799666766494949bdc546bcd90bbb"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-a35-prime-resident-wave.patch"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.h" | cut -d' ' -f1)" = "4da4ce222c1b23d9c04cf60cc68566a49d8aae1f58255dd756c79b68640a1a94"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.cpp" | cut -d' ' -f1)" = "3bd679326ef25ddb57cf2f1dda84086a26289d72b1fb0601440bafabd842ef6d"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-a35-verified-filenames.patch"
test "$(sha256sum "$rv_stage/wwaudio/SoundBuffer.cpp" | cut -d' ' -f1)" = "bf72cd60a94d81b1831791d91ba71a96995870c7ae03e5fb95f9affe45406bd0"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-a35-load-profile.patch"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.cpp" | cut -d' ' -f1)" = "975f7e0fa5301ff4aae3c42019535978c1873f49120a04b4b0d0df338131197c"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-a35-profile-member.patch"
test "$(sha256sum "$rv_stage/wwaudio/Threads.cpp" | cut -d' ' -f1)" = "05c9c8c1b7677f99a3fe799f229fc3cd1175ba61d1e7bca1f415aaf4d0b07ed6"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.cpp" | cut -d' ' -f1)" = "0f68569aca51e3c52d4da76c0b0c95231ec1d51604c8583ffdefd6349d02b662"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-a45-release-on-game-thread.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-a45-unplayable-sound-ends.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-a45-audible-buffers.patch"
for rv_alias in SoundScene.H soundscene.h soundscene.H; do
	cp -- "$rv_stage/wwaudio/SoundScene.h" "$rv_stage/wwaudio/$rv_alias"
done
for rv_alias in AudibleSound.H audiblesound.h audiblesound.H; do
	cp -- "$rv_stage/wwaudio/AudibleSound.h" "$rv_stage/wwaudio/$rv_alias"
done
# The sound plan reads which sounds the scripts of placed objects play.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a45-active-script-access.patch"
for rv_alias in Threads.H threads.h threads.H; do
	cp -- "$rv_stage/wwaudio/Threads.h" "$rv_stage/wwaudio/$rv_alias"
done
test "$(sha256sum "$rv_stage/combat/vehicle.h" | cut -d' ' -f1)" = "71bf963133ab3d9dfe54f307bd5a4af8552d0b787bb20ea123ec0e6db72ba94f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a35-vehicle-sound-reference.patch"
test "$(sha256sum "$rv_stage/scripts/Mission01.cpp" | cut -d' ' -f1)" = "fadc1a636b76c6f4e76c6fd1d5d36645f046c16fcdf3ec3d3ab7ae6ac2cf30cb"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a35-m01-restore-gate-signal.patch"
test "$(sha256sum "$rv_stage/scripts/Mission07.cpp" | cut -d' ' -f1)" = "de78891ce5000580a1d6f766a3811ff588568c36f274e587fb1a1d506fd2d484"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a35-m07-restore-resistance-signal.patch"
test "$(sha256sum "$rv_stage/combat/ccamera.cpp" | cut -d' ' -f1)" = "69f00251b17ebb3149ad2efb8a50655f4588d1f94550e010624228444bf068d0"
test "$(sha256sum "$rv_stage/combat/ccamera.h" | cut -d' ' -f1)" = "52189507bb5a6050e0aa47f50eb94a15b62305778015f3bd1277fa81a3f0cdc8"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a35-camera-return-state.patch"
test "$(sha256sum "$rv_stage/scripts/Mission02.cpp" | cut -d' ' -f1)" = "961796e66c15265c0e3c3cb27c9a7e5a19d2659caa1c4f4b2dc1bd2d0fb0dbf8"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a35-m02-secure-zone-reload.patch"
# Every selected original caller must use the engine's 16-bit wide-string
# boundary directly.  Host libc implements these symbols for four-byte
# wchar_t and cannot safely inspect the original Windows/Vita buffers.
test "$(sha256sum "$rv_stage/commando/DlgPasswordPrompt.cpp" | cut -d' ' -f1)" = "90072033390c232fd30436aa661f56d6f7eb7a090cb0278b0996e41e594dbff8"
test "$(sha256sum "$rv_stage/commando/dlgmpchangelannickname.cpp" | cut -d' ' -f1)" = "475fc3ca99ef3dd8bb92d358e0b3f593239f93ae755f5df1b224ab5a15de5052"
test "$(sha256sum "$rv_stage/commando/dlgmplanhostoptions.cpp" | cut -d' ' -f1)" = "f0bf72b8702d2b74369215da4b68929cc7e01f1b2a81ae76111b6d170145a365"
test "$(sha256sum "$rv_stage/commando/renegadedialogmgr.cpp" | cut -d' ' -f1)" = "7ffffb486b46b8afe74bbcc74c601e13a0a0405437729b76b92b8ac2e19f6b27"
test "$(sha256sum "$rv_stage/wwlib/readline.cpp" | cut -d' ' -f1)" = "9492d95f82154295a8f63e82fb2035949db83a0e16e61e852a7ec442cd032f5f"
test "$(sha256sum "$rv_stage/wwlib/trim.cpp" | cut -d' ' -f1)" = "e41d8ca3cde5e47b23b6e649a39bddb5dd289f8ce94dbf3f466bca8106ddf740"
test "$(sha256sum "$rv_stage/wwui/dropdownctrl.cpp" | cut -d' ' -f1)" = "d79baa99145552443f8572f56b99fe6f9d5f81d58afb00f0857f1d159f25146d"
test "$(sha256sum "$rv_stage/wwui/listctrl.cpp" | cut -d' ' -f1)" = "e3e2437130d8ea916b4538b861aa77d76d92da313d94498c9c2cf6b20eb0404c"
test "$(sha256sum "$rv_stage/wwui/textmarqueectrl.cpp" | cut -d' ' -f1)" = "013dd9d5f282e0ef84ea120e6317dae6f073476f9767157736c14be3d2c9b802"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/runtime-a35-utf16-libc-boundaries.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a35-short-wchar-callers.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a35-controller-dialog-controls.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a35-binding-row-waiting-state.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a35-map-cloud-array-delete.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwui" -p1 < "$rv_root/port/patches/wwui-a35-menu-entry-arrow-focus.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-control-profile-durability.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-control-profile-open-failure.patch"
test "$(sha256sum "$rv_stage/commando/inputconfigmgr.cpp" | cut -d' ' -f1)" = "bfc0af79c1602c3ae8fa4189ea18637a3c36201a86b212eedc1d7151b7a20371"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a49-control-profile-selection.patch"
test "$(sha256sum "$rv_stage/commando/inputconfigmgr.cpp" | cut -d' ' -f1)" = "0f7bbfc33dfe06b57e1cea9faf386a1b9394601de918cf30bb4f547489d9c496"
test "$(sha256sum "$rv_stage/commando/pkthandlers.cpp" | cut -d' ' -f1)" = "d12d0898291373f1a6f8322453c1d3e14048df516ca7bec68dbb6d2320a715c1"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-client-bandwidth.patch"
test "$(sha256sum "$rv_stage/commando/dlgmainmenu.cpp" | cut -d' ' -f1)" = "69058ef64e6af22186f1191140e738a6b4987c72df27f05d38c1934116087520"
test "$(sha256sum "$rv_stage/commando/dlgcredits.cpp" | cut -d' ' -f1)" = "d092dac0571db5024a499a64bc3aec74e1d35d0eae45cd12b8c1d978df7a0563"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-vita-frontend-identity.patch"
test "$(sha256sum "$rv_stage/commando/gamedata.cpp" | cut -d' ' -f1)" = "87dc3c1f3bb0575d2999bd4efa6b2f888fc1a3d311f9d065a19dca7a2d4e5e11"
test "$(sha256sum "$rv_stage/combat/smartgameobj.cpp" | cut -d' ' -f1)" = "60ce4e263686acc32ee19639b8bda73756b60237dfa23b5a17d6fd4673576052"
test "$(sha256sum "$rv_stage/combat/action.cpp" | cut -d' ' -f1)" = "ea888f2c5612325f297c9f4c263c9126d442f209a2a2815ca52229c3a479fc99"
test "$(sha256sum "$rv_stage/combat/soldierobserver.cpp" | cut -d' ' -f1)" = "610efc15450d24baf914e50266b4b038f7cf3d957e0a7811d115cb8ea155f73e"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/practice-a35-time-stealth.patch"
test "$(sha256sum "$rv_stage/ww3d2/ww3d.cpp" | cut -d' ' -f1)" = "19dd345dbe46c791631584bd88559429e81b35e363067792fe6ac0e849b70fd9"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-menu-scene-clear.patch"
test "$(sha256sum "$rv_stage/commando/nicenum.cpp" | cut -d' ' -f1)" = "9cfcca381536aac34c1dbd5194d5a02bbac43a8b2d2e3c5e7eea72c2a55b6e5b"
test "$(sha256sum "$rv_stage/commando/dlgmainmenu.cpp" | cut -d' ' -f1)" = "e94d58e4eaea972fad21eedd20a7c997726bd70269caf0676f4c94bdc9b56cd8"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-vita-wlan.patch"
test "$(sha256sum "$rv_stage/commando/changeteamevent.cpp" | cut -d' ' -f1)" = "fc58cfba7adc268a2a112273568a29ba8e11839a685662159f1bacc8d098572f"
test "$(sha256sum "$rv_stage/commando/suicideevent.cpp" | cut -d' ' -f1)" = "1b4baa3589160fe52bee0d786ebf672ef3f148b127c57f6735f53c6f1f6cd076"
test "$(sha256sum "$rv_stage/commando/AnnounceEvent.cpp" | cut -d' ' -f1)" = "af582a90acc50ff6fcdd40ddd67982450ccab72d043afab05f2329622cebcf54"
test "$(sha256sum "$rv_stage/commando/bioevent.cpp" | cut -d' ' -f1)" = "67f94187366c662ba87f62adefb724e370373c51c267c2f0bf2848eb13d548a8"
test "$(sha256sum "$rv_stage/commando/dlgcncbattleinfo.cpp" | cut -d' ' -f1)" = "3197e6e7e36eb1de889ae634120498028589a68a7968e7956819597fffb66666"
test "$(sha256sum "$rv_stage/commando/dlgcncteaminfo.cpp" | cut -d' ' -f1)" = "e9fb347b4ce3fa398b877befbf363747b408f63d3a4d411cbf10cae996c1aa5b"
test "$(sha256sum "$rv_stage/commando/dlgcncwinscreen.cpp" | cut -d' ' -f1)" = "9f31541d4a8910601b7c8f2a9ab57f8851091e18e21d198442075a821113da14"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-player-name-format.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwnet-a35-tt-frame-service.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a35-tt-mounted-options.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a35-boolean-intersection.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a35-early-win-event.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a35-building-hud-sample.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a35-chat-broadcast.patch"
test "$(sha256sum "$rv_stage/commando/gamemenu.cpp" | cut -d' ' -f1)" = "5a8e6fdeea0556a4d72f9ca75954fc9df5bb33a750d4fe4b589b46eb91e910c3"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/commando" -p1 < "$rv_root/port/patches/commando-a35-practice-live-music.patch"
test "$(sha256sum "$rv_stage/combat/smartgameobj.h" | cut -d' ' -f1)" = "b05b21c1d60f4a75c3035423234fd5c71baf1745aa3a83f4bce2b01569ea506b"
test "$(sha256sum "$rv_stage/combat/smartgameobj.cpp" | cut -d' ' -f1)" = "835a18ebfffcebddec4ea87cdde690cc4eb5af864de231090eebae59dfdc4a4e"
test "$(sha256sum "$rv_stage/scripts/Mission06.cpp" | cut -d' ' -f1)" = "95c5b8ec5e07c855c6eab3dd233fffa45e82224b56daaafd710672ce0da3f3bc"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a35-m06-listener-recovery.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a35-long-step-contact.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a35-air-steering-step.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwmath-a35-touching-box-contact.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-a39-saved-sound-ids.patch"
for rv_alias in SoundScene.H soundscene.h soundscene.H; do
	cp -- "$rv_stage/wwaudio/SoundScene.h" "$rv_stage/wwaudio/$rv_alias"
done
for rv_alias in SoundSceneObj.H soundsceneobj.h soundsceneobj.H; do
	cp -- "$rv_stage/wwaudio/SoundSceneObj.h" "$rv_stage/wwaudio/$rv_alias"
done
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a39-save-signals-in-flight.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a39-save-hidden-objects.patch"
for rv_alias in WWAudio.H wwaudio.h wwaudio.H; do
	cp -- "$rv_stage/wwaudio/WWAudio.h" "$rv_stage/wwaudio/$rv_alias"
done
test "$(sha256sum "$rv_stage/ww3d2/assetmgr.cpp" | cut -d' ' -f1)" = \
	"bfc3eda40f6166f1aa06e7c842f97f9d9e90ac063a900713913df01db1bff9b7"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-profile-named-load.patch"
test "$(sha256sum "$rv_stage/wwlib/rawfile.cpp" | cut -d' ' -f1)" = \
	"7d38c8d9a259b1b829eb759fa168e04f97314ae383c0de6b0323ea29b27da065"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a35-profile-refill.patch"
test "$(sha256sum "$rv_stage/wwlib/rawfile.cpp" | cut -d' ' -f1)" = \
	"49a13d86268ee820b01db906f46746a9fdab793acbf516de29d7cdb49163b756"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwlib" -p1 < "$rv_root/port/patches/wwlib-a35-biased-open.patch"
test "$(sha256sum "$rv_stage/combat/ccamera.cpp" | cut -d' ' -f1)" = \
	"5ca3852fb937034bb67d7c2e39265466bf835bfd09b73d171a93466fff68e322"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a35-camera-target-inside-object.patch"
test "$(sha256sum "$rv_stage/ww3d2/aabtree.cpp" | cut -d' ' -f1)" = \
	"c5e5dc1a0091825b4fe9cc154cadb285873afd918e8cd18c04d92c823d5fd588"
test "$(sha256sum "$rv_stage/ww3d2/coltest.h" | cut -d' ' -f1)" = \
	"2a105cccf6c64d81cde47763ff6a533a3c4bdadcdefe2e4564193aaf54883033"
test "$(sha256sum "$rv_stage/ww3d2/mesh.cpp" | cut -d' ' -f1)" = \
	"74ddeab0bed7a5f36be472c734dd90c48dc2b1c182df6248cd39098b15d6dab9"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-ray-geometry-cull.patch"
test "$(sha256sum "$rv_stage/ww3d2/assetmgr.cpp" | cut -d' ' -f1)" = \
	"6456ced3de10dd08a165176743b808d5bf7adff35d27e263196d9b1e35f644f4"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-failed-load-memo.patch"
# A copied sound object kept a pointer to a definition on the stack.
test "$(sha256sum "$rv_stage/ww3d2/soundrobj.cpp" | cut -d' ' -f1)" = \
	"a525fa6b2d75c1cd5b7935729e25bb4acea0c510c30125bed649de579e895136"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-sound-object-copy-definition.patch"
# Draw blended meshes where the original sorting renderer would.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-sorted-mesh-order.patch"
# A retained aggregate or HLOD template stays out of play. Copying one that was
# also in the scene carried along whatever the game had attached to it.
test "$(sha256sum "$rv_stage/ww3d2/agg_def.cpp" | cut -d' ' -f1)" = \
	"2d72161d15080aac46cf470516dc1dd210688b9118040db2a8cc1a11b37d634a"
test "$(sha256sum "$rv_stage/ww3d2/hlod.cpp" | cut -d' ' -f1)" = \
	"1f435e537ce2deb5e4457889c6c421b4c1813bdfccca4280ef4a8312868dc964"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-a35-unused-instance-templates.patch"
# Each explosion creates its own model and physics object, as the original
# does. The reuse pool marked every explosion as pre-lit and restarted
# emitters that the original keeps hidden.
test "$(sha256sum "$rv_stage/combat/combat.cpp" | cut -d' ' -f1)" = \
	"e8ca1719f5de72a90aaf386788536f255c2c03dac6fb7e47d4709b56529beeec"
test "$(sha256sum "$rv_stage/combat/explosion.cpp" | cut -d' ' -f1)" = \
	"6b20b986a0beb8b376e5e8fbdadc9473d8aec126ad4cb71c9e40ddd8294848fa"
test "$(sha256sum "$rv_stage/combat/explosion.h" | cut -d' ' -f1)" = \
	"4eded635a63aea9cc9d0e0fea7a91233a6c4d66ec32510dcf929b5691cf048c6"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a36-original-explosion-instances.patch"
# Particle buffers keep a budget of their own at Low geometry detail.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a39-particle-lod-budget.patch"
# Collision trees of meshes without one are built from triangle extents.
test "$(sha256sum "$rv_stage/ww3d2/aabtreebuilder.cpp" | cut -d' ' -f1)" = \
	"4c21f3ee95919eceb16ee9f889b6b9e44ac5b9906271ce4ec02000a34660a237"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-a39-tree-builder-extents.patch"
# A collision tree takes none of the game's random numbers.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-a45-tree-builder-numbers.patch"
# Every thinking object marked itself for all 127 clients again in every frame
# although the bit was set since the first one.
test "$(sha256sum "$rv_stage/wwnet/networkobject.cpp" | cut -d' ' -f1)" = \
	"9479631021835ba1bf933c3d6f4fdfe8335910df2f3fd956af61807db32d47f3"
test "$(sha256sum "$rv_stage/wwnet/networkobject.h" | cut -d' ' -f1)" = \
	"ec45c3c9457c24bb72c1d9e2f9103e54eb63bb09d0027842213a6615b5a50946"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwnet-a39-known-dirty-bits.patch"
# Zones, doors and shadows ask for all objects near them; a face axis of one
# box rules most of them out before the general test of two oriented boxes.
test "$(sha256sum "$rv_stage/wwmath/colmathobbobb.cpp" | cut -d' ' -f1)" = \
	"11359a411ae1d074cd1faa817e3d26e04317d84ce94eaaa6d029af5891483fe6"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwmath-a39-box-face-axes-first.patch"
# A shadow asks for the objects and the triangles near it: gaps along the faces
# of its box first, the edges only for what is left.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwmath-a39-shadow-boxes.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-a39-shadow-triangles.patch"
# Protected values keep their keys while nobody else plays: moving and
# re-keying all of them took a whole frame every few hundred frames.
test "$(sha256sum "$rv_stage/commando/datasafe.cpp" | cut -d' ' -f1)" = \
	"8a93653ccef16a3255cb97562b010ce3bd3a19a463043fa9eafe915dd4daa21e"
test "$(sha256sum "$rv_stage/commando/datasafe.h" | cut -d' ' -f1)" = \
	"175f4b4485acc0305ceddbff6360dc984d15a910bfda8cac65a44c605af987a7"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a35-datasafe-solo-play.patch"
# String objects handed to printf-style calls arrive as an address there, not
# as text: animations named without a model, team names, radio command keys.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a35-printf-string-arguments.patch"
# Deliberate difference from the original, with a switch: somebody who is not an
# enemy of the player does not wait for a sleeping soldier for good.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a39-sleeping-soldier-in-the-way.patch"
# Scene commands of every mission are reported from 10 ms on, not of three only from 100.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a39-slow-scene-commands.patch"
# A restart loads the same asset lists as the first start of the level.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a39-restart-without-always-list.patch"
# A blended pose that is still valid is not computed again for each bounding box.
test "$(sha256sum "$rv_stage/ww3d2/animobj.cpp" | cut -d' ' -f1)" = \
	"7d33c554989781cbba13b6738d8e1b259c7977e6e93241b30c8ca6e2248fdd60"
test "$(sha256sum "$rv_stage/ww3d2/animobj.h" | cut -d' ' -f1)" = \
	"b75ecdb69cf4694f7922f78107c8b5abd288d6406d583eb16cd85c5bc317343b"
test "$(sha256sum "$rv_stage/ww3d2/hlod.cpp" | cut -d' ' -f1)" = \
	"102f48b7e090c973a3aed1d99eded2a63e4d6b42719f89bc128cbad1f3f48f6b"
test "$(sha256sum "$rv_stage/ww3d2/hlod.h" | cut -d' ' -f1)" = \
	"1261a9a4feada62f05f2f9e53b37d9a0b4a278b83f0104c3d556d0259e9fc4c4"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-valid-pose-reuse.patch"
# Host runs in equal frames may give the path finder a counted share of a frame.
test "$(sha256sum "$rv_stage/wwphys/pathmgr.cpp" | cut -d' ' -f1)" = \
	"a2a43259ca1ea31785ae340a317981cc99829e0e5ef33c16c5a312a359f6123c"
test "$(sha256sum "$rv_stage/wwphys/pathsolve.cpp" | cut -d' ' -f1)" = \
	"396933bbfde93ff15549d831903c138c4c1d842cd5b99f353adad58676947949"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a36-host-path-clock.patch"
# Boxes beside the ray stay as long as the original would keep them near the hit.
test "$(sha256sum "$rv_stage/ww3d2/coltest.h" | cut -d' ' -f1)" = \
	"9fd1510cfebcec3364e372bcc1585977bfe0bfe1ec6a463ac7fb1bbe8d13d7ef"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a36-ray-cull-margin.patch"
# Development builds log who casts rays through the scene, and the drawing of weather.
test "$(sha256sum "$rv_stage/wwphys/pscene_collision.cpp" | cut -d' ' -f1)" = \
	"759db85bced6696cf054b44eb2074e00015cd786c2d3f04558552f7ceb3b921c"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/wwphys" -p1 < "$rv_root/port/patches/wwphys-a36-ray-caller-timing.patch"
# A sight check or a lamp only asks whether the way is free. Their rays end at
# the first hit that settles it; every pose is still refreshed on the way.
test "$(sha256sum "$rv_stage/combat/combatdazzle.cpp" | cut -d' ' -f1)" = \
	"8baf8566931a77a14c2a52a9f01c2b7c855d4c8112c4c4d807e163334babd4f4"
test "$(sha256sum "$rv_stage/combat/smartgameobj.cpp" | cut -d' ' -f1)" = \
	"13124f1e86c52fa1f083f6f704bca9a6ed5ff5758ff6c390c99e5e27966370cd"
test "$(sha256sum "$rv_stage/ww3d2/boxrobj.h" | cut -d' ' -f1)" = \
	"d4e87b8a343604d1e9071f8468baf14dd75e9c345759d950959bed10011434d6"
test "$(sha256sum "$rv_stage/ww3d2/coltest.h" | cut -d' ' -f1)" = \
	"05c98968af32901a0fdf6ca428e0c7a0804dcb985247dcc306cb8f6a332a481b"
test "$(sha256sum "$rv_stage/ww3d2/hlod.cpp" | cut -d' ' -f1)" = \
	"715f6e8afabee07be5d3e5329f0d8a4b99ee77395f3ab7b3474a723716897cde"
test "$(sha256sum "$rv_stage/ww3d2/hlod.h" | cut -d' ' -f1)" = \
	"3a2599af16d3f58f9a668c7b913aed3ecadb78c845c963e0ffa4de115042ab33"
test "$(sha256sum "$rv_stage/wwphys/physaabtreecull.cpp" | cut -d' ' -f1)" = \
	"57e10235b7ca922ee6edb6fff0b83a27a2d486ba9a149750c23b3aecff9a4471"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a39-settled-ray-end.patch"
# A wheel update collected the objects around the vehicle and released them again
# without one ray using them: the spring rays search the whole scene.
test "$(sha256sum "$rv_stage/ww3d2/coltest.h" | cut -d' ' -f1)" = \
	"b5cfba866ee2182f9b8650671fb54bac1f3976f42e9f10f1660c669536b911df"
test "$(sha256sum "$rv_stage/wwphys/vehiclephys.cpp" | cut -d' ' -f1)" = \
	"65d58589f8ea8b6c5045812f158b54b07ec70279327d7b28fd43f0bfedd084df"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a39-wheel-update-region.patch"
# Diagnostic only: the visibility census reports how long the visible lists are.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a39-visible-list-lengths.patch"
# Shadows: decide without a box first, frame a single object with its own
# camera, and offer the shadow options that the port stores.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a39-shadow-early-outs.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a39-shadow-work-counters.patch"
# What a shadow falls on: out of view first, then the exact tests.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a39-shadow-receivers.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a39-shadow-outline-count.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-single-object-camera.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a35-shadow-options.patch"
# An unknown amount of free space does not forbid a save.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a39-save-with-unknown-space.patch"
# A quick save is written by a thread; the slot and the message follow when
# the file is complete.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a39-quick-save-beside-play.patch"
# Levels of detail: no switching back and forth, and a log line per switch.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a35-steady-lod.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a39-lod-change-log.patch"
# Texts, dialogs and loading pictures name the controls of the device.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a45-device-text.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a45-device-text.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a45-curved-surfaces-hidden.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a45-help-current-buttons.patch"
# Four retail people have body vertices on the root of the skeleton; films that
# move the body away from it drew them out into spikes.
test "$(sha256sum "$rv_stage/ww3d2/meshmdlio.cpp" | cut -d' ' -f1)" = \
	"6f0ad339b8241e3a4ed2d80a7131a6d7d36c28cc1c2872176a92cd1258a847fd"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a45-people-root-vertices.patch"
# The texts of the loading pictures stand inside their frames, at the pixels
# of the display.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a45-loading-text.patch"
# Matrix products, skin runs and the segment against box test four values at
# a time on the console, bit for bit equal to the code they stand in for.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwmath-a39-matrix-kernels.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwmath-a39-segment-box-kernel.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-a39-skin-kernel.patch"
# Two directories carry matrix3d.h under a mixed-case name; keep them equal.
cp -- "$rv_stage/wwmath/matrix3d.h" "$rv_stage/wwaudio/Matrix3D.H"
cp -- "$rv_stage/wwmath/matrix3d.h" "$rv_stage/combat/matrix3D.h"
# Two retail models are marked with a light map that their file does not hold.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-a39-marked-light-map-missing.patch"
# Lit static streams belong to one mesh and leave graphics memory with it.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/ww3d2" -p1 < "$rv_root/port/patches/ww3d2-a45-static-mesh-instance-lifetime.patch"
# Idle surface effect emitters and their textures end with the level.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a45-idle-emitters-end-with-level.patch"
# A button name with SELECT breaks into two lines in the boxes of the help page.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a45-help-long-names.patch"
# The mouse pointer of the dialogs appears once the stick or a finger has moved it.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwui-a45-pointer-after-first-move.patch"
# Shorter loading: no wait for a load that has finished, one access for a texture.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a45-finished-load-no-wait.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-a45-dds-single-read.patch"
# The Humvee and the tank of M13 stop at the end of their lists of targets.
test "$(sha256sum "$rv_stage/scripts/MissionX0.cpp" | cut -d' ' -f1)" = \
	"8cef9a5651f38694c349eac1ceb7e31ee22aaa8aabf60864570c07c011c3939f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a45-m13-target-lists.patch"
# Whether a finished effect leaves the scene goes with it into every copy.
test "$(sha256sum "$rv_stage/ww3d2/part_emt.cpp" | cut -d' ' -f1)" = \
	"017191ecd04552ae42f290fe4bc73b99d3e1c62f8302af8b02b50d76326eaf8c"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-a45-emitter-copy-flags.patch"
# The cover of the map keeps a bit for each of its squares: a shift by 32 is
# nothing on ARM, and a square left of or above the map counts as its edge.
test "$(sha256sum "$rv_stage/combat/mapmgr.h" | cut -d' ' -f1)" = \
	"00b68180a53215fc8224611473f425e7101bb12f3f30f3c0829661d94cdd0422"
test "$(sha256sum "$rv_stage/wwui/mapctrl.h" | cut -d' ' -f1)" = \
	"85e1c703456c2affb01dfa67bc816291531edc13ef722c4db0998c2154e9831b"
test "$(sha256sum "$rv_stage/wwui/mapctrl.cpp" | cut -d' ' -f1)" = \
	"5b82581e32fd31795e4b6c0e62db561b119602b0a139baa61598793be5bce238"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a45-map-cover-bits.patch"
# The grid of moving objects keeps a bit for each of its cells: a lookup opens
# the cells which hold something, in the order it always had, not all of them.
test "$(sha256sum "$rv_stage/wwmath/gridcull.cpp" | cut -d' ' -f1)" = \
	"0037e021fbd46bb0a6de60e57341e744e19c56617a093ecb714e10a7fd6e0a4d"
test "$(sha256sum "$rv_stage/wwmath/gridcull.h" | cut -d' ' -f1)" = \
	"91ec1271bdff09b3610a1e4bca48ac033605c784fcf832a71b22daf789928b8b"
test "$(sha256sum "$rv_stage/wwphys/physgridcull.cpp" | cut -d' ' -f1)" = \
	"25735a163e5593f25857c70a07a76333149c2e17070dee8da8e68aa221ef8860"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwmath-a45-grid-used-cells.patch"
# Volume queries clamp both ends, unlike grid placement of individual objects.
test "$(sha256sum "$rv_stage/wwmath/gridcull.h" | cut -d' ' -f1)" = \
	"0de795dcd2ebb51dc006c48b5877102ff49e52e67928d2729223f983fe6cc13c"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwmath-a59-grid-volume.patch"
test "$(sha256sum "$rv_stage/wwmath/gridcull.h" | cut -d' ' -f1)" = \
	"fa3378dea36309056f76281464192065abdb33f6946aa7a67bbf75adcaec94e7"
# The rays of rain and snow search the nearer branch of the level first, with the
# answer of the original order. The log times the rays and the drops apart.
test "$(sha256sum "$rv_stage/combat/WeatherMgr.cpp" | cut -d' ' -f1)" = \
	"a9dedc13c0832abe5fd2ef58a173f89a99e160b5ee0e760b5af17326595539a0"
test "$(sha256sum "$rv_stage/ww3d2/coltest.h" | cut -d' ' -f1)" = \
	"37ad004f18570c18984adb4ecaa0d8cd43db432dd9235bd7e7121b93922d05f4"
test "$(sha256sum "$rv_stage/wwphys/physaabtreecull.cpp" | cut -d' ' -f1)" = \
	"645b88d88b0c997b448be7c4fa5c9430d86d09ba68e792aa0bfa831ba70f8d24"
test "$(sha256sum "$rv_stage/wwphys/physcoltest.h" | cut -d' ' -f1)" = \
	"f2e82240b20c834ab73ef0f617a0e768744c5272258b290c9d14f8b510a660e9"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a47-weather-rays-nearest-first.patch"
test "$(sha256sum "$rv_stage/combat/WeatherMgr.cpp" | cut -d' ' -f1)" = \
	"2f20702da1843dfae1baf0579bf76f37056d79ba96aaeec24a020cce3c5effc8"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a48-weather-camera.patch"
test "$(sha256sum "$rv_stage/combat/WeatherMgr.cpp" | cut -d' ' -f1)" = \
	"7bd634f46c44a8fd72de7c710741fd6c4df5c23448e89c10fd62bb6d69482dc7"
# Whoever is carried by a film keeps its clip when an idle movement is due.
test "$(sha256sum "$rv_stage/combat/humanstate.cpp" | cut -d' ' -f1)" = \
	"c14ecc46afab78963209a90f275abeec7a28e7e161251567cd57820106985c03"
test "$(sha256sum "$rv_stage/combat/humanstate.h" | cut -d' ' -f1)" = \
	"54fa846bdc3dbffd371e21f91e44eb02e7377d86d0d7135c4b7f1350c9b9213c"
test "$(sha256sum "$rv_stage/combat/soldier.cpp" | cut -d' ' -f1)" = \
	"2e24f844bc40d0a4feb850916d553d09db85252353963218b58e5322fbd9d4eb"
test "$(sha256sum "$rv_stage/combat/animcontrol.h" | cut -d' ' -f1)" = \
	"bf950f0835e010eb3284e0aa269201027c14e12a8fae66edba323b3a512a5bf1"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a45-film-clip-over-loiter.patch"
# Clearing the level of a refused save is no event for its scripts, and its
# objects may have no physics body.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a39-refused-save-teardown.patch"
# Saves carry the length and checksum of their file, and a damaged one is
# refused in the menu, before the current game ends.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a39-sealed-save.patch"
# Damaged content of a save: text without its end, an object without a model,
# a pointer that leads to an object of another class.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a39-damaged-save-content.patch"
# Existing Vita and full-width path actions share a microchunk ID.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a39-path-action-save.patch"
# A new soldier or tank: scripts and definitions are found by their name and a
# protected value finds room in the data safe without a walk through all of them;
# a scene reads its control text in blocks; a bone is compared with the names of
# tracks where its letters begin like one.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a47-scripts-by-name.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwsaveload-a47-definitions-by-name.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a47-datasafe-open-lists.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a47-text-file-read-ahead.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a47-track-name-first-letter.patch"
# Every door compared both of its sides with all objects of the level, all doors in
# the same frame: first it asks whether a player or a vehicle is near.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a47-doors-ask-who-is-near.patch"
# Development builds name the parts of a shot, the explosion of a bullet and script events.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a47-fight-scopes.patch"
# During play a sound is created from its header; another thread reads the file.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwlib-a45-archive-place.patch"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.cpp" | cut -d' ' -f1)" = \
	"e27db31b389da763128d3f4bf0d5ef84d362a0e02c98ad7fd70e935d19852049"
test "$(sha256sum "$rv_stage/wwaudio/SoundBuffer.cpp" | cut -d' ' -f1)" = \
	"1534df0b5e3e58967fd49c90134bdd6eaee7bc5248268b6584f8b3398a460dc0"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-a45-arriving-sounds.patch"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-a45-record-effects.patch"
for rv_alias in WWAudio.H wwaudio.h wwaudio.H; do
	cp -- "$rv_stage/wwaudio/WWAudio.h" "$rv_stage/wwaudio/$rv_alias"
done
for rv_alias in SoundBuffer.H soundbuffer.h soundbuffer.H; do
	cp -- "$rv_stage/wwaudio/SoundBuffer.h" "$rv_stage/wwaudio/$rv_alias"
done
# A save collects its open chunks before the file gets them: seven calls of the
# file for each variable were most of the time the picture stood.
test "$(sha256sum "$rv_stage/wwlib/chunkio.cpp" | cut -d' ' -f1)" = \
	"731a85befcca65ebf3e94f7b199bc4999f37457d069c15232f772241a7b2d9ae"
test "$(sha256sum "$rv_stage/wwlib/chunkio.h" | cut -d' ' -f1)" = \
	"d93d9239e5a0e8950f04463d09c30eeb9fc1dc91cf2b66de36b748c44ee077f8"
test "$(sha256sum "$rv_stage/combat/savegame.cpp" | cut -d' ' -f1)" = \
	"e112769506a0947fb02690e29dc03df3efdedd24d08a69b6373a940d3c712707"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/campaign-a45-save-chunk-window.patch"
test "$(sha256sum "$rv_stage/combat/savegame.cpp" | cut -d' ' -f1)" = \
	"a7dbde7077fe6cfa11c5b5f0d5b6fa5b4d160f5261a7ba08371cae9995656cfa"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a45-save-selection.patch"
test "$(sha256sum "$rv_stage/combat/activeconversation.cpp" | cut -d' ' -f1)" = \
	"cdddc22f4a64c428ca2206c67dccb44173b4f3a836ebb8a200120ce15e1d379f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a45-refused-conversation-end.patch"
test "$(sha256sum "$rv_stage/wwsaveload/saveload.cpp" | cut -d' ' -f1)" = \
	"b8e796808424c3b120be5407606dec35fcf99f44beb2fc5a02c27398242110e2"
test "$(sha256sum "$rv_stage/wwsaveload/saveload.h" | cut -d' ' -f1)" = \
	"ade9a22bf3c1dda9655ebee9adfc5a0d41e3ee836a75879cb5e1643d3bbd9f82"
test "$(sha256sum "$rv_stage/combat/savegame.cpp" | cut -d' ' -f1)" = \
	"44ecc8dc517271bab599fd9bb5434e9f5bffe836b9ac52eac55f611a595e0aec"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/campaign-a45-save-required-preflight.patch"
test "$(sha256sum "$rv_stage/commando/dlgloadspgame.cpp" | cut -d' ' -f1)" = \
	"cea1eb9348432abffb27d4c7ab09da7f1559ad22cd46c3687555383fb0b60bac"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a45-pending-save-selection.patch"
test "$(sha256sum "$rv_stage/commando/dlgloadspgame.cpp" | cut -d' ' -f1)" = \
	"bd752fe0b81f0bcd9c3e277026678d191d0c7be691085640ff2870fe35486829"
test "$(sha256sum "$rv_stage/commando/dlgsavegame.cpp" | cut -d' ' -f1)" = \
	"e6447f6ce6dca512460e9339296043fa915bb2a7cec177904a523ef91744d741"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a45-safe-save-menu.patch"
test "$(sha256sum "$rv_stage/commando/dlgloadspgame.cpp" | cut -d' ' -f1)" = \
	"e24c06e6ef699d8707272245a177894c8d23f3109e6422c33d08a274786ab977"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a45-load-menu-recovery.patch"
test "$(sha256sum "$rv_stage/commando/dlgloadspgame.cpp" | cut -d' ' -f1)" = \
	"94b394d1eba32878c2cf7160461ecb117ea716acb168a1e39ebc37ba8ed08850"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a45-single-load-request.patch"
test "$(sha256sum "$rv_stage/commando/scorescreen.cpp" | cut -d' ' -f1)" = \
	"7ed41f8c87c01cc8a1c3c938bce696678e8a102a85148a1e8439473bd2ac9d08"
test "$(sha256sum "$rv_stage/commando/dlgloadspgame.cpp" | cut -d' ' -f1)" = \
	"0a8d0469383c836bb3d13b9be262f0f1cd0bc01f1f7f3cd83b28ccbf8670f764"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a45-loaded-score-and-save-selection.patch"
test "$(sha256sum "$rv_stage/commando/dlgloadspgame.cpp" | cut -d' ' -f1)" = \
	"b62528ffcbc6c8fd91851fca755a3784be6963554d89523158f0dcecced3f469"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a45-valid-mission-stars.patch"
test "$(sha256sum "$rv_stage/commando/scorescreen.h" | cut -d' ' -f1)" = \
	"6c69dd9ef6f1090bf0d1a80a20cda4663ceb7a56a17fae30ff9ac41c92f3a70f"
test "$(sha256sum "$rv_stage/commando/scorescreen.cpp" | cut -d' ' -f1)" = \
	"9bc43de26c7f40b90c64d0e284c04c6413db909f96e7f2702b7b75fa5165fecc"
test "$(sha256sum "$rv_stage/commando/dlgloadspgame.h" | cut -d' ' -f1)" = \
	"7e6b1ed14dc1270a8d15861ffc1f4a192664ae62394f84386a60e2c127b98dfd"
test "$(sha256sum "$rv_stage/commando/dlgloadspgame.cpp" | cut -d' ' -f1)" = \
	"07a4eb29d8554179ca2db7370de9b280cf59f0fc37b91c0dd6f8a4d37c19985f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a45-rank-save-warning.patch"
test "$(sha256sum "$rv_stage/commando/god.cpp" | cut -d' ' -f1)" = \
	"b28e88a05384b1c42efd7905c3405cdccbb8a9f69c7d85c52af307cbb8393933"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a45-player-save-state.patch"
test "$(sha256sum "$rv_stage/commando/combatgmode.cpp" | cut -d' ' -f1)" = \
	"b1392cbb94dd8503d6e5c4aa3164a9ae04c053992a0b553018ee46a2920fd714"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a45-quicksave-refusal.patch"
test "$(sha256sum "$rv_stage/commando/combatgmode.cpp" | cut -d' ' -f1)" = \
	"fe2a96d925b74d8ba425a1d03777b0f2ec3a2af5b99ff2c6afa7d9bb10427c76"
test "$(sha256sum "$rv_stage/commando/textdisplay.cpp" | cut -d' ' -f1)" = \
	"6912ebdd228d469e054cab061977130b0f159d886b6bde2186b6b88e517910d5"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a48-background-autosave.patch"
test "$(sha256sum "$rv_stage/commando/combatgmode.cpp" | cut -d' ' -f1)" = \
	"205e80add6818ca499b4a0f21ff500656ce038cc95c955cc7fa93e072becdc76"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a50-quicksave-messages.patch"
test "$(sha256sum "$rv_stage/commando/combatgmode.cpp" | cut -d' ' -f1)" = \
	"f1261d15f91779ef6a7ba766f69cea286ae0ef1fe6799ca9dea3e373d27c62ed"
test "$(sha256sum "$rv_stage/commando/dlgevaobjectivestab.cpp" | cut -d' ' -f1)" = \
	"af50c1220c02d1e92ff7d3069ddb43d5bad1ea24552da622a87d91450c5cd3ed"
test "$(sha256sum "$rv_stage/commando/dlgevamaptab.cpp" | cut -d' ' -f1)" = \
	"e087896c48eb78fea56b3b8005e0f7fcd4c1f58e8a9988b182b66bc4a5ae8a1f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a51-eva-objective-order.patch"
test "$(sha256sum "$rv_stage/commando/dlgevaobjectivestab.cpp" | cut -d' ' -f1)" = \
	"1817fe4aad75a70894257ff1e88bc71c9057afde0acab8d92820de1bb7f132a8"
test "$(sha256sum "$rv_stage/commando/dlgevamaptab.cpp" | cut -d' ' -f1)" = \
	"a9d5a66bcf212b54eb1b052e08fbf20151b0c83490a5e08cffd0a18e6e715330"
test "$(sha256sum "$rv_stage/commando/dlgsavegame.cpp" | cut -d' ' -f1)" = \
	"8f04d16dd576d01784e8f087dd60b5e9c05fe6fc10e2108e2dfbacaa5ff25f26"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a52-manual-quicksave-rotation.patch"
test "$(sha256sum "$rv_stage/commando/dlgsavegame.cpp" | cut -d' ' -f1)" = \
	"a65185d5a9071b3be2e22a6f4f9cb9dd5fba07ef9ebdcad11020ac3e80228849"
test "$(sha256sum "$rv_stage/commando/dlgloadspgame.cpp" | cut -d' ' -f1)" = \
	"16bd401d292c918e1c0a9169c18422e3636fa26dac573081849e6bf74bfc911b"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a53-save-recovery-guard.patch"
test "$(sha256sum "$rv_stage/commando/dlgsavegame.cpp" | cut -d' ' -f1)" = \
	"5086ec2314a4aeaafe5e29fb1a4004796d5899e7a9e7d9f3e2ec452dd5b87894"
test "$(sha256sum "$rv_stage/commando/dlgloadspgame.cpp" | cut -d' ' -f1)" = \
	"e999c70f86ac2f8604eb4c30960794f8886bb1549a0f7b160dd5f374a486f085"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a54-save-map-preflight.patch"
test "$(sha256sum "$rv_stage/commando/dlgloadspgame.cpp" | cut -d' ' -f1)" = \
	"afa090728067e8ff536683a0134cb9a734badcb106123d5594735344d39216b1"
test "$(sha256sum "$rv_stage/commando/combatgmode.h" | cut -d' ' -f1)" = \
	"8934b6bd8f47b088dd762b1c4a67dcad557318bbed4f5ab78af8ef0aacd8427f"
test "$(sha256sum "$rv_stage/commando/combatgmode.cpp" | cut -d' ' -f1)" = \
	"f1261d15f91779ef6a7ba766f69cea286ae0ef1fe6799ca9dea3e373d27c62ed"
test "$(sha256sum "$rv_stage/commando/dlgsavegame.cpp" | cut -d' ' -f1)" = \
	"5086ec2314a4aeaafe5e29fb1a4004796d5899e7a9e7d9f3e2ec452dd5b87894"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a55-manual-save-order.patch"
test "$(sha256sum "$rv_stage/commando/combatgmode.h" | cut -d' ' -f1)" = \
	"a3b91ea7ff4ab655c6ed2e69c25ab7eb62eb0d3f2f216dde2ee996cab01e947e"
test "$(sha256sum "$rv_stage/commando/combatgmode.cpp" | cut -d' ' -f1)" = \
	"1dbf1edada02d5d0b8ebddbc4ed703c4f72c5c45106239d2b61cbf59d4f97f2b"
test "$(sha256sum "$rv_stage/commando/dlgsavegame.cpp" | cut -d' ' -f1)" = \
	"6480d77d85ee8785beb2b5432d5e17e45013eb15721e5ea6b9e99528adfb0f78"
test "$(sha256sum "$rv_stage/commando/textdisplay.cpp" | cut -d' ' -f1)" = \
	"101ff69a3a0482f96a5e7bb1c9df802cff73acbd12ac0cd670794d3967b582b9"
test "$(sha256sum "$rv_stage/commando/multihud.cpp" | cut -d' ' -f1)" = \
	"edc34f153ad32f90426eb72c500ad1cc3bb4837b9f4455fabe1b7ebca1925894"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-a49-display-console-boundary.patch"
test "$(sha256sum "$rv_stage/commando/textdisplay.cpp" | cut -d' ' -f1)" = \
	"396bfa97bca90d383cd1d968502c95c015cf2caf0ecf83db5f62300ce2b173ea"
test "$(sha256sum "$rv_stage/commando/multihud.cpp" | cut -d' ' -f1)" = \
	"6a3ea4142cc8993c5657601aab77362e4d6feb468ff0d2346713811d5dfac4d4"
test "$(sha256sum "$rv_stage/combat/unitcoordinationzonemgr.cpp" | cut -d' ' -f1)" = \
	"725c68946fb0e3f7d33a42cf89b4946457245eb3be92d1ea3b5492174985b47e"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a47-ladder-zone-size.patch"
test "$(sha256sum "$rv_stage/combat/bullet.cpp" | cut -d' ' -f1)" = \
	"f05c985ac02fc9db398afb5659518e44ff2d8f012a3213c2ec327b0a4480283a"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a47-save-model-checksum.patch"
test "$(sha256sum "$rv_stage/combat/input.cpp" | cut -d' ' -f1)" = "093c6082987b0957edd71d564d3f3f06bc99a793a9a25962481995a1e18c56bd"
test "$(sha256sum "$rv_stage/combat/input.h" | cut -d' ' -f1)" = "7b56b6a515e38b0b95dc6a086f35954522ddb99a158f43361f0a34bf0ba862fe"
test "$(sha256sum "$rv_stage/commando/inputconfigmgr.cpp" | cut -d' ' -f1)" = "0f7bbfc33dfe06b57e1cea9faf386a1b9394601de918cf30bb4f547489d9c496"
test "$(sha256sum "$rv_stage/commando/inputconfigmgr.h" | cut -d' ' -f1)" = "91c0bd29a27703d6ddbb20f0feec4261cb623e02b9e1d94fdfd8baed12df421e"
test "$(sha256sum "$rv_stage/commando/dlgcontrolsaveload.cpp" | cut -d' ' -f1)" = "50c349b495fd0f4db860254e2b30d6740c0b3bc61e62ef011250e2b951ed9a2a"
test "$(sha256sum "$rv_stage/commando/dlgcontrols.cpp" | cut -d' ' -f1)" = "a02a1ec2cb8a0844fe84748ea33cf309887488692f0b959e3ba10387ade8d5c1"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/controls-a50-profile-recovery.patch"
test "$(sha256sum "$rv_stage/combat/input.cpp" | cut -d' ' -f1)" = "b8378a3aeabe54c07f516e9a52d7fadb7691c2b80015be5d7c6ae882938090ce"
test "$(sha256sum "$rv_stage/combat/input.h" | cut -d' ' -f1)" = "ba776e5eba97f17dd6ecb129b83b140f5bc8f70b3201303defd5e2f0065920be"
test "$(sha256sum "$rv_stage/commando/inputconfigmgr.cpp" | cut -d' ' -f1)" = "f8049188b7a344f8539d9266671bfe14ff4bf06df5b70d54f627a772e08958b2"
test "$(sha256sum "$rv_stage/commando/inputconfigmgr.h" | cut -d' ' -f1)" = "b744ec41be652fdea0eb1bacb7947c829f5f8576284a3446eb78f3d8db22779f"
test "$(sha256sum "$rv_stage/commando/dlgcontrolsaveload.cpp" | cut -d' ' -f1)" = "13350281156eb814605ddc216dc2f3bdaccd5e00e4b6d5700afca290af72db7f"
test "$(sha256sum "$rv_stage/commando/dlgcontrols.cpp" | cut -d' ' -f1)" = "9259be2c07a5526a5c43c89d0abc1f2533bfd32c51a32c5de20af435841f77fe"
test "$(sha256sum "$rv_stage/commando/inputconfigmgr.cpp" | cut -d' ' -f1)" = "f8049188b7a344f8539d9266671bfe14ff4bf06df5b70d54f627a772e08958b2"
test "$(sha256sum "$rv_stage/commando/inputconfigmgr.h" | cut -d' ' -f1)" = "b744ec41be652fdea0eb1bacb7947c829f5f8576284a3446eb78f3d8db22779f"
test "$(sha256sum "$rv_stage/commando/dlgcontrolsaveload.cpp" | cut -d' ' -f1)" = "13350281156eb814605ddc216dc2f3bdaccd5e00e4b6d5700afca290af72db7f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/controls-a51-profile-delete.patch"
test "$(sha256sum "$rv_stage/commando/inputconfigmgr.cpp" | cut -d' ' -f1)" = "5637cff0689f01cb3541abb55776c09ce3f0807b0c9c134c0500fe7d18c6d0d0"
test "$(sha256sum "$rv_stage/commando/inputconfigmgr.h" | cut -d' ' -f1)" = "2fc2e082a77d5d374977cd0bd38d08335d0c2c4bbea19825c199927fbce8777e"
test "$(sha256sum "$rv_stage/commando/dlgcontrolsaveload.cpp" | cut -d' ' -f1)" = "fc9ee120ba7d9caec8ab776df94ec4c70232f5b6df85bf4a50227375dcefabf2"
# Apply the display aspect to the original combat camera only.
test "$(sha256sum "$rv_stage/combat/ccamera.cpp" | cut -d' ' -f1)" = "1aa55fbb5c6efa6ff696bd45bcfdbd1403d6a7c4e0188fc4c8ad45f6497962d6"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a52-display-aspect.patch"
test "$(sha256sum "$rv_stage/combat/ccamera.cpp" | cut -d' ' -f1)" = "9bdeb0a550bf05f19c92b4cd84510b5ae7b087ad1b1a48e8a42c33cae0f284cf"
# Preserve both filtered stick axes and sub-unit camera motion on Vita.
test "$(sha256sum "$rv_stage/combat/directinput.h" | cut -d' ' -f1)" = "d9ed6a7d2d39aa763eb09363fbbe9bbbcfc65ababadc20aa52e2aec2126b511e"
test "$(sha256sum "$rv_stage/combat/input.cpp" | cut -d' ' -f1)" = "b8378a3aeabe54c07f516e9a52d7fadb7691c2b80015be5d7c6ae882938090ce"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a53-analog-sliders.patch"
test "$(sha256sum "$rv_stage/combat/directinput.h" | cut -d' ' -f1)" = "6dcc66389c60abdee048751655777957a59af0563bbaee99fd44c5a201d13769"
test "$(sha256sum "$rv_stage/combat/input.cpp" | cut -d' ' -f1)" = "3f617102e5e5f48ef6b06b7786d063aa5e7806b989559c76b0ee33a28ab607be"
# Keep weather list traversal local and reject only outside points.
test "$(sha256sum "$rv_stage/combat/WeatherMgr.h" | cut -d' ' -f1)" = "3fd16b500869147635fcf15a9c02349b956aed0c2e95250056b56830f7af0d85"
test "$(sha256sum "$rv_stage/combat/WeatherMgr.cpp" | cut -d' ' -f1)" = "7bd634f46c44a8fd72de7c710741fd6c4df5c23448e89c10fd62bb6d69482dc7"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a54-weather-particles.patch"
test "$(sha256sum "$rv_stage/combat/WeatherMgr.h" | cut -d' ' -f1)" = "b8d016b563cf77b0382671f2abc2f77aef4b4370857462ecc9875c0d6a365a70"
test "$(sha256sum "$rv_stage/combat/WeatherMgr.cpp" | cut -d' ' -f1)" = "328a49ed5f2a8b8af55fb7d369f1eb09cbc433033953d167f3f0d73e9248f752"
# Skip a proven unchanged windless projection, retaining the rotating refresh.
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a59-weather-ray-scan.patch"
test "$(sha256sum "$rv_stage/combat/WeatherMgr.h" | cut -d' ' -f1)" = "b3eb13d56dade7777cd35f8bb5dbe1d537f2dd620140c35e790cb4dd36364e20"
test "$(sha256sum "$rv_stage/combat/WeatherMgr.cpp" | cut -d' ' -f1)" = "f5904274790f010c63c420d1aaf17a0f63699ac560a319bb40b7349ea6180715"
# This patch follows the lowercase alias pass. WeatherMgr.cpp includes
# weathermgr.h, while savegame.cpp includes WeatherMgr.h.
cp -- "$rv_stage/combat/WeatherMgr.h" "$rv_stage/combat/weathermgr.h"
test "$(sha256sum "$rv_stage/ww3d2/mesh.cpp" | cut -d' ' -f1)" = "538cecf3010cfbda1a3ff729add79248902161af77dc7c0496b5ad1e1bf4ae46"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-a55-mesh-frustum.patch"
test "$(sha256sum "$rv_stage/ww3d2/mesh.cpp" | cut -d' ' -f1)" = "285146fb120b0efdf413b4f3f43fdb15963e74be1e3da748c810a7327c59f413"
test "$(sha256sum "$rv_stage/scripts/Mission06.cpp" | cut -d' ' -f1)" = "39c36374fbbbde5fb4f6ed94fe4728933980eb7a86e332e52791bbf1ce2beebb"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a56-m06-courtyard-marker.patch"
test "$(sha256sum "$rv_stage/scripts/Mission06.cpp" | cut -d' ' -f1)" = "fc74146a7205dcb5c756e02dd5aba1c217621c5277c700ffcf9a24ad54ea198f"
test "$(sha256sum "$rv_stage/combat/mendozabossgameobj.cpp" | cut -d' ' -f1)" = "a50b7228aca98c32f7fd99533266fda0e498616b83592d347520f3a26fb30fd0"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a56-m06-courtyard-completion.patch"
test "$(sha256sum "$rv_stage/combat/mendozabossgameobj.cpp" | cut -d' ' -f1)" = "3c3dc15e2d4d345d89c1848af105e198b37dc6a45dea48513baf828c1c9f57fc"
test "$(sha256sum "$rv_stage/scripts/Mission10.cpp" | cut -d' ' -f1)" = "3cbb233cf092f5698939cbf93e08c4e16413794bfc5e726e42717cfb245255c0"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a56-m10-secondary-conversations.patch"
test "$(sha256sum "$rv_stage/scripts/Mission10.cpp" | cut -d' ' -f1)" = "2f1f14445a025c060ab20dfc85500d411c782df2f50371fd9822feab1aeaa050"
test "$(sha256sum "$rv_stage/scripts/Mission11.cpp" | cut -d' ' -f1)" = "70c89793e46bce1023f6490f3cae063ec3b9ab513f255e2be0017caec4102468"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a56-m11-rescue-marker.patch"
test "$(sha256sum "$rv_stage/scripts/Mission11.cpp" | cut -d' ' -f1)" = "7956822268545072c62b649f44ad3eafa21a5d8e52b0ef63a1ad2c97dc01e6eb"
test "$(sha256sum "$rv_stage/scripts/Mission03.cpp" | cut -d' ' -f1)" = "764a8bfbbb190ec9422983aa3c39f1319054949f25b3d80f61059b553d59ef49"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a57-m03-keycard-guidance.patch"
test "$(sha256sum "$rv_stage/scripts/Mission03.cpp" | cut -d' ' -f1)" = "b83b7eafaef5da463f1d67a76d4db61bb7e9579076540f66a4e4d0863b17b251"
test "$(sha256sum "$rv_stage/scripts/Mission05.cpp" | cut -d' ' -f1)" = "8c2ee1301efb54041d0f7ac1c656aeea4b15ca6f85e115087ea46edf7e4e3702"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a57-m05-objective-routing.patch"
test "$(sha256sum "$rv_stage/scripts/Mission05.cpp" | cut -d' ' -f1)" = "54cd798b5cdf68230e2c9bd6b0e6062d91830d86b0eecccee1dacec38c36de2c"
test "$(sha256sum "$rv_stage/combat/scriptcommands.cpp" | cut -d' ' -f1)" = "3df6c808326e688250a47b2acfa4bab609ae6c30e6efef347c2722024331ec90"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a57-path-action-busy.patch"
test "$(sha256sum "$rv_stage/combat/scriptcommands.cpp" | cut -d' ' -f1)" = "8580fbefbef7a538f6fc79c100991899a8f0383b6f52dfa20a90757668208faf"
test "$(sha256sum "$rv_stage/scripts/Mission04.cpp" | cut -d' ' -f1)" = "a601efc75d60e24d9a0ebea42fc3851914b678a5826a633ebc7651cbcad64a9f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a57-m04-prisoner-path-refresh.patch"
test "$(sha256sum "$rv_stage/scripts/Mission04.cpp" | cut -d' ' -f1)" = "60f5e927ccbf95bfd8ae19d382e62223c9073b352f7a0be97292dc558fdaaaeb"
test "$(sha256sum "$rv_stage/combat/objectives.cpp" | cut -d' ' -f1)" = "099011b39f7403e79688ddd5fbe39c21f70203fea58573984b0256fab036edc3"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a58-shared-objective-radar.patch"
test "$(sha256sum "$rv_stage/combat/objectives.cpp" | cut -d' ' -f1)" = "8fe6225f33e4773b01e0f9fbb2df029f7d3b57b589e6fde2b2f1f395e1ed54b1"
test "$(sha256sum "$rv_stage/scripts/Mission05.cpp" | cut -d' ' -f1)" = "54cd798b5cdf68230e2c9bd6b0e6062d91830d86b0eecccee1dacec38c36de2c"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a58-m05-objective-events.patch"
test "$(sha256sum "$rv_stage/scripts/Mission05.cpp" | cut -d' ' -f1)" = "456a34d28191d8ad7e72d7659e2adc6e67836430cc47fa5e94ca4f767903f6f6"
test "$(sha256sum "$rv_stage/scripts/Mission07.cpp" | cut -d' ' -f1)" = "3bf9e5521c3e44091afdfa0575cdce8736a797547e7e341280acdb14eb880ca6"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a58-m07-objective-events.patch"
test "$(sha256sum "$rv_stage/scripts/Mission07.cpp" | cut -d' ' -f1)" = "8418b0d120b5b0d539d47336f9fa2512655d063b7e6faebcfcd3cffd4fb97236"
test "$(sha256sum "$rv_stage/wwui/mapctrl.cpp" | cut -d' ' -f1)" = "e1ebceb7ef0559f2ecc4fce5e0fead7f83185869558774d76e732d6e1f933b37"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwui-a58-map-viewport.patch"
test "$(sha256sum "$rv_stage/wwui/mapctrl.cpp" | cut -d' ' -f1)" = "ee4515639ef4d576a77a99934357c59869cddd3dc83fa148f5322867636347d0"
test "$(sha256sum "$rv_stage/combat/physicalgameobj.h" | cut -d' ' -f1)" = "5f6be1403114f0bb1108e995abb2e247e0fb1ad9a222ad759a81d519ff5f5924"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a60-conversation-owner.patch"
test "$(sha256sum "$rv_stage/combat/physicalgameobj.h" | cut -d' ' -f1)" = "34244e03a137dabefd82aa4abb209031efb788c4aca5879f5612de8f9bdf46d9"
test "$(sha256sum "$rv_stage/combat/conversationmgr.cpp" | cut -d' ' -f1)" = "86a92dda1ebe533fd82eabf5720367029c798335506a8d15802076d5db4696d4"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a60-key-dialogue-lifetime.patch"
test "$(sha256sum "$rv_stage/combat/conversationmgr.cpp" | cut -d' ' -f1)" = "731c323d416132b7d62795dbb4b08f5a91c47ace131cb0eed2b1cf9c807f47b9"
test "$(sha256sum "$rv_stage/combat/activeconversation.cpp" | cut -d' ' -f1)" = "233c9ff8d455d91d4f11592963cefaf8efd9e9475bd1d426d2bbf4d6947148de"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a60-dialogue-ownership.patch"
test "$(sha256sum "$rv_stage/combat/activeconversation.cpp" | cut -d' ' -f1)" = "4c64835bae92e29c094764441a418110bd948965c5fe160bc9f5165055730205"
test "$(sha256sum "$rv_stage/scripts/Mission11.cpp" | cut -d' ' -f1)" = "7956822268545072c62b649f44ad3eafa21a5d8e52b0ef63a1ad2c97dc01e6eb"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a60-m11-escort-warnings.patch"
test "$(sha256sum "$rv_stage/scripts/Mission11.cpp" | cut -d' ' -f1)" = "f841b13b9bae47dc98921f4740f9956ff4bdab5ef4195c00babfeb933dd1ab5d"
test "$(sha256sum "$rv_stage/scripts/Mission03.cpp" | cut -d' ' -f1)" = "b83b7eafaef5da463f1d67a76d4db61bb7e9579076540f66a4e4d0863b17b251"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a60-m03-early-keycard-history.patch"
test "$(sha256sum "$rv_stage/scripts/Mission03.cpp" | cut -d' ' -f1)" = "0e9adf0861843ca9f175b6477fe746cba464a4bc9db7824a66c4fe09331ba680"
test "$(sha256sum "$rv_stage/scripts/mission08.cpp" | cut -d' ' -f1)" = "e92df951fd9a6d9c4da9d3222c1e77f7b1eacb2820e68d7e57a1f3cf1b335431"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a61-m08-objective-targets.patch"
test "$(sha256sum "$rv_stage/scripts/mission08.cpp" | cut -d' ' -f1)" = "380b54780e33730015e24b627368266646bfbdc9cd483ef02a81cc10d6b7b0cd"
test "$(sha256sum "$rv_stage/combat/raveshawbossgameobj.cpp" | cut -d' ' -f1)" = "9acc31a915061240d1eb1d0db262f6582050645c98ff7f34e424ba8f24331394"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a61-m08-objective-credit.patch"
test "$(sha256sum "$rv_stage/combat/raveshawbossgameobj.cpp" | cut -d' ' -f1)" = "71c63d57bf5a2cb0a63b335a94a6951625d181df013508375d622295f743998b"
test "$(sha256sum "$rv_stage/combat/scriptcommands.cpp" | cut -d' ' -f1)" = "8580fbefbef7a538f6fc79c100991899a8f0383b6f52dfa20a90757668208faf"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a61-script-stop-reference.patch"
test "$(sha256sum "$rv_stage/combat/scriptcommands.cpp" | cut -d' ' -f1)" = "58a9dabb00aaf3855d69fbf7352846859095c6796ee93cb85044da1b0ffa4968"
test "$(sha256sum "$rv_stage/combat/scriptcommands.cpp" | cut -d' ' -f1)" = "58a9dabb00aaf3855d69fbf7352846859095c6796ee93cb85044da1b0ffa4968"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a62-localized-announcement.patch"
test "$(sha256sum "$rv_stage/combat/scriptcommands.cpp" | cut -d' ' -f1)" = "e9a3758139b0ceb0c9d6b78465ed22a54d9a2dc8fd196d7af121572ab0a24bbf"
test "$(sha256sum "$rv_stage/scripts/Mission10.cpp" | cut -d' ' -f1)" = "2f1f14445a025c060ab20dfc85500d411c782df2f50371fd9822feab1aeaa050"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a62-m10-radar-notice.patch"
test "$(sha256sum "$rv_stage/scripts/Mission10.cpp" | cut -d' ' -f1)" = "663ecc6fbaea7d009297560b8f8324262d1b573545085c2d6a7b64790e109f9a"
test "$(sha256sum "$rv_stage/scripts/Mission09.cpp" | cut -d' ' -f1)" = "a27d0ac6f1692cb48b374e041e79ba3780220eced2c7bc88e590fc3922399bd3"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-a63-m09-evacuation.patch"
test "$(sha256sum "$rv_stage/scripts/Mission09.cpp" | cut -d' ' -f1)" = "e5aa6b242262092f63b110ef46089ddc57882f7b916e32bf6e00aa72591e2e3b"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-m09-evacuation-follow.patch"
test "$(sha256sum "$rv_stage/scripts/Mission09.cpp" | cut -d' ' -f1)" = "ffc56943b1f773127db04a5fa709e3307673ecfc52d38b210e322adb14da3374"
# Preserve the marker order only while the player is in the original evacuation zone.
test "$(sha256sum "$rv_stage/combat/scriptzone.cpp" | cut -d' ' -f1)" = "8cd6b2778f3946a65cc7a9496f970b8feb1a62766d205868a5f6478a8c083c6e"
test "$(sha256sum "$rv_stage/combat/scriptzone.h" | cut -d' ' -f1)" = "6921e97842b594483a98dd036a2a8d3a057757aec8d3e9f3c37af281102ee142"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-m09-evacuation-zone.patch"
test "$(sha256sum "$rv_stage/combat/scriptzone.cpp" | cut -d' ' -f1)" = "8dbcc96f4803707bced42624b7a9bc0ff2a0b04f14e9b131b3cc8966a618afa2"
test "$(sha256sum "$rv_stage/combat/scriptzone.h" | cut -d' ' -f1)" = "83b046c09d7a3d18d6da0c686bb2938669452a5410ddedaca6cd743810574ab8"
test "$(sha256sum "$rv_stage/scripts/Mission09.cpp" | cut -d' ' -f1)" = "a5642495938ef72ec071f7c2be086ebd9e859d1a1f6589bafc903a5574cee538"
test "$(sha256sum "$rv_stage/ww3d2/ddsfile.cpp" | cut -d' ' -f1)" = "662ca73ecd5e58077a2289dd282dc2d0122ae8674b154c1a6e7176a197dfbc72"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-a63-dxt3-pixels.patch"
test "$(sha256sum "$rv_stage/ww3d2/ddsfile.cpp" | cut -d' ' -f1)" = "d95a6ad932847ac47acd77d40e2c74f5b2c45de78993f915844c124f4fb13125"
test "$(sha256sum "$rv_stage/ww3d2/texture.cpp" | cut -d' ' -f1)" = "839063dbb077c84df3ef5c2d1321d6d5fbf2969b020a65efff96aecf70b6a4b0"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-a63-texture-readback.patch"
test "$(sha256sum "$rv_stage/ww3d2/texture.cpp" | cut -d' ' -f1)" = "948ea0459da6812409af820b8174abdbfc1d9c02d30cb311074cf6a76df5a3a3"
test "$(sha256sum "$rv_stage/ww3d2/metalmap.cpp" | cut -d' ' -f1)" = "a1d5d7390090bf0c887242e011119c0223227b8e3175fce52b80ff0d99335297"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-a63-metalmap-surface.patch"
test "$(sha256sum "$rv_stage/ww3d2/metalmap.cpp" | cut -d' ' -f1)" = "5e1e809b0ea27963ba661f0998cfd3d98db78e2b43b88d140bedd65be348ef26"
test "$(sha256sum "$rv_stage/wwphys/pscene_projectors.cpp" | cut -d' ' -f1)" = "a07388002eda2c3817eab5ae26499a347a959f0147bf2caa5d3d6a59181d4c43"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-a63-shadow-readback.patch"
test "$(sha256sum "$rv_stage/wwphys/pscene_projectors.cpp" | cut -d' ' -f1)" = "18cdccda367d84bfb20b595a2e8c5ec1dbf0f15ccb26d916baafbda43fdce1dc"
test "$(sha256sum "$rv_stage/combat/objectives.cpp" | cut -d' ' -f1)" = "8fe6225f33e4773b01e0f9fbb2df029f7d3b57b589e6fde2b2f1f395e1ed54b1"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-a63-bonus-count.patch"
test "$(sha256sum "$rv_stage/combat/objectives.cpp" | cut -d' ' -f1)" = "bb8be051626c8df1830ca0bac0741512eda92c77c17d61ff799dba7ab68e0556"
test "$(sha256sum "$rv_stage/ww3d2/render2dsentence.cpp" | cut -d' ' -f1)" = "7bce8e2f5d05a151779378a782640a724afc8898dd9c0e6746149faca45d1c48"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-a63-atlas-surface.patch"
test "$(sha256sum "$rv_stage/ww3d2/render2dsentence.cpp" | cut -d' ' -f1)" = "9c47112435d63f96e1501c7b934f527252298049403d2b0cd960ee12849cd660"
test "$(sha256sum "$rv_stage/scripts/Mission11.cpp" | cut -d' ' -f1)" = "f841b13b9bae47dc98921f4740f9956ff4bdab5ef4195c00babfeb933dd1ab5d"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-beta-m11-sydney-pivot.patch"
test "$(sha256sum "$rv_stage/scripts/Mission11.cpp" | cut -d' ' -f1)" = "6361b411e711c472af46014812b40b6f670b72f0d3ceae1e416da7f3f6129d48"
test "$(sha256sum "$rv_stage/scripts/Mission06.cpp" | cut -d' ' -f1)" = "fc74146a7205dcb5c756e02dd5aba1c217621c5277c700ffcf9a24ad54ea198f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-beta-m06-collapse-hierarchy.patch"
test "$(sha256sum "$rv_stage/scripts/Mission06.cpp" | cut -d' ' -f1)" = "e64721bcac733f28f684b55bad15610bf9b32447c19593811fd7c261ac95d418"
test "$(sha256sum "$rv_stage/commando/dlgevaviewertab.h" | cut -d' ' -f1)" = "64484ad39ca271ae1151312cd533cf19d2372fe8a5b92fd7981b6d75287e2a15"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-beta-eva-visible-preview-h.patch"
test "$(sha256sum "$rv_stage/commando/dlgevaviewertab.h" | cut -d' ' -f1)" = "5d8deb046c09b666c5983634b735bd88c90f368a58c974d66cc0764de98c46e7"
test "$(sha256sum "$rv_stage/commando/dlgevaviewertab.cpp" | cut -d' ' -f1)" = "db04afa8b7554d9666d92e21df0fea13283231be74591871418af9233cd5c485"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-beta-eva-visible-preview-cpp.patch"
test "$(sha256sum "$rv_stage/commando/dlgevaviewertab.cpp" | cut -d' ' -f1)" = "393a3fa1dc623ecbf4ac7fb7c5080cb0c5e6f84b6caf0dd8916c627979c1b304"
test "$(sha256sum "$rv_stage/ww3d2/part_ldr.cpp" | cut -d' ' -f1)" = "f0e3377f9fe1ea2c333461d52eb5e582320a04f18077456c2a224623669838ea"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-beta-emitter-keyframes.patch"
test "$(sha256sum "$rv_stage/ww3d2/part_ldr.cpp" | cut -d' ' -f1)" = "dde8aeefa56832d36cc992c0869ebcefa015a54e7747ae385d91651e2b8f50cb"
test "$(sha256sum "$rv_stage/ww3d2/hrawanim.cpp" | cut -d' ' -f1)" = "3d44cef18ce7fc1f13f827358e4dc61bd0b148fb6a61895a12f5d774a1810ce2"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-beta-transport-hierarchy.patch"
test "$(sha256sum "$rv_stage/ww3d2/hrawanim.cpp" | cut -d' ' -f1)" = "883efc46f47abd0bdddea38b484d329355519983aa4d2b31adcf4d81580863be"
test "$(sha256sum "$rv_stage/wwlib/rndstrng.h" | cut -d' ' -f1)" = "a995b7770eae6a2bd0f7fae4bdb6b9fcf69d883183eefc2d0999dc5d02f04098"
test "$(sha256sum "$rv_stage/combat/surfaceeffects.h" | cut -d' ' -f1)" = "dfb65d153f2c058f9a035eaa0704e3e7c010e340a27b3ae21da0ed669f76c5d3"
test "$(sha256sum "$rv_stage/combat/surfaceeffects.cpp" | cut -d' ' -f1)" = "00f3df78bb0ffd0885d0dff5a4b2a96a61c3b26b9d17e8c974fd5d6148e4d51b"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-beta-decal-pictures.patch"
test "$(sha256sum "$rv_stage/wwlib/rndstrng.h" | cut -d' ' -f1)" = "8e404829a7e1939afaaa3c6543bc0112787990d06169718549e467b96dbb8c6b"
test "$(sha256sum "$rv_stage/combat/surfaceeffects.h" | cut -d' ' -f1)" = "2b978c245aa6c97ae909b09ebd75108b2c4e246344d207a56b16013d009d11fd"
test "$(sha256sum "$rv_stage/combat/surfaceeffects.cpp" | cut -d' ' -f1)" = "15dd19e09b57410334b3b206626d9e2074dd06465ed7709e7f7047f368463653"
test "$(sha256sum "$rv_stage/wwmath/colmathline.cpp" | cut -d' ' -f1)" = "9ffba687f547d39ab2ab69beda1fd43dee989049456cc432e81180dbedfc6429"
test "$(sha256sum "$rv_stage/wwmath/tri.cpp" | cut -d' ' -f1)" = "e66a2392290e29a2bcaebb04d1ac08f721188a0f2f7d41a4ce7a40a9ff0a3b1c"
test "$(sha256sum "$rv_stage/ww3d2/mesh.cpp" | cut -d' ' -f1)" = "285146fb120b0efdf413b4f3f43fdb15963e74be1e3da748c810a7327c59f413"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwmath-beta-nearest-triangle.patch"
test "$(sha256sum "$rv_stage/wwmath/colmathline.cpp" | cut -d' ' -f1)" = "41acdb1b9c1c812eb7f378333352225f8f0653276cf74515373b020e85fb0434"
test "$(sha256sum "$rv_stage/wwmath/tri.cpp" | cut -d' ' -f1)" = "a5b00bd3d2cfe2a3bd9e518f261b702d127bca785894b1953815ca0d7d4f4d8a"
test "$(sha256sum "$rv_stage/ww3d2/mesh.cpp" | cut -d' ' -f1)" = "a7760c64ab16689c85eef35c8f00b34372cb26e1ca0ac6df222ef0c98306d08d"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.cpp" | cut -d' ' -f1)" = "bf6969a6f9c919423e0d84b43edb215def6938cdd6cbdad4912d014e6f31042c"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-beta-sample-lock.patch"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.cpp" | cut -d' ' -f1)" = "0f03719c9a1efc3b80134c0e92ab5d20b893ff1da547d9c044c440ab8c978b2c"
test "$(sha256sum "$rv_stage/wwphys/physaabtreecull.cpp" | cut -d' ' -f1)" = "5961c817dd341205e752553223ec4fda764d46fbd888725c97f01bb9d2bc7364"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-beta-weather-branches.patch"
test "$(sha256sum "$rv_stage/wwphys/physaabtreecull.cpp" | cut -d' ' -f1)" = "e0bc2737d5d3bbeb6dcf62e3749bba66c0eba9c8bb5f8eda01373fb577b9b2d9"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.cpp" | cut -d' ' -f1)" = "0f03719c9a1efc3b80134c0e92ab5d20b893ff1da547d9c044c440ab8c978b2c"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.h" | cut -d' ' -f1)" = "4d0a598658515ddc1369e9e155e3467c43dc27faa64f2e5c670e8ff9d320bc83"
test "$(sha256sum "$rv_stage/wwaudio/AudibleSound.cpp" | cut -d' ' -f1)" = "9dabb1efc7f3123146208cca7d11d79570169373896ab223f257a17695cba53e"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-beta-spatial-restore.patch"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.cpp" | cut -d' ' -f1)" = "c7c61941124d395d296453ff1c2b628d21c4cda4d1e1db47fe76b76efea5b2b4"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.h" | cut -d' ' -f1)" = "282fcd8efb14e73b4fb451820faca9b3170a276b7eb4c90a6c40cdb80ca694c0"
test "$(sha256sum "$rv_stage/wwaudio/AudibleSound.cpp" | cut -d' ' -f1)" = "b327dd79a9ebdc47a8a68815d642aec83b043e520a70153b17984a43b3b3a925"
for rv_alias in WWAudio.H wwaudio.h wwaudio.H; do
	cp -- "$rv_stage/wwaudio/WWAudio.h" "$rv_stage/wwaudio/$rv_alias"
	cmp -- "$rv_stage/wwaudio/WWAudio.h" "$rv_stage/wwaudio/$rv_alias"
done
test "$(sha256sum "$rv_stage/scripts/Mission04.cpp" | cut -d' ' -f1)" = "60f5e927ccbf95bfd8ae19d382e62223c9073b352f7a0be97292dc558fdaaaeb"
test "$(sha256sum "$rv_stage/scripts/Mission07.cpp" | cut -d' ' -f1)" = "8418b0d120b5b0d539d47336f9fa2512655d063b7e6faebcfcd3cffd4fb97236"
test "$(sha256sum "$rv_stage/scripts/Mission11.cpp" | cut -d' ' -f1)" = "6361b411e711c472af46014812b40b6f670b72f0d3ceae1e416da7f3f6129d48"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-beta-fixed-radar-targets.patch"
test "$(sha256sum "$rv_stage/scripts/Mission04.cpp" | cut -d' ' -f1)" = "9525daf5cd52dbe483ba1fc0e84822b56c62bf3e9a664a4d51f4c484710663ab"
test "$(sha256sum "$rv_stage/scripts/Mission07.cpp" | cut -d' ' -f1)" = "14a1ea340899d49c9396dc2c2fb03d51bb965d257028fa093c3800757537ad7d"
test "$(sha256sum "$rv_stage/scripts/Mission11.cpp" | cut -d' ' -f1)" = "78717ddec4f07fdeae06591bc69ae5612c5361720e8473023ad90af8ab71752e"

test "$(sha256sum "$rv_stage/ww3d2/part_buf.cpp" | cut -d' ' -f1)" = "fa641896d3bce016f0e0d116213e89cdafc89db71b7d49f63384535b1f762448"
test "$(sha256sum "$rv_stage/ww3d2/predlod.cpp" | cut -d' ' -f1)" = "f64fc4d3ca659c654169b77441d22436934571aa453af37ac8a64201584e6967"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-beta-lod-work.patch"
test "$(sha256sum "$rv_stage/ww3d2/part_buf.cpp" | cut -d' ' -f1)" = "8801479df0d598a6d99194c4c655162f7bd69ba8235be88b1f783377a9578cae"
test "$(sha256sum "$rv_stage/ww3d2/predlod.cpp" | cut -d' ' -f1)" = "30b023926b4117a178b6a18ad6ea46433f2c94d515f7f7e5be8ee74c1b789a3a"

test "$(sha256sum "$rv_stage/ww3d2/htree.h" | cut -d' ' -f1)" = "d4fdc6cc8797b8557f21fb64c9496b1f91706d5c1db29d5f2f3bf79392dce7cb"
test "$(sha256sum "$rv_stage/ww3d2/htree.cpp" | cut -d' ' -f1)" = "0f8e2178aa9a9ac527b8c1cbae16679bc25b2c9703aeb131b429ec8b2d43292d"
test "$(sha256sum "$rv_stage/ww3d2/hlod.cpp" | cut -d' ' -f1)" = "09b08cc5d21e0a07697ff8fdc5603ef66e1cd5c49a8c9a61374f74b3bf720879"
test "$(sha256sum "$rv_stage/ww3d2/pivot.h" | cut -d' ' -f1)" = "b31b0eff197490a0296b5ae86813317e0f120673801390c4225a4b66b7d6be61"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-beta-hlod-bounds.patch"
test "$(sha256sum "$rv_stage/ww3d2/htree.h" | cut -d' ' -f1)" = "cdbc528830bc06f2c4fd0c729b4cbad6e7e75f865d8e3988bdec1efae4672b53"
test "$(sha256sum "$rv_stage/ww3d2/htree.cpp" | cut -d' ' -f1)" = "1b5df88f2d20ce00dbda0bf3c84e73ef7a73f3d441db611582adb30e5c4c800f"
test "$(sha256sum "$rv_stage/ww3d2/hlod.cpp" | cut -d' ' -f1)" = "96eec5119a8f4c1a5961006e4e20bfb0b2d4171be38abc4866202b7c3139a37e"
test "$(sha256sum "$rv_stage/ww3d2/pivot.h" | cut -d' ' -f1)" = "ab5ee6ff38b1e6e322d2e4c6ac4facf8e24867a9876c83e3f62afd3864e9b34b"

test "$(sha256sum "$rv_stage/scripts/Mission11.cpp" | cut -d' ' -f1)" = "78717ddec4f07fdeae06591bc69ae5612c5361720e8473023ad90af8ab71752e"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-beta-sydney-warnings.patch"
test "$(sha256sum "$rv_stage/scripts/Mission11.cpp" | cut -d' ' -f1)" = "eb297ce7c5866d42bf10fc31cb1fbedab0cd34e4ca26f03623724c6ad2221b97"

test "$(sha256sum "$rv_stage/scripts/Mission11.cpp" | cut -d' ' -f1)" = "eb297ce7c5866d42bf10fc31cb1fbedab0cd34e4ca26f03623724c6ad2221b97"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-beta-live-escort-status.patch"
test "$(sha256sum "$rv_stage/scripts/Mission11.cpp" | cut -d' ' -f1)" = "131a36ddfa71bbd37601a5e7e53cb5c2fb5f5f8bb196c0b0a8936e2b2ffcad83"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-beta-m11-finale-loss.patch"
test "$(sha256sum "$rv_stage/scripts/Mission11.cpp" | cut -d' ' -f1)" = "39651fd8bef7ae92fa761382cbd96cab5a283668d2ac37b094627e63deeb9c86"

test "$(sha256sum "$rv_stage/wwaudio/WWAudio.cpp" | cut -d' ' -f1)" = "c7c61941124d395d296453ff1c2b628d21c4cda4d1e1db47fe76b76efea5b2b4"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-beta-startup-scope.patch"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.cpp" | cut -d' ' -f1)" = "1b9dad6bb7c2743c779aecb37114f553d81bcd43510e51dc68d903e25dd68c39"

test "$(sha256sum "$rv_stage/wwaudio/AudibleSound.h" | cut -d' ' -f1)" = "17198d29f85cdf754379fb53af791d096418aafdc1a212c09087678189d0c8ce"
test "$(sha256sum "$rv_stage/wwaudio/AudibleSound.cpp" | cut -d' ' -f1)" = "b327dd79a9ebdc47a8a68815d642aec83b043e520a70153b17984a43b3b3a925"
test "$(sha256sum "$rv_stage/wwaudio/Sound3D.cpp" | cut -d' ' -f1)" = "8feeee06fc31f788e06cd439e6264f49767cecf2481155f288c66296abe2eb4f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-beta-listener-gain.patch"
test "$(sha256sum "$rv_stage/wwaudio/AudibleSound.h" | cut -d' ' -f1)" = "c9788b6c4e51952a05bb4dfa4b695578b816b1b713e9e97154c69900a5604bd1"
test "$(sha256sum "$rv_stage/wwaudio/AudibleSound.cpp" | cut -d' ' -f1)" = "546764b99f594c03509dd0532b90610a789e39d07e1379bd76a262dcd6582055"
test "$(sha256sum "$rv_stage/wwaudio/Sound3D.cpp" | cut -d' ' -f1)" = "09c7bedbbf6e93ee9bc50e680d8a88ffd0f6bfe79b16bc96f836ce1ee8549038"

for rv_alias in AudibleSound.H audiblesound.h audiblesound.H; do
	cp -- "$rv_stage/wwaudio/AudibleSound.h" "$rv_stage/wwaudio/$rv_alias"
done

test "$(sha256sum "$rv_stage/wwaudio/SoundBuffer.cpp" | cut -d' ' -f1)" = "ecfe358ecca85da3f347d80ba912f3e5c7fa8aa254408cbd31caf56daf96784e"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-beta-private-stream-prefix.patch"
test "$(sha256sum "$rv_stage/wwaudio/SoundBuffer.cpp" | cut -d' ' -f1)" = "e9d37127625cd399b22cde673d97b44613980cfd0ab622a752e523bebab73766"

test "$(sha256sum "$rv_stage/wwlib/mixfile.cpp" | cut -d' ' -f1)" = "0de3bf8d1d3b3be8f859fe47d6ca6c8240fd59da6fe79eb7bcbaabb32108855b"
test "$(sha256sum "$rv_stage/wwlib/mixfile.h" | cut -d' ' -f1)" = "623937b0ff1758f997479075651e679e9c908ee1390064be6e1a4639cd0b8c0f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwlib-beta-mix-filename-scan.patch"
test "$(sha256sum "$rv_stage/wwlib/mixfile.cpp" | cut -d' ' -f1)" = "f193feadc9b3df552f6dd791647736005126fda6e09f2fb73aeb7771f5769ee6"
test "$(sha256sum "$rv_stage/wwlib/mixfile.h" | cut -d' ' -f1)" = "9d09417e587cc5e4e584a661bd42f30f3cbd4f593072ef33841cc2b5f12efb89"

test "$(sha256sum "$rv_stage/ww3d2/aabtree.cpp" | cut -d' ' -f1)" = "e80c6e0d00cf64211a1055f1f102af085b7096f86b48f25d8409ffd235a936ae"
test "$(sha256sum "$rv_stage/wwmath/colmathaabtri.cpp" | cut -d' ' -f1)" = "73f97867085aed4c49ac3a2255f9d71188420d7e2124cc5fa9f48df1a16e9118"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwmath-beta-overlap-normal.patch"
test "$(sha256sum "$rv_stage/ww3d2/aabtree.cpp" | cut -d' ' -f1)" = "58bd6d820d5b274a6c28d920888b3b74f6189006e71a1effd457a12860307ed7"
test "$(sha256sum "$rv_stage/wwmath/colmathaabtri.cpp" | cut -d' ' -f1)" = "1744e0dd844d5e92eee9b9b9a0570e3bffc7a75a5e791d379b1a84987aec3631"

test "$(sha256sum "$rv_stage/wwlib/hashtemplate.h" | cut -d' ' -f1)" = "d927da4b70831f4e07307211008ec03beb49a9a027cd3bfc4bade8870a61e495"
test "$(sha256sum "$rv_stage/wwtranslatedb/translatedb.cpp" | cut -d' ' -f1)" = "df4a368f5b6e2dd8b72f327f4270ada51101a5795abcb22a8cbe62387767e14a"
test "$(sha256sum "$rv_stage/combat/ccamera.cpp" | cut -d' ' -f1)" = "9bdeb0a550bf05f19c92b4cd84510b5ae7b087ad1b1a48e8a42c33cae0f284cf"
test "$(sha256sum "$rv_stage/ww3d2/animatedsoundmgr.cpp" | cut -d' ' -f1)" = "e5aa85e619bf1760bc4c2a7126b93b619c9b322e21a732c0bbebb91b58e3fab0"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwlib-stable-name-table-reload.patch"
test "$(sha256sum "$rv_stage/wwlib/hashtemplate.h" | cut -d' ' -f1)" = "10a5f44f1c1063e25ec5ae737474f97f4f1d4093275924aff55e8a22e21b84e7"
test "$(sha256sum "$rv_stage/wwtranslatedb/translatedb.cpp" | cut -d' ' -f1)" = "6359dfc83411ec87b3e52ee13d380c18eece9c4a8040893167450981be74dca3"
test "$(sha256sum "$rv_stage/combat/ccamera.cpp" | cut -d' ' -f1)" = "039d41661eb260b29a00ace96e1a0b70b6742c7a0dd251dc4a3a6f086a06580f"
test "$(sha256sum "$rv_stage/ww3d2/animatedsoundmgr.cpp" | cut -d' ' -f1)" = "9b93f57431101bcbeb84060b0542ed8bdcfad0d8128abac731bb40748e3bf745"

test "$(sha256sum "$rv_stage/wwphys/phys.h" | cut -d' ' -f1)" = "86cbc8765f0f7c106fcd65ff242e68cf854bed11883de1df064cebf202be06b4"
test "$(sha256sum "$rv_stage/wwphys/phys.cpp" | cut -d' ' -f1)" = "b954a10b20ceaac4f913293b5deec07e1c4ac8e49b74ea608db97f7aee0f0cca"
test "$(sha256sum "$rv_stage/wwphys/pscene.h" | cut -d' ' -f1)" = "c9a06297ef0f5efa23349023109e842455681f88f34b8ec7d8b18fc053b4348b"
test "$(sha256sum "$rv_stage/wwphys/pscene.cpp" | cut -d' ' -f1)" = "8b4d5eb16cbf5d779bd41d2aa81a61edb219691549124807cc77be9378982048"
test "$(sha256sum "$rv_stage/wwphys/pscene_saveload.cpp" | cut -d' ' -f1)" = "e56ec8aa910073713533c08f85ffef1c5492741e3dd5a1bd6c07744021d2e656"
test "$(sha256sum "$rv_stage/wwphys/pscene_collision.cpp" | cut -d' ' -f1)" = "33b57d4b46551bd954d47485ac518640eac065163fe9a5926dd48e7b7d796863"
test "$(sha256sum "$rv_stage/combat/WeatherMgr.cpp" | cut -d' ' -f1)" = "f5904274790f010c63c420d1aaf17a0f63699ac560a319bb40b7349ea6180715"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-weather-dynamic-groups.patch"
test "$(sha256sum "$rv_stage/wwphys/phys.h" | cut -d' ' -f1)" = "cb63c504a4ce612fad4e45de95b7832a0df769f65d836971efe9fc6392dcf32f"
test "$(sha256sum "$rv_stage/wwphys/phys.cpp" | cut -d' ' -f1)" = "34fb8aa5722b7ba1e97c55c6a3fca794263539395c2a1cfbb33746c203fa0ffd"
test "$(sha256sum "$rv_stage/wwphys/pscene.h" | cut -d' ' -f1)" = "47939ddb56f01141ae4b3e2c70e167b8f5fad86e0aba9e59f4184e7dd00b2c28"
test "$(sha256sum "$rv_stage/wwphys/pscene.cpp" | cut -d' ' -f1)" = "3648d00ed232bd9c59ef2b4f881adcd861a5cee1a71968da0b4c06cc7d89ec7f"
test "$(sha256sum "$rv_stage/wwphys/pscene_saveload.cpp" | cut -d' ' -f1)" = "b9a59fbb075c9e5cbbc0c1ffcd26b0954a029f578df1d0fda98db91403aba045"
test "$(sha256sum "$rv_stage/wwphys/pscene_collision.cpp" | cut -d' ' -f1)" = "e8710e3887f1f254d94e93bd04924a7b6b85b26e2e4136b0bd7c7966b7bbc99b"
test "$(sha256sum "$rv_stage/combat/WeatherMgr.cpp" | cut -d' ' -f1)" = "a4fdf55ec4d3889c0a5e9168cbeabf3958a3bb51c82265ecd7fd74d11b857dde"
test "$(sha256sum "$rv_stage/combat/WeatherMgr.h" | cut -d' ' -f1)" = "b3eb13d56dade7777cd35f8bb5dbe1d537f2dd620140c35e790cb4dd36364e20"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-weather-particle-order.patch"
test "$(sha256sum "$rv_stage/combat/WeatherMgr.h" | cut -d' ' -f1)" = "a4f6dbb55a68b805e9544bf1b6fe7541a1dec4ff215b83f1238770a9d9020cec"
test "$(sha256sum "$rv_stage/combat/WeatherMgr.cpp" | cut -d' ' -f1)" = "3696378633a889eba05b0660fbcf29245b57fe0140dee98996430d32f06b96f2"
cp -- "$rv_stage/combat/WeatherMgr.h" "$rv_stage/combat/weathermgr.h"

test "$(sha256sum "$rv_stage/wwphys/staticphys.cpp" | cut -d' ' -f1)" = "fd8452301d95f80ed458b3a5c991fac98b411f595fbdcc138385cba686952aa8"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-static-lookup.patch"
test "$(sha256sum "$rv_stage/wwphys/phys.h" | cut -d' ' -f1)" = "94396309f525f6906ee1732d6f982af1410729c0e87ef31b8e4ae677e0e21d0b"
test "$(sha256sum "$rv_stage/wwphys/phys.cpp" | cut -d' ' -f1)" = "a19b7abed3f7662e8267040d79f22bd1fba1420af20d67a1e85490ba3bc6f51d"
test "$(sha256sum "$rv_stage/wwphys/staticphys.cpp" | cut -d' ' -f1)" = "11492862479d017779def91be6641e52ca7c9d803cfa744177322b007fe43ac5"
test "$(sha256sum "$rv_stage/wwphys/pscene.cpp" | cut -d' ' -f1)" = "dd339251c74d26e8cf3b9df952935dbe2d65d2e41f87956d40b613b6bfb737c6"

test "$(sha256sum "$rv_stage/ww3d2/decalmsh.cpp" | cut -d' ' -f1)" = "9cec0d5dcb333181a7f3acd6e61fa44c0b50013d4332c2526c20c3b245950161"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d-decal-material-runs.patch"
test "$(sha256sum "$rv_stage/ww3d2/decalmsh.cpp" | cut -d' ' -f1)" = "6e8dc635c11fec9553057662646d7869498d6a66112472a2e3143479ae1b0312"

test "$(sha256sum "$rv_stage/scripts/Mission07.cpp" | cut -d' ' -f1)" = "14a1ea340899d49c9396dc2c2fb03d51bb965d257028fa093c3800757537ad7d"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-m07-evac-arrivals.patch"
test "$(sha256sum "$rv_stage/scripts/Mission07.cpp" | cut -d' ' -f1)" = "163a0a9586a44b28fe61f2c3bc793ba8257f8b567fb06213b0b6e1afc259e9c5"

test "$(sha256sum "$rv_stage/ww3d2/hrawanim.cpp" | cut -d' ' -f1)" = "883efc46f47abd0bdddea38b484d329355519983aa4d2b31adcf4d81580863be"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d-gdi-transport-base.patch"
test "$(sha256sum "$rv_stage/ww3d2/hrawanim.cpp" | cut -d' ' -f1)" = "47b53a7f0fe949a41e422eb213429d96c83df30ef8be9accacc5633042f051e4"

test "$(sha256sum "$rv_stage/combat/scriptcommands.cpp" | cut -d' ' -f1)" = "e9a3758139b0ceb0c9d6b78465ed22a54d9a2dc8fd196d7af121572ab0a24bbf"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-m05-gunner-head.patch"
test "$(sha256sum "$rv_stage/combat/scriptcommands.cpp" | cut -d' ' -f1)" = "4887eea3a27590637cc6b7833d4891d4b8d77fcc8b887270d40aa7c1433ba5ba"

test "$(sha256sum "$rv_stage/ww3d2/hlod.cpp" | cut -d' ' -f1)" = "96eec5119a8f4c1a5961006e4e20bfb0b2d4171be38abc4866202b7c3139a37e"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d-hlod-bounds.patch"
test "$(sha256sum "$rv_stage/ww3d2/hlod.cpp" | cut -d' ' -f1)" = "0ab97e3d888ff67c3beee2730a5548ca1b6055d1486d147f47fbc804c5dde244"

test "$(sha256sum "$rv_stage/wwaudio/WWAudio.h" | cut -d' ' -f1)" = "282fcd8efb14e73b4fb451820faca9b3170a276b7eb4c90a6c40cdb80ca694c0"
test "$(sha256sum "$rv_stage/commando/gamemenu.cpp" | cut -d' ' -f1)" = "1f79925d36d2e3d10b370f036337227e5b66177075849aa5773191d5b6b29674"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwaudio-eva-quit.patch"
test "$(sha256sum "$rv_stage/wwaudio/WWAudio.h" | cut -d' ' -f1)" = "a784199ae1871cb71b4065761c58e9efdac3fdef94a0a43ee801627156e49fc1"
test "$(sha256sum "$rv_stage/commando/gamemenu.cpp" | cut -d' ' -f1)" = "aca6ef5860655306ebc451093d434bd8b87479e10dbf3593fccaee9da7874cef"
for rv_alias in WWAudio.H wwaudio.h wwaudio.H; do
	cp -- "$rv_stage/wwaudio/WWAudio.h" "$rv_stage/wwaudio/$rv_alias"
	cmp -- "$rv_stage/wwaudio/WWAudio.h" "$rv_stage/wwaudio/$rv_alias"
done

test "$(sha256sum "$rv_stage/scripts/Mission10.cpp" | cut -d' ' -f1)" = "663ecc6fbaea7d009297560b8f8324262d1b573545085c2d6a7b64790e109f9a"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-m10-airstrip-briefing.patch"
test "$(sha256sum "$rv_stage/scripts/Mission10.cpp" | cut -d' ' -f1)" = "10aec2a875bbed29f78511af1305a59f7a0ca3417cc97b272725e996a410f091"

test "$(sha256sum "$rv_stage/scripts/mission08.cpp" | cut -d' ' -f1)" = "380b54780e33730015e24b627368266646bfbdc9cd483ef02a81cc10d6b7b0cd"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-m08-petra-escort.patch"
test "$(sha256sum "$rv_stage/scripts/mission08.cpp" | cut -d' ' -f1)" = "810e41f4d3843dcd0acb5e0b81a550d004ce08e351f5bdcc1f671ab43e6d5e60"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage/scripts" -p1 < "$rv_root/port/patches/scripts-m08-petra-controller.patch"
test "$(sha256sum "$rv_stage/scripts/mission08.cpp" | cut -d' ' -f1)" = "3fb052cc1859fb581bfecfe81fd796ea6ab35e304689ff3f24d6307175bd5161"

test "$(sha256sum "$rv_stage/combat/weapons.cpp" | cut -d' ' -f1)" = "0ee2e2fcc3885cb31b3f265394872d49787fc5996368842e5cda2213549cee0a"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-inventory-empty-save.patch"
test "$(sha256sum "$rv_stage/combat/weapons.cpp" | cut -d' ' -f1)" = "f71a86eee9c010412eeb41d57a615889891b72fc7a335ee562dad2a8ba534ae9"

# Retain the linked order while scanning boxes from crowded dynamic cells.
test "$(sha256sum "$rv_stage/wwmath/gridcull.cpp" | cut -d' ' -f1)" = "fa6f002369d6333d839a58b7f741b2372aaed20222bda104bcb3b7a0d8bc2e1b"
test "$(sha256sum "$rv_stage/wwmath/gridcull.h" | cut -d' ' -f1)" = "fa3378dea36309056f76281464192065abdb33f6946aa7a67bbf75adcaec94e7"
test "$(sha256sum "$rv_stage/wwmath/cullsys.h" | cut -d' ' -f1)" = "d8015025e4ee4d1d92730bad3918e0f99cc15425928878c5c79388d41eba019c"
test "$(sha256sum "$rv_stage/wwmath/cullsys.cpp" | cut -d' ' -f1)" = "f469cfe8dabc656c5627486c31656804ac84168731307f190c3190644e164c31"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwmath-grid-box-lists.patch"
test "$(sha256sum "$rv_stage/wwmath/gridcull.cpp" | cut -d' ' -f1)" = "a86eff0b5404236eaf1d64d0d5a5e05cc36a22bfce5cf687f95d84ab2547602e"
test "$(sha256sum "$rv_stage/wwmath/gridcull.h" | cut -d' ' -f1)" = "95b60a6bd615adee564932fe3ba59412b5ab1c013b976df251c32ce5a0cbae62"
test "$(sha256sum "$rv_stage/wwmath/cullsys.h" | cut -d' ' -f1)" = "889ce7c66973fa6b12053355cc1cee3d64d923dcc091bf2f37366ec421e1db7b"
test "$(sha256sum "$rv_stage/wwmath/cullsys.cpp" | cut -d' ' -f1)" = "255af410790cb4dede2a3e6bb895e5ac5bd2cae7fb85ac3d5abbc1aa3573cf1a"

# Use authored M08 waypaths for the two pairs of prisoners without object destinations.
test "$(sha256sum "$rv_stage/scripts/mission08.cpp" | cut -d' ' -f1)" = "3fb052cc1859fb581bfecfe81fd796ea6ab35e304689ff3f24d6307175bd5161"
test "$(sha256sum "$rv_stage/wwphys/waypath.cpp" | cut -d' ' -f1)" = "dbef93c3ca43839234e9c5aef4197b2e684baf2d3fba9e43505983537d197eb3"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-m08-prison-exits.patch"
test "$(sha256sum "$rv_stage/scripts/mission08.cpp" | cut -d' ' -f1)" = "6b233a24e726ab3de252e1ba2fdb8752e4e416d673bb3c45481bb84eb0df320e"
test "$(sha256sum "$rv_stage/wwphys/waypath.cpp" | cut -d' ' -f1)" = "269917d920c8e8df81314815efc31f9c7943a42ed35cecc99bc5190620993b7c"

test "$(sha256sum "$rv_stage/ww3d2/ddsfile.cpp" | cut -d' ' -f1)" = "d95a6ad932847ac47acd77d40e2c74f5b2c45de78993f915844c124f4fb13125"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-dds-block-rows.patch"
test "$(sha256sum "$rv_stage/ww3d2/ddsfile.cpp" | cut -d' ' -f1)" = "1f912b35ce36089bbb885b42398df21d19508cf98fef697843c6e381304c2ebb"

test "$(sha256sum "$rv_stage/ww3d2/bitmaphandler.h" | cut -d' ' -f1)" = "e5d1eb0c37a5e9a9d9221ad52b7501a21f832c28ce959a3ec944c8f56edb75cb"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-packed-bitmap-pixels.patch"
test "$(sha256sum "$rv_stage/ww3d2/bitmaphandler.h" | cut -d' ' -f1)" = "f4348c5aa5a134c905cba947d77f4e56f3dbc8a7e933509d68dc7cc25dd34469"

test "$(sha256sum "$rv_stage/ww3d2/ddsfile.cpp" | cut -d' ' -f1)" = "1f912b35ce36089bbb885b42398df21d19508cf98fef697843c6e381304c2ebb"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-dds-level-layout.patch"
test "$(sha256sum "$rv_stage/ww3d2/ddsfile.cpp" | cut -d' ' -f1)" = "c2e15f0201d0740004e45ead148a96ce92077889b15d4c9d67a3bdd663e6ca52"

test "$(sha256sum "$rv_stage/scripts/Mission10.cpp" | cut -d' ' -f1)" = "10aec2a875bbed29f78511af1305a59f7a0ca3417cc97b272725e996a410f091"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-beta-m10-gate-confirmations.patch"
test "$(sha256sum "$rv_stage/scripts/Mission10.cpp" | cut -d' ' -f1)" = "d9d2c6f4440327f22b71271f8255deb5da0ec76f00892b7bd8cf45805f5665c3"
test "$(sha256sum "$rv_stage/combat/scriptcommands.cpp" | cut -d' ' -f1)" = "4887eea3a27590637cc6b7833d4891d4b8d77fcc8b887270d40aa7c1433ba5ba"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-beta-m10-key-guidance.patch"
test "$(sha256sum "$rv_stage/scripts/Mission10.cpp" | cut -d' ' -f1)" = "d623b3847a5652de532e7e601d9f2918d228368749c189172c4d28be75e0e372"
test "$(sha256sum "$rv_stage/combat/scriptcommands.cpp" | cut -d' ' -f1)" = "d6fd86c70d3d9fe87e156c21e65d39de114c87d85ce164e99f299c1ef1d2474d"

test "$(sha256sum "$rv_stage/wwlib/bufffile.h" | cut -d' ' -f1)" = "714a37acfbfb8e53f35aca212f863fd4fcf3c94376e63bd6cb4e998ca532a880"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwlib-beta-buffered-member-fields.patch"
test "$(sha256sum "$rv_stage/wwlib/bufffile.h" | cut -d' ' -f1)" = "36afb6657f2e7318e4ffa65a76121883ca4608b861bbef3460d1ff2f77846388"

test "$(sha256sum "$rv_stage/ww3d2/ddsfile.cpp" | cut -d' ' -f1)" = "c2e15f0201d0740004e45ead148a96ce92077889b15d4c9d67a3bdd663e6ca52"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d-beta-dds-endpoints.patch"
test "$(sha256sum "$rv_stage/ww3d2/ddsfile.cpp" | cut -d' ' -f1)" = "b0c05970590c166d6f83c478b8caf5acb77c63de48dfc599b9036b07c0ea308d"

test "$(sha256sum "$rv_stage/scripts/Mission05.cpp" | cut -d' ' -f1)" = "456a34d28191d8ad7e72d7659e2adc6e67836430cc47fa5e94ca4f767903f6f6"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-beta-resistance-replies.patch"
test "$(sha256sum "$rv_stage/scripts/Mission05.cpp" | cut -d' ' -f1)" = "0ee4f863328977d2754b6545c864ba6b2dd76ee15b2337f6e5656ab164819895"

test "$(sha256sum "$rv_stage/commando/dlgtechoptions.cpp" | cut -d' ' -f1)" = "640add8a01a665ccc2834f6e01598b39295128d716cdde5d40f48560d9cf55ff"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-beta-dlgtechoptions-preferences.patch"
test "$(sha256sum "$rv_stage/commando/dlgtechoptions.cpp" | cut -d' ' -f1)" = "b67f4d228c63aeea5bbeb6ec4b0b48033a6b5dab4a564086b6ae549b67583afb"

test "$(sha256sum "$rv_stage/commando/dlgconfigaudiotab.cpp" | cut -d' ' -f1)" = "c383acfd169c463f488f82e4d11337e8ad8561051fa6e80668a529e5c490a3ae"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-beta-dlgconfigaudiotab-preferences.patch"
test "$(sha256sum "$rv_stage/commando/dlgconfigaudiotab.cpp" | cut -d' ' -f1)" = "163a4b2c475abdf71ac06f046b336d6ce2e0f429faf7f5c54432b709e957d5a0"

test "$(sha256sum "$rv_stage/commando/gamemenu.cpp" | cut -d' ' -f1)" = "aca6ef5860655306ebc451093d434bd8b87479e10dbf3593fccaee9da7874cef"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-beta-gamemenu-preferences.patch"
test "$(sha256sum "$rv_stage/commando/gamemenu.cpp" | cut -d' ' -f1)" = "2f643ed6324b5ddc0f320ff93a2bd7cfd30f8fba3fb6309dc4f5585437dc9afc"

test "$(sha256sum "$rv_stage/scripts/Mission06.cpp" | cut -d' ' -f1)" = "e64721bcac733f28f684b55bad15610bf9b32447c19593811fd7c261ac95d418"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-beta-m06-shared-objective.patch"
test "$(sha256sum "$rv_stage/scripts/Mission06.cpp" | cut -d' ' -f1)" = "8d4ea7978bb7cd357be902f88bfcfe2aaa0739bcaf65e770efa50c770f6bc8d0"

test "$(sha256sum "$rv_stage/scripts/Mission05.cpp" | cut -d' ' -f1)" = "0ee4f863328977d2754b6545c864ba6b2dd76ee15b2337f6e5656ab164819895"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-m05-m07-repeat-replies.patch"
test "$(sha256sum "$rv_stage/scripts/Mission05.cpp" | cut -d' ' -f1)" = "eb282f8069362bb6e6149f0fe262be428b3be7bfa4bf05cbbe869430de0e15da"

test "$(sha256sum "$rv_stage/scripts/mission08.cpp" | cut -d' ' -f1)" = "6b233a24e726ab3de252e1ba2fdb8752e4e416d673bb3c45481bb84eb0df320e"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-m08-prisoner-replies.patch"
test "$(sha256sum "$rv_stage/scripts/mission08.cpp" | cut -d' ' -f1)" = "14d5c1d68f80f5916f41ced0fc57cb12f45d3c04b11d5b469d0bd5031947fd79"

test "$(sha256sum "$rv_stage/wwmath/colmath.h" | cut -d' ' -f1)" = "bac552796e3e4a3dd8042e51e297168f6605cdfe7018d9c7c3f668428b51dfdd"
test "$(sha256sum "$rv_stage/wwmath/colmathfrustum.h" | cut -d' ' -f1)" = "31b1215275e743482622d7ce24a03eb8acde5946d92c4c9dd0603de7dd269d10"
test "$(sha256sum "$rv_stage/wwmath/gridcull.h" | cut -d' ' -f1)" = "95b60a6bd615adee564932fe3ba59412b5ab1c013b976df251c32ce5a0cbae62"
test "$(sha256sum "$rv_stage/wwmath/gridcull.cpp" | cut -d' ' -f1)" = "a86eff0b5404236eaf1d64d0d5a5e05cc36a22bfce5cf687f95d84ab2547602e"
test "$(sha256sum "$rv_stage/wwphys/physgridcull.cpp" | cut -d' ' -f1)" = "7c4a89dbea6a38bd2981161b8fa3ffdbd78012772bf87dc1eb1de04ffff0598b"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwmath-grid-frustum-rejection.patch"
test "$(sha256sum "$rv_stage/wwmath/colmath.h" | cut -d' ' -f1)" = "e2d1e1eb9059f454360480d315e5b9ddcfa7164816d02941196e286f089133c6"
test "$(sha256sum "$rv_stage/wwmath/colmathfrustum.h" | cut -d' ' -f1)" = "a5c4750e71dc03d5f27fbe15642595fe44e374e05ded627caf082e1d6b9d0d91"
test "$(sha256sum "$rv_stage/wwmath/gridcull.h" | cut -d' ' -f1)" = "db21c96a42dd324813acd223e380ad2b5f36f3fec2027277ec11adc2cd094b09"
test "$(sha256sum "$rv_stage/wwmath/gridcull.cpp" | cut -d' ' -f1)" = "897a4d7050ce61dc88bf597bf7a74cdff7ac055b0d9ce4d4cba2e57ba718998e"
test "$(sha256sum "$rv_stage/wwphys/physgridcull.cpp" | cut -d' ' -f1)" = "f89e71f186cda9dd6e265ab5a73e97db6fc49353227fe4c31c1d1e38ffd52424"

test "$(sha256sum "$rv_stage/combat/conversationmgr.cpp" | cut -d' ' -f1)" = "731c323d416132b7d62795dbb4b08f5a91c47ace131cb0eed2b1cf9c807f47b9"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-conversation-category-ownership.patch"
test "$(sha256sum "$rv_stage/combat/conversationmgr.cpp" | cut -d' ' -f1)" = "48f4f957aab3fd3178fd44a21843a1a8c35a48bb843510d8c377a37c88f64d62"

test "$(sha256sum "$rv_stage/ww3d2/render2dsentence.cpp" | cut -d' ' -f1)" = "9c47112435d63f96e1501c7b934f527252298049403d2b0cd960ee12849cd660"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-beta-font-page-growth.patch"
test "$(sha256sum "$rv_stage/ww3d2/render2dsentence.cpp" | cut -d' ' -f1)" = "a688bdeef0dd003b7c6e9a3f749dae096962305f8f32022c03a92d2302c9d2a3"

test "$(sha256sum "$rv_stage/wwui/editctrl.cpp" | cut -d' ' -f1)" = "d9b58c5b3d231b1f7283656ac06348fac609ce2ac89f00b6d00314e856657a4b"
test "$(sha256sum "$rv_stage/wwui/dropdownctrl.cpp" | cut -d' ' -f1)" = "d99f542f611cb77bad78315129a3c9eeff121d540f1974aa4240ff121602aabf"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwui-beta-text-and-confirm.patch"
test "$(sha256sum "$rv_stage/wwui/editctrl.cpp" | cut -d' ' -f1)" = "a8c2f73451bec9622b73573b115adf7e1974452268e47d413d4217796fcf7907"
test "$(sha256sum "$rv_stage/wwui/dropdownctrl.cpp" | cut -d' ' -f1)" = "1dabcece6ec28c62e8d043f7ed5202448e320cf9bd672bcd0bbdf535a7ebc11f"

test "$(sha256sum "$rv_stage/combat/messagewindow.cpp" | cut -d' ' -f1)" = "3523404984b921aa27de22841a89884fedf8eb93c5761269d23af617c0784139"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-beta-message-window-resolution.patch"
test "$(sha256sum "$rv_stage/combat/messagewindow.cpp" | cut -d' ' -f1)" = "032a7a938372b373cc56e3544874bf19b536b36a8ac10ebebe790401d392d35c"

test "$(sha256sum "$rv_stage/wwui/buttonctrl.cpp" | cut -d' ' -f1)" = "aecf71baa8eab64adc30d4634729efce20ccf9666901925bc8919d00a231ab5b"
test "$(sha256sum "$rv_stage/wwui/dialogtext.cpp" | cut -d' ' -f1)" = "bc81da8973411ef05a058616024372738a964f26fa264624120c59734cff07d4"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwui-beta-glow-labels.patch"
test "$(sha256sum "$rv_stage/wwui/buttonctrl.cpp" | cut -d' ' -f1)" = "b727b8d81924195faea3169f1e691621b2d3725946eb80fe98d1687595e733bf"
test "$(sha256sum "$rv_stage/wwui/dialogtext.cpp" | cut -d' ' -f1)" = "ad3a7aa50f6a9190587fe490dd31d7c65a51c908459419ba2cd7920b6a474417"

test "$(sha256sum "$rv_stage/scripts/Mission03.cpp" | cut -d' ' -f1)" = "0e9adf0861843ca9f175b6477fe746cba464a4bc9db7824a66c4fe09331ba680"
test "$(sha256sum "$rv_stage/scripts/Mission05.cpp" | cut -d' ' -f1)" = "eb282f8069362bb6e6149f0fe262be428b3be7bfa4bf05cbbe869430de0e15da"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-beta-m03-m05-interactions.patch"
test "$(sha256sum "$rv_stage/scripts/Mission03.cpp" | cut -d' ' -f1)" = "963e476a051f42fa491c9a2b922d6e849840d8833f843be59eab9becfb9a2f94"
test "$(sha256sum "$rv_stage/scripts/Mission05.cpp" | cut -d' ' -f1)" = "aca421d2a2731a4876555e672adf4e795b70eaae48592cac8975cee9b8dd9795"

test "$(sha256sum "$rv_stage/commando/dlgcontrols.h" | cut -d' ' -f1)" = "0009375c19c9dcefb18086d3fb2ab1504015e170ed30adec9c8ff64cc1e2dfcd"
test "$(sha256sum "$rv_stage/commando/dlgcontrols.cpp" | cut -d' ' -f1)" = "9259be2c07a5526a5c43c89d0abc1f2533bfd32c51a32c5de20af435841f77fe"
test "$(sha256sum "$rv_stage/commando/dlgcontrolslisttab.cpp" | cut -d' ' -f1)" = "d4789ac937bb56f3576166f3e98d317035eb9f3e68b409345624ca2cba72994a"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-beta-rebind-settings.patch"
test "$(sha256sum "$rv_stage/commando/dlgcontrols.h" | cut -d' ' -f1)" = "0ac49c7ecfe88055174bf0bcdcb8d6d951546a21cd37abe36e33c128be04111e"
test "$(sha256sum "$rv_stage/commando/dlgcontrols.cpp" | cut -d' ' -f1)" = "3c5d507cf4777da8fb3f16dfe4fbbbb12ef66059e5788c9484042a9fb63522b0"
test "$(sha256sum "$rv_stage/commando/dlgcontrolslisttab.cpp" | cut -d' ' -f1)" = "f57d3f94df6d7136fb35548abc4e0e22d03d77baae94891a08ddaf9a0e0ba151"
test "$(sha256sum "$rv_stage/wwmath/colmath.h" | cut -d' ' -f1)" = "e2d1e1eb9059f454360480d315e5b9ddcfa7164816d02941196e286f089133c6"
test "$(sha256sum "$rv_stage/wwmath/colmathaabox.cpp" | cut -d' ' -f1)" = "96404fd26dcd550ee2b62d20bfd8df482a7ff62672f269e84c62881ee12b2f59"
test "$(sha256sum "$rv_stage/wwphys/physaabtreecull.cpp" | cut -d' ' -f1)" = "e0bc2737d5d3bbeb6dcf62e3749bba66c0eba9c8bb5f8eda01373fb577b9b2d9"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-static-ray-boxes.patch"
test "$(sha256sum "$rv_stage/wwmath/colmath.h" | cut -d' ' -f1)" = "e04ae585655455bd8b7d425ce9fe02a67addecde29ef8632fda0431b04c961b0"
test "$(sha256sum "$rv_stage/wwmath/colmathaabox.cpp" | cut -d' ' -f1)" = "3ff11241faa22de8ad1dfa5c3260cb1b836ddccecf3de7ef252b36375ad9607f"
test "$(sha256sum "$rv_stage/wwphys/physaabtreecull.cpp" | cut -d' ' -f1)" = "8ba753a657f381120096496186c96e39d1cfda0a96983f384c73b87b29bdecd7"
test "$(sha256sum "$rv_stage/ww3d2/mesh.cpp" | cut -d' ' -f1)" = "a7760c64ab16689c85eef35c8f00b34372cb26e1ca0ac6df222ef0c98306d08d"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-mesh-ray-stack.patch"
test "$(sha256sum "$rv_stage/ww3d2/mesh.cpp" | cut -d' ' -f1)" = "683e009fa6869916a8c7abb03d8ea69b18d316d28ec9ef81fcb83a401c0e61d2"

test "$(sha256sum "$rv_stage/combat/scriptzone.cpp" | cut -d' ' -f1)" = "8dbcc96f4803707bced42624b7a9bc0ff2a0b04f14e9b131b3cc8966a618afa2"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-scriptzone-frame-time.patch"
test "$(sha256sum "$rv_stage/combat/scriptzone.cpp" | cut -d' ' -f1)" = "4dd69bb8ae3270af6eaa1c2e021dab7a0b450021f5cd7135ca9bcabc89813c38"

test "$(sha256sum "$rv_stage/wwmath/gridcull.cpp" | cut -d' ' -f1)" = "897a4d7050ce61dc88bf597bf7a74cdff7ac055b0d9ce4d4cba2e57ba718998e"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwmath-grid-list-bounds.patch"
test "$(sha256sum "$rv_stage/wwmath/gridcull.cpp" | cut -d' ' -f1)" = "26f580ec1a88ed464bca8f50059a5df776091b2ce2972b0cbf9b1fe46e9efdda"

test "$(sha256sum "$rv_stage/ww3d2/hanim.h" | cut -d' ' -f1)" = "1889bb525d4db952339adf57279faed6eecdad866f71480482df0c925df242cd"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-raw-pose-identity.patch"
test "$(sha256sum "$rv_stage/ww3d2/hanim.h" | cut -d' ' -f1)" = "0d2a654f97c742c7516c8f96ccfd370e84efa828281bff49c0d976f880b29fca"

test "$(sha256sum "$rv_stage/ww3d2/hrawanim.cpp" | cut -d' ' -f1)" = "47b53a7f0fe949a41e422eb213429d96c83df30ef8be9accacc5633042f051e4"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-raw-pose-lifetime.patch"
test "$(sha256sum "$rv_stage/ww3d2/hrawanim.cpp" | cut -d' ' -f1)" = "5ad6672ad2fbe7a951a9b6a023fd1ae01d7eced73453ebcc368f02a9085e00bc"

test "$(sha256sum "$rv_stage/ww3d2/htree.cpp" | cut -d' ' -f1)" = "1b5df88f2d20ce00dbda0bf3c84e73ef7a73f3d441db611582adb30e5c4c800f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-shared-raw-pose.patch"
test "$(sha256sum "$rv_stage/ww3d2/htree.cpp" | cut -d' ' -f1)" = "9a7c9ddec9c1e8806348b0bd99aa05a96662f93b5eab8eb0d1014d1af6dca6b9"

test "$(sha256sum "$rv_stage/wwlib/binheap.h" | cut -d' ' -f1)" = "704258788e07b091c3cb780e1607515ddb3bf9162457fe51bd705a17ea070bff"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwlib-path-heap-membership.patch"
test "$(sha256sum "$rv_stage/wwlib/binheap.h" | cut -d' ' -f1)" = "75e841e3ae8f290a5bc73e07299b68eb8d13b822480891e85edd8dc96bf2cab7"

test "$(sha256sum "$rv_stage/combat/gameobjmanager.cpp" | cut -d' ' -f1)" = "56503679c6b00aaa6d8ae2a7ddfcd69ec5185b3a212b8b5d027de57f310f18f4"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-pickup-tick.patch"
test "$(sha256sum "$rv_stage/combat/gameobjmanager.cpp" | cut -d' ' -f1)" = "363b90e3bd6c599486a77f4abe9ce354b77493101b9cd55049c571917ca71f7e"

test "$(sha256sum "$rv_stage/combat/smartgameobj.cpp" | cut -d' ' -f1)" = "427449b6b497dd635b9d16fe966956efd5c82db8c0e871124d67555cd5d22809"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-pickup-list-membership.patch"
test "$(sha256sum "$rv_stage/combat/smartgameobj.cpp" | cut -d' ' -f1)" = "cd1ea1477cf0a5c8388fd1f8e7bf635c51aead84299ad27edf8ab2700166433a"

test "$(sha256sum "$rv_stage/combat/soldier.cpp" | cut -d' ' -f1)" = "67cc91c50af09b61ddfa824dca1e34f361009c9bae71163f9fb79b10f256f92b"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-pickup-control-owner.patch"
test "$(sha256sum "$rv_stage/combat/soldier.cpp" | cut -d' ' -f1)" = "7e727955ac49966762c88730109282a8e5f99488843c6a5fa02ccf6e1f5bb472"

test "$(sha256sum "$rv_stage/combat/powerup.cpp" | cut -d' ' -f1)" = "b1a26bb387335db100cf6afbbfa118fa693de6fc4c8aecbfa62651eb4cdfcd5c"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-pickup-order.patch"
test "$(sha256sum "$rv_stage/combat/powerup.cpp" | cut -d' ' -f1)" = "77b82abcf7b712047e1410ec08932711d6a922e520570fd3b7e8a8072421e393"

test "$(sha256sum "$rv_stage/wwphys/phys3.cpp" | cut -d' ' -f1)" = "a6c17d9cb3c5c390d5b06e64b17ebc964c470fcd5bc11ca9616870e731892093"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-history-assignment.patch"
test "$(sha256sum "$rv_stage/wwphys/phys3.cpp" | cut -d' ' -f1)" = "51fa20f7fccffa9c9ced871386530d647abed23478e9aef0ad3aa02b79b7b1b7"

test "$(sha256sum "$rv_stage/ww3d2/dazzle.cpp" | cut -d' ' -f1)" = "927bd4d371881e1c6cb2482cc0f994e02d95eab8313bbb9f17201c2d7b074547"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-dazzle-pair.patch"
test "$(sha256sum "$rv_stage/ww3d2/dazzle.cpp" | cut -d' ' -f1)" = "a8b0fa95e8969f9aa787ed0485eb9938adfdb7418fd7b0d94dab2da7b06e697f"

test "$(sha256sum "$rv_stage/combat/action.cpp" | cut -d' ' -f1)" = "68e6a160237f4a08a007505ea34c5a4fdb4349ff2ae959b6172de9fd631802c3"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-logan-observer-format.patch"
test "$(sha256sum "$rv_stage/combat/action.cpp" | cut -d' ' -f1)" = "d0d163c1e476036b06b4f57db532d67132834eb12ed825f2191e28524e851934"

test "$(sha256sum "$rv_stage/commando/buildnum.cpp" | cut -d' ' -f1)" = "3ed54e0a54cb2e9931af05d8421ce361bd6b75199533d12538cad596627f3efd"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-build-format.patch"
test "$(sha256sum "$rv_stage/commando/buildnum.cpp" | cut -d' ' -f1)" = "8ea18c7f5fc470a8e4715a488f1145a331e3257b983c58ddeba86b221fe3e95c"

test "$(sha256sum "$rv_stage/wwnet/netutil.cpp" | cut -d' ' -f1)" = "c49a6e705a1b4c0667acc00576bc8cff6f793eab7fa95a41eb2d6a710476c73b"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwnet-address-format.patch"
test "$(sha256sum "$rv_stage/wwnet/netutil.cpp" | cut -d' ' -f1)" = "173c676a592054613ce95160f36815df6dcbf8de10a03a8d11960dd7cf8cf70f"

test "$(sha256sum "$rv_stage/wwmath/gridcull.cpp" | cut -d' ' -f1)" = "26f580ec1a88ed464bca8f50059a5df776091b2ce2972b0cbf9b1fe46e9efdda"
test "$(sha256sum "$rv_stage/wwmath/gridcull.h" | cut -d' ' -f1)" = "db21c96a42dd324813acd223e380ad2b5f36f3fec2027277ec11adc2cd094b09"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwmath-growing-grid-bounds.patch"
test "$(sha256sum "$rv_stage/wwmath/gridcull.cpp" | cut -d' ' -f1)" = "acefe9e88a292646e20dd1e88ae157a348ba8ff3717f1956dd9fec3446783283"
test "$(sha256sum "$rv_stage/wwmath/gridcull.h" | cut -d' ' -f1)" = "23b26e67c18062c7c8a7b66c968b34c9f2056c0998f0a8c004c931ca0f222a78"

test "$(sha256sum "$rv_stage/wwphys/pscene.cpp" | cut -d' ' -f1)" = "dd339251c74d26e8cf3b9df952935dbe2d65d2e41f87956d40b613b6bfb737c6"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-scene-scope-cost.patch"
test "$(sha256sum "$rv_stage/wwphys/pscene.cpp" | cut -d' ' -f1)" = "7cca3f77c00326c4caacb852950e7ed7484439fd2f6ac5eb00675bfca93acd8a"

test "$(sha256sum "$rv_stage/ww3d2/hlod.cpp" | cut -d' ' -f1)" = "0ab97e3d888ff67c3beee2730a5548ca1b6055d1486d147f47fbc804c5dde244"
test "$(sha256sum "$rv_stage/ww3d2/hlod.h" | cut -d' ' -f1)" = "4a2a2ad33aef565c64eaad7c1486efd3aaf0bb5495d3436a0ae97bd8774f286c"
test "$(sha256sum "$rv_stage/ww3d2/meshgeometry.cpp" | cut -d' ' -f1)" = "eb12d5ced4f6ede1a9b0313819bdc75a6f2b1f8ac821598d752c2d1dfb073caa"
test "$(sha256sum "$rv_stage/ww3d2/meshgeometry.h" | cut -d' ' -f1)" = "5e3c05237e938bc752a7ece0324f73631a0799d7cb1701e50a0c891cc6ee482a"
test "$(sha256sum "$rv_stage/ww3d2/mesh.cpp" | cut -d' ' -f1)" = "683e009fa6869916a8c7abb03d8ea69b18d316d28ec9ef81fcb83a401c0e61d2"
test "$(sha256sum "$rv_stage/ww3d2/rendobj.h" | cut -d' ' -f1)" = "37952ce319a6dc59dc1ef9c5b34e65bfc2eb053dd430eb005ef7cc182fd7a7e2"
test "$(sha256sum "$rv_stage/ww3d2/rendobj.cpp" | cut -d' ' -f1)" = "ce45c0d3ac583aa5f1c4aea6af1d1a8b3a3fae4dc5e7dd2015393766ce48f2e8"
test "$(sha256sum "$rv_stage/ww3d2/coltest.h" | cut -d' ' -f1)" = "90a80a340b856b7014ba489fe66586b0db2c84fb109fdffaef1df10a32a9a106"
test "$(sha256sum "$rv_stage/ww3d2/meshmdlio.cpp" | cut -d' ' -f1)" = "509a6f7acee80d665d1f33c1efbc0855139644dd81d10838fc2e3cd72523af16"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-pose-mesh-rays.patch"
test "$(sha256sum "$rv_stage/ww3d2/hlod.cpp" | cut -d' ' -f1)" = "96138de0d691ecea9c3ce3199b1202c1f6f4b42920b31f5020a75b8b7278e4fa"
test "$(sha256sum "$rv_stage/ww3d2/hlod.h" | cut -d' ' -f1)" = "6b2d69fd1c7dc96ad5c510862f6d9f4f5c677f20656ab661756e601ad46920e4"
test "$(sha256sum "$rv_stage/ww3d2/meshgeometry.cpp" | cut -d' ' -f1)" = "d80c18de3364d6f80eec7f6605828fe9a3250a2905043c6ffa7f078e439f23b3"
test "$(sha256sum "$rv_stage/ww3d2/meshgeometry.h" | cut -d' ' -f1)" = "b931dc50796626ce642d3bba313ab80e96580e78d39c69e27006c1155f476efd"
test "$(sha256sum "$rv_stage/ww3d2/mesh.cpp" | cut -d' ' -f1)" = "22bbe15e91928852db23aca80a6eea0544f2742fceada22f27997fc3aff75ccb"
test "$(sha256sum "$rv_stage/ww3d2/rendobj.h" | cut -d' ' -f1)" = "ea7941921e158ccfd98713ec38f44ec5bdb4acf3041c3b75c55c52e407253776"
test "$(sha256sum "$rv_stage/ww3d2/rendobj.cpp" | cut -d' ' -f1)" = "2e4234727fcc75481280bcfc581af82d21adf112681fe94ac8b4f864c0d506b1"
test "$(sha256sum "$rv_stage/ww3d2/coltest.h" | cut -d' ' -f1)" = "3974d43df729cf7fa5e2a10cd9827feedcb0ebd8baaf88adfd24d06cfc5f7275"
test "$(sha256sum "$rv_stage/ww3d2/meshmdlio.cpp" | cut -d' ' -f1)" = "1cf70197d5ace070569a449bdc8a402fba823a0f1430093d84620088ad5a9fb6"

test "$(sha256sum "$rv_stage/commando/netinterface.cpp" | cut -d' ' -f1)" = "ef160bd2dbb045b8d0a8b75b78b53ebdbf59257feb24e7f42bc31b810262b5ac"
test "$(sha256sum "$rv_stage/commando/dlgmplangamelist.cpp" | cut -d' ' -f1)" = "010c4a6a0b452f3087d200afcb9932770d026e75750dbb131d23b64c2e2bb76d"
test "$(sha256sum "$rv_stage/commando/lanchat.cpp" | cut -d' ' -f1)" = "7418d87c1fc3781aefe5335938dd6ff7ad18fd867dfd29705d0a20c76a6250ad"
test "$(sha256sum "$rv_stage/wwnet/netutil.cpp" | cut -d' ' -f1)" = "173c676a592054613ce95160f36815df6dcbf8de10a03a8d11960dd7cf8cf70f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-lan-presence.patch"
test "$(sha256sum "$rv_stage/commando/netinterface.cpp" | cut -d' ' -f1)" = "6159bf799ee031aca1dfad6c5cfe31560e915199e9013420e166e2d8d5ec74b6"
test "$(sha256sum "$rv_stage/commando/dlgmplangamelist.cpp" | cut -d' ' -f1)" = "01f55a72652c183f7852034275aedd3698f58d38ccca0c8932aad38575e089f8"
test "$(sha256sum "$rv_stage/commando/lanchat.cpp" | cut -d' ' -f1)" = "d6a99e934f685612eec16273fa61810043db5c76307073a6e5a5de71b60b1302"
test "$(sha256sum "$rv_stage/wwnet/netutil.cpp" | cut -d' ' -f1)" = "250ba11108841561d0dd15a99d76bb0e42d507a37fed0fd7fd7b58f169a70ec3"

test "$(sha256sum "$rv_stage/commando/dlgmplangamelist.cpp" | cut -d' ' -f1)" = "01f55a72652c183f7852034275aedd3698f58d38ccca0c8932aad38575e089f8"
test "$(sha256sum "$rv_stage/commando/lanchat.cpp" | cut -d' ' -f1)" = "d6a99e934f685612eec16273fa61810043db5c76307073a6e5a5de71b60b1302"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-lan-connect.patch"
test "$(sha256sum "$rv_stage/commando/dlgmplangamelist.cpp" | cut -d' ' -f1)" = "5c5533d86c32ce570d728f05e9a5d0401f1d7ae5bae66b31b5b7d0d294a7e36d"
test "$(sha256sum "$rv_stage/commando/lanchat.cpp" | cut -d' ' -f1)" = "c1ddb69112478a62b113f31c7f6db7f73e401ce96d5c51b0c5ff57fb6d5474cf"

test "$(sha256sum "$rv_stage/combat/staticnetworkobject.cpp" | cut -d' ' -f1)" = "8b944bb48693e675d85d6f49de18d7bda269a46415e1121be47a8964bbe6ade9"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-lan-doors.patch"
test "$(sha256sum "$rv_stage/combat/staticnetworkobject.cpp" | cut -d' ' -f1)" = "fc17231b7f6aa314c51d78d8ed765ba2c18ee4903b7007f0c2fa821e3ee15e60"

test "$(sha256sum "$rv_stage/combat/basecontroller.cpp" | cut -d' ' -f1)" = "150b0aa7fc281e3d5d607c330d967ee0d1df489f5323eea2aadc1108fc95628b"
test "$(sha256sum "$rv_stage/combat/vehicle.cpp" | cut -d' ' -f1)" = "e0bde5189b824336c0c8f1b16f49f136850185a02e8a8194030128ddfc7bc137"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-lan-damage-announcements.patch"
test "$(sha256sum "$rv_stage/combat/basecontroller.cpp" | cut -d' ' -f1)" = "de4ec3c32ce65643830c1dde4a54f962ca4da725b0a1a7e95363380c681c09a3"
test "$(sha256sum "$rv_stage/combat/vehicle.cpp" | cut -d' ' -f1)" = "d9d9384067173826508a7ffb4b1ac1624726654fafd05e30ba8004ee084c5a91"

test "$(sha256sum "$rv_stage/commando/dlgcncwinscreen.cpp" | cut -d' ' -f1)" = "21c344ae5bfaa1917fc71d8323db3a3f507a1c0db851fe94ef2b85b128d16a8d"
test "$(sha256sum "$rv_stage/commando/lanchat.cpp" | cut -d' ' -f1)" = "c1ddb69112478a62b113f31c7f6db7f73e401ce96d5c51b0c5ff57fb6d5474cf"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-lan-results.patch"
test "$(sha256sum "$rv_stage/commando/dlgcncwinscreen.cpp" | cut -d' ' -f1)" = "4ad5808b3d6c3a81b29136e7b514779f7d7eda7d8ded57b067af0cb950f0d8bd"
test "$(sha256sum "$rv_stage/commando/lanchat.cpp" | cut -d' ' -f1)" = "220a8bc5d3b333ee1a7416bdffa0a09dd0da6136203eb02e4b10916340506752"

test "$(sha256sum "$rv_stage/commando/god.cpp" | cut -d' ' -f1)" = "c5a2b93e4a56a91e92b159f9475eb46535c7df5733cd439109abe4d6af055ba1"
test "$(sha256sum "$rv_stage/commando/dlgmainmenu.cpp" | cut -d' ' -f1)" = "945c90564d6ad984f012e44e8cb5ab5fa46fbb24dd2e5584358154033a9f18ab"
test "$(sha256sum "$rv_stage/commando/dlgmplanhostoptions.cpp" | cut -d' ' -f1)" = "2e1c6ed568fa5dae33a94dbadcd0bf564108d95f8cc33726ef25bbf2b92329f3"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-match-bots.patch"
test "$(sha256sum "$rv_stage/commando/god.cpp" | cut -d' ' -f1)" = "3145a7c6559ce05c1d3f4f2bce07b07f8d3786c8ef97cd3a9e515f9bef7d041c"
test "$(sha256sum "$rv_stage/commando/dlgmainmenu.cpp" | cut -d' ' -f1)" = "7fa1374746c04b55b5e84e92c3cd97c5a8c79dadcc876b793b978e6525e098e1"
test "$(sha256sum "$rv_stage/commando/dlgmplanhostoptions.cpp" | cut -d' ' -f1)" = "b17304c8b3391728833b1ecff63cb7a6da5c21eec728a28c556080cbe177f3a8"

test "$(sha256sum "$rv_stage/wwphys/pscene.cpp" | cut -d' ' -f1)" = "7cca3f77c00326c4caacb852950e7ed7484439fd2f6ac5eb00675bfca93acd8a"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-initialize-projector-state.patch"
test "$(sha256sum "$rv_stage/wwphys/pscene.cpp" | cut -d' ' -f1)" = "410572296ffff311f842fc1ff0119319f3731268b4093fa1c4fa5655cc8adc6f"

test "$(sha256sum "$rv_stage/commando/dlgmplanhostoptions.h" | cut -d' ' -f1)" = "8d795641b0d400c032ea97496c206794a052b38a2e9edc34e2ecef7477218478"
test "$(sha256sum "$rv_stage/commando/dlgmplanhostoptions.cpp" | cut -d' ' -f1)" = "b17304c8b3391728833b1ecff63cb7a6da5c21eec728a28c556080cbe177f3a8"
test "$(sha256sum "$rv_stage/commando/dlgmainmenu.cpp" | cut -d' ' -f1)" = "7fa1374746c04b55b5e84e92c3cd97c5a8c79dadcc876b793b978e6525e098e1"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-lan-inline-host-options.patch"
test "$(sha256sum "$rv_stage/commando/dlgmplanhostoptions.h" | cut -d' ' -f1)" = "fab93f7769132c02f5db107a1a2ea123ed6149a30391b73d153b424b42a793f5"
test "$(sha256sum "$rv_stage/commando/dlgmplanhostoptions.cpp" | cut -d' ' -f1)" = "bad410e61f342db3f717ec3640e318cbb3aa872da538677b18595672d77e04ad"
test "$(sha256sum "$rv_stage/commando/dlgmainmenu.cpp" | cut -d' ' -f1)" = "fe1cff1c14db5faf8d3ff2eab86fea06de0656bc0258b0199e640c707460c1f9"

test "$(sha256sum "$rv_stage/combat/building.h" | cut -d' ' -f1)" = "5b5af215d0f7841e38d1908892a8b7ebd6fa5b0e5d7930677c84b203a1f0f939"
test "$(sha256sum "$rv_stage/combat/building.cpp" | cut -d' ' -f1)" = "01accc4d25a4383dd2cf7724bdb748e4b83a68033bb0c5cb1ca292ffbdf36f4a"
test "$(sha256sum "$rv_stage/combat/vehicle.h" | cut -d' ' -f1)" = "2cc37c5633969cb0bedc3282ab12ebcf9bc0592e48a8e4eec877916a7c6e383b"
test "$(sha256sum "$rv_stage/combat/vehicle.cpp" | cut -d' ' -f1)" = "d9d9384067173826508a7ffb4b1ac1624726654fafd05e30ba8004ee084c5a91"
test "$(sha256sum "$rv_stage/commando/sctextobj.cpp" | cut -d' ' -f1)" = "fa1bda723bb47e518e47cc8c4c3a8ce54af0ee363e2d8bcc16f0c6b357820785"
test "$(sha256sum "$rv_stage/commando/player.cpp" | cut -d' ' -f1)" = "6b6cd3af13ed3f4541e3f85c3ca5a8115581013cd36d1e3d6cf2c0e333fd4851"
test "$(sha256sum "$rv_stage/combat/basecontroller.cpp" | cut -d' ' -f1)" = "de4ec3c32ce65643830c1dde4a54f962ca4da725b0a1a7e95363380c681c09a3"
test "$(sha256sum "$rv_stage/commando/messages.cpp" | cut -d' ' -f1)" = "a12b0b088d1d8800e802c09d1bd4edc3d91d1393cff2b4e5bc61e055773ff8b8"
test "$(sha256sum "$rv_stage/combat/doors.cpp" | cut -d' ' -f1)" = "bf806e93e03a96ae8bb4d2b22cf1f6841fa80cdbfec91039ea4478f6bcc85aa7"
test "$(sha256sum "$rv_stage/commando/gamedata.cpp" | cut -d' ' -f1)" = "e65df8ae527bada8c802c35241b2b1beada578b7602830c5591864fe0f3347c7"
test "$(sha256sum "$rv_stage/combat/soldier.cpp" | cut -d' ' -f1)" = "7e727955ac49966762c88730109282a8e5f99488843c6a5fa02ccf6e1f5bb472"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-lan-team-helpers.patch"
test "$(sha256sum "$rv_stage/combat/building.h" | cut -d' ' -f1)" = "c2c455d0c178aae9bf57b4abfaf93ce42499b72aaadd822439cb7eadf37df0f2"
test "$(sha256sum "$rv_stage/combat/building.cpp" | cut -d' ' -f1)" = "63ef043d76b3b2f3a42b68a9a6b6d4d2808386739e5f4386de26488a30f6ba4c"
test "$(sha256sum "$rv_stage/combat/vehicle.h" | cut -d' ' -f1)" = "fb6af4e67908ec86d0e4d725825859e575efcd133bb7e6ca451b1e2b8c751bf6"
test "$(sha256sum "$rv_stage/combat/vehicle.cpp" | cut -d' ' -f1)" = "77e8d0e64669f843532b5e77c6ff422a36d0bb30c93c86a813ca777c3322219c"
test "$(sha256sum "$rv_stage/commando/sctextobj.cpp" | cut -d' ' -f1)" = "ffd02d35cda7380331dd28849e8f1ac571d0e95a671f255acb9979d3c1d2ee8b"
test "$(sha256sum "$rv_stage/commando/player.cpp" | cut -d' ' -f1)" = "2298c66305938630be606ff00c9557a63dba17b9351e7fa8d6b03f72b1930315"
test "$(sha256sum "$rv_stage/combat/basecontroller.cpp" | cut -d' ' -f1)" = "f0e07d850e9697d28a91a1f1930eceff170b75fb50f0735cbbc967b3b4a2e90d"
test "$(sha256sum "$rv_stage/commando/messages.cpp" | cut -d' ' -f1)" = "cf0ffb7c70d53e08baf2d66c29b3c1d54e0e76a2a86624f1aa942b05a50c5498"
test "$(sha256sum "$rv_stage/combat/doors.cpp" | cut -d' ' -f1)" = "a91566071a9ee58bfc093fb224414d6fb7f6c653b24e49c685e9bad4c7fc1359"
test "$(sha256sum "$rv_stage/commando/gamedata.cpp" | cut -d' ' -f1)" = "3b8e300a1fa4856fb7eb69d71989c93baf8e7c953eeed0c1a27d4978a09ccee6"
test "$(sha256sum "$rv_stage/combat/soldier.cpp" | cut -d' ' -f1)" = "3d3289e6791505a18a70e75b38e1861ba116cad2fd597287ad0f53e48ca896af"

test "$(sha256sum "$rv_stage/wwphys/Path.cpp" | cut -d' ' -f1)" = "8b1d44c2dcbfd65c89273a0db635553052c431e088895f1ac7963836164ef20e"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-waypath-portal-pairs.patch"
test "$(sha256sum "$rv_stage/wwphys/Path.cpp" | cut -d' ' -f1)" = "59b2bee381d33391fef381163a784e5979f2b298db386ebdc7ccfff22cbc9284"

# Controller confirmation in Practice and LAN. Balance bot roles on exact ties.
test "$(sha256sum "$rv_stage/commando/DlgMPTeamSelect.cpp" | cut -d' ' -f1)" = "b484008fd44bf6f17add519475248ca5d8f704a5ec2cdda3dd6c4f21b67045df"
test "$(sha256sum "$rv_stage/commando/DlgMPTeamSelect.h" | cut -d' ' -f1)" = "a16e6020e5f79bf2c9b338a00824d8c5233fc8fc41c021316bd5f0037ee5e7a7"
test "$(sha256sum "$rv_stage/commando/gamedata.cpp" | cut -d' ' -f1)" = "3b8e300a1fa4856fb7eb69d71989c93baf8e7c953eeed0c1a27d4978a09ccee6"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-practice-team-confirm.patch"
test "$(sha256sum "$rv_stage/commando/DlgMPTeamSelect.cpp" | cut -d' ' -f1)" = "6fcd0498be31ec459b4b378734670303a253a2e7f46083663037320db63368f5"
test "$(sha256sum "$rv_stage/commando/DlgMPTeamSelect.h" | cut -d' ' -f1)" = "a6aee6e9f8deaf4c51b497ca2a89271db6a8e4e6ffb6ef20e94a19c7c31a8996"
test "$(sha256sum "$rv_stage/commando/gamedata.cpp" | cut -d' ' -f1)" = "d9285e722b9a7c6cc3506d7a088e28d29c57d9f5b3a238402e64fbda2203a40f"

# Cache portal spans, mark disconnected destinations on load and compact the solver.
test "$(sha256sum "$rv_stage/wwlib/binheap.h" | cut -d' ' -f1)" = "75e841e3ae8f290a5bc73e07299b68eb8d13b822480891e85edd8dc96bf2cab7"
test "$(sha256sum "$rv_stage/wwphys/Path.cpp" | cut -d' ' -f1)" = "59b2bee381d33391fef381163a784e5979f2b298db386ebdc7ccfff22cbc9284"
test "$(sha256sum "$rv_stage/wwphys/PathNode.h" | cut -d' ' -f1)" = "4a8ff3f521aaf772d46067040ddda6d93c8e643865488f0b0eaf9b5d7a68126d"
test "$(sha256sum "$rv_stage/wwphys/Pathfind.cpp" | cut -d' ' -f1)" = "84b2bcd36e913e78657c8bdf7e4ec43479e8ef577f8cc9a9e0014e09f2297f27"
test "$(sha256sum "$rv_stage/wwphys/Pathfind.h" | cut -d' ' -f1)" = "cd1aaabfa1baa40f641d138a3cc64b9c9b0b1342201c6b39645e1b85d7a634c8"
test "$(sha256sum "$rv_stage/wwphys/PathfindPortal.cpp" | cut -d' ' -f1)" = "11727c564025a4ce0786113698edcedc8d80580a13a75eec009c6e903260803a"
test "$(sha256sum "$rv_stage/wwphys/PathfindPortal.h" | cut -d' ' -f1)" = "ce322b5873a9a936431776b9edfc0b436bbf80ec7ec52aac8059453017c4f849"
test "$(sha256sum "$rv_stage/wwphys/PathfindSector.cpp" | cut -d' ' -f1)" = "0d5c6cadc103a586eb7087deeb419859e8d643266b14c05dbbccfe43cdb380be"
test "$(sha256sum "$rv_stage/wwphys/PathfindSector.h" | cut -d' ' -f1)" = "e78689d6c19751b696f861303cad0f44f3ae0f5ea48f423886a2d6109cb3292b"
test "$(sha256sum "$rv_stage/wwphys/pathfind.h" | cut -d' ' -f1)" = "cd1aaabfa1baa40f641d138a3cc64b9c9b0b1342201c6b39645e1b85d7a634c8"
test "$(sha256sum "$rv_stage/wwphys/pathfindportal.h" | cut -d' ' -f1)" = "ce322b5873a9a936431776b9edfc0b436bbf80ec7ec52aac8059453017c4f849"
test "$(sha256sum "$rv_stage/wwphys/pathfindsector.h" | cut -d' ' -f1)" = "e78689d6c19751b696f861303cad0f44f3ae0f5ea48f423886a2d6109cb3292b"
test "$(sha256sum "$rv_stage/wwphys/pathnode.h" | cut -d' ' -f1)" = "4a8ff3f521aaf772d46067040ddda6d93c8e643865488f0b0eaf9b5d7a68126d"
test "$(sha256sum "$rv_stage/wwphys/pathsolve.cpp" | cut -d' ' -f1)" = "71c6ac693c55cb7ded2cd4aebd0d175ef1362152dd721436b8852c39e53f1af6"
test "$(sha256sum "$rv_stage/wwphys/pathsolve.h" | cut -d' ' -f1)" = "7db1a8aab1b5f38ded417aae892ede43faa4e8ebca2145c4c8d15465b7c2f6e8"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwphys-path-portal-cost.patch"
test "$(sha256sum "$rv_stage/wwlib/binheap.h" | cut -d' ' -f1)" = "c0455cbc915b8962c40ced4eefc63fa1445c6fdf834c520dc4b00501d0fdc040"
test "$(sha256sum "$rv_stage/wwphys/Path.cpp" | cut -d' ' -f1)" = "e8d7fc8af054a8a3212eecd0eb7b5b7d40c42e739f0a37c5d1dc5fd98cb05f6f"
test "$(sha256sum "$rv_stage/wwphys/PathNode.h" | cut -d' ' -f1)" = "a1178e49c7692328f85acf9cb5995a514b187cc75c7febd1de1479683fb1cdf5"
test "$(sha256sum "$rv_stage/wwphys/Pathfind.cpp" | cut -d' ' -f1)" = "6976f2f1ba9f7f7f190ade2b5cd66ffaab717a5c5957851641a8151a2693f0ca"
test "$(sha256sum "$rv_stage/wwphys/Pathfind.h" | cut -d' ' -f1)" = "d68bad26d9b9cde3a9776333752d33aeac401462835ce3f00083716ab8ecf130"
test "$(sha256sum "$rv_stage/wwphys/PathfindPortal.cpp" | cut -d' ' -f1)" = "4d9adc08031a6cfdeb49ed1e44c000bb27b785d22659995aca8eb8ab5e74c596"
test "$(sha256sum "$rv_stage/wwphys/PathfindPortal.h" | cut -d' ' -f1)" = "cfa26c06eafe49f2751bf6802cc626ff3aa64a8916568eb894b2e9ca9341f931"
test "$(sha256sum "$rv_stage/wwphys/PathfindSector.cpp" | cut -d' ' -f1)" = "ad652a16d807451547180c677a66baf2ead6d681fa294fd43ed3884c78e657ce"
test "$(sha256sum "$rv_stage/wwphys/PathfindSector.h" | cut -d' ' -f1)" = "fb632028c543e82bc60e1a218dd52a67f268ca5bb8c2b22dc24e1da819a33088"
test "$(sha256sum "$rv_stage/wwphys/pathfind.h" | cut -d' ' -f1)" = "d68bad26d9b9cde3a9776333752d33aeac401462835ce3f00083716ab8ecf130"
test "$(sha256sum "$rv_stage/wwphys/pathfindportal.h" | cut -d' ' -f1)" = "cfa26c06eafe49f2751bf6802cc626ff3aa64a8916568eb894b2e9ca9341f931"
test "$(sha256sum "$rv_stage/wwphys/pathfindsector.h" | cut -d' ' -f1)" = "fb632028c543e82bc60e1a218dd52a67f268ca5bb8c2b22dc24e1da819a33088"
test "$(sha256sum "$rv_stage/wwphys/pathnode.h" | cut -d' ' -f1)" = "a1178e49c7692328f85acf9cb5995a514b187cc75c7febd1de1479683fb1cdf5"
test "$(sha256sum "$rv_stage/wwphys/pathsolve.cpp" | cut -d' ' -f1)" = "265936ea51f1c598716ab65af26720fe280e56d41bee0ebbd1247565c04b605f"
test "$(sha256sum "$rv_stage/wwphys/pathsolve.h" | cut -d' ' -f1)" = "8c53e0b59fce59769fc075f372a1758ecf996948df6e82f51ce1e92481afc425"

# Visit smart objects in sight order and look up missing player links on demand.
test "$(sha256sum "$rv_stage/combat/smartgameobj.h" | cut -d' ' -f1)" = "8a5ef56cf33ed8883d25ab9e4b6693bb20c6dca6d1c374a9b6a208a89981be8a"
test "$(sha256sum "$rv_stage/combat/smartgameobj.cpp" | cut -d' ' -f1)" = "cd1ea1477cf0a5c8388fd1f8e7bf635c51aead84299ad27edf8ab2700166433a"
test "$(sha256sum "$rv_stage/commando/god.cpp" | cut -d' ' -f1)" = "3145a7c6559ce05c1d3f4f2bce07b07f8d3786c8ef97cd3a9e515f9bef7d041c"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-sight-membership.patch"
test "$(sha256sum "$rv_stage/combat/smartgameobj.h" | cut -d' ' -f1)" = "c287dff7226db3cbbdc9f9f5fb0bbc419f3dae3f1886727ae303af2bfff0884c"
test "$(sha256sum "$rv_stage/combat/smartgameobj.cpp" | cut -d' ' -f1)" = "5886f94f89373a3f092e4082d2355dd27116eff254ad34693d6bbc68e288f619"
test "$(sha256sum "$rv_stage/commando/god.cpp" | cut -d' ' -f1)" = "6f7cbc10baa81d26a8bbe96f221aa9e7d4b4164e709aae96300809dbbe87d4ed"

# Preserve registry order and the 255-byte limit of serialized script fields.
test "$(sha256sum "$rv_stage/scripts/ScriptRegistrar.cpp" | cut -d' ' -f1)" = "cc9d2a23260066f9abc5075e192766a3b683d52b04a32b9ffda1f695342a9f41"
test "$(sha256sum "$rv_stage/scripts/scripts.cpp" | cut -d' ' -f1)" = "a044b19571787307fb4fa64b8dfb0c92c07dc8ba7fe42f0e25e32557dd059196"
test "$(sha256sum "$rv_stage/wwlib/chunkio.cpp" | cut -d' ' -f1)" = "e7d44e5c8ad9490e5c19f3a3cc31f6eac529488a2e291fc0ee4e73cb76a34c88"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-factory-parameter-bounds.patch"
test "$(sha256sum "$rv_stage/scripts/ScriptRegistrar.cpp" | cut -d' ' -f1)" = "5e9d1a186137ba7a5b69fe7337f58e97b9f26b0ec39dacf3f5aa4035b3c4556e"
test "$(sha256sum "$rv_stage/scripts/scripts.cpp" | cut -d' ' -f1)" = "ce93256405ee6a6b44c536d889d54674c3f3d8634478617fa7583bac766133a6"
test "$(sha256sum "$rv_stage/wwlib/chunkio.cpp" | cut -d' ' -f1)" = "c6ad83b3b2117f31a34af49ae49766c24b39d074a9b633dda7ecde685921fa04"

# Route human team commands to the host and track the active command page.
test "$(sha256sum "$rv_stage/commando/AnnounceEvent.cpp" | cut -d' ' -f1)" = "df8b55839d0a34397a3bc56bf07b5874a4f05e9da2929111f77e314b01343ca1"
test "$(sha256sum "$rv_stage/commando/radiocommanddisplay.cpp" | cut -d' ' -f1)" = "22ae52259dcb8460b8363936bf3e7975252f143844b7d910041c2149751be5f1"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-team-radio-orders.patch"
test "$(sha256sum "$rv_stage/commando/AnnounceEvent.cpp" | cut -d' ' -f1)" = "dd09f8fad0543d6216ca3fdf75fd19f874036315db2646ea18a1aac526814658"
test "$(sha256sum "$rv_stage/commando/radiocommanddisplay.cpp" | cut -d' ' -f1)" = "6376ab42f9653dcc650f7e3594694519987b90acc2e59a7584f530b894240f36"

# Preserve nearest-hit ties and avoid needless triangle work on swept boxes.
test "$(sha256sum "$rv_stage/wwphys/physaabtreecull.cpp" | cut -d' ' -f1)" = "8ba753a657f381120096496186c96e39d1cfda0a96983f384c73b87b29bdecd7"
test "$(sha256sum "$rv_stage/wwphys/pscene.h" | cut -d' ' -f1)" = "47939ddb56f01141ae4b3e2c70e167b8f5fad86e0aba9e59f4184e7dd00b2c28"
test "$(sha256sum "$rv_stage/wwphys/pscene_collision.cpp" | cut -d' ' -f1)" = "e8710e3887f1f254d94e93bd04924a7b6b85b26e2e4136b0bd7c7966b7bbc99b"
test "$(sha256sum "$rv_stage/ww3d2/aabtree.cpp" | cut -d' ' -f1)" = "58bd6d820d5b274a6c28d920888b3b74f6189006e71a1effd457a12860307ed7"
test "$(sha256sum "$rv_stage/wwmath/colmathaabtri.cpp" | cut -d' ' -f1)" = "1744e0dd844d5e92eee9b9b9a0570e3bffc7a75a5e791d379b1a84987aec3631"
test "$(sha256sum "$rv_stage/wwmath/colmathobbtri.cpp" | cut -d' ' -f1)" = "646160af0e6341a8e50d5b8da003c5671513bf743ed550a622db3ffe52e24c8c"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/physics-box-sweep-axes.patch"
test "$(sha256sum "$rv_stage/wwphys/physaabtreecull.cpp" | cut -d' ' -f1)" = "e590f0092890459963d08b6d7e1fc11cbc5ab21336712b78e4614b1356a96d82"
test "$(sha256sum "$rv_stage/wwphys/pscene.h" | cut -d' ' -f1)" = "338071431cce172c0b4c29518136003af6a8257be42a4e36a7b299cff8beca0e"
test "$(sha256sum "$rv_stage/wwphys/pscene_collision.cpp" | cut -d' ' -f1)" = "d6e72496748be5c1e81a5e0e865a19e9371121bf45cbf1c5c277cb4dad5c0b33"
test "$(sha256sum "$rv_stage/ww3d2/aabtree.cpp" | cut -d' ' -f1)" = "1839e81e2368774fc5011a8ea1528f22259334e5770a926c037d820dade366e3"
test "$(sha256sum "$rv_stage/wwmath/colmathaabtri.cpp" | cut -d' ' -f1)" = "a66b69c2ffa967236d64f4380568c4bc89e654f647c27989392f9806b8bc2270"
test "$(sha256sum "$rv_stage/wwmath/colmathobbtri.cpp" | cut -d' ' -f1)" = "d4c3faac610df58d48ac71c9c75a58b557a15c43a6a2cb4811350f81b55b339c"

# Count active timers per observer in the host simulation probe.
test "$(sha256sum "$rv_stage/combat/scriptablegameobj.h" | cut -d' ' -f1)" = "8cf89152867aaa59963d689ed9382462cce92d95f331ae72552d2d865502a48c"
test "$(sha256sum "$rv_stage/combat/scriptablegameobj.cpp" | cut -d' ' -f1)" = "6f1d7dd4c98c50e63728d53843aa8202c5edf437442ffd86bbf2269715460d9f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-host-observer-timers.patch"
test "$(sha256sum "$rv_stage/combat/scriptablegameobj.h" | cut -d' ' -f1)" = "2158caad742b612c01c7058943c49d40b5c73a6dbb219395d292b8ae63912841"
test "$(sha256sum "$rv_stage/combat/scriptablegameobj.cpp" | cut -d' ' -f1)" = "a055a1a2ecc5601e2cb4cfa44d5d85df8093ac6cdd4391bc00d09b3efa4a9ed6"

# Keep one innate observer across class changes and stop dead soldiers reclaiming cover.
test "$(sha256sum "$rv_stage/combat/soldier.cpp" | cut -d' ' -f1)" = "3d3289e6791505a18a70e75b38e1861ba116cad2fd597287ad0f53e48ca896af"
test "$(sha256sum "$rv_stage/combat/soldierobserver.cpp" | cut -d' ' -f1)" = "6fbb6b3ad04114097dab50293a0997f1bcb2d1cca5fab6e6d9e052272af2eabc"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-innate-observer-lifetime.patch"
test "$(sha256sum "$rv_stage/combat/soldier.cpp" | cut -d' ' -f1)" = "4edae8ca3c8eaccf471e97351316d10171498a4a111bf53ef8dba528636c47ce"
test "$(sha256sum "$rv_stage/combat/soldierobserver.cpp" | cut -d' ' -f1)" = "f747f0913ffee9605f9df51f2d96a810f62cdbdf0f003f3ae8d3df778ed5157b"

# Update building damage after importing health and report confirmed harvester losses.
test "$(sha256sum "$rv_stage/combat/basecontroller.cpp" | cut -d' ' -f1)" = "f0e07d850e9697d28a91a1f1930eceff170b75fb50f0735cbbc967b3b4a2e90d"
test "$(sha256sum "$rv_stage/combat/building.cpp" | cut -d' ' -f1)" = "63ef043d76b3b2f3a42b68a9a6b6d4d2808386739e5f4386de26488a30f6ba4c"
test "$(sha256sum "$rv_stage/combat/building.h" | cut -d' ' -f1)" = "c2c455d0c178aae9bf57b4abfaf93ce42499b72aaadd822439cb7eadf37df0f2"
test "$(sha256sum "$rv_stage/combat/vehicle.cpp" | cut -d' ' -f1)" = "77e8d0e64669f843532b5e77c6ff422a36d0bb30c93c86a813ca777c3322219c"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-client-building-state.patch"
test "$(sha256sum "$rv_stage/combat/basecontroller.cpp" | cut -d' ' -f1)" = "364eaf736e252968380398ed8c45b02220f4f7b37af738c43306f61156a803c3"
test "$(sha256sum "$rv_stage/combat/building.cpp" | cut -d' ' -f1)" = "45e8e0efb008cf266a1984c3cb2fa2590226bef7330550585a1285f6a6b27bd5"
test "$(sha256sum "$rv_stage/combat/building.h" | cut -d' ' -f1)" = "07b86f54931068f471e9f130f3aa8688b5efa20f3d959cc73c47a7870228abd1"
test "$(sha256sum "$rv_stage/combat/vehicle.cpp" | cut -d' ' -f1)" = "349245f897620e5611b760a18217d320df4c29bae18d9890be79a692dcc6635f"

# Keep a cinematic line alive during callbacks and restore ambient sound timers on load.
test "$(sha256sum "$rv_stage/scripts/Test_Cinematic.cpp" | cut -d' ' -f1)" = "aca113657fae2aa0f8308f7e794c248d57a7698d83c9faa9f32859715806753e"
test "$(sha256sum "$rv_stage/scripts/Toolkit_Sounds.cpp" | cut -d' ' -f1)" = "6f4be24348eed4766da5712866f14b75e55008b96c60b2b6f3081c3f80fb2269"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-cinematic-sound-scheduling.patch"
test "$(sha256sum "$rv_stage/scripts/Test_Cinematic.cpp" | cut -d' ' -f1)" = "f7b3956e01dccfe32b92173823b94f4dc67be097e11f70b68c5ea2ab4019f2eb"
test "$(sha256sum "$rv_stage/scripts/Toolkit_Sounds.cpp" | cut -d' ' -f1)" = "2ad45d85d49a810cac472a1c51404b890e7397ad48fceb22869d441e1b41fc08"

# Keep network object and round ownership stable during intermission, late join and cleanup.
test "$(sha256sum "$rv_stage/commando/bioevent.cpp" | cut -d' ' -f1)" = "8b26396073852cdb2f936571453309eedba72886f079a001e835955c67f79a37"
test "$(sha256sum "$rv_stage/commando/changeteamevent.cpp" | cut -d' ' -f1)" = "666b63b07dd3c2fcdbfe42559bac74d87555f358409c79f79baaf829d1d927e1"
test "$(sha256sum "$rv_stage/commando/playerkill.cpp" | cut -d' ' -f1)" = "2059f00d577a342d0d4a23067a6ce62959cea21067b030af91cfedd4b7e0e40c"
test "$(sha256sum "$rv_stage/commando/playermanager.cpp" | cut -d' ' -f1)" = "cf65182acccc64c65844c00e649264e9c5e96acb03180f426c497bf6975b5738"
test "$(sha256sum "$rv_stage/commando/winevent.cpp" | cut -d' ' -f1)" = "0b444d4bd88ffba881dae65ca27115854af420cc0eae19a429eff42ef1ee83b0"
test "$(sha256sum "$rv_stage/commando/winevent.h" | cut -d' ' -f1)" = "1a9e1986d2a5f6e1a25af82b9ca9f972c8362789189303f8a0ddf4b9af7d8b4f"
test "$(sha256sum "$rv_stage/wwnet/networkobject.cpp" | cut -d' ' -f1)" = "89c33021057f8e2e8b564caa125e64281fe3ebac950c1b4ba67f35f9d34b73e7"
test "$(sha256sum "$rv_stage/wwnet/networkobjectmgr.cpp" | cut -d' ' -f1)" = "ea351f430ffe1616c2160c3feb594f274a3016904c82b6de6c68dfe59d145c7b"
test "$(sha256sum "$rv_stage/wwnet/networkobjectmgr.h" | cut -d' ' -f1)" = "ae4d80bf8e6091314ac90b20a5e31f4d8170ccd5c2b7464b3bc139f7bad7f2a1"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/wwnet-round-result-ownership.patch"
test "$(sha256sum "$rv_stage/commando/bioevent.cpp" | cut -d' ' -f1)" = "076372cb72086de49217ee304b43dffe0528a77e7624a453c12db1aa524d7002"
test "$(sha256sum "$rv_stage/commando/changeteamevent.cpp" | cut -d' ' -f1)" = "52dafce2645c0e841d8e2b860c332fe09941f3f03857fef2e02a32a1d30cb609"
test "$(sha256sum "$rv_stage/commando/playerkill.cpp" | cut -d' ' -f1)" = "6a3bcc632e0e2afd8a5173f2922b5639b7906a490423a947b97898a4d562c13d"
test "$(sha256sum "$rv_stage/commando/playermanager.cpp" | cut -d' ' -f1)" = "0a5541dd1b01e2b9137eb46a1b30bda7858fafec86858f975570bd3443e87ce6"
test "$(sha256sum "$rv_stage/commando/winevent.cpp" | cut -d' ' -f1)" = "d708f4a14322837967be3be937f2d65e87972d107e0e65e03adbd50722c3a9e1"
test "$(sha256sum "$rv_stage/commando/winevent.h" | cut -d' ' -f1)" = "15702a7f6afde39dea47f314820281f9f6c29f229774cd314d3a19fc0d127570"
test "$(sha256sum "$rv_stage/wwnet/networkobject.cpp" | cut -d' ' -f1)" = "a1218ea06ec934ebf381d7ca6e9411f1e2c202fff06fb5b52b7fcbfbff49c892"
test "$(sha256sum "$rv_stage/wwnet/networkobjectmgr.cpp" | cut -d' ' -f1)" = "a5ad88c513662207f239a5370c7128ddcc843db65f7be41f9a652348c4af529c"
test "$(sha256sum "$rv_stage/wwnet/networkobjectmgr.h" | cut -d' ' -f1)" = "c18e8fa1596099e28c92fbfea7c20090f3c3cb73567f5da1cc0f68f06888fb72"

# Finish deliveries before releasing a factory and track late vehicle occupants on LAN.
test "$(sha256sum "$rv_stage/combat/airstripgameobj.cpp" | cut -d' ' -f1)" = "8bc21c88583e2263b7836a1fdeb73bc495b99fd92e6f1ca3a3e3470f499acc4d"
test "$(sha256sum "$rv_stage/combat/airstripgameobj.h" | cut -d' ' -f1)" = "f2279109a5ad6e3a5135434b98a1de7a0843006290f5d8517fdf9abb19fa5b75"
test "$(sha256sum "$rv_stage/combat/transition.cpp" | cut -d' ' -f1)" = "3feee72ad9c23ac8036307eb5da4b066c109923a0dad68c104d3669a690f91bd"
test "$(sha256sum "$rv_stage/combat/vehiclefactorygameobj.cpp" | cut -d' ' -f1)" = "1a3004ea5451f7fb0b7ab76ed6f3206cb9f462edf3400b33df855ac869e342f8"
test "$(sha256sum "$rv_stage/combat/vehiclefactorygameobj.h" | cut -d' ' -f1)" = "131c71ff55d275331fc34b20b5ad9d638d38382c1d8a04d2cb8d4cd28f44e4c0"
test "$(sha256sum "$rv_stage/combat/warfactorygameobj.cpp" | cut -d' ' -f1)" = "6f9738d79c70d10bebe0fe0b3b04e7392c3d5b1b99abd1255d4acd24119d1877"
test "$(sha256sum "$rv_stage/combat/warfactorygameobj.h" | cut -d' ' -f1)" = "8cdfca0a57e1369bc5590f1198d598cd0c4cf0345fede765b1e964a08fbe3d13"
test "$(sha256sum "$rv_stage/commando/pkthandlers.cpp" | cut -d' ' -f1)" = "099b57a5b8e420c062a992b27a47c4091f2dea9d8ed226e4d187d3d4150ac1b1"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-factory-handover.patch"
test "$(sha256sum "$rv_stage/combat/airstripgameobj.cpp" | cut -d' ' -f1)" = "bc606c73bdfa60187e26be2cc408efa1693e9ea9649f1dd3f60aa7dead989164"
test "$(sha256sum "$rv_stage/combat/airstripgameobj.h" | cut -d' ' -f1)" = "c890d70e964693089b3c3003ef3c8fc821ec3ef188e3d39b21b38748dd5f4055"
test "$(sha256sum "$rv_stage/combat/transition.cpp" | cut -d' ' -f1)" = "e7fa6cc5bc9b01a021fd693669dcfbf33b896b76beae19726b8004c389d06ec9"
test "$(sha256sum "$rv_stage/combat/vehiclefactorygameobj.cpp" | cut -d' ' -f1)" = "63fcc09c873d07cf3481aa75bdd68809aa9dd1ea90d3a0e1b8c451c67d9b8021"
test "$(sha256sum "$rv_stage/combat/vehiclefactorygameobj.h" | cut -d' ' -f1)" = "d8f7ef3d8ade950d18696cfc74753b7b11eee63c0d267a7936dfc2ebcff65c61"
test "$(sha256sum "$rv_stage/combat/warfactorygameobj.cpp" | cut -d' ' -f1)" = "cf344bab356444c94f8fcfbb43486d92bb555848b281f4cfac9def1d928b6dc7"
test "$(sha256sum "$rv_stage/combat/warfactorygameobj.h" | cut -d' ' -f1)" = "d8f52302f94c9336d4000bc22a759cbcaea059509a9beb37dc0606f65119d52c"
test "$(sha256sum "$rv_stage/commando/pkthandlers.cpp" | cut -d' ' -f1)" = "3821e1bcb638a20e2ab8620b7f3b48b44c0370182b181dee87ff44eb4f774cce"

# Unlink old catalog entries and validate prices, production, choices and purchase results.
test "$(sha256sum "$rv_stage/combat/purchasesettings.cpp" | cut -d' ' -f1)" = "72b12c8b68e617b6c8a1c914e3b12494eceaa869c30b4c43946bd83fc4b7b639"
test "$(sha256sum "$rv_stage/combat/teampurchasesettings.cpp" | cut -d' ' -f1)" = "0383e69e616deec806dc338019bc69ea8b3d98fecb59ba7793295ab31c3a5266"
test "$(sha256sum "$rv_stage/commando/dlgcncpurchasemainmenu.cpp" | cut -d' ' -f1)" = "998cc0c9e28774e76f651f551ff8edb8fd688d67b87a56cc4b4ed93dfb931403"
test "$(sha256sum "$rv_stage/commando/dlgcncpurchasemenu.cpp" | cut -d' ' -f1)" = "1422d7aa1e7aa3760ec8f81ae12858ddc065b817f256183f0ba442a7cf2aca23"
test "$(sha256sum "$rv_stage/commando/dlgcncpurchasemenu.h" | cut -d' ' -f1)" = "049183cf6ee89dbedbba0382e6610148597cced3b875203758ec6561b3f52f32"
test "$(sha256sum "$rv_stage/commando/purchaseresponseevent.cpp" | cut -d' ' -f1)" = "1bef175037ab2cc49017ee9441c471a7d29739108c60cdcaa9218083d4dbd017"
test "$(sha256sum "$rv_stage/commando/vendor.cpp" | cut -d' ' -f1)" = "86f33a0ce601bddc200eec1277434281d096f99b635f8594b69b3302dc66135d"
test "$(sha256sum "$rv_stage/commando/vendor.h" | cut -d' ' -f1)" = "042d0dbdd78f361ee95726759e5e34d506106f5c37fafbdc28f27cd7474aff62"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-purchase-state.patch"
test "$(sha256sum "$rv_stage/combat/purchasesettings.cpp" | cut -d' ' -f1)" = "4608ebfce70dbc0591b319a74ced00b84efc48ac928d87d5a05ccbf831b4e314"
test "$(sha256sum "$rv_stage/combat/teampurchasesettings.cpp" | cut -d' ' -f1)" = "d37192833455796ce37edca91b42d7691b3588bb7734f6e441357c280d596167"
test "$(sha256sum "$rv_stage/commando/dlgcncpurchasemainmenu.cpp" | cut -d' ' -f1)" = "83e790220e9569101eca021cb3edd755e230a1ee8d56cd9021d0f19f364b88c5"
test "$(sha256sum "$rv_stage/commando/dlgcncpurchasemenu.cpp" | cut -d' ' -f1)" = "f37303817614c4b1363361cb2e5418a33f726723b1dc9ebeacbd900dac77cf1f"
test "$(sha256sum "$rv_stage/commando/dlgcncpurchasemenu.h" | cut -d' ' -f1)" = "ec1d7485c478d00f62f5ee0e9911fea5c7ed5ce60ec0bc4ec24e4fa3160a31f3"
test "$(sha256sum "$rv_stage/commando/purchaseresponseevent.cpp" | cut -d' ' -f1)" = "acc94b507ada75aaf563affa2d3088845bf97d435ea60dd5a6939440eefdd389"
test "$(sha256sum "$rv_stage/commando/vendor.cpp" | cut -d' ' -f1)" = "11be1bfe2e8955ae1f404aa6fd1a54ab7931cc9ef24e1f044e6b126cb923792e"
test "$(sha256sum "$rv_stage/commando/vendor.h" | cut -d' ' -f1)" = "0e5545a3e879e80cc15ebe8cba35ddef0e70955cee2f172ec62d8612224e3067"

# Filter TT team visibility independently of script hiding and map radar art.
test "$(sha256sum "$rv_stage/combat/radar.cpp" | cut -d' ' -f1)" = "fdd04bb4733a2931cfd798567572e6193f39cfe54e04eade3b4e081bb35ceaf4"
test "$(sha256sum "$rv_stage/combat/physicalgameobj.cpp" | cut -d' ' -f1)" = "1cd540c3d6a036ba487e22c67f0b7ac50bb63a603c52882cb9eb8dad55fa460e"
test "$(sha256sum "$rv_stage/combat/physicalgameobj.h" | cut -d' ' -f1)" = "34244e03a137dabefd82aa4abb209031efb788c4aca5879f5612de8f9bdf46d9"
test "$(sha256sum "$rv_stage/ww3d2/rendobj.h" | cut -d' ' -f1)" = "ea7941921e158ccfd98713ec38f44ec5bdb4acf3041c3b75c55c52e407253776"
test "$(sha256sum "$rv_stage/ww3d2/rendobj.cpp" | cut -d' ' -f1)" = "2e4234727fcc75481280bcfc581af82d21adf112681fe94ac8b4f864c0d506b1"
test "$(sha256sum "$rv_stage/wwphys/dynamicshadowmanager.cpp" | cut -d' ' -f1)" = "ed5645c34faf3810dd7b05f0dd82c78ad0702dc20cbf9aafb3f4f175c23bdb9c"
test "$(sha256sum "$rv_stage/commando/multihud.cpp" | cut -d' ' -f1)" = "6a3ea4142cc8993c5657601aab77362e4d6feb468ff0d2346713811d5dfac4d4"
test "$(sha256sum "$rv_stage/combat/hudinfo.cpp" | cut -d' ' -f1)" = "fa7775f1d41f2d34cb7164cfc1a47ddf6d33777c20e0951b970b35f5b6d0cc9c"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-tt-team-visibility.patch"
test "$(sha256sum "$rv_stage/combat/radar.cpp" | cut -d' ' -f1)" = "5daf4c8eb8fee856f927c299d173c29121403eaa1474fdf19e5e1e1711613abb"
test "$(sha256sum "$rv_stage/combat/physicalgameobj.cpp" | cut -d' ' -f1)" = "4f1b147ec3fc27c7b9e176931f940481cca9cc18aba7fe7daa15dd5d1530a3e4"
test "$(sha256sum "$rv_stage/combat/physicalgameobj.h" | cut -d' ' -f1)" = "ee18c849c1a679c04d239321717d98ac4c8354f66f2b5e59a62b17852bff6456"
test "$(sha256sum "$rv_stage/ww3d2/rendobj.h" | cut -d' ' -f1)" = "746d295a454228e83cdca1c8c39065f48474fa598e3297b74e89eab9c39e5323"
test "$(sha256sum "$rv_stage/ww3d2/rendobj.cpp" | cut -d' ' -f1)" = "059ca7e710649d3463d221a2893bfe57c40ea598609055a08444af1b3e2fd914"
test "$(sha256sum "$rv_stage/wwphys/dynamicshadowmanager.cpp" | cut -d' ' -f1)" = "eb8585f53ecd696f3e86401973f62a9c5ece94732d218052cc4fdacb2b80edbe"
test "$(sha256sum "$rv_stage/commando/multihud.cpp" | cut -d' ' -f1)" = "281ad6cea622cebeced6cbff04a627ab6226c5eb29f08ad844f9555aaa050a70"
test "$(sha256sum "$rv_stage/combat/hudinfo.cpp" | cut -d' ' -f1)" = "b61a3f7c3fd880df23316a42d14103f9e5bfb0771f2ba66ec85137238cc0ee06"

# Keep random speech, text and animation on one line and accept English-only entries.
test "$(sha256sum "$rv_stage/combat/objectivesviewer.cpp" | cut -d' ' -f1)" = "9d32c30721ccda4ac7abd6611b00457b1b8a4d7838ec3190d4c45abba327c9a5"
test "$(sha256sum "$rv_stage/wwtranslatedb/stringtwiddler.cpp" | cut -d' ' -f1)" = "15328af89a00fe96976a543e2d95a87251d002022f1a4be21fc44cc0933f30ae"
test "$(sha256sum "$rv_stage/wwtranslatedb/stringtwiddler.h" | cut -d' ' -f1)" = "74a1395ce04d31d9e305ce5adecbdc2a380b843e864cc83e75ba2998688bdef6"
test "$(sha256sum "$rv_stage/wwtranslatedb/translatedb.cpp" | cut -d' ' -f1)" = "6359dfc83411ec87b3e52ee13d380c18eece9c4a8040893167450981be74dca3"
test "$(sha256sum "$rv_stage/wwtranslatedb/translateobj.cpp" | cut -d' ' -f1)" = "7f959abc708de233001c8c4bdd6cac16e0550d2ae55f12c0a38e5a9573528abb"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/translatedb-voice-selection.patch"
test "$(sha256sum "$rv_stage/combat/objectivesviewer.cpp" | cut -d' ' -f1)" = "96f4eb6834d89e1f72c9d4d8f42b8b4ff1c877794aa2f477d540994be57f451a"
test "$(sha256sum "$rv_stage/wwtranslatedb/stringtwiddler.cpp" | cut -d' ' -f1)" = "f9e74cb1e8c320d304e4a1116f84ce6d89e4cca7cf0da3b348ab68bb81aebed3"
test "$(sha256sum "$rv_stage/wwtranslatedb/stringtwiddler.h" | cut -d' ' -f1)" = "ad78b82a70e3ff558fd5b496b8e571fbb1296c228258cff28cfcc0191e4fc0da"
test "$(sha256sum "$rv_stage/wwtranslatedb/translatedb.cpp" | cut -d' ' -f1)" = "2e6900e1bb69bdcc3a518786de9677481414f9d6eaf92b473a83c0661113e97a"
test "$(sha256sum "$rv_stage/wwtranslatedb/translateobj.cpp" | cut -d' ' -f1)" = "96678b7f4ccd10077b05c0941539442da33ee847dfa62c65796d0aa77733e470"

# Bound original MIX members while retaining the name-table checks and archive order.
test "$(sha256sum "$rv_stage/combat/ffactorylist.cpp" | cut -d' ' -f1)" = "e1091f2610f32c53dd15b2ba6af879eab7626b77a4e767ad003573769f943ee8"
test "$(sha256sum "$rv_stage/commando/modpackage.cpp" | cut -d' ' -f1)" = "d6da8e4068f0ee1a7476ab9b23129ada5645bdccf7c83a7577663859218f4845"
test "$(sha256sum "$rv_stage/wwlib/ffactory.cpp" | cut -d' ' -f1)" = "13a0b6a0e1df585b5ef5c1ce8f77200d56d485e83012e0aa446323965e9388b0"
test "$(sha256sum "$rv_stage/wwlib/mixfile.cpp" | cut -d' ' -f1)" = "f193feadc9b3df552f6dd791647736005126fda6e09f2fb73aeb7771f5769ee6"
test "$(sha256sum "$rv_stage/wwlib/mixfile.h" | cut -d' ' -f1)" = "9d09417e587cc5e4e584a661bd42f30f3cbd4f593072ef33841cc2b5f12efb89"
test "$(sha256sum "$rv_stage/wwlib/rawfile.cpp" | cut -d' ' -f1)" = "7fd8e1b7dc9186436fd84fb90e261390a7df06d3fa4b6b14d347a42e3a0c3c95"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/mix-member-file-bounds.patch"
test "$(sha256sum "$rv_stage/combat/ffactorylist.cpp" | cut -d' ' -f1)" = "4ac93966bab676cb850945cc4e25095cfc5b23b7bf19ce5178d78148857eb847"
test "$(sha256sum "$rv_stage/commando/modpackage.cpp" | cut -d' ' -f1)" = "276ca712825cf6fc4e644cff146912f0acf1288af14455b17516e7feb2964472"
test "$(sha256sum "$rv_stage/wwlib/ffactory.cpp" | cut -d' ' -f1)" = "07a3754e3c3aa4ce9317ee3779833c21e9ee452c8e869087c21934e9205ee2c8"
test "$(sha256sum "$rv_stage/wwlib/mixfile.cpp" | cut -d' ' -f1)" = "c5f8c9b9bcddfe11ae2cd105f8a99416f550be17d2041d48012fc5c43480a23e"
test "$(sha256sum "$rv_stage/wwlib/mixfile.h" | cut -d' ' -f1)" = "b684de4fd147a75fca3b6cf6595dc88031885097ca1bc88fc57f7748b2fed357"
test "$(sha256sum "$rv_stage/wwlib/rawfile.cpp" | cut -d' ' -f1)" = "f474d009a84e91df1000ef4adb409eb13d116ec942f6284e2a4343de6dda6285"

# Use the same fixed-width finite checks in the separate Scripts WWMath copy.
test "$(sha256sum "$rv_stage/scripts/wwmath.h" | cut -d' ' -f1)" = "306027cdecf4c0458b31d188d0987dab66823c76de9f4b411b125d2d23d4c670"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-wwmath-float-layout.patch"
test "$(sha256sum "$rv_stage/scripts/wwmath.h" | cut -d' ' -f1)" = "9d7b79c2c8335bf45e6468f1a6f6f1dcba26828113c258f67430404f73594139"

# Release host bot actions on seat changes and recognize fixed tracking mounts.
test "$(sha256sum "$rv_stage/combat/vehicle.cpp" | cut -d' ' -f1)" = "349245f897620e5611b760a18217d320df4c29bae18d9890be79a692dcc6635f"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-bot-vehicle-seats.patch"
test "$(sha256sum "$rv_stage/combat/vehicle.cpp" | cut -d' ' -f1)" = "885e6628c38010f8d48b21f278a011a862f68a53d0df08fab78acee5a696952f"

# Keep human slots in the C&C preset and extra players in the live roster.
test "$(sha256sum "$rv_stage/commando/gdcnc.cpp" | cut -d' ' -f1)" = "49ecd340f878b375c858056ecc4166cbe5ee41356abcf897b8d05e0abd9b5915"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-bot-slot-reload.patch"
test "$(sha256sum "$rv_stage/commando/gdcnc.cpp" | cut -d' ' -f1)" = "6d1fe5850b6b5c46856eb4674f172894dfe1e6844343628a1490258fa0d36a19"

# Expose read-only timer state to the Vita development profiler.
test "$(sha256sum "$rv_stage/combat/physicalgameobj.h" | cut -d' ' -f1)" = "ee18c849c1a679c04d239321717d98ac4c8354f66f2b5e59a62b17852bff6456"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/combat-activity-sampling.patch"
test "$(sha256sum "$rv_stage/combat/physicalgameobj.h" | cut -d' ' -f1)" = "5c1885f1503c1be453c419d5c1dbec821a58c8aebd7d61a529e0370fde6ca639"

# Sample the original campaign visibility and wake decisions.
test "$(sha256sum "$rv_stage/commando/messages.cpp" | cut -d' ' -f1)" = "cf0ffb7c70d53e08baf2d66c29b3c1d54e0e76a2a86624f1aa942b05a50c5498"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/commando-activity-sampling.patch"
test "$(sha256sum "$rv_stage/commando/messages.cpp" | cut -d' ' -f1)" = "a74f3f1a3a39c4ce72f4da2c07f67a2a37207a7b3797e4b46322b750b9ff26a8"

# Preserve the provider field limit without copying each description.
test "$(sha256sum "$rv_stage/scripts/scripts.cpp" | cut -d' ' -f1)" = "ce93256405ee6a6b44c536d889d54674c3f3d8634478617fa7583bac766133a6"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/scripts-named-fields.patch"
test "$(sha256sum "$rv_stage/scripts/scripts.cpp" | cut -d' ' -f1)" = "c3a7086843f9c9ba03ada7529f87266a88744e713507232eecb016b91d63b5b7"

# Reuse fully parsed detail files within one mounted archive search order.
test "$(sha256sum "$rv_stage/combat/ffactorylist.h" | cut -d' ' -f1)" = "a045bf24b6c9f48e4c6ec6592a97caa428c3cb875f6ddd7bf1d21f0c5e28518b"
test "$(sha256sum "$rv_stage/combat/ffactorylist.cpp" | cut -d' ' -f1)" = "4ac93966bab676cb850945cc4e25095cfc5b23b7bf19ce5178d78148857eb847"
test "$(sha256sum "$rv_stage/ww3d2/assetmgr.cpp" | cut -d' ' -f1)" = "6bcd4f9c273b055161da4a9fd731a1f1b2f419d2dfda9622e69dd906b6cfc345"
patch --batch --forward --fuzz=0 --no-backup-if-mismatch \
	-d "$rv_stage" -p1 < "$rv_root/port/patches/ww3d2-a35-parsed-lod-files.patch"
test "$(sha256sum "$rv_stage/combat/ffactorylist.h" | cut -d' ' -f1)" = "cda16cc994566404ca54c8c93e4f34d37905b098448f4b15ec33fe16f0f1d36b"
test "$(sha256sum "$rv_stage/combat/ffactorylist.cpp" | cut -d' ' -f1)" = "27af0832c0981f775efbab4d952b17f82dc9f352c6ccde34916d5a3879ccdb9f"
test "$(sha256sum "$rv_stage/ww3d2/assetmgr.cpp" | cut -d' ' -f1)" = "49e893d263053e9779f9955fc1d642f38903e9e3ef8510154f45ed67c86cbad1"

# Quoted includes can select an alias in the source directory before any
# compatibility header. Keep class layouts, vtables and script enums identical.
cp -- "$rv_stage/commando/DlgMPTeamSelect.h" "$rv_stage/commando/dlgmpteamselect.h"
cp -- "$rv_stage/wwsaveload/persistfactory.h" "$rv_stage/wwsaveload/PersistFactory.h"
cp -- "$rv_stage/wwsaveload/definition.h" "$rv_stage/wwsaveload/Definition.h"
cp -- "$rv_stage/combat/CNCModeSettings.h" "$rv_stage/combat/cncmodesettings.h"
cp -- "$rv_stage/scripts/mission00.h" "$rv_stage/scripts/Mission00.h"
for rv_alias in AudioSaveLoad.H audiosaveload.h audiosaveload.H; do
	cp -- "$rv_stage/wwaudio/AudioSaveLoad.h" "$rv_stage/wwaudio/$rv_alias"
done
if [[ "$rv_incremental_stage" == "1" ]]; then
	rv_sync_args=()
	for rv_dir in "${rv_managed_stage_dirs[@]}"; do
		rv_sync_args+=(--managed-dir "$rv_dir")
	done
	python3 "$rv_root/tools/sync_staged_tree.py" \
		--source "$rv_stage" \
		--target "$rv_stage_target" \
		"${rv_sync_args[@]}"
	rv_stage="$rv_stage_target"
fi
python3 "$rv_root/tools/renegade_patch_inventory.py" --root "$rv_root" --write-staging-receipt
python3 "$rv_root/tools/staging_fingerprint.py" --root "$rv_root" record || \
	echo "Staging fingerprint not recorded; the next fast build will restage." >&2
