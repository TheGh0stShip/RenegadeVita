"""Retail people whose body vertices hang on the root of the skeleton.

Film animations move the body of a person hundreds of metres away from the root.
Four retail meshes have vertices bound to the root, so such a film drew them out
into spikes. The exporter writes a vertex that was given no bone that way. Run the loader's own repair on the retail meshes and measure their
edges in the S_A_HUMAN animations of the archives, before and after."""
import math
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest

from tools.original_owner_source_replay import replay_to_patch
from tools.renegade_cinematic_dependency_scan import MixArchive

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / 'retail-pc/Data'
PATCH = 'ww3d2-a45-people-root-vertices.patch'
# mesh: (root vertices, new bone, a mesh of the same person that has the same points on that bone)
MESHES = {
    'C_CIV1_L2.BODY_2': (2, 1, 'C_CIV1_L3.BODY_3'),
    'C_GDI_MGO_L2.C_MGO_LOD_2': (1, 16, 'C_GDI_MGO_L1.C_GDI_MGO_L1'),
    'C_NOD_RAV_L2.BODY_2': (1, 2, 'C_NOD_RAV_L1.BODY_1'),
    'C_NOD_KSMA_L0.OBJECT01T2': (49, 1, None),
}
# (film, mesh that plays in it): the longest edge in metres that the retail file gives
FILMS = {('H_A_X1Z_CIV201', 'C_CIV1_L2.BODY_2'): 655, ('H_A_X1Z_CIV202', 'C_CIV1_L2.BODY_2'): 646,
         ('H_A_X2K_RAV', 'C_NOD_RAV_L2.BODY_2'): 1313}

HARNESS = r'''
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include <strings.h>
#define stricmp strcasecmp
typedef uint16_t uint16;
struct Vector3 { float X, Y, Z; void Set(float x, float y, float z) { X = x; Y = y; Z = z; } };
'''
MAIN = r'''
int main()
{
    // A skin without bone links, under a known name, is left alone.
    if (Rebind_Root_Vertices("C_CIV1_L2.BODY_2", 182, 214, NULL, NULL, NULL) != 0) return 1;
    char name[64];
    int polygons, vertices;
    while (scanf("%63s %d %d", name, &polygons, &vertices) == 3) {
        std::vector<uint16> links(vertices);
        std::vector<Vector3> points(vertices), normals(vertices);
        for (int i = 0; i < vertices; ++i)
            if (scanf("%hu %f %f %f %f %f %f", &links[i], &points[i].X, &points[i].Y, &points[i].Z,
                      &normals[i].X, &normals[i].Y, &normals[i].Z) != 7) return 1;
        printf("%d\n", Rebind_Root_Vertices(name, polygons, vertices, links.data(), points.data(), normals.data()));
        for (int i = 0; i < vertices; ++i)
            printf("%d %.9g %.9g %.9g %.9g %.9g %.9g\n", links[i], points[i].X, points[i].Y, points[i].Z,
                   normals[i].X, normals[i].Y, normals[i].Z);
    }
}
'''


def chunks(data, start=0, end=None):
    end = len(data) if end is None else end
    while start + 8 <= end:
        kind, size = struct.unpack_from('<II', data, start)
        size &= 0x7fffffff
        yield kind, start + 8, start + 8 + size
        start += 8 + size


def text(data):
    return data.split(b'\0')[0].decode('latin1')


def turn(q):
    x, y, z, w = q
    return ((1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (z * x + y * w)),
            (2 * (x * y + z * w), 1 - 2 * (z * z + x * x), 2 * (y * z - x * w)),
            (2 * (z * x - y * w), 2 * (y * z + x * w), 1 - 2 * (y * y + x * x)))


def rotate(r, v):
    return tuple(r[i][0] * v[0] + r[i][1] * v[1] + r[i][2] * v[2] for i in range(3))


def move(pose, v):
    r, t = pose
    x, y, z = rotate(r, v)
    return x + t[0], y + t[1], z + t[2]


def join(a, b):
    ra, rb = a[0], b[0]
    return (tuple(tuple(ra[i][0] * rb[0][k] + ra[i][1] * rb[1][k] + ra[i][2] * rb[2][k] for k in range(3))
                  for i in range(3)), move(a, b[1]))


class Skin:
    def __init__(self, faces, links, points, normals):
        self.faces, self.links, self.points, self.normals = faces, links, points, normals


class Animation:
    """Raw animation of the W3D format: one channel per pivot and component."""

    def __init__(self, data, start, end):
        self.channels = {}
        for kind, a, b in chunks(data, start, end):
            if kind == 0x201:
                self.name, self.tree = text(data[a + 4:a + 20]).upper(), text(data[a + 20:a + 36]).upper()
                self.frames, = struct.unpack_from('<I', data, a + 36)
            elif kind == 0x202:
                first, last, size, flags, pivot, _ = struct.unpack_from('<6H', data, a)
                values = struct.unpack_from('<%df' % ((last - first + 1) * size), data, a + 12)
                self.channels[pivot, flags] = first, last, size, values

    def value(self, pivot, flags, frame, default):
        channel = self.channels.get((pivot, flags))
        if channel is None or not channel[0] <= frame <= channel[1]:
            return default
        first, _, size, values = channel
        at = (frame - first) * size
        return values[at] if size == 1 else values[at:at + size]


def read_retail():
    skins, animations, tree = {}, [], None
    wanted = set(MESHES) | {level[2] for level in MESHES.values()}
    for path in sorted(DATA.iterdir()):
        if path.name.lower() != 'always.dat' and path.suffix.lower() != '.mix':
            continue
        try:
            entries = MixArchive(path).entry_records
        except (ValueError, struct.error):
            continue
        with path.open('rb') as stream:
            for name, _, offset, size in entries:
                if not name.lower().endswith('.w3d'):
                    continue
                stream.seek(offset)
                data = stream.read(size)
                for kind, a, b in chunks(data):
                    if kind == 0x200:
                        animation = Animation(data, a, b)
                        if animation.tree == 'S_A_HUMAN':
                            animations.append(animation)
                    elif kind == 0x100:
                        parts = {k: (x, y) for k, x, y in chunks(data, a, b)}
                        head = parts[0x101][0]
                        if text(data[head + 4:head + 20]).upper() == 'S_A_HUMAN':
                            x, y = parts[0x102]
                            tree = [(struct.unpack_from('<i', data, i + 16)[0],
                                     (turn(struct.unpack_from('<4f', data, i + 44)),
                                      struct.unpack_from('<3f', data, i + 20))) for i in range(x, y, 60)]
                    elif kind == 0:
                        parts = {k: (x, y) for k, x, y in chunks(data, a, b)}
                        head = parts[0x1f][0]
                        full = '.'.join((text(data[head + 24:head + 40]), text(data[head + 8:head + 24]))).upper()
                        if full in wanted and 0xe in parts:
                            def table(kind, form, step):
                                return [struct.unpack_from(form, data, i) for i in range(*parts[kind], step)]
                            skins[full] = Skin(table(0x20, '<3I', 32), [v[0] for v in table(0xe, '<H', 8)],
                                               table(2, '<3f', 12), table(3, '<3f', 12))
    return skins, animations, tree


@unittest.skipUnless((DATA / 'always.dat').is_file(), 'needs the retail archives')
class PeopleRootVertices(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.skins, cls.animations, cls.tree = read_retail()
        folder = tempfile.TemporaryDirectory()
        cls.addClassCleanup(folder.cleanup)
        root = Path(folder.name)
        replay_to_patch(root, 'ww3d2', ('meshmdlio.cpp',), PATCH)
        source = cls.source = (root / 'meshmdlio.cpp').read_text(encoding='latin1')
        body = source[source.index('struct RootBoundSkinStruct'):source.index('** MeshLoadContextClass\n')]
        (root / 'rebind.cpp').write_text(HARNESS + body[:body.rindex('/**')] + MAIN)
        cls.program = root / 'rebind'
        subprocess.run(['g++', '-std=c++17', '-Wall', '-Werror', '-fsanitize=address,undefined',
                        str(root / 'rebind.cpp'), '-o', str(cls.program)], check=True)
        cls.repaired = {name: cls.load(name, cls.skins[name]) for name in MESHES}
        cls.edges = {name: cls.edges_of(name) for name in MESHES}
        cls.base = cls.pose(None, 0)

    @classmethod
    def load(cls, name, skin, polygons=None):
        lines = ['%s %d %d' % (name, len(skin.faces) if polygons is None else polygons, len(skin.links))]
        lines += [' '.join(map(repr, (link, *point, *normal)))
                  for link, point, normal in zip(skin.links, skin.points, skin.normals)]
        out = subprocess.run([str(cls.program)], input='\n'.join(lines), text=True, check=True,
                             stdout=subprocess.PIPE).stdout.split('\n')
        rows = [line.split() for line in out[1:len(skin.links) + 1]]
        result = Skin(skin.faces, [int(row[0]) for row in rows], [tuple(map(float, row[1:4])) for row in rows],
                      [tuple(map(float, row[4:])) for row in rows])
        result.count = int(out[0])
        return result

    @classmethod
    def pose(cls, animation, frame, bones=None):
        """HTreeClass::Anim_Update with the object at the origin."""
        poses = {0: (((1, 0, 0), (0, 1, 0), (0, 0, 1)), (0, 0, 0))}
        for pivot, (parent, base) in enumerate(cls.tree):
            if pivot == 0 or bones is not None and pivot not in bones:
                continue
            pose = join(poses[parent], base)
            if animation is not None:
                step = tuple(animation.value(pivot, axis, frame, 0.0) for axis in range(3))
                pose = join(pose, (turn(animation.value(pivot, 6, frame, (0, 0, 0, 1))), step))
            poses[pivot] = pose
        return poses

    @classmethod
    def edges_of(cls, name):
        """The edges of every triangle that uses a root vertex, and their bones with all parents."""
        links = cls.skins[name].links
        edges = {tuple(sorted(pair)) for a, b, c in cls.skins[name].faces if 0 in (links[a], links[b], links[c])
                 for pair in ((a, b), (b, c), (c, a))}
        bones = set()
        for vertex in {v for edge in edges for v in edge}:
            for bone in (links[vertex], cls.repaired[name].links[vertex]):
                while bone > 0:
                    bones.add(bone)
                    bone = cls.tree[bone][0]
        return edges, bones

    def test_only_the_root_vertices_change_and_keep_their_place(self):
        for name, (count, bone, finer) in MESHES.items():
            before, after = self.skins[name], self.repaired[name]
            root = [i for i, link in enumerate(before.links) if link == 0]
            self.assertEqual((after.count, len(root)), (count, count), name)
            for i, link in enumerate(before.links):
                if link:
                    self.assertEqual(after.links[i], link)
                    self.assertLess(math.dist(after.points[i], before.points[i]), 1e-6)
                    self.assertLess(math.dist(after.normals[i], before.normals[i]), 1e-6)
                    continue
                self.assertEqual(after.links[i], bone)
                self.assertLess(math.dist(move(self.base[bone], after.points[i]), before.points[i]), 1e-5)
                self.assertLess(math.dist(rotate(self.base[bone][0], after.normals[i]), before.normals[i]), 1e-5)
                if finer:
                    other = self.skins[finer]
                    self.assertLess(min(math.dist(after.points[i], point) for point, link in
                                        zip(other.points, other.links) if link == bone), 0.002, name)
        # The pelvis ring of the fourth mesh is the whole pelvis: nothing else is bound to it.
        self.assertNotIn(1, self.skins['C_NOD_KSMA_L0.OBJECT01T2'].links)

    def test_the_loader_repairs_after_reading_and_creates_no_bone_links(self):
        load = self.source[self.source.index('WW3DErrorType MeshModelClass::Load_W3D('):]
        load = load[:load.index('return WW3D_ERROR_OK;')]
        call = load[load.index('Rebind_Root_Vertices('):]
        call = ''.join(call[:call.index(';')].split())
        self.assertEqual(call, 'Rebind_Root_Vertices(Get_Name(),Get_Polygon_Count(),Get_Vertex_Count(),'
                               'get_bone_links(false),Get_Vertex_Array(),get_vert_normals())')
        # Reading, the bone numbers of old files, then the repair.
        self.assertLess(load.index('read_chunks(cload,context)'), load.index('links[bi] += 1'))
        self.assertLess(load.index('links[bi] += 1'), load.index('Rebind_Root_Vertices('))

    def test_a_changed_model_stays_as_it_is(self):
        name = 'C_CIV1_L2.BODY_2'
        skin = self.skins[name]
        fewer = Skin(skin.faces, [1] + skin.links[1:], skin.points, skin.normals)
        more = Skin(skin.faces, skin.links[:-1] + [0], skin.points, skin.normals)
        for case in (self.load(name, fewer), self.load(name, more), self.load('C_CIV1_L2.BODY_3', skin),
                     self.load(name, skin, 181), self.load(name, self.repaired[name])):
            self.assertEqual(case.count, 0)
        self.assertEqual(self.load(name, fewer).links, fewer.links)
        self.assertEqual(self.load(name, more).links, more.links)

    def longest(self, name, animation, frames):
        """Longest edge at the root vertices, with the retail and with the repaired binding."""
        edges, bones = self.edges[name]
        vertices = {v for edge in edges for v in edge}
        worst = [0.0, 0.0]
        for frame in frames:
            poses = self.pose(animation, frame, bones)
            for k, skin in enumerate((self.skins[name], self.repaired[name])):
                placed = {v: move(poses[skin.links[v]], skin.points[v]) for v in vertices}
                worst[k] = max(worst[k], max(math.dist(placed[a], placed[b]) for a, b in edges))
        return worst

    def test_the_films_that_show_the_spike(self):
        for (film, name), metres in FILMS.items():
            animation = next(a for a in self.animations if a.name == film)
            before, after = self.longest(name, animation, range(animation.frames))
            self.assertAlmostEqual(before, metres, delta=1.5)
            self.assertLess(after, 0.7, (film, name))

    def test_no_animation_stretches_the_repaired_body(self):
        self.assertGreater(len(self.animations), 600)
        for name in MESHES:
            for animation in self.animations:
                # The longest edge of the four over all frames is 0.765 m, in a jump on a rope.
                self.assertLess(self.longest(name, animation, range(0, animation.frames, 24))[1], 0.8,
                                (name, animation.name))


if __name__ == '__main__':
    unittest.main()
