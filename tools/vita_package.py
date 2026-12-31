"""Vita package inventory and locally supplied Renegade retail font pair."""
from __future__ import annotations

import argparse
import hashlib
import os
from pathlib import Path
from zipfile import ZipFile


BASE_FILES = (
    "eboot.bin", "sce_sys/icon0.png", "sce_sys/livearea/contents/bg0.png",
    "sce_sys/livearea/contents/startup.png",
    "sce_sys/livearea/contents/template.xml", "sce_sys/param.sfo",
    "sce_sys/pic0.png",
)
# Never select a substitute from the system font directory or scan arbitrary TTFs.
RETAIL_FONTS = {
    "fonts/54251___.TTF": (30093, "bca394f59392445732cdfb315fdbb8bdfd650b26fe12bd4151b44f9b5ca8a460"),
    "fonts/ARI_____.TTF": (70788, "f96ba07bb7b31f6935ba85e2726f70397ad291229c51e6491cd39eda108358b6"),
}
BUNDLED_FILES = tuple(sorted((*BASE_FILES, *RETAIL_FONTS)))


def check_font(member: str, data: bytes) -> None:
    if (len(data), hashlib.sha256(data).hexdigest()) != RETAIL_FONTS[member]:
        raise ValueError(f"{member} does not match the original Renegade retail font")


def check_package(archive: ZipFile, bundled: bool | None = None) -> bool:
    """Accept historical seven-file packages or the exact, verified nine-file build."""
    names = tuple(sorted(archive.namelist()))
    if names == BASE_FILES and bundled is not True:
        return False
    if names != BUNDLED_FILES or bundled is False:
        raise ValueError("unexpected VPK inventory or incomplete retail font pair")
    for member, (size, _) in RETAIL_FONTS.items():
        if archive.getinfo(member).file_size != size:
            raise ValueError(f"incorrect size for {member}")
        check_font(member, archive.read(member))
    return True


def stage_fonts(root: Path, output: Path) -> None:
    """Use canonical destination case even when the PC installation uses lowercase."""
    if not root.is_dir():
        raise ValueError(f"PC game folder not found at {root}. Set RENEGADE_RETAIL_ROOT "
                         "to the PC game folder containing both retail TTFs")
    pair = {}
    for member, (size, _) in RETAIL_FONTS.items():
        name = Path(member).name
        matches = [p for p in root.iterdir() if p.name.casefold() == name.casefold()]
        if len(matches) != 1 or not matches[0].is_file() or matches[0].stat().st_size != size:
            raise ValueError(f"expected one original {name} in {root}. Set RENEGADE_RETAIL_ROOT "
                             "to the PC game folder containing both retail TTFs")
        data = matches[0].read_bytes()
        check_font(member, data)
        pair[name] = data
    output.mkdir(parents=True, exist_ok=True)
    for name, data in pair.items():
        dest = output / name
        if dest.is_file() and dest.read_bytes() == data:
            continue
        temp = dest.with_suffix(".tmp")
        temp.write_bytes(data)
        os.replace(temp, dest)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    try:
        stage_fonts(args.root, args.output)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
