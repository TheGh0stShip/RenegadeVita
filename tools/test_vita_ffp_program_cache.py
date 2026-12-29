"""vitaGL FFP program cache: patch application, wiring and key-record logic."""
from pathlib import Path
import os
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PATCHES = ROOT / 'port/renderer/vita/dependency-patches'
ORDER = ['compact-unlit', 'indexed-immediate', 'full-rgba-upload', 'dds-chain',
         'projective-immediate', 'attribute-invalidation', 'immediate-vertex-records',
         'ffp-program-cache', 'ffp-program-set']
TARBALL = Path(os.environ.get('RENEGADE_VITAGL_TARBALL',
                              ROOT / 'build/deps/vitagl-demo/source.tar.gz'))
WARM_H = ROOT / 'port/renderer/vita/ww3d_vita_ffp_program_warm.h'


def stat_names(text, prefix):
    body = text[text.index(prefix + 'VERSION'):]
    body = body[:body.index(prefix + 'COUNT')]
    return [name[len(prefix):] for name in re.findall(prefix + r'[A-Z_]+', body)]


class FfpProgramCacheTests(unittest.TestCase):
    @unittest.skipUnless(TARBALL.exists(), 'pinned vitaGL tarball unavailable')
    def test_opaque_white_stream_is_scoped_to_one_frame(self):
        def function(source, name):
            start = source.index('void ' + name + '(')
            return source[start:source.index('\n}', start) + 2]

        with tempfile.TemporaryDirectory(prefix='renegade-ffp-white-') as tmp:
            folder = Path(tmp)
            subprocess.run(['tar', '-xzf', str(TARBALL), '--strip-components=1', '-C', tmp], check=True)
            for name in [*ORDER, 'purge-lists', 'draw-state', 'depth-stats', 'white-stream']:
                subprocess.run(['patch', '--batch', '--fuzz=0', '-p1', '-i',
                                str(PATCHES / ('vitagl-' + name + '.patch'))],
                               cwd=tmp, check=True, capture_output=True)
            ffp = (folder / 'source/ffp.c').read_text()
            draw = (folder / 'source/draw.c').read_text()
            gxm = (folder / 'source/gxm.c').read_text()
            self.assertIn('vglRenegadeForgetWhiteStream();\n\tvgl_framecount++;', gxm)
            start = ffp.index('static const GLfloat *rv_white_source;')
            end = ffp.index('void _glDrawElements_FixedFunctionIMPL(', start)
            upload = ffp.index('// Uploading vertex streams', end)
            stop = ffp.index('#ifdef HAVE_PROFILING', upload)
            (folder / 'white_upload.inc').write_text('\n'.join((
                function(ffp, 'glColorPointer'), function(draw, 'glDrawRangeElements'),
                ffp[start:end], 'static void upload(uint32_t top_idx, uint32_t base_idx) {',
                ffp[upload:stop], '}')))
            # Static arrays must fit vitaGL's 32-bit pointer slots in this host fixture.
            for extra in ([], ['-DDISABLE_CIRCULAR_POOL'], ['-DCIRCULAR_POOL_SPEEDHACK']):
                with self.subTest(flags=extra):
                    subprocess.run(['gcc', '-std=gnu11', '-O1', '-fno-pie', '-no-pie',
                                    '-Wno-pointer-to-int-cast', '-fsanitize=address,undefined',
                                    '-fno-sanitize-recover=all', *extra, '-I', tmp,
                                    str(ROOT / 'tools/vitagl_white_stream_test.c'), '-o', 'white'],
                                   cwd=tmp, check=True)
                    subprocess.run([str(folder / 'white')], cwd=tmp, check=True, timeout=30)

            renderer = (ROOT / 'port/renderer/vita/ww3d_vita_renderer.cpp').read_text()
            start = renderer.index('struct VertexArrayStreams {')
            end = renderer.index('static void Draw_Vertex_Array_Batch(', start)
            (folder / 'white_draw.inc').write_text(renderer[start:end])
            flags = ['-O1', '-fno-pie', '-fsanitize=address,undefined',
                     '-fno-sanitize-recover=all', '-I', tmp]
            subprocess.run(['gcc', *flags, '-Dmain=white_test_main', '-Wno-pointer-to-int-cast',
                            '-c', str(ROOT / 'tools/vitagl_white_stream_test.c'), '-o', 'white.o'],
                           cwd=tmp, check=True)
            subprocess.run(['g++', *flags, '-no-pie', '-std=c++17', 'white.o',
                            str(ROOT / 'tools/vitagl_white_dispatch_test.cpp'), '-o', 'dispatch'],
                           cwd=tmp, check=True)
            subprocess.run([str(folder / 'dispatch')], cwd=tmp, check=True, timeout=30)

    @unittest.skipUnless(TARBALL.exists(), 'pinned vitaGL tarball unavailable')
    def test_patch_applies_in_build_order_and_redirects_every_ffp_path(self):
        with tempfile.TemporaryDirectory(prefix='renegade-ffp-cache-') as folder:
            subprocess.run(['tar', '-xzf', str(TARBALL), '--strip-components=1', '-C', folder],
                           check=True)
            for name in ORDER:
                subprocess.run(['patch', '--batch', '--fuzz=0', '-p1', '-i',
                                str(PATCHES / ('vitagl-' + name + '.patch'))],
                               cwd=folder, check=True, capture_output=True)
            ffp = (Path(folder) / 'source/ffp.c').read_text()
            vgl = (Path(folder) / 'source/vgl.c').read_text()
        # One function names, loads, compiles and stores a program, for first
        # use as for the pre-warm, in the application-owned directory.
        self.assertEqual(ffp.count('"%s/v/%08X-%d.gxp", vgl_renegade_ffp_cache_path'), 1)
        self.assertEqual(ffp.count('"%s/f/%08X-%016llX.gxp", vgl_renegade_ffp_cache_path'), 1)
        self.assertNotIn('sprintf(fname, "ux0:data/shader_cache', ffp)
        self.assertEqual(ffp.count('shark_compile_shader_extended('), 1)
        self.assertEqual(ffp.count('renegade_load_cached_ffp_program(fname)'), 1)
        self.assertIn('sceGxmProgramCheck(prog) != 0', ffp)
        reload = ffp[ffp.index('uint8_t reload_ffp_shaders('):
                     ffp.index('void _glDrawArrays_FixedFunctionIMPL(')]
        self.assertEqual(reload.count('renegade_obtain_ffp_program('), 2)
        self.assertEqual(reload.count('GL_FALSE, &builtin)'), 2)
        # The patcher owns both timestamp reads. A cached draw never starts
        # an outer timer, and first-use events report the actual link time.
        # vitaGL's separate optional HAVE_PROFILING wraps the whole reload.
        linking = reload[reload.index('if (ffp_dirty_vert_attr) {'):
                         reload.index('ffp_blend_info.raw = blend_info.raw;')]
        self.assertNotIn('sceKernelGetProcessTimeLow()', linking)
        self.assertEqual(reload.count('&link_us))'), 2)
        self.assertEqual(reload.count(', link_us);'), 2)
        obtain = ffp[ffp.index('static SceGxmProgram *renegade_obtain_ffp_program('):]
        obtain = obtain[:obtain.index('\n}\n')]
        self.assertLess(obtain.index('renegade_ffp_source('),
                        obtain.index('renegade_load_cached_ffp_program('))
        self.assertLess(obtain.index('else if (!prewarm)'),
                        obtain.index('renegade_compile_ffp_program('))
        # The key alone decides the text: the draw path no longer builds any.
        self.assertNotIn('ffp_frag_src', ffp)
        self.assertNotIn('ffp_vert_src', ffp)
        # Pre-warm never evicts and restores the active program globals.
        prewarm = ffp[ffp.index('void vglRenegadePrewarmFfpPrograms('):
                      ffp.index('int vglRenegadePrewarmFfpLinks(')]
        self.assertIn('vert_shader_cache_size < SHADER_CACHE_SIZE', prewarm)
        self.assertIn('frag_shader_cache_size < FRAG_SHADER_CACHE_SIZE', prewarm)
        self.assertEqual(prewarm.count('GL_TRUE, &builtin)'), 2)
        for name in ['ffp_vertex_program', 'ffp_vertex_params', 'ffp_vertex_attribs',
                     'ffp_fragment_program', 'ffp_fragment_params']:
            self.assertIn('%s = saved_%s;' % (name, name.replace('ffp_', '')), prewarm)
        # vglInit derives the FFP directory from the application root and
        # creates it (and v/, f/) at runtime; the default stays upstream's.
        init = vgl[vgl.index('if (shader_cache_root[0]) {'):]
        init = init[:init.index('#ifdef HAVE_SHADER_CACHE')]
        self.assertIn('"%s/ffp-%s", shader_cache_root, vglRenegadeGetFfpCacheTag()', init)
        self.assertIn('sceIoMkdir(vgl_renegade_ffp_cache_path, 0777);', init)
        self.assertIn('"ux0:data/shader_cache/v%d", FFP_SHADER_CACHE_MAGIC', init)
        # The tag carries revision, FFP magic, WVP mode and patch digest.
        self.assertIn('return VGL_GIT_HASH "-m" RENEGADE_FFP_STR(FFP_SHADER_CACHE_MAGIC) '
                      '"-w" RENEGADE_FFP_STR(WVP_ON_GPU) "-p" RENEGADE_VGL_FFP_CACHE_DIGEST;', ffp)

    @unittest.skipUnless(TARBALL.exists(), 'pinned vitaGL tarball unavailable')
    def test_prewarm_and_loader_against_mocks(self):
        """Compile the patched cache types, loader, key export and pre-warm
        with GXM/IO mocks: exact file bytes inserted, invalid files rejected,
        resident and out-of-mask keys skipped, no wrap, globals restored. Also
        the order of program sources, first-use events, the memo of patched
        programs and eviction from the full ring."""
        with tempfile.TemporaryDirectory(prefix='renegade-ffp-prewarm-') as folder:
            subprocess.run(['tar', '-xzf', str(TARBALL), '--strip-components=1', '-C', folder],
                           check=True)
            for name in ORDER:
                subprocess.run(['patch', '--batch', '--fuzz=0', '-p1', '-i',
                                str(PATCHES / ('vitagl-' + name + '.patch'))],
                               cwd=folder, check=True, capture_output=True)
            ffp = (Path(folder) / 'source/ffp.c').read_text()
            start = ffp.index('#define SHADER_CACHE_SIZE 256')
            sizes = ffp[start:ffp.index('#ifdef HAVE_WVP_ON_GPU', start)]
            start = ffp.index('typedef struct {\n\tSceGxmProgram *prog;')
            types = ffp[start:ffp.index('uint8_t ffp_vertex_num_params', start)]
            start = ffp.index('// Renegade platform extension: application-owned FFP GXP cache')
            loader = ffp[start:ffp.index('uint8_t reload_ffp_shaders(', start)]
            tail = ffp[ffp.index('// Renegade platform extension: export the FFP program keys'):]
            (Path(folder) / 'ffp_extract.inc').write_text(sizes + types + loader + tail)
            binary = Path(folder) / 'prewarm'
            subprocess.run(['gcc', '-std=gnu11', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
                            '-Wno-format', '-Wno-unused-function',
                            '-Wno-pointer-to-int-cast', '-Wno-int-to-pointer-cast',
                            '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                            '-fno-omit-frame-pointer', '-I' + folder,
                            str(ROOT / 'tools/vitagl_ffp_prewarm_test.c'), '-o', str(binary)],
                           check=True)
            result = subprocess.run([str(binary)], check=True, capture_output=True, text=True)
            self.assertIn('OK', result.stdout)

    def test_stat_indices_match_between_patches_and_port(self):
        added = ''.join(line[1:] for name in ('ffp-program-cache', 'ffp-program-set')
                        for line in (PATCHES / ('vitagl-%s.patch' % name)).read_text().splitlines(True)
                        if line.startswith('+\tRENEGADE_FFP_STAT_') and line.endswith(',\n'))
        patch_names = re.findall(r'^\tRENEGADE_FFP_STAT_([A-Z_]+),$', added, re.M)
        port_names = stat_names(WARM_H.read_text(), 'STAT_')
        self.assertEqual(patch_names, port_names)
        self.assertGreater(len(port_names), 20)

    def test_build_script_applies_versions_and_reextracts(self):
        script = (ROOT / 'tools/build_vitagl_demo.sh').read_text()
        self.assertIn('vitagl-ffp-program-cache.patch', script)
        self.assertLess(script.index('-p1 < "$attribute_patch"'),
                        script.index('-p1 < "$program_cache_patch"'))
        self.assertLess(script.index('-p1 < "$program_cache_patch"'), script.index('make -C'))
        identity = script[script.index('identity=$('):]
        self.assertIn('"$program_cache_patch"', identity[:identity.index('\n')])
        extract = script[script.index('tar -xzf "$work/source.tar.gz" --strip-components=1 -C "$work/source" \\'):]
        extract = extract[:extract.index('patch --batch')]
        self.assertIn('source/vgl.c', extract)
        self.assertIn('source/ffp.c', extract)
        self.assertIn('-DRENEGADE_VGL_FFP_CACHE_DIGEST=', script)
        digest = script[script.index('ffp_cache_digest=$('):script.index('make -C')]
        # The tag names the program text and nothing else, so that a change
        # elsewhere in vitaGL does not disown the shipped programs.
        for name in ['ffp_program_key.h', 'ffp_program_text.h', 'shaders/ffp_v.h',
                     'shaders/ffp_f.h', 'texture_combiners/']:
            self.assertIn(name, digest[:digest.index('sha256sum')])
        self.assertNotIn('ffp.c', digest[:digest.index('sha256sum')])

    def test_renderer_and_runtime_wiring(self):
        renderer = (ROOT / 'port/renderer/vita/ww3d_vita_renderer.cpp').read_text()
        self.assertIn('vglSetShaderCachePath(shader_cache_path);', renderer)
        self.assertIn('"ux0:data/renegade/cache/vitagl-shader-cache"', renderer)
        init = renderer[renderer.index('const GLboolean resolution_fallback = vglInitExtended('):]
        self.assertIn('RenegadeVitaFfpProgramWarm::Prewarm_From_Record("renderer-init");',
                      init[:init.index('Log_VitaGL_Memory();')])
        self.assertLess(renderer.index('vglSetShaderCachePath(shader_cache_path);'),
                        renderer.index('Prewarm_From_Record("renderer-init")'))
        self.assertEqual(renderer.count('RenegadeVitaFfpProgramWarm::Sample_Window('), 1)
        self.assertEqual(renderer.count('RenegadeVitaFfpProgramWarm::Record_Resident_Keys('), 1)
        runtime = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()
        prepare = runtime[runtime.index('void Prepare_Original_Level_Loading_Resources('):]
        self.assertIn('RenegadeVitaFfpProgramWarm::Record_Resident_Keys("level-prepare");',
                      prepare[:prepare.index('Warm_Level_Cinematic_Preset_Models(')])
        cmake = (ROOT / 'CMakeLists.txt').read_text()
        self.assertIn('port/renderer/vita/ww3d_vita_ffp_program_warm.cpp', cmake)
        self.assertIn('port/renderer/vita/ww3d_vita_ffp_program_pack.cpp', cmake)
        warm = (ROOT / 'port/renderer/vita/ww3d_vita_ffp_program_warm.cpp').read_text()
        opened = warm.index('RenegadeVitaFfpProgramPack::Open(vglRenegadeGetFfpCacheTag())')
        self.assertLess(opened, warm.index('vglRenegadeSetFfpProgramSource(Pack_Source);'))
        self.assertLess(opened, warm.index('if (enabled) Prewarm_Pack();'))

    def test_key_record_harness(self):
        with tempfile.TemporaryDirectory(prefix='renegade-ffp-keys-') as folder:
            binary = Path(folder) / 'test'
            subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
                            '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                            '-fno-omit-frame-pointer',
                            '-I' + str(ROOT / 'port/renderer/vita'),
                            str(ROOT / 'tools/vita_ffp_program_keys_test.cpp'),
                            '-o', str(binary)], check=True)
            result = subprocess.run([str(binary)], check=True, capture_output=True, text=True)
            self.assertIn('OK', result.stdout)


if __name__ == '__main__':
    unittest.main()
