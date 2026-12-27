"""The shipped fixed-function program set is complete, current and used.

Programs are listed by ww3d_vita_ffp_program_select.h, compiled from the text
of vitaGL's generator (vitagl-ffp-program-set.patch) and shipped in
ffp_program_pack.inc.
"""
from pathlib import Path
import hashlib
import os
import re
import struct
import subprocess
import tempfile
import unittest
import zlib

ROOT = Path(__file__).resolve().parents[1]
RENDERER = ROOT / 'port/renderer/vita'
PATCHES = RENDERER / 'dependency-patches'
ORDER = ['compact-unlit', 'indexed-immediate', 'full-rgba-upload', 'dds-chain',
         'projective-immediate', 'attribute-invalidation', 'immediate-vertex-records',
         'ffp-program-cache', 'ffp-program-set']
TARBALL = Path(os.environ.get('RENEGADE_VITAGL_TARBALL',
                              ROOT / 'build/deps/vitagl-demo/source.tar.gz'))
INCLUDES = ['-I' + str(ROOT / 'port/renderer/vita'), '-Wno-unknown-pragmas']
for original in ('port/compatibility/include', 'staging/ww3d2', 'staging/wwlib',
                 'staging/wwmath', 'staging/wwdebug'):
    INCLUDES += ['-isystem', str(ROOT / original)]
SANITIZE = ['-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
            '-fno-omit-frame-pointer']


def patched_vitagl(folder, names=ORDER):
    subprocess.run(['tar', '-xzf', str(TARBALL), '--strip-components=1', '-C', str(folder)],
                   check=True)
    for name in names:
        subprocess.run(['patch', '--batch', '--fuzz=0', '-p1', '-i',
                        str(PATCHES / ('vitagl-' + name + '.patch'))],
                       cwd=folder, check=True, capture_output=True)


def body(source, signature):
    """One function, from its signature to its closing brace."""
    start = source.index(signature)
    while source.find(';', start) < source.index('{', start):  # a declaration
        start = source.index(signature, start + 1)
    return source[start:source.index('\n}\n', start) + 3]


def pack_programs():
    """((stage, mask, low, high) -> program bytes, keys in pack order, likely
    count, links and tag) of the shipped pack."""
    text = (RENDERER / 'ffp_program_pack.inc').read_text(encoding='ascii')
    tag = re.search(r'PackTag\[\] = "([^"]+)"', text).group(1)
    count, likely, link_count = map(int, re.search(
        r'PackEntries = (\d+), PackLikely = (\d+), PackLinks = (\d+)', text).groups())
    table = [tuple(map(int, row)) for row in re.findall(
        r'\{(\d+)U, (\d+)U, (\d+)U\}', text[:text.index('PackData[] = {')])]
    data = b''.join(struct.pack('<I', int(value, 16)) for value in re.findall(
        r'0x([0-9a-f]+)U', text[text.index('PackData[] = {'):]))
    parts = [zlib.decompress(data[start:start + packed]) for start, packed, _ in table]
    assert [len(part) for part in parts] == [size for _, _, size in table]
    index, blocks = parts[0], parts[1:]
    programs, keys = {}, []
    for number in range(count):
        mask, low, high, block, offset = struct.unpack_from('<3I2H', index, number * 16)
        start = (offset & 0x7fff) * 16
        size = (struct.unpack_from('<I', blocks[block], start + 8)[0] + 3) & ~3
        keys.append(('v' if offset & 0x8000 else 'f', mask, low, high))
        programs[keys[-1]] = blocks[block][start:start + size]
    start = count * 16 + ((count * 2 + 3) & ~3)
    links = {(vertex, *keys[entry][1:], blend) for vertex, blend, entry in (
        struct.unpack_from('<3I', index, start + number * 12) for number in range(link_count))}
    return programs, keys, likely, links, tag


class ProgramSelectionTests(unittest.TestCase):
    @unittest.skipUnless(TARBALL.exists(), 'pinned vitaGL tarball unavailable')
    def test_selection_equals_renderer_and_vitagl_for_every_input(self):
        renderer = (RENDERER / 'ww3d_vita_renderer.cpp').read_text()
        with tempfile.TemporaryDirectory(prefix='renegade-ffp-select-') as folder:
            folder = Path(folder)
            patched_vitagl(folder)
            ffp = (folder / 'source/ffp.c').read_text()
            blending = (folder / 'source/blending.c').read_text()
            tests = (folder / 'source/tests.c').read_text()
            header = (folder / 'source/vitaGL.h').read_text()
            names = dict(re.findall(r'^#define (GL_[A-Z0-9_]+)\s+(0x[0-9A-Fa-f]+|\d+)', header, re.M))
            (folder / 'gl_names.inc').write_text(''.join(
                '#ifndef %s\n#define %s %s\n#endif\n' % (name, name, value)
                for name, value in names.items()))
            shared = (folder / 'source/shared.h').read_text()
            # Combiner arguments and argument modes: the two enums around PRIMARY_COLOR.
            end = shared.index('}', shared.index('ONE_MINUS_SRC_COLOR,'))
            enums = shared[shared.rindex('typedef enum', 0, shared.index('PRIMARY_COLOR,')):
                           shared.index(';', end) + 1]
            (folder / 'vitagl_state.inc').write_text('\n'.join((
                enums,
                body(blending, 'void change_blend_factor()'),
                body(blending, 'void change_blend_mask()'),
                body(blending, 'void glBlendFunc('),
                body(tests, 'inline __attribute__((always_inline)) void update_alpha_test_settings()'),
                body(ffp, 'inline void glTexEnvi('))))
            key = body(ffp, 'uint8_t reload_ffp_shaders(')
            (folder / 'vitagl_key.inc').write_text(
                key[key.index('\tmask.alpha_test_mode = alpha_op;'):
                    key.index('\tvector4f *clip_planes;')].replace(
                        '\tuint16_t draw_mask_state = ffp_vertex_attrib_state;\n', ''))
            (folder / 'renderer_state.inc').write_text(
                renderer[renderer.index('struct NativeTextureStageCache {'):
                         renderer.index('struct NativeRenderStateCache {')] +
                'NativeTextureStageCache g_texture_stage_cache[2];\n' +
                renderer[renderer.index('bool g_texture_stage_once_enabled = true;'):
                         renderer.index('void Read_Texture_Stage_Once_Mode()')] +
                renderer[renderer.index('void Begin_Batch_Texture_State('):
                         renderer.index('// Called once per 120-frame End_Frame window.\nvoid Log_Draw_Cost')] +
                ''.join(body(renderer, signature) for signature in (
                    'bool Set_Texture_Stage_Enabled(uint32_t stage, bool enabled)',
                    'GLenum To_GL_Depth_Function(', 'GLenum To_GL_Source_Blend(',
                    'GLenum To_GL_Destination_Blend(', 'int Texture_Env_Shadow_Slot(',
                    'void Set_Texture_Env(', 'void Set_Texture_Env_White_Constant(',
                    'void Apply_Original_Fog_State(const ShaderClass &shader)',
                    'void Apply_Original_Shader_State(const ShaderClass &shader)',
                    'GLenum To_GL_Texture_Argument(',
                    'void Apply_GL_RGB_Texture_Op(', 'void Apply_GL_Alpha_Texture_Op(')) +
                '#define __vita__ 1\n' +
                body(renderer, 'bool Apply_DX8_Texture_Stage_State(uint32_t stage, uint32_t color_op,') +
                '#undef __vita__\n' +
                renderer[renderer.index('uint32_t Original_Primary_Color_Op('):
                         renderer.index('int Get_Original_UV_Source(')])
            binary = folder / 'select'
            subprocess.run(['g++', '-std=c++17', '-O2', '-Wall', '-Wextra', '-Wno-unused-function',
                            '-fsanitize=undefined', '-fno-sanitize-recover=all',
                            '-I' + str(folder), *INCLUDES,
                            str(ROOT / 'tools/vita_ffp_program_select_test.cpp'),
                            '-o', str(binary)], check=True)
            result = subprocess.run([str(binary)], capture_output=True, text=True, timeout=600)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn('programs=1380 reached=1380', result.stdout)


@unittest.skipUnless(TARBALL.exists(), 'pinned vitaGL tarball unavailable')
class ProgramTextTests(unittest.TestCase):
    def test_every_program_has_its_own_complete_text(self):
        """The generator is a function of the key alone: it neither reads the
        current texture units nor writes past its buffer, and no two keys give
        the same text."""
        with tempfile.TemporaryDirectory(prefix='renegade-ffp-text-') as folder:
            folder = Path(folder)
            patched_vitagl(folder)
            lister = folder / 'list'
            subprocess.run(['g++', '-std=c++17', *INCLUDES,
                            str(ROOT / 'tools/vita_ffp_program_list.cpp'), '-o', str(lister)],
                           check=True)
            keys = subprocess.run([str(lister), 'all'], check=True, capture_output=True, text=True).stdout
            (folder / 'text.c').write_text(r'''
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define GL_TRUE 1
#define GL_FALSE 0
#include "source/ffp_program_text.h"
int main(void) {
	char kind;
	unsigned mask, low, high;
	char *text = malloc(FFP_PROGRAM_TEXT_SIZE);
	while (scanf(" %c %x", &kind, &mask) == 2) {
		low = high = 0;
		if (kind == 'f' && scanf("%x %x", &low, &high) != 2) return 1;
		memset(text, 'x', FFP_PROGRAM_TEXT_SIZE);
		if (kind == 'v') renegade_ffp_vertex_text(text, mask, WVP_ON_GPU);
		else renegade_ffp_fragment_text(text, mask, low | ((uint64_t)high << 32));
		printf("\001 %c %08X %08X %08X\n%s\n", kind, mask, low, high, text);
	}
	free(text);
	return 0;
}
''')
            binary = folder / 'text'
            subprocess.run(['gcc', '-std=gnu11', *SANITIZE, '-Wno-format', '-DWVP_ON_GPU=0',
                            '-I' + str(folder), str(folder / 'text.c'), '-o', str(binary)], check=True)
            output = subprocess.run([str(binary)], input=keys, check=True, capture_output=True,
                                    text=True).stdout
        texts = {}
        for part in output.split('\001 ')[1:]:
            name, _, text = part.partition('\n')
            texts[name] = text
        self.assertEqual(len(texts), 1386)
        self.assertEqual(len(set(texts.values())), 1386)
        for name, text in texts.items():
            self.assertEqual(text.count('{'), text.count('}'), name)
            self.assertNotIn('%', re.sub(r'[\w)] % [\w(]', '', text), name)


class ProgramPackTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.programs, cls.keys, cls.likely, cls.links, cls.tag = pack_programs()

    def listed(self, *arguments):
        with tempfile.TemporaryDirectory(prefix='renegade-ffp-list-') as folder:
            binary = Path(folder) / 'list'
            subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror', *INCLUDES,
                            str(ROOT / 'tools/vita_ffp_program_list.cpp'), '-o', str(binary)],
                           check=True)
            output = subprocess.run([str(binary), *arguments], check=True, capture_output=True,
                                    text=True).stdout
        rows = [line.split() for line in output.splitlines()]
        keys = {(row[0], *(int(value, 16) for value in (row[1:] + ['0', '0'])[:3]))
                for row in rows if row[0] in 'vf'}
        links = {tuple(int(value, 16) for value in row[1:]) for row in rows if row[0] == 'l'}
        return keys, links

    def test_pack_holds_exactly_the_reachable_programs(self):
        keys, _ = self.listed('all')
        self.assertEqual(set(self.programs), keys)
        self.assertEqual(len(self.programs), 1386)
        for key, program in self.programs.items():
            self.assertEqual(program[:4], b'GXP\0', key)
            size = struct.unpack_from('<I', program, 8)[0]
            self.assertEqual((size + 3) & ~3, len(program), key)
            # Bit 0 of the type word is set in fragment programs.
            self.assertEqual(struct.unpack_from('<I', program, 20)[0] & 1, key[0] == 'f', key)

    def test_likely_programs_and_links_come_from_the_recorded_draws(self):
        draws = [str(path) for path in sorted((ROOT / 'tools/ffp_program_draws').glob('*.txt'))]
        self.assertEqual([Path(name).stem for name in draws],
                         ['code-built', 'host-runs', 'retail-models'])
        keys, links = self.listed('likely', *draws)
        self.assertEqual(set(self.keys[:self.likely]), keys)
        self.assertEqual(self.links, links)
        # Each new variant takes patcher memory (three pools of 1 MiB).
        self.assertLessEqual(len(self.links), 1024)

    def test_pack_equals_the_programs_a_console_compiled(self):
        """Every program a handheld kept is in the pack, byte for byte."""
        lines = (ROOT / 'tools/ffp_program_draws/console-keys.lst').read_text().splitlines()
        rows = [line.split() for line in lines if line[0] != '#']
        self.assertEqual(len(rows), 18)
        for stage, *words, digest in rows:
            mask, low, high = (int(word, 16) for word in words)
            low, high = canonical(low), canonical(high)
            if stage == 'f' and (mask >> 3) & 3 < 2:
                mask, high = mask & ~(7 << 18), 0
            program = self.programs.get((stage, mask, low, high))
            self.assertIsNotNone(program, '%s %08X %08X %08X' % (stage, mask, low, high))
            self.assertEqual(hashlib.sha256(program).hexdigest(), digest)

    @unittest.skipUnless(TARBALL.exists(), 'pinned vitaGL tarball unavailable')
    def test_pack_belongs_to_the_text_the_build_generates(self):
        """The tag the pack carries is the tag this vitaGL will report. A new
        generator without a new pack would silently fall back to compiling."""
        script = (ROOT / 'tools/build_vitagl_demo.sh').read_text()
        block = script[script.index('ffp_cache_digest=$('):]
        block = block[block.index('(') + 1:block.index('cut -c1-12)') + len('cut -c1-12')]
        with tempfile.TemporaryDirectory(prefix='renegade-ffp-tag-') as folder:
            patched_vitagl(folder)
            work = Path(folder) / 'work'
            work.mkdir()
            (work / 'source').symlink_to(folder)
            digest = subprocess.run(['bash', '-c', 'work=$1\n' + block, 'digest', str(work)],
                                    check=True, capture_output=True, text=True).stdout.strip()
            magic = re.search(r'#define FFP_SHADER_CACHE_MAGIC (\d+)', '\n'.join(
                path.read_text(errors='replace') for path in Path(folder).glob('source/*.[ch]'))).group(1)
        self.assertEqual(self.tag, '6e7fe40-m%s-w0-p%s' % (magic, digest))

    def test_loader_returns_every_program_and_survives_damage(self):
        with tempfile.TemporaryDirectory(prefix='renegade-ffp-pack-') as folder:
            binary = Path(folder) / 'pack'
            subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror', *SANITIZE,
                            *INCLUDES,
                            str(ROOT / 'tools/vita_ffp_program_pack_test.cpp'),
                            '-lz', '-o', str(binary)], check=True)
            for mode, expected in (('intact', 'OK programs=1386'), ('damaged', 'OK damaged lost=1')):
                result = subprocess.run([str(binary), mode, self.tag], capture_output=True, text=True)
                self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
                self.assertIn(expected, result.stdout)

    def test_start_play_report_and_batch(self):
        """The console code around the pack, in checkpoint and release builds."""
        stubs = {
            'vita_runtime_log.h': 'void Vita_Append_A22_Runtime_Breadcrumb(const char *, const char *, ...);\n',
            'psp2/gxm.h': '',
            'psp2/kernel/processmgr.h': '#include <stdint.h>\nuint64_t sceKernelGetProcessTimeWide();\n',
            'psp2/io/fcntl.h': '''#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
typedef int SceUID;
typedef long long SceOff;
enum { SCE_O_RDONLY = O_RDONLY, SCE_O_WRONLY = O_WRONLY, SCE_O_CREAT = O_CREAT, SCE_O_TRUNC = O_TRUNC,
       SCE_SEEK_SET = SEEK_SET, SCE_SEEK_END = SEEK_END };
inline SceUID sceIoOpen(const char *path, int flags, int mode) { return open(path, flags, mode); }
inline SceOff sceIoLseek(SceUID file, SceOff offset, int from) { return lseek(file, offset, from); }
inline int sceIoRead(SceUID file, void *data, size_t size) { return static_cast<int>(read(file, data, size)); }
inline int sceIoWrite(SceUID file, const void *data, size_t size) { return static_cast<int>(write(file, data, size)); }
inline int sceIoClose(SceUID file) { return close(file); }
inline int sceIoRemove(const char *path) { return remove(path); }
inline int sceIoRename(const char *from, const char *to) { return rename(from, to); }
''',
            'psp2/io/stat.h': '''#include <sys/stat.h>
inline int sceIoMkdir(const char *path, int mode) { return mkdir(path, static_cast<mode_t>(mode)); }
''',
        }
        with tempfile.TemporaryDirectory(prefix='renegade-ffp-warm-') as folder:
            folder = Path(folder)
            for name, text in stubs.items():
                (folder / 'stubs' / name).parent.mkdir(parents=True, exist_ok=True)
                (folder / 'stubs' / name).write_text('#pragma once\n' + text)
            for checkpoint in (1, 0):
                binary = folder / ('warm%d' % checkpoint)
                subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror', *SANITIZE,
                                '-DRENEGADE_VITA_DEVELOPMENT_CHECKPOINT=%d' % checkpoint,
                                '-I' + str(folder / 'stubs'), *INCLUDES,
                                str(ROOT / 'tools/vita_ffp_program_warm_test.cpp'),
                                str(RENDERER / 'ww3d_vita_ffp_program_pack.cpp'),
                                '-lz', '-o', str(binary)], check=True)
                for mode in ('open', 'closed'):
                    work = folder / ('%s%d' % (mode, checkpoint))
                    (work / 'ux0:data/renegade/user/config').mkdir(parents=True)
                    (work / 'cache').mkdir()
                    result = subprocess.run([str(binary), mode, self.tag], cwd=work,
                                            capture_output=True, text=True, timeout=120)
                    self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
                    self.assertIn('OK ' + mode, result.stdout)

    def test_packer_refuses_an_incomplete_set(self):
        program = b'GXP\0' + b'\0' * 4 + struct.pack('<I', 128) + b'\0' * 116
        tag = '0-m1-w0-p000000000000'
        with tempfile.TemporaryDirectory(prefix='renegade-ffp-packer-') as folder:
            folder = Path(folder)
            for kind in 'vf':
                (folder / kind).mkdir()
            (folder / 'v/00000020-0.gxp').write_bytes(program)
            (folder / 'f/00000027-0000000000000000.gxp').write_bytes(program)
            (folder / 'all').write_text('v 00000020\nf 00000027 00000000 00000000\n')
            (folder / 'likely').write_text('v 00000020\nf 00000027 00000000 00000000\n'
                                           'l 00000020 00000027 00000000 00000000 0154000F\n')

            def run():
                return subprocess.run(['python3', str(ROOT / 'tools/pack_ffp_programs.py'), str(folder),
                                       '--all', str(folder / 'all'), '--likely', str(folder / 'likely'),
                                       '--tag', tag, '--output', str(folder / 'out.inc')],
                                      capture_output=True, text=True).returncode
            self.assertEqual(run(), 0)
            (folder / 'f/00000028-0000000000000000.gxp').write_bytes(program)
            self.assertNotEqual(run(), 0, 'a program nobody listed')
            (folder / 'f/00000028-0000000000000000.gxp').unlink()
            (folder / 'all').write_text('v 00000020\nf 00000027 00000000 00000000\nf 00000028 00000000 00000000\n')
            self.assertNotEqual(run(), 0, 'a listed program is missing')


def canonical(raw):
    replace, interpolate = 4, 2
    if raw == 0:
        return 0
    rgb, alpha = raw & 7, (raw >> 3) & 7
    if rgb == replace:
        raw &= ~(0x33 << 14)
    if alpha == replace:
        raw &= ~(0xcc << 14)
    if rgb != interpolate:
        raw &= ~(0x33 << 22)
    if alpha != interpolate:
        raw &= ~(0xcc << 22)
    return raw & 0x3fffffff


class WiringTests(unittest.TestCase):
    def test_draws_add_no_other_input_to_the_key(self):
        """The key also holds lights, clip planes, shading, point sprites, a
        missing colour and fixed-point vertices. No draw may use them."""
        sources = {path: re.sub(r'//[^\n]*', '', path.read_text(errors='replace'))
                   for folder in ('port/renderer/vita', 'port/platform')
                   for path in (ROOT / folder).rglob('*.cpp')}
        for path, text in sources.items():
            self.assertNotRegex(text, r'\bgl(ShadeModel|ClipPlane|Hint|NormalPointer)\w*\(', path)
            self.assertNotRegex(text, r'glEnable\(GL_(LIGHT|NORMALIZE|CLIP_PLANE|POINT_SPRITE|FRAMEBUFFER_SRGB)', path)
            for name, kind in re.findall(r'\bgl(Vertex|Color|TexCoord)Pointer\(\s*\d,\s*(GL_\w+)', text):
                self.assertIn((name, kind), {('Vertex', 'GL_FLOAT'), ('Color', 'GL_FLOAT'),
                                             ('Color', 'GL_UNSIGNED_BYTE'), ('TexCoord', 'GL_FLOAT')}, path)
            self.assertEqual(text.count('glEnableClientState(GL_VERTEX_ARRAY);'),
                             len(re.findall(r'glEnableClientState\(GL_VERTEX_ARRAY\);\s*'
                                            r'glEnableClientState\(GL_COLOR_ARRAY\);', text)), path)
        renderer = sources[RENDERER / 'ww3d_vita_renderer.cpp']
        self.assertGreater(renderer.count('glEnableClientState(GL_VERTEX_ARRAY);'), 2)

    def test_checkpoint_builds_contain_the_program_batch(self):
        """The define reaches listed files only; without it the batch is not built."""
        cmake = (ROOT / 'CMakeLists.txt').read_text()
        listed = re.search(r'set_property\(SOURCE([^)]*?)APPEND PROPERTY\s+COMPILE_DEFINITIONS\s+'
                           r'RENEGADE_VITA_DEVELOPMENT_CHECKPOINT=', cmake)
        self.assertIsNotNone(listed)
        self.assertIn('port/renderer/vita/ww3d_vita_ffp_program_warm.cpp', listed[1].split())

    def test_late_programs_are_reported_as_play(self):
        renderer = (RENDERER / 'ww3d_vita_renderer.cpp').read_text()
        self.assertEqual(renderer.count('RenegadeVitaFfpProgramWarm::End_Frame(Shown_Frame());'), 1)
        runtime = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()
        ready = runtime.index('RenegadeVitaFfpProgramWarm::Level_Ready(label);')
        self.assertLess(runtime.index('RenegadeVitaFfpProgramWarm::Record_Resident_Keys("level-prepare");'), ready)
        self.assertLess(ready, runtime.index('A4 level preparation: complete owner='))
        warm = (RENDERER / 'ww3d_vita_ffp_program_warm.cpp').read_text()
        self.assertIn('first-use: version=1 kind=%s phase=%s level=%s frame=%u', warm)
        batch = warm[warm.index('#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT\n'):]
        batch = batch[:batch.index('#else')]
        # Only development checkpoints ever compile a program on request.
        self.assertIn('vglRenegadeCompileFfpProgram(fragment', batch)
        self.assertNotIn('vglRenegadeCompileFfpProgram(fragment', warm.replace(batch, ''))

    def test_movie_picture_uses_a_listed_plain_program(self):
        movie = (ROOT / 'port/platform/a4_binkmovie_boundary.cpp').read_text()
        render = movie[movie.index('GLfloat previous_color[4]'):]
        state = render.index('ShaderClass::_PresetOpaque2DShader, true, false);')
        self.assertLess(state, render.index('glBegin('))
        self.assertLess(state, render.index('glIsEnabled('))


if __name__ == '__main__':
    unittest.main()
