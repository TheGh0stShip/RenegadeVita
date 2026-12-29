"""Replay the Vita recorder's real sampling functions across uneven level loads."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def extract(text, signature, end='\n}'):
    start = text.index(signature)
    return text[start:text.index(end, start) + len(end)]


class FlightSampling(unittest.TestCase):
    def test_depth_budget_and_purge_age(self):
        renderer = ROOT / 'port/renderer/vita'
        header = (renderer / 'ww3d_vita_renderer.h').read_text()
        cpp = (renderer / 'ww3d_vita_renderer.cpp').read_text()
        runtime = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()
        self.assertIn('Log_Offscreen_Depth(point, mission, frame, &reading.pools);', runtime)
        self.assertIn('if (g_depth_followup) Log_Offscreen_Depth("post-start"', runtime)
        source = '\n'.join([
            '#include <cassert>\n#include <cstdint>\n#define __vita__ 1',
            extract(header, 'struct BackendMemoryStatistics', '\n};'),
            extract(header, 'struct OffscreenDepthStatistics', '\n};'),
            DEPTH,
            extract(cpp, 'bool Query_Offscreen_Depth('),
            extract(runtime, 'bool Early_Depth_Sample_Due('),
            DEPTH_RUN,
        ])
        with tempfile.TemporaryDirectory() as work:
            binary = Path(work) / 'depth'
            subprocess.run(['g++', '-std=c++17', '-O2', '-Wall', '-Werror',
                            '-fsanitize=address,undefined', '-no-pie',
                            '-fno-sanitize-recover=all', '-x', 'c++', '-', '-o', str(binary)],
                           input=source, text=True, check=True)
            subprocess.run([str(binary)], check=True, timeout=10)

    def test_transition_and_busy_mixer(self):
        code = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()
        flight = (ROOT / 'port/developer/a35_campaign_flight_recorder.h').read_text()
        capture = (ROOT / 'port/developer/a31_capture_telemetry.h').read_text()
        renderer = (ROOT / 'port/renderer/vita/ww3d_vita_renderer.h').read_text()
        self.assertIn('flight_memory_age = 0U;\n\t\t\t\tA35_Campaign_Flight_Reset(', code)
        self.assertIn('Make_Flight_Audio_State(result.frames)', code)
        source = '\n'.join([
            '#include <cassert>\n#include <cstring>\n#include "renegade_miles_runtime_stats.h"',
            extract(flight, 'struct A35CampaignFlightAudioState', '\n};'),
            extract(capture, 'struct A31MemoryTelemetry', '\n};'),
            'namespace RenegadeVitaRenderer {',
            extract(renderer, 'struct BackendMemoryStatistics', '\n};'),
            FIXTURE,
            extract(code, 'static uint32_t flight_audio_peak_us'),
            extract(code, 'void Copy_Flight_Memory(A31MemoryTelemetry &output)\n{'),
            RUN,
        ])
        with tempfile.TemporaryDirectory() as work:
            binary = Path(work) / 'sample'
            subprocess.run(['g++', '-std=c++17', '-O2', '-Wall', '-Werror',
                            '-fsanitize=address,undefined', '-no-pie',
                            '-fno-sanitize-recover=all', '-I'+str(ROOT / 'port/audio/vita'),
                            '-x', 'c++', '-', '-o', str(binary)], input=source,
                           text=True, check=True)
            subprocess.run([str(binary)], timeout=10, check=True)


DEPTH = r"""
enum { VGL_MEM_VRAM, kTimingWindowFrames = 120 };
unsigned cycles, depth_queries, walks;
bool known = true;
bool Known_VitaGL_Pools() { return known; }
unsigned vglMemFree(unsigned kind) { assert(kind == VGL_MEM_VRAM); ++walks; return 1234; }
unsigned vglRenegadeGetPurgeStats(uint32_t *p, unsigned n) { *p=cycles; return n; }
unsigned vglRenegadeGetDepthStats(uint32_t *p, unsigned n) {
    ++depth_queries;
    for (unsigned i=0; i<n; ++i) p[i]=10+i;
    return n;
}
"""

DEPTH_RUN = r"""
int main() {
    BackendMemoryStatistics pools = {};
    pools.available = true;
    pools.vram_free = 9876;
    OffscreenDepthStatistics d;
    const uint32_t start = UINT32_MAX-4;
    cycles = start;
    assert(Query_Offscreen_Depth(d, &pools, nullptr));
    assert(walks == 0 && d.vram_free == 9876 && d.created==10 && d.vram_bytes_256==15);
    for (unsigned i=0; i<8; ++i, ++cycles)
        assert(!Query_Offscreen_Depth(d, nullptr, &start));
    assert(walks == 0 && depth_queries == 1);
    assert(Query_Offscreen_Depth(d, nullptr, &start));
    assert(walks == 1 && depth_queries == 2 && d.vram_free == 1234);
    pools.available = false;
    assert(Query_Offscreen_Depth(d, &pools, nullptr) && d.vram_free == 1234);
    known = false;
    assert(!Query_Offscreen_Depth(d, nullptr, nullptr) && walks == 2 && d.vram_free == 0);
    for (unsigned frame=0; frame<245; ++frame) {
        assert(Early_Depth_Sample_Due(frame,25999) == (frame>=8 && frame<120));
        assert(!Early_Depth_Sample_Due(frame,26000));
    }
}
"""


FIXTURE = r"""
unsigned free_now, queries;
bool Query_Backend_Memory(BackendMemoryStatistics &s) {
    ++queries;
    s.available = true;
    s.all_free = free_now;
    return true;
}
}
struct WWAudioClass {
    static WWAudioClass *Get_Instance() { return nullptr; }
    float Get_Dialog_Volume() { return 0; }
    float Get_Cinematic_Volume() { return 0; }
};
void A30_Vita_Log(const char*, ...) {}
uint64_t sceKernelGetProcessTimeWide() { static uint64_t n; return ++n; }
bool busy;
unsigned position, blocking, attempts;
void Renegade_Miles_Get_Runtime_Stats(RenegadeMilesRuntimeStats *s) {
    ++blocking;
    s->active_stream_position_ms = position;
}
bool Renegade_Miles_Try_Runtime_Stats(RenegadeMilesRuntimeStats *s) {
    ++attempts;
    if (busy) return false;
    s->active_stream_position_ms = position;
    return true;
}
"""

RUN = r"""
int main() {
    using namespace RenegadeVitaRenderer;
    for (unsigned level=1;level<=3;++level) {
        flight_memory_age = 0;
        blocking = attempts = queries = 0;
        for (unsigned frame=1;frame<=37;++frame) {
            free_now = position = 1000*level + frame;
            busy = frame >= 31 && frame <= 32;
            A31MemoryTelemetry mem = {};
            Copy_Flight_Memory(mem);
            auto audio = Make_Flight_Audio_State(frame);
            assert(mem.available && mem.vitagl_all_free == 1000*level+1);
            assert(audio.active_stream_position_ms == 1000*level+(frame<33 ? 1:33));
        }
        assert(blocking==1 && queries==1 && attempts==3);
    }
    assert(flight_audio_deferred==6);
    // The walk of the graphics pools stalls a frame: once a minute, not more.
    flight_memory_age = queries = 0;
    for (unsigned frame=1;frame<=5400;++frame) {
        A31MemoryTelemetry mem = {};
        free_now = frame;
        Copy_Flight_Memory(mem);
        assert(mem.vitagl_all_free == (frame-1)/1800*1800+1);
    }
    assert(queries==3);
}
"""
