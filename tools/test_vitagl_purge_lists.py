"""vitaGL purge lists: nothing is freed while the GPU can still read it."""
from pathlib import Path
import os
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PATCHES = ROOT / 'port/renderer/vita/dependency-patches'
BEFORE = ['compact-unlit', 'indexed-immediate', 'full-rgba-upload', 'dds-chain',
          'projective-immediate', 'attribute-invalidation', 'immediate-vertex-records',
          'ffp-program-cache']
TARBALL = Path(os.environ.get('RENEGADE_VITAGL_TARBALL',
                              ROOT / 'build/deps/vitagl-demo/source.tar.gz'))


def between(text, first, last):
    start = text.index(first)
    return text[start:text.index(last, start)]


def extract(source):
    """The lists, the marking code, the collector and the end of the swap."""
    shared = (source / 'shared.h').read_text()
    marking = (source / 'utils/mem_utils.h').read_text()
    gxm = (source / 'gxm.c').read_text()
    text = '\n'.join(re.findall(r'#define FRAME_PURGE_[^\n]*', shared)) + '\n'
    text += between(marking, '// Garbage collector related stuffs', '#ifdef HAVE_SHARED_RENDERTARGETS')
    old_target_macro = re.search(r'#define _mark_rt_as_dirty\(x\) frame[^\n]*\n', marking)
    if old_target_macro:
        text += old_target_macro[0]
    text += between(gxm, 'void *frame_purge_list[', 'static int gc_thread_priority')
    text += between(gxm, '// Garbage collector\n', 'GLboolean start_shader_compiler')
    return text + ('static void end_of_swap(void) {\n' +
                   between(gxm, '\t// Starting garbage collector job', '\n}\n') + '\n}\n')


@unittest.skipUnless(TARBALL.exists(), 'pinned vitaGL tarball unavailable')
class PurgeListTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.folder = tempfile.TemporaryDirectory(prefix='renegade-purge-lists-')
        cls.binaries = {}
        for name, patches in (('upstream', BEFORE), ('patched', BEFORE + ['purge-lists'])):
            tree = Path(cls.folder.name) / name
            tree.mkdir()
            subprocess.run(['tar', '-xzf', str(TARBALL), '--strip-components=1', '-C', str(tree)],
                           check=True)
            for patch in patches:
                subprocess.run(['patch', '--batch', '--fuzz=0', '-p1', '-i',
                                str(PATCHES / ('vitagl-' + patch + '.patch'))],
                               cwd=tree, check=True, capture_output=True)
            (tree / 'purge_extract.inc').write_text(extract(tree / 'source'))
            binary = tree / 'purge-lists'
            subprocess.run(['gcc', '-std=gnu11', '-O1', '-g', '-Wall', '-Wno-unused-variable',
                            '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                            '-I' + str(tree), str(ROOT / 'tools/vitagl_purge_lists_test.c'),
                            '-o', str(binary), '-lpthread'], check=True, capture_output=True)
            cls.binaries[name] = binary

    @classmethod
    def tearDownClass(cls):
        cls.folder.cleanup()

    def run_case(self, name, *arguments):
        return subprocess.run([str(self.binaries[name])] + [str(a) for a in arguments],
                              capture_output=True, text=True, timeout=120)

    def youngest(self, name, *arguments):
        result = self.run_case(name, *arguments)
        match = re.search(r'twice=(\d+) youngest=(\d+)', result.stdout)
        self.assertIsNotNone(match, result.stdout + result.stderr)
        self.assertEqual(match[1], '0', result.stdout)
        return int(match[2]), result.returncode

    def test_a_late_collector_never_frees_early(self):
        for late in range(4):
            self.assertEqual(self.youngest('patched', late, 3), (4, 0), late)
        # The drawing thread runs ahead until all permits are used.
        self.assertEqual(self.youngest('patched', 4, 3, 'ahead'), (4, 0))

    def test_the_former_collector_frees_early(self):
        """The defect this patch removes: each late cycle costs one frame."""
        self.assertEqual(self.youngest('upstream', 0, 3)[0], 4)
        self.assertEqual(self.youngest('upstream', 2, 3), (2, 1))
        self.assertEqual(self.youngest('upstream', 4, 3, 'ahead'), (1, 1))

    def test_a_full_list_does_not_run_into_the_next_one(self):
        self.assertEqual(self.youngest('patched', 0, 17000), (4, 0))
        former = self.run_case('upstream', 0, 17000)
        self.assertNotEqual(former.returncode, 0)
        self.assertIn('runtime error', former.stderr)

    def test_every_forced_cycle_moves_the_open_list(self):
        source = Path(self.folder.name) / 'patched/source'
        allocator = (source / 'utils/gpu_utils.c').read_text()
        self.assertEqual(allocator.count('vgl_purge_next_frame();'), 2)
        self.assertNotIn('gc_mutex', allocator)
        swap = (source / 'gxm.c').read_text()
        self.assertEqual(swap.count('frame_purge_idx = ('), 1)

    def test_build_script_applies_the_patch(self):
        script = (ROOT / 'tools/build_vitagl_demo.sh').read_text()
        self.assertLess(script.index('-p1 < "$program_cache_patch"'),
                        script.index('-p1 < "$purge_patch"'))
        self.assertLess(script.index('-p1 < "$purge_patch"'), script.index('make -C'))
        identity = script[script.index('identity=$('):]
        self.assertIn('"$purge_patch"', identity[:identity.index('\n')])
        archive = script[script.index('tar -xzf "$work/source.tar.gz" --strip-components=1 -C "$work/source" \\'):]
        archive = archive[:archive.index('patch --batch')]
        for name in re.findall(r'^\+\+\+ b/(\S+)', (PATCHES / 'vitagl-purge-lists.patch').read_text(), re.M):
            self.assertIn(name, archive)


class AttachedDepthTests(unittest.TestCase):
    def test_offscreen_snapshot_excludes_retired_storage_and_counts_pool_fallback(self):
        patch = (PATCHES / 'vitagl-depth-stats.patch').read_text()
        script = (ROOT / 'tools/build_vitagl_demo.sh').read_text()
        self.assertIn('"$depth_patch"', re.search(r'^identity=.*$', script, re.M)[0])
        self.assertIn('--patch "$depth_patch"', script)
        self.assertLess(script.index('-p1 < "$depth_patch"'), script.index('make -C'))
        self.assertIn('"vitaGL-$revision/source/framebuffers.c"', script)
        # Compile the exact added function with fake, bounded allocator records.
        code = '\n'.join(line[1:] for line in patch.split('--- a/source/gxm.c')[0].splitlines()
                         if line.startswith('+') and not line.startswith('+++'))
        program = r'''
#include <stdint.h>
#include <assert.h>
enum { BUFFERS_NUM = 256, DEPTHBUFFER_READY = 2, VGL_MEM_VRAM = 1 };
typedef struct { void *depthData; } surface;
typedef struct {
    int active, depthbuffer_state, width, height;
    surface depthbuffer, *depthbuffer_ptr;
} framebuffer;
static framebuffer framebuffers[BUFFERS_NUM];
typedef struct { uint32_t size, pool; } allocation;
uint32_t vgl_mem_get_type_by_addr(void *p) { return ((allocation*)p)->pool; }
uint32_t vgl_malloc_usable_size(void *p) { return ((allocation*)p)->size; }
@CODE@
int main(void) {
    allocation vram = {524288, VGL_MEM_VRAM}, other = {524288, 2}, small = {8192, VGL_MEM_VRAM};
    for (int i = 0; i < 7; ++i) {
        framebuffer *fb = &framebuffers[i];
        fb->active = 1;
        fb->depthbuffer_state = DEPTHBUFFER_READY;
        fb->width = fb->height = 256;
        fb->depthbuffer_ptr = &fb->depthbuffer;
        fb->depthbuffer.depthData = (void *)(uintptr_t)1; // must never be read
    }
    framebuffers[0].depthbuffer.depthData = &vram;
    framebuffers[1].depthbuffer.depthData = &other;
    framebuffers[2].depthbuffer.depthData = &small;
    framebuffers[2].height = 4;
    framebuffers[3].active = 0;
    framebuffers[4].depthbuffer_state = 1;
    framebuffers[5].depthbuffer_ptr = &framebuffers[0].depthbuffer;
    framebuffers[6].depthbuffer.depthData = 0;
    vglRenegadeDepthCreated = 7;
    uint32_t out[7] = {0};
    assert(vglRenegadeGetDepthStats(0, 0) == 0);
    assert(vglRenegadeGetDepthStats(out, 1) == 1 && out[0] == 7 && out[1] == 0);
    assert(vglRenegadeGetDepthStats(out, 7) == 6 && out[6] == 0);
    assert(out[1] == 3 && out[2] == 1056768 && out[3] == 532480);
    assert(out[4] == 2 && out[5] == 524288);
    framebuffers[0].depthbuffer_ptr = 0; // detached, collector may still hold it
    assert(vglRenegadeGetDepthStats(out, 6) == 6);
    assert(out[0] == 7 && out[1] == 2 && out[3] == 8192 && out[4] == 1 && out[5] == 0);
}
'''
        with tempfile.TemporaryDirectory() as directory:
            binary = Path(directory) / 'depth'
            subprocess.run(['gcc', '-std=c11', '-Wall', '-Werror', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all', '-x', 'c', '-', '-o', str(binary)],
                           input=program.replace('@CODE@', code), text=True, check=True)
            subprocess.run([str(binary)], check=True)


if __name__ == '__main__':
    unittest.main()
