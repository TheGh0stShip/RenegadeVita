"""Read-only stock campaign evidence for the static alpha regression fixture."""
import os
from pathlib import Path
import struct
import unittest

from tools.audit_campaign_asset_closure import Archive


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
