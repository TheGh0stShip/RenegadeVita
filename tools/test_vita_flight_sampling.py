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
