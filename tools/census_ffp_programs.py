"""List the distinct ShaderClass/texture-stage inputs of all retail W3D data.

Reads every .w3d of the given MIX archives and records, for each material
pass run, the inputs that select a fixed-function program: the ShaderClass
bits as W3dUtilityClass::Convert_Shader makes them, which of the two texture
stages carry a texture, and whether a stage uses a projected mapper. Every
prelit variant of a mesh is read, not only the one the default setting uses.
Particle, ring and sphere shaders are included.

The output holds aggregate state numbers with their use counts and nothing
else from the archives. It is the "likely" list: the shipped program set
itself covers every input vita_ffp_program_list can form.
"""
import argparse
from collections import Counter
from pathlib import Path
import struct
import sys

if __package__ in (None, ''):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from tools.audit_m13_level_owners import chunks
from tools.renegade_cinematic_dependency_scan import MixArchive

PRELIT = (0x23, 0x24, 0x25, 0x26)
OPAQUE = bytes((3, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0))
SCREEN_MAPPER = 3
FOG_FOR_BLEND = {(0, 2): 3, (1, 0): 1, (1, 1): 2, (1, 3): 2, (2, 5): 1, (3, 4): 1}


def kids(node):
    return node.children or chunks(node.data)


def find(nodes, kind):
    return [node for node in nodes if node.kind == kind]


def shader_bits(raw):
    """W3dUtilityClass::Convert_Shader (fog is chosen later by Enable_Fog)."""
    return (raw[0] & 7 | (raw[1] & 1) << 3 | 1 << 4 | (raw[3] & 7) << 5 | (raw[5] & 7) << 10 |
            (raw[6] & 1) << 13 | (raw[7] & 3) << 14 | (raw[8] & 1) << 16 | (raw[12] & 1) << 18 |
            1 << 19 | (raw[9] & 15) << 20 | (raw[10] & 7) << 24)


def fogged(bits):
    """ShaderClass::Enable_Fog: the fog function for the shader's blend."""
    return bits | FOG_FOR_BLEND.get((bits >> 14 & 3, bits >> 5 & 7), 0) << 8


def u32s(data):
    return struct.unpack('<%dI' % (len(data) // 4), data[:len(data) // 4 * 4])


def expand(ids, count, default):
    if ids is None:
        return [default] * count
    return ids if len(ids) >= count and len(ids) > 1 else [ids[0]] * count


def scope_inputs(nodes, triangles, corners, out):
    shaders = [shader_bits(node.data[i:i + 16]) for node in find(nodes, 0x29)
               for i in range(0, len(node.data) - 15, 16)] or [shader_bits(OPAQUE)]
    projected = []
    for group in find(nodes, 0x2a):
        for material in find(kids(group), 0x2b):
            info = find(kids(material), 0x2d)
            flags = u32s(info[0].data[:4])[0] if info else 0
            projected.append((flags >> 16 & 0xff) == SCREEN_MAPPER or
                             (flags >> 8 & 0xff) == SCREEN_MAPPER)
    for material_pass in find(nodes, 0x38):
        parts = kids(material_pass)
        shader_ids = find(parts, 0x3a)
        material_ids = find(parts, 0x39)
        stages = []
        for stage in find(parts, 0x48)[:2]:
            ids = find(kids(stage), 0x49)
            stages.append(u32s(ids[0].data) if ids and ids[0].data else None)
        stages += [None] * (2 - len(stages))
        ids = expand(u32s(shader_ids[0].data) if shader_ids else None, triangles, 0)
        tex = [expand(s, triangles, 0xffffffff) for s in stages]
        mats = u32s(material_ids[0].data) if material_ids and material_ids[0].data else (0,)
        if len(mats) > 1:
            flags = [projected[mats[c]] if c < len(mats) and mats[c] < len(projected) else False
                     for c in corners]
        else:
            single = projected[mats[0]] if mats[0] < len(projected) else False
            flags = [single] * triangles
        for (shader, t0, t1, flag), count in Counter(
                zip(ids, tex[0], tex[1], flags)).items():
            if shader < len(shaders):
                out[shaders[shader], t0 != 0xffffffff, t1 != 0xffffffff, flag] += 1


def scan_mesh(mesh, out, notes):
    nodes = kids(mesh)
    header = find(nodes, 0x1f)
    if not header:
        notes['mesh without header'] += 1
        return
    triangles = struct.unpack_from('<I', header[0].data, 40)[0]
    corner_node = find(nodes, 0x20)
    corners = [struct.unpack_from('<I', corner_node[0].data, i * 32)[0]
               for i in range(len(corner_node[0].data) // 32)] if corner_node else []
    notes['meshes'] += 1
    if any(find(nodes, kind) for kind in (0x15, 0x16, 0x17)):
        notes['legacy material chunks'] += 1
    scope_inputs(nodes, triangles, corners, out)
    for kind in PRELIT:
        for wrapper in find(nodes, kind):
            scope_inputs(kids(wrapper), triangles, corners, out)


def scan(paths):
    out, notes = Counter(), Counter()
    for path in paths:
        archive = MixArchive(path)
        with path.open('rb') as stream:
            for name, _crc, offset, size in archive.entry_records:
                if not name.lower().endswith('.w3d'):
                    continue
                notes['w3d files'] += 1
                stream.seek(offset)
                try:
                    nodes = chunks(stream.read(size))
                except ValueError:
                    notes['unreadable w3d files'] += 1
                    continue
                for node in nodes:
                    if node.kind == 0:
                        scan_mesh(node, out, notes)
                    elif node.kind == 0x500:
                        # W3dEmitterInfoStructV2: the shader follows two
                        # volume randomizers and two floats.
                        for info in find(kids(node), 0x504):
                            bits = shader_bits(info.data[76:92])
                            out[bits, True, False, False] += 1
                            out[bits, False, False, False] += 1
                            notes['emitters'] += 1
                    elif node.kind in (0x741, 0x742):
                        notes['ring/sphere objects'] += 1
    return out, notes


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('archives', type=Path, nargs='+')
    parser.add_argument('--output', type=Path)
    args = parser.parse_args(argv)
    out, notes = scan(args.archives)
    lines = ['# shader-bits stage0 stage1 projected uses (tools/census_ffp_programs.py)']
    lines += ['%08X %d %d %d %d' % (fogged(bits), t0, t1, flag, uses)
              for (bits, t0, t1, flag), uses in sorted(out.items())]
    text = '\n'.join(lines) + '\n'
    if args.output:
        args.output.write_text(text)
    else:
        sys.stdout.write(text)
    print(', '.join('%s: %d' % item for item in sorted(notes.items())), file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main())
