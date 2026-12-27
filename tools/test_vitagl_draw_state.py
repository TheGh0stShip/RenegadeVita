"""vitaGL draw state shortcut: every draw sees the state it saw before."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PATCH = ROOT / 'port/renderer/vita/dependency-patches/vitagl-draw-state.patch'


class DrawStateTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.folder = tempfile.TemporaryDirectory(prefix='renegade-draw-state-')
        text = PATCH.read_text()
        start = text.index('+++ c/source/draw_state.h')
        body = text[text.index('\n', text.index('@@', start)) + 1:text.index('\n--- ', start) + 1]
        cls.header = ''.join(line[1:] + '\n' for line in body.splitlines())

    @classmethod
    def tearDownClass(cls):
        cls.folder.cleanup()

    def run_case(self, name, header, enabled=1):
        folder = Path(self.folder.name) / name
        folder.mkdir()
        (folder / 'draw_state.h').write_text(header)
        subprocess.run(['gcc', '-std=gnu11', '-O1', '-Wall', '-Wextra', '-Werror', '-I' + str(folder),
                        '-fsanitize=undefined', '-fno-sanitize-recover=all',
                        str(ROOT / 'tools/vitagl_draw_state_test.c'), '-o', str(folder / 'test')],
                       check=True)
        return subprocess.run([str(folder / 'test'), str(enabled)], capture_output=True, text=True,
                              timeout=60).stdout

    def test_every_draw_sees_the_same_state(self):
        result = self.run_case('on', self.header)
        match = re.match(r'same=200000 plain=(\d+) handed_over=(\d+) counted=(\d+)', result)
        self.assertIsNotNone(match, result)
        self.assertEqual(match[2], match[3])
        self.assertLess(int(match[2]) * 10, int(match[1]) * 8)

    def test_switched_off_hands_over_every_call(self):
        result = self.run_case('off', self.header, 0)
        match = re.match(r'same=200000 plain=(\d+) handed_over=(\d+)', result)
        self.assertIsNotNone(match, result)
        self.assertEqual(match[1], match[2])

    def test_each_part_of_the_comparison_is_needed(self):
        """Every weaker variant must draw with a wrong state in this test."""
        variants = [(' | (known[%d] ^ now[%d])' % (word, word), '') for word in (1, 2, 3)]
        variants += [('(known[0] ^ now[0]) | ', ''),
                     (' && draw_state.streams[index] == data', ''),
                     ('\tdraw_state.streams_known = 0;\n\tdraw_state.sets++;', '\tdraw_state.sets++;'),
                     ('\tdraw_state.textures_known = 0;\n\tdraw_state.sets++;', '\tdraw_state.sets++;'),
                     ('\tdraw_state_forget();\n\treturn sceGxmBeginScene', '\treturn sceGxmBeginScene'),
                     ('\tdraw_state_forget();\n\treturn sceGxmShaderPatcherForce',
                      '\treturn sceGxmShaderPatcherForce')]
        for index, (part, instead) in enumerate(variants):
            self.assertEqual(self.header.count(part), 1, part)
            result = self.run_case('weaker-%d' % index, self.header.replace(part, instead))
            self.assertTrue(result.startswith('different='), part + ': ' + result)

    def test_build_script_applies_the_patch(self):
        script = (ROOT / 'tools/build_vitagl_demo.sh').read_text()
        applied = script.index('-p1 < "$draw_state_patch"')
        self.assertLess(script.index('-p1 < "$purge_patch"'), applied)
        self.assertLess(applied, script.index('make -C'))
        # The header is new: a second build must not find the old one.
        self.assertLess(script.index('rm -f "$work/source/source/draw_state.h"'), applied)
        identity = script[script.index('identity=$('):]
        self.assertIn('"$draw_state_patch"', identity[:identity.index('\n')])

    def test_the_renderer_reads_the_switch_once_and_leaves_it_off(self):
        source = (ROOT / 'port/renderer/vita/ww3d_vita_renderer.cpp').read_text()
        self.assertEqual(source.count('Read_GL_Draw_State_Mode();'), 1)
        self.assertIn('gl-draw-state-v1.flag', source)
        self.assertIn('bool g_gl_draw_state_enabled = false;', source)


if __name__ == '__main__':
    unittest.main()
