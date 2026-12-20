"""Source-only dazzle lifecycle replay; no compiler or renderer execution."""
from pathlib import Path
import tempfile
import unittest
from tools.original_effect_source_replay import replay

ROOT = Path(__file__).resolve().parents[1]


class OriginalDazzleLifecycle(unittest.TestCase):
    def test_pointgroup_tables_follow_material_init_and_precede_teardown(self):
        with tempfile.TemporaryDirectory() as directory:
            replay(directory)
            ww3d = Path(directory, 'ww3d.cpp').read_text()
        init = ww3d.split('WW3DErrorType WW3D::Init(', 1)[1].split('#else', 1)[0]
        shutdown = ww3d.split('WW3DErrorType WW3D::Shutdown(', 1)[1].split('#else', 1)[0]
        self.assertEqual(init.count('PointGroupClass::_Init();'), 1)
        self.assertLess(init.index('VertexMaterialClass::Init();'), init.index('PointGroupClass::_Init();'))
        self.assertLess(init.index('PointGroupClass::_Init();'), init.index('IsInitted = true;'))
        self.assertEqual(shutdown.count('PointGroupClass::_Shutdown();'), 1)
        self.assertLess(shutdown.index('Free_Assets();'), shutdown.index('PointGroupClass::_Shutdown();'))
        self.assertLess(shutdown.index('PointGroupClass::_Shutdown();'), shutdown.index('VertexMaterialClass::Shutdown();'))
        self.assertLess(shutdown.index('PointGroupClass::_Shutdown();'), shutdown.index('RenegadeVitaRenderer::Shutdown();'))

    def test_anchored_replay_and_native_original_visibility_body(self):
        with tempfile.TemporaryDirectory() as directory:
            replay(directory)
            dazzle = Path(directory, 'dazzle.cpp').read_text()
            ww3d = Path(directory, 'ww3d.cpp').read_text()
            # The historical lifecycle proof must replay to the owner bytes
            # actually selected now, including later load/queue corrections.
            for name in ('dazzle.cpp', 'decalmsh.cpp', 'mesh.cpp', 'ww3d.cpp'):
                self.assertEqual(Path(directory, name).read_bytes(),
                                 (ROOT / 'staging/ww3d2' / name).read_bytes(), name)
        body = dazzle.split('void DazzleRenderObjClass::Render(RenderInfoClass & rinfo)', 1)[1].split(
            'void DazzleRenderObjClass::Render_Dazzle', 1)[0]
        original = (ROOT / 'upstream/CnC_Renegade/Code/ww3d2/dazzle.cpp').read_text()
        reference = original.split('void DazzleRenderObjClass::Render(RenderInfoClass & rinfo)', 1)[1].split(
            'void DazzleRenderObjClass::Render_Dazzle', 1)[0]
        # Native branch is the unchanged original body, not a new effect.
        restored = '{\n' + body.split('#else\n', 1)[1].replace('\n#endif\n}', '\n}', 1)
        self.assertEqual(restored.strip('\n'), reference.strip('\n'))
        self.assertIn('#if defined(RENEGADE_VITA_PORT) && !defined(__vita__)', body)
        init = ww3d.split('WW3DErrorType WW3D::Init(', 1)[1].split('#else', 1)[0]
        self.assertLess(init.index('VertexMaterialClass::Init();'), init.index('DazzleRenderObjClass::Init_From_INI'))
        self.assertLess(init.index('DazzleRenderObjClass::Init_From_INI'), init.index('IsInitted = true;'))
        shutdown = ww3d.split('WW3DErrorType WW3D::Shutdown(', 1)[1].split('#else', 1)[0]
        self.assertLess(shutdown.index('DazzleRenderObjClass::Deinit();'), shutdown.index('Free_Assets();'))

    def test_interactive_full_init_and_original_layer_owners(self):
        runtime = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()
        self.assertIn('WW3D::Init(NULL, NULL, false)', runtime)
        host = (ROOT / 'tools/host_a30_definitions/a31_interactive_main.cpp').read_text()
        self.assertIn('ww3d_initialized = WW3D::Init(NULL, NULL, false)', host)
        combat = (ROOT / 'staging/combat/combat.cpp').read_text()
        self.assertIn('DazzleLayer = new DazzleLayerClass;', combat)
        self.assertIn('dlayer->Render(COMBAT_CAMERA);', combat)
        render = combat.split('void CombatManager::Render()', 1)[1]
        self.assertLess(render.index('WW3D::Render(COMBAT_SCENE'), render.index('dlayer->Render(COMBAT_CAMERA)'))
        self.assertLess(render.index('dlayer->Render(COMBAT_CAMERA)'), render.index('HUDClass::Render()'))
