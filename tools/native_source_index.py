"""Generate reproducible, path-independent native build inputs."""
from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SUFFIXES = {".c", ".cpp", ".cc", ".cxx", ".h", ".hpp", ".in", ".inc", ".patch",
            ".cmake", ".py", ".sh", ".ps1", ".java", ".s"}


def sources(root: Path):
    folders = ("port", "cmake", "tools", "experiments")
    top = ("CMakeLists.txt", "RenegadeVita_BUILD.ps1")
    if (root / ".git").exists():
        raw = subprocess.check_output(["git", "ls-files", "-z", "--", *folders, *top], cwd=root)
        paths = (root / name for name in raw.decode().split("\0") if name)
    else:
        paths = [root / name for name in top]
        for folder in folders:
            paths.extend((root / folder).rglob("*"))
    for path in paths:
        if path.suffix.lower() not in SUFFIXES and path.name != "CMakeLists.txt":
            continue
        if path.is_file() and path.resolve() == path:
            yield path


def write_changed(path: Path, data: bytes):
    if path.is_file() and path.read_bytes() == data:
        return
    temp = path.with_suffix(path.suffix + ".tmp")
    temp.write_bytes(data)
    temp.replace(path)


def generate(root: Path, directory: Path, units: list[str]):
    root = root.resolve()
    directory.mkdir(parents=True, exist_ok=True)
    groups = {name: [] for name in sorted(set(units))}
    names = list(groups)
    if not names:
        raise ValueError("Empty native target")
    paths = set(sources(root))
    for name in names:
        path = root / name
        if path.resolve() != path or not path.is_relative_to(root / "port") or not path.is_file():
            raise ValueError(f"Invalid native unit: {name}")
        paths.add(path)
    for path in sorted(paths):
        relative = path.relative_to(root).as_posix()
        key = hashlib.sha256(relative.encode()).digest()
        owner = relative if relative in groups else names[int.from_bytes(key[:4], "big") % len(names)]
        digest = hashlib.sha256(path.read_bytes().replace(b"\r\n", b"\n")).hexdigest()
        groups[owner].append((relative, digest))
    for unit, rows in groups.items():
        key = hashlib.sha256(unit.encode()).hexdigest()[:16]
        entries = "".join("  {" + ",".join(map(str, bytes.fromhex(digest[:32]))) + "},\n"
                          for _, digest in rows)
        text = f'extern "C" const unsigned char rv_inputs_{key}[][16] = {{\n{entries}}};\n'
        write_changed(directory / f"{key}.h", text.encode())
    write_changed(directory / "index.json", (json.dumps(groups, indent=2) + "\n").encode())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("units", nargs="+")
    args = parser.parse_args()
    generate(ROOT, args.output, args.units)
