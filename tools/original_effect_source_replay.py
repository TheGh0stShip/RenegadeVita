"""Replay only original effect source hunks in a caller-owned temporary tree.

Never executes staging scripts, compilers, builds or game code.
"""
from pathlib import Path
import hashlib
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
NAMES = ('dazzle.cpp', 'decalmsh.cpp', 'mesh.cpp', 'ww3d.cpp')
ANCHORS = {
    # Match the canonical stage_sources.sh preimages after the complete
    # format-table / font / scene / sorting boundary patch chain. Replaying
    # from pristine owners still verifies every earlier hunk with zero fuzz.
    'ww3d-a35-original-dazzle-lifecycle.patch': {
        'dazzle.cpp': '2bbcba91d75327b7fa35b4c1f50718ab05d3b252a687a78d0b3c62a90dfefd58',
        'ww3d.cpp': 'e213b455754c3580ab82412c682044e2bfb9c210c6f8f1143ecc3eac8e3a95c3'},
    'ww3d-a35-original-decal-submission.patch': {
        'ww3d.cpp': '3ce7b24a1e3075414c22b9b2a6ae7d8ef8de23c35534ba366f3e81bccbe09322',
        'decalmsh.cpp': 'a235a5a53c279f59d92099b1efb7ccaa039ba83cec176b9162ede5c7e1d64d4b',
        'mesh.cpp': '628232c017e9ffe25ec68d4732e133b31f13094c2653322c95a5e06319d137ca'}}


def replay(directory):
    directory = Path(directory)
    for name in NAMES:
        directory.joinpath(name).write_bytes((ROOT / 'upstream/CnC_Renegade/Code/ww3d2' / name).read_bytes())
    stage = (ROOT / 'tools/stage_sources.sh').read_text()
    # A patch for several directories is applied one level higher and names ww3d2/ itself.
    paths = re.findall(r'-d "\$rv_stage(/ww3d2)?" -p1 < "\$rv_root/port/patches/([^"]+)"', stage)
    seen = set()
    receipt = []
    for inside, name in paths:
        prefix = '' if inside else 'ww3d2/'
        path = ROOT / 'port/patches' / name
        selected = []
        for block in re.split(r'(?=^--- )', path.read_text(), flags=re.M):
            match = re.match(r'--- (?:a/)?([^\s]+)', block)
            if match and match.group(1) in [prefix + owner for owner in NAMES]:
                selected.append(block)
        if not selected:
            continue
        for file, expected in ANCHORS.get(name, {}).items():
            actual = hashlib.sha256(directory.joinpath(file).read_bytes()).hexdigest()
            if actual != expected:
                raise ValueError(f'{name}: input identity mismatch for {file}: {actual}')
        result = subprocess.run(['patch', '--batch', '--forward', '--fuzz=0',
                                 '--no-backup-if-mismatch', '-p1' if inside else '-p2', '-d', str(directory)],
                                input=''.join(selected).encode(), capture_output=True, check=True)
        offset = b'offset' in result.stdout
        if name in ANCHORS:
            seen.add(name)
            if offset:
                raise ValueError(f'{name}: restoration requires an offset')
        receipt.append({'patch': name, 'sha256': hashlib.sha256(path.read_bytes()).hexdigest(),
                        'historical_offset': offset})
    if seen != set(ANCHORS):
        raise ValueError('staging script omitted a required effect restoration')
    return receipt
