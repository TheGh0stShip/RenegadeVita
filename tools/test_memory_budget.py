"""One memory budget for all loading ahead of use (a39_memory_budget.h)."""
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
RUNTIME = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()

PROGRAM = r'''
#undef NDEBUG
#include "a39_memory_budget.h"
#include <cassert>
#include <cstring>
using namespace RenegadeMemoryBudget;

static const uint64_t MiB = 1024U * 1024U;
static unsigned walks;
static Free now;
static Free Measure() { ++walks; return now; }

int main()
{
	// The console figures of 24 December: 192 MiB of heap, 64.7 MB claimed.
	assert(Heap_Left(201326592U, 64704512U, 58904U) == 136680984U);
	assert(Heap_Left(100U, 200U, 7U) == 7U);
	assert(Play_Heap_Deficit(192*MiB, 160*MiB, MiB) == 0);
	assert(Play_Heap_Deficit(192*MiB, 170*MiB, 32*MiB) == 0);
	assert(Play_Heap_Deficit(192*MiB, 172*MiB, 9*MiB) == 12*MiB);
	assert(Play_Heap_Deficit(192*MiB, 172*MiB, 24*MiB) == 8*MiB);
	assert(Play_Heap_Deficit(192*MiB, 193*MiB, 0) == 32*MiB);
	// Free main memory before vitaGL starts: handheld with the extension, PSTV without.
	assert(Extended_Memory_Granted(148897792U) && !Extended_Memory_Granted(34603008U));

	// Tightening the graphics memory stops the users in the documented order.
	const User order[] = { DEVELOPMENT, SHADOW_TARGETS, SHADER_SET, FIRST_USE,
		STATIC_GEOMETRY, SOLDIER_ANIMATIONS, LEVEL_MODELS, LEVEL_TEXTURES };
	uint64_t previous = ~static_cast<uint64_t>(0U);
	for (User user : order) {
		uint64_t stop = 100U * MiB;
		while (stop != 0U && Allowance(user, Free{ true, stop, 150U * MiB }) != 0U) stop -= MiB;
		assert(stop != 0U && stop <= previous);
		previous = stop;
	}
	assert(previous == 24U * MiB);
	// Sounds live in the heap only and leave it 64 MiB.
	assert(Allowance(SOUND_READ_AHEAD, Free{ true, 0U, 70U * MiB }) == 6U * MiB);
	assert(Allowance(SOUND_READ_AHEAD, Free{ true, 0U, 64U * MiB }) == 0U);
	// The tighter of the two sides decides, and without a graphics figure the
	// heap alone does.
	assert(Allowance(LEVEL_TEXTURES, Free{ true, 30U * MiB, 150U * MiB }) == 6U * MiB);
	assert(Allowance(LEVEL_TEXTURES, Free{ true, 150U * MiB, 33U * MiB }) == MiB);
	assert(Allowance(LEVEL_TEXTURES, Free{ false, 0U, 40U * MiB }) == 8U * MiB);
	assert(Allowance(DEVELOPMENT, Free{ false, 0U, 190U * MiB }) != 0U);
	assert(Allowance(DEVELOPMENT, Free{ false, 0U, 64U * MiB }) == 0U);

	Meter meter;
	char text[128];
	meter.Begin_Level();
	assert(meter.Lowest_Graphics() == 0U && meter.Lowest_Heap() == 0U);
	now = Free{ true, 80U * MiB, 130U * MiB };
	assert(!meter.Stops(LEVEL_TEXTURES, 1000U, Measure) && walks == 1U);
	// A recent figure far from the floor is good enough.
	assert(!meter.Stops(LEVEL_MODELS, 2000U, Measure) && walks == 1U);
	assert(!meter.Stops(LEVEL_TEXTURES, 1000U + Meter::MaxAgeUs, Measure) && walks == 2U);
	assert(!strcmp(meter.Stopped(text, sizeof(text)), "none"));
	// Near the floor every answer is measured.
	now.graphics = 30U * MiB;
	assert(!meter.Stops(LEVEL_TEXTURES, 900000U, Measure) && walks == 3U);
	now.graphics = 25U * MiB;
	assert(!meter.Stops(LEVEL_TEXTURES, 900001U, Measure) && walks == 4U);
	assert(meter.Stops(STATIC_GEOMETRY, 900002U, Measure) && walks == 5U);
	assert(!strcmp(meter.Stopped(text, sizeof(text)), "geometry"));
	now.graphics = 23U * MiB;
	assert(meter.Stops(LEVEL_TEXTURES, 900003U, Measure));
	assert(!strcmp(meter.Stopped(text, sizeof(text)), "textures+geometry"));
	assert(!strcmp(meter.Stopped(text, 12U), "textures+ge") || strlen(text) < 12U);
	assert(meter.Lowest_Graphics() == 23U * MiB && meter.Lowest_Heap() == 130U * MiB);
	// A limited request gets no more than it asked for or than is left.
	assert(meter.Allow(SOUND_READ_AHEAD, 12U * MiB, 900004U, Measure) == 12U * MiB);
	now.heap = 67U * MiB;
	assert(meter.Allow(SOUND_READ_AHEAD, 12U * MiB, 2000000U, Measure) == 3U * MiB);
	// The next level starts without a figure and without the old marks.
	meter.Begin_Level();
	assert(!strcmp(meter.Stopped(text, sizeof(text)), "none") && meter.Lowest_Heap() == 0U);
	const unsigned before = walks;
	now = Free{ true, 100U * MiB, 100U * MiB };
	assert(!meter.Stops(FIRST_USE, 2000001U, Measure) && walks == before + 1U);
	return 0;
}
'''


class MemoryBudget(unittest.TestCase):
    def test_floors_order_and_measuring(self):
        compiler = shutil.which('clang++') or shutil.which('g++')
        if not compiler:
            self.skipTest('no C++ compiler')
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / 'budget.cpp'
            source.write_text(PROGRAM)
            program = source.with_suffix('')
            subprocess.run([compiler, '-std=c++17', '-Wall', '-Wextra', '-Werror',
                            '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                            '-I', str(ROOT / 'port/platform'), str(source), '-o', str(program)],
                           check=True)
            subprocess.run([str(program)], check=True, timeout=20)

    def test_no_loader_keeps_a_floor_of_its_own(self):
        # Preparation asks the shared owner; only its own reading, the log and
        # the per-frame telemetry look at the pools directly.
        self.assertNotRegex(RUNTIME, r'all_free\s*<')
        self.assertNotRegex(RUNTIME, r'24ULL \* 1024ULL \* 1024ULL')
        self.assertEqual(RUNTIME.count('mallinfo()'), RUNTIME.count('= mallinfo();'))
        for user in ('LEVEL_TEXTURES', 'LEVEL_MODELS', 'SOLDIER_ANIMATIONS',
                     'STATIC_GEOMETRY', 'FIRST_USE', 'SOUND_READ_AHEAD', 'DEVELOPMENT'):
            self.assertIn('RenegadeMemoryBudget::' + user, RUNTIME)

    def test_recorder_does_not_measure_pools_that_do_not_exist_yet(self):
        # Before vitaGL starts its pools read as empty, which would refuse
        # the recorder on every console.
        self.assertIn('if (Heap_Allows_Recorder()) Run_Recorder_Latch();', RUNTIME)
        self.assertEqual(RUNTIME.count('Run_Recorder_Latch();'), 1)
        heap_only = RUNTIME[RUNTIME.index('bool Heap_Allows_Recorder()'):]
        heap_only = heap_only[:heap_only.index('\n}\n')]
        self.assertIn('free = { false, 0U, Heap_Left(heap) };', heap_only)
        self.assertNotIn('Query_Backend_Memory', heap_only)

    def test_line_at_level_start_and_during_play(self):
        start = RUNTIME[RUNTIME.index('A4 level preparation: begin owner='):]
        start = start[:start.index('A4 level preparation: complete owner=')]
        self.assertIn('Log_Memory_Budget("level-start", archive, 0U);', start)
        self.assertIn('Log_Memory_Budget_In_Play(selected_archive, result.frames);', RUNTIME)
        line = re.search(r'"(\[LIFECYCLE\] MEMORY point=%s [^"]*)"', RUNTIME).group(1)
        for field in ('point=', 'mission=', 'heap limit/claimed/used/left/lowest=',
                      'ram/vram/slow/all/lowest=', 'textures=', 'meshes=', 'sounds=', 'stopped='):
            self.assertIn(field, line)

    def test_rendered_shadows_ask_when_the_level_is_loaded(self):
        body = RUNTIME[RUNTIME.index('void Prepare_Original_Level_Loading_Resources('):]
        order = [body.index(part) for part in ('Warm_Original_Campaign_Referenced_Textures(presenter, label);',
                 'Prebuild_Level_Static_Geometry(presenter, label);', 'Loading_Must_Stop(RenegadeMemoryBudget::SHADOW_TARGETS)',
                 'Log_Memory_Budget("level-start"')]
        self.assertEqual(order, sorted(order))

    def test_start_line_names_a_missing_memory_extension(self):
        # The free memory has to be read before vitaGL takes its pools.
        self.assertRegex(RUNTIME, r'Log_Extended_Memory_Once\(\);\s*ww3d_initialized = WW3D::Init\(')
        # Every session passes here, but from the second one on the pools are
        # taken and a healthy console would look like one without the extension.
        start = RUNTIME[RUNTIME.index('void Log_Extended_Memory_Once()'):]
        start = start[:start.index('\n}\n')]
        self.assertRegex(start, r'(?s)static bool logged = false;\s*if \(logged\) return;\s*'
                                r'logged = true;.*sceKernelGetFreeMemorySize')
        line = start[start.index('"[LIFECYCLE] MEMORY point=start'):]
        self.assertIn('extended memory not granted, reinstall the package', line)


if __name__ == '__main__':
    unittest.main()
