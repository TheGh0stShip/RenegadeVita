"""Retail movers that mix solid and blended faces in one depth-ordered mesh.

Group_Mixed_Faces draws their solid faces one texture at a time. That cannot
change the picture unless two solid faces with different state are coplanar and
overlap, because everything else is settled by the depth buffer. Check the
meshes with more than one solid state, and that the saving is real."""
import itertools
import math
from pathlib import Path
import struct
import unittest
import zlib

ROOT = Path(__file__).resolve().parents[1]
ARCHIVE = ROOT / 'retail-pc/Data/always.dat'
MESHES = {'ag_l0_blockage1.w3d': 'V_NODTNK_HULL', 'pwr_prsnl_lift.w3d': 'PWR_PRSNL_LIFT',
          'v_gdi_medtnk.w3d': 'V_HATCH1', 'vdc_gdi_medtnk.w3d': 'V_HATCH1'}


def read_members(path, wanted):
    with path.open('rb') as stream:
        magic, info = struct.unpack('<4sI', stream.read(8))
        assert magic == b'MIX1'
        stream.seek(info)
        entries = {crc: (offset, size) for crc, offset, size in (
            struct.unpack('<III', stream.read(12))
            for _ in range(struct.unpack('<I', stream.read(4))[0]))}
        found = {}
        for name in wanted:
            offset, size = entries[zlib.crc32(name.upper().encode('latin1'))]
            stream.seek(offset)
            found[name] = stream.read(size)
    return found


def chunks(data, start, end):
    while start + 8 <= end:
        kind, size = struct.unpack_from('<II', data, start)
        size &= 0x7fffffff
        yield kind, start + 8, start + 8 + size
        start += 8 + size


def load(data, wanted):
    for kind, start, end in chunks(data, 0, len(data)):
        if kind != 0:
            continue
        parts = {k: (a, b) for k, a, b in chunks(data, start, end)}
        header = parts[0x1f][0]
        if data[header + 8:header + 24].split(b'\0')[0].decode('latin1') != wanted:
            continue
        array = lambda span, form, step: [struct.unpack_from(form, data, i)
                                          for i in range(span[0], span[1], step)]
        shaders = array(parts[0x29], '<16B', 16)
        faces = array(parts[0x20], '<3I', 32)
        per_face = {k: (a, b) for k, a, b in chunks(data, *parts[0x38])}
        ids = lambda span: [v[0] for v in array(span, '<I', 4)]
        spread = lambda values: values if len(values) > 1 else values * len(faces)
        shader = spread(ids(per_face[0x3a]))
        stage = {k: (a, b) for k, a, b in chunks(data, *per_face[0x48])}
        texture = spread(ids(stage[0x49]))
        return array(parts[2], '<3f', 12), faces, [shaders[i] for i in shader], texture
    raise AssertionError(wanted)


def subtract(a, b): return tuple(x - y for x, y in zip(a, b))
def dot(a, b): return sum(x * y for x, y in zip(a, b))


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def overlap_area(first, second, normal):
    drop = max(range(3), key=lambda i: abs(normal[i]))
    flat = lambda points: [tuple(p[i] for i in range(3) if i != drop) for p in points]
    area = lambda p: sum(p[i - 1][0] * p[i][1] - p[i][0] * p[i - 1][1] for i in range(len(p))) / 2
    shape, clip = flat(first), flat(second)
    if area(clip) < 0:
        clip.reverse()
    for a, b in zip(clip, clip[1:] + clip[:1]):
        side = lambda p: (b[0] - a[0]) * (p[1] - a[1]) - (b[1] - a[1]) * (p[0] - a[0])
        result = []
        for p, q in zip(shape, shape[1:] + shape[:1]):
            sp, sq = side(p), side(q)
            if sp >= 0:
                result.append(p)
            if sp * sq < 0:
                t = sp / (sp - sq)
                result.append(tuple(x + t * (y - x) for x, y in zip(p, q)))
        shape = result
        if len(shape) < 3:
            return 0.0
    return abs(area(shape))


@unittest.skipUnless(ARCHIVE.is_file(), 'needs the retail always.dat')
class MixedFaceOrderRetailTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        members = read_members(ARCHIVE, set(MESHES))
        cls.meshes = {name: load(members[name], mesh) for name, mesh in MESHES.items()}

    def test_solid_faces_never_share_a_visible_plane(self):
        for name, (points, faces, shaders, textures) in self.meshes.items():
            solid = []
            for face, shader, texture in zip(faces, shaders, textures):
                # Destination blend zero with depth writes.
                if shader[3] != 0 or shader[1] != 1:
                    continue
                corners = [points[i] for i in face]
                normal = cross(subtract(corners[1], corners[0]), subtract(corners[2], corners[0]))
                length = math.sqrt(dot(normal, normal))
                if length > 1e-12:
                    solid.append((tuple(c / length for c in normal), corners, (shader, texture)))
            self.assertGreater(len({entry[2] for entry in solid}), 1, name)
            for (normal, first, a), (other, second, b) in itertools.combinations(solid, 2):
                if a == b or dot(normal, other) < 0.9999:
                    continue
                if all(abs(dot(normal, subtract(p, first[0]))) < 1e-3 for p in second):
                    self.assertLess(overlap_area(first, second, normal), 1e-6, name)

    def test_roadblock_depth_order_restarts_batches(self):
        points, faces, shaders, textures = self.meshes['ag_l0_blockage1.w3d']
        self.assertEqual(len(faces), 548)
        for step in range(8):
            view = (math.cos(step * math.pi / 4), math.sin(step * math.pi / 4), -0.1)
            order = sorted(range(len(faces)),
                           key=lambda i: sum(dot(points[v], view) for v in faces[i]))
            state = [(shaders[i], textures[i]) for i in order]
            self.assertGreater(sum(a != b for a, b in zip(state, state[1:])), 200)
            self.assertEqual(len(set(state)), 3)


if __name__ == '__main__':
    unittest.main()
