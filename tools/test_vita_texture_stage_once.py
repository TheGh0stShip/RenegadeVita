"""RVTO1: a cached batch applies each texture stage state once, and every draw
sees the texture environment and texture matrices it saw before."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

from tools.test_vita_render_state_shadow import BOUNDARY, RENDERER, ROOT, function_body


def extract(source):
    def part(first, last):
        start = source.index(first)
        return source[start:source.index(last, start)]
    apply_state = function_body(source, 'void Apply_Original_Shader_State(const ShaderClass &shader)\n{')
    environment = apply_state[apply_state.index('\tbool combiner_follows = false;'):
                              apply_state.index('\t// Raster calls go through')]
    tail = re.search(r'\tg_texture_stage_cache\[0\]\.enabled_known = true;.*?combiner_known = false;\n',
                     apply_state, re.S)[0]
    return '\n'.join((
        part('struct NativeTextureStageCache {', '\nstruct NativeRenderStateCache'),
        'static NativeTextureStageCache g_texture_stage_cache[2];',
        '#define __vita__ 1',
        part('bool g_texture_stage_once_enabled = true;', 'void Read_Texture_Stage_Once_Mode()'),
        part('void Begin_Batch_Texture_State(bool stage0_texture)', '// Called once per 120-frame'),
        function_body(source, 'bool Set_Texture_Stage_Enabled(uint32_t stage, bool enabled)\n{'),
        function_body(source, 'GLenum To_GL_Texture_Argument(uint32_t argument)'),
        function_body(source, 'int Texture_Env_Shadow_Slot(GLenum name)'),
        part('void Set_Texture_Env(uint32_t stage, GLenum name, GLint value)\n{',
             'uint32_t Original_Primary_Color_Op('),
        'void Shader_Environment(const ShaderClass &shader)\n{\n' + environment + tail + '}\n',
        function_body(source, 'bool Apply_DX8_Texture_Stage_State(uint32_t stage, uint32_t color_op,'),
        function_body(source, 'bool Texture_Combiner_Follows()'),
        '#undef __vita__'))


class TextureStageOnceTests(unittest.TestCase):
    def run_text(self, text):
        with tempfile.TemporaryDirectory(prefix='renegade-texture-stage-once-') as folder:
            folder = Path(folder)
            (folder / 'extracted.inc').write_text(text)
            (folder / 'texture_stage_once_run.inc').write_text(
                (ROOT / 'tools/vita_texture_stage_once_run.inc').read_text())
            subprocess.run(['g++', '-std=c++17', '-O1', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all', '-Wall', '-Wextra', '-Wno-unused-function',
                            '-I' + str(folder), str(ROOT / 'tools/vita_texture_stage_once_test.cpp'),
                            '-o', str(folder / 'test')], check=True)
            return subprocess.run([str(folder / 'test')], capture_output=True, text=True,
                                  timeout=120).stdout

    def test_every_draw_sees_the_same_environment(self):
        result = self.run_text(extract(RENDERER.read_text()))
        match = re.match(r'same steps=400000 writes=(\d+)/(\d+)', result)
        self.assertIsNotNone(match, result)
        self.assertLess(int(match[1]), int(match[2]))

    def test_the_comparison_finds_wrong_versions(self):
        text = extract(RENDERER.read_text())
        for right, wrong in (
                # The end of a batch is forgotten: later state changes get lost.
                ('void End_Batch_Texture_State()\n{\n\tg_batch_combiner_follows = false;\n',
                 'void End_Batch_Texture_State()\n{\n'),
                ('\tg_batch_stage0_combiner_follows = false;\n}', '}'),
                # The mode was written, but the old combiner still counts as applied.
                ('\tif (!combiner_follows) g_texture_stage_cache[0].combiner_known = false;\n', '')):
            self.assertEqual(text.count(right), 1, right)
            result = self.run_text(text.replace(right, wrong))
            self.assertTrue(result.startswith('different step='), right + result)

    def test_both_replays_hold_the_state_for_one_batch(self):
        source = RENDERER.read_text()
        for signature in ('void Opaque_Sort_Flush()', 'void Replay_Static_Mesh_Entry('):
            self.assertIn('Replay_Static_Mesh_Batch(batch, previous, window);',
                          function_body(source, signature))
        body = function_body(source, 'void Replay_Static_Mesh_Batch(')
        order = [body.index(text) for text in (
            'Begin_Batch_Texture_State(texture0 != NULL);',
            'Apply_Original_Shader_State(shader);',
            'Apply_Platform_Texture_Stage(*texture1, 1U);',
            'Apply_Original_Texture_Stage_State(shader, texture0 != NULL, batch.detail_stage);',
            'End_Batch_Texture_State();', 'glDrawElements(')]
        self.assertEqual(order, sorted(order))
        self.assertNotIn('return', body[order[0]:order[4]])
        # Nothing else holds the combiner back.
        self.assertEqual(source.count('\tBegin_Batch_Texture_State('), 1)
        self.assertEqual(source.count('\tEnd_Batch_Texture_State();'), 1)
        self.assertEqual(BOUNDARY.read_text().count('Texture_Combiner_Follows()'), 1)

    def test_identity_is_loaded_once(self):
        body = function_body(RENDERER.read_text(), 'bool Load_Texture_Identity_Once(uint32_t stage)')
        self.assertLess(body.index('if ((g_gl_state_shadow.known & field) != 0U)'),
                        body.index('Shadow_Load_Texture_Identity(stage);'))
        transform = function_body(BOUNDARY.read_text(), 'bool Apply_Texture_Stage_Transform(DWORD stage)')
        self.assertRegex(transform, r'== D3DTTFF_DISABLE &&\s+RenegadeVitaRenderer::Load_Texture_Identity_Once')
        # Every other matrix still ends the known identity.
        self.assertLess(transform.index('glLoadMatrixf('), transform.index('Invalidate_Texture_Matrix_Shadow(stage)'))

    def test_the_switch(self):
        source = RENDERER.read_text()
        reader = function_body(source, 'void Read_Texture_Stage_Once_Mode()')
        self.assertIn('texture-stage-once-v1.flag', reader)
        self.assertIn('"RVTO1 "', reader)
        self.assertEqual(source.count('\tRead_Texture_Stage_Once_Mode();'), 1)


if __name__ == '__main__':
    unittest.main()
