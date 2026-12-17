"""Exercise the renderer's pool snapshot and static-mesh reserve math."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RENDERER = ROOT / 'port/renderer/vita/ww3d_vita_renderer.cpp'

FIXTURE = r"""
#include <cassert>
#include <cstdint>
#include <random>
#include <initializer_list>
enum { VGL_MEM_VRAM, VGL_MEM_RAM, VGL_MEM_SLOW, VGL_MEM_BUDGET,
#ifdef EXTRA_POOL
    EXTRA,
#endif
    VGL_MEM_EXTERNAL, VGL_MEM_ALL };
#define RENEGADE_VITAGL_HAS_PHYCONT_MEM 1
#define RENEGADE_VITAGL_PHYCONT_MEM VGL_MEM_SLOW
uint32_t pools[VGL_MEM_EXTERNAL];
unsigned walks;
uint32_t vglMemFree(unsigned pool) {
    if (pool != VGL_MEM_ALL) { ++walks; return pools[pool]; }
    uint32_t n = 0;
    for (unsigned i=0; i<VGL_MEM_EXTERNAL; ++i) n += vglMemFree(i);
    return n;
}
uint32_t vglMemTotal(unsigned pool) {
    return pool == VGL_MEM_ALL ? VGL_MEM_EXTERNAL * 67108864U : 67108864U;
}
"""

CHECK = r"""
int main() {
    std::mt19937 rng(269);
    for (int round=0; round<10002; ++round) {
        for (auto &pool:pools)
            pool = round == 0 ? 0 : round == 1 ? 67108864U : rng()%67108865U;
        const uint32_t sum = vglMemFree(VGL_MEM_ALL);
        BackendMemoryStatistics s = {};
        uint64_t total, free_bytes;
        walks = 0;
        Read_VitaGL_Pools(s, total, free_bytes);
        assert(s.all_free == sum && s.all_total == vglMemTotal(VGL_MEM_ALL));
        assert(s.ram_free == pools[1] && s.vram_free == pools[0]);
        assert(s.slow_free == pools[2] && free_bytes == pools[3]);
        assert(s.ram_total == total && s.vram_total == total && s.slow_total == total);
#ifdef EXTRA_POOL
        assert(!Known_VitaGL_Pools());
#else
        assert(walks == 4);
#endif
        for (uint32_t need : {0U, 16777216U, sum, sum+1U, sum ? sum-1U : 0U}) {
            walks = 0;
            assert(VitaGL_Has_Reserve(need) == (sum >= need));
            assert(walks <= VGL_MEM_EXTERNAL);
#ifndef EXTRA_POOL
            if (need <= pools[0]) assert(walks == 1);
#endif
        }
    }
}
"""


class PoolSnapshot(unittest.TestCase):
    def test_totals_and_thresholds(self):
        source = RENDERER.read_text()
        header = RENDERER.with_suffix('.h').read_text()
        start = header.index('struct BackendMemoryStatistics {')
        fields = header[start:header.index('};', start) + 2]
        start = source.index('uint64_t VitaGL_Phycont_Mem_Total()')
        code = source[start:source.index('void Log_VitaGL_Memory()', start)]
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'pools.cpp'
            path.write_text('\n'.join([FIXTURE, fields, code, CHECK]))
            for flags in ([], ['-DEXTRA_POOL']):
                with self.subTest(flags=flags):
                    subprocess.run(['g++', '-std=c++17', '-O2', '-Wall', '-Werror',
                                    '-fsanitize=address,undefined', '-no-pie',
                                    '-fno-sanitize-recover=all', *flags, str(path),
                                    '-o', str(path.with_suffix(''))], check=True)
                    subprocess.run([str(path.with_suffix(''))], check=True, timeout=20)
