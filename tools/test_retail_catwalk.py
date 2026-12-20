"""Read-only stock campaign evidence for the static alpha regression fixture."""
import os
import math
from pathlib import Path
import struct
import unittest

from tools.audit_campaign_asset_closure import Archive
from tools.audit_hlod_dependencies import inspect_hlod


def chunks(data):
    offset = 0
    while offset < len(data):
        kind, size = struct.unpack_from('<II', data, offset)
        offset += 8
        end = offset + (size & 0x7fffffff)
        if end > len(data):
            raise ValueError('truncated W3D chunk')
        yield kind, data[offset:end]
        offset = end


@unittest.skipUnless(os.environ.get('RENEGADE_RETAIL_ROOT'), 'requires stock retail data')
class RetailCatwalk(unittest.TestCase):
    def setUp(self):
        data = Path(os.environ['RENEGADE_RETAIL_ROOT']) / 'Data'
        self.files = {p.name.lower(): p for p in data.iterdir()}

    def member(self, archive, name):
        source = Archive(self.files[archive])
        hit = source.lookup(name)
        self.assertIsNotNone(hit, name)
        return source.read(hit)

    def test_campaign_references(self):
        for mission in ('m02', 'm07', 'm10'):
            with self.subTest(mission=mission):
                scene = self.member(mission + '.mix', mission + '.lsd')
                self.assertIn(b'obl_int_lm003.obl#cat', scene.lower())

    def test_power_plant_moving_panels(self):
        data = self.member('always.dat', 'pwr_glass_door.w3d')
        model, = inspect_hlod(data)
        lod, = model['arrays']
        self.assertEqual([(o['name'], o['bone_index']) for o in lod['objects']],
                         [('PWR_GLASS_DOOR.DOOR_GLASS03', 3),
                          ('PWR_GLASS_DOOR.DOOR_GLASS02', 2)])
        for mission in ('m02', 'm10'):
            scene = self.member(mission + '.mix', mission + '.lsd')
            self.assertIn(b'pwr_glass_door', scene.lower())
        meshes = [dict(chunks(body)) for kind, body in chunks(data) if kind == 0]
        self.assertEqual(len(meshes), 2)
        for mesh in meshes:
            shaders = list(struct.iter_unpack('<16B', mesh[0x29]))
            self.assertEqual([tuple(s[i] for i in (0, 1, 7, 3, 12)) for s in shaders],
                             [(3, 0, 2, 5, 0), (3, 1, 1, 0, 0)])
            ids = dict(chunks(mesh[0x38]))[0x3a]
            self.assertEqual([x for x, in struct.iter_unpack('<I', ids)], [0]*4 + [1]*14)

    def test_round_door_glass_overlaps_rear_frame(self):
        # Fixed orthographic rays in model space. The nearest glass must
        # survive opaque metal behind it in both directions. Geometry and
        # blend state only, independent of texture contents or GPU output.
        data = self.member('always.dat', 'pwr_rnd_door.w3d')
        mesh, = [dict(chunks(body)) for kind, body in chunks(data) if kind == 0]
        points = list(struct.iter_unpack('<3f', mesh[2]))
        faces = list(struct.iter_unpack('<4I4f', mesh[0x20]))
        ids = [i for i, in struct.iter_unpack('<I', dict(chunks(mesh[0x38]))[0x3a])]
        shaders = list(struct.iter_unpack('<16B', mesh[0x29]))
        self.assertEqual([tuple(s[i] for i in (1, 7, 3, 12)) for s in shaders],
                         [(0, 2, 5, 0), (1, 1, 0, 0)])
        self.assertEqual(ids, [0] * 36 + [1] * 110)
        for angle in (45, 225):
            c, s = math.cos(math.radians(angle)), math.sin(math.radians(angle))
            projected = [(-s*x+c*y, z, c*x+s*y) for x, y, z in points]
            rays = {}
            for i, face in enumerate(faces):
                if face[4]*c + face[5]*s <= 0:
                    continue
                p, q, r = (projected[index] for index in face[:3])
                a, b, dz = (q[j]-p[j] for j in range(3))
                d, e, dw = (r[j]-p[j] for j in range(3))
                det = a*e - b*d
                if abs(det) < 1e-6:
                    continue
                for x in range(-48, 49):
                    for y in range(75):
                        dx, dy = x/20-p[0], y/20-p[1]
                        u, w = (e*dx-d*dy)/det, (a*dy-b*dx)/det
                        if u > 0 and w > 0 and u+w < 1:
                            depth = p[2]+u*dz+w*dw
                            centroid = p[2]+(dz+dw)/3
                            rays.setdefault((x, y), []).append((depth, centroid, ids[i]))
            overlaps = 0
            for hits in rays.values():
                if len({h[2] for h in hits}) < 2:
                    continue
                if max(h[0] for h in hits if h[2]) >= max(h[0] for h in hits if not h[2]):
                    continue
                overlaps += 1
                self.assertEqual(hits[-1][2], 1)
                self.assertEqual(max(hits, key=lambda h: h[1])[2], 0)
            self.assertEqual(overlaps, 108)

    def test_blend_and_cutout_variants(self):
        data = self.member('always.dat', 'obl_int_lm003.w3d')
        meshes = {}
        for kind, payload in chunks(data):
            if kind == 0:
                mesh = dict(chunks(payload))
                meshes[mesh[31][8:24].split(b'\0')[0]] = mesh
        # W3dShaderStruct depth mask, source, destination and alpha test.
        for key, expected in [(b'OBL#CAT', (0, 2, 5, 0)),
                              (b'OBL#ALPHA_GRT01', (1, 1, 0, 1))]:
            for variant in (0x24, 0x26):
                with self.subTest(mesh=key, variant=variant):
                    desc = dict(chunks(meshes[key][variant]))
                    self.assertEqual(struct.unpack('<4I', desc[0x28])[::2], (1, 1))
                    shader = desc[0x29]
                    self.assertEqual(tuple(shader[i] for i in (1, 7, 3, 12)), expected)
                    if key == b'OBL#CAT':
                        self.assertIn(b'ob_vent01.tga', desc[0x30].lower())
                        self.assertEqual(len(dict(chunks(desc[0x38]))[0x3a]), 4)
