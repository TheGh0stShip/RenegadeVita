"""Camera-facing transforms and the deferred order of blended meshes.

The first two tests compile the production headers with the original WWMath.
The last runs the original MeshClass, scene and WW3D::Flush through the host
engine when it has been built.
"""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RENDERER = ROOT / 'port/renderer/vita'

FACING = r'''
#include <cassert>
#include <cmath>
#include "matrix3d.h"
#include "vector3.h"
// The resolver only asks the model for its flags.
class MeshGeometryClass {
public:
	enum FlagsType { ALIGNED = 0x200, ORIENTED = 0x800 };
	int flags = 0;
	int Get_Flag(FlagsType flag) { return flags & flag; }
};
#include "ww3d_vita_mesh_transform.h"

static void near(const Vector3 &a, const Vector3 &b) { assert((a - b).Length() < 1.0e-4f); }

int main() {
	MeshGeometryClass model;
	Matrix3D mesh(true), world(true);
	mesh.Rotate_Z(0.7f);
	mesh.Set_Translation(Vector3(3, 12, 1));
	assert(!RenegadeVitaRenderer::Resolve_Mesh_World_Transform(model, mesh, Matrix3D(true), &world));
	assert(world == mesh);
	for (int step = 0; step < 24; ++step) {
		Matrix3D camera(true);
		const Vector3 eye(3 + 9 * cosf(step * 0.26f), 12 + 9 * sinf(step * 0.26f), step % 5 - 1.0f);
		camera.Look_At(eye, Vector3(3, 12, 3), 0.0f);
		Vector3 view, toward = eye - Vector3(3, 12, 1);
		camera.Get_Z_Vector(&view);
		toward.Normalize();
		model.flags = MeshGeometryClass::ALIGNED;
		assert(RenegadeVitaRenderer::Resolve_Mesh_World_Transform(model, mesh, camera, &world));
		near(world.Get_X_Vector(), view);
		near(world.Get_Translation(), Vector3(3, 12, 1));
		model.flags = MeshGeometryClass::ORIENTED;
		assert(RenegadeVitaRenderer::Resolve_Mesh_World_Transform(model, mesh, camera, &world));
		near(world.Get_X_Vector(), toward);
		near(world.Get_Translation(), Vector3(3, 12, 1));
	}
}
'''

ORDER = r'''
#include <cassert>
#include <string>
#include <vector>
#include "ww3d_vita_sorted_meshes.h"
struct Mesh {
	char name; float z; int refs = 1;
	void Add_Ref() { ++refs; }
	void Release_Ref() { --refs; }
};
int main() {
	RenegadeVitaRenderer::SortedMeshList<Mesh> list;
	Mesh a{'a', -5}, b{'b', -9}, c{'c', -5}, d{'d', 2}, late{'l', -1};
	for (int frame = 0; frame < 3; ++frame) {
		std::string drawn;
		for (Mesh *mesh : { &a, &b, &c, &d }) assert(list.Add(*mesh));
		assert(list.Count() == 4 && a.refs == 2);
		list.Flush([](Mesh &m) { return m.z; }, [&](Mesh &m) {
			drawn += m.name;
			// Something met while drawing waits for the next flush.
			if (m.name == 'a') assert(list.Add(late));
		});
		assert(drawn == "bacd");
		assert(list.Count() == 1 && late.refs == 2);
		list.Drain();
		assert(list.Count() == 0);
		for (Mesh *mesh : { &a, &b, &c, &d, &late }) assert(mesh->refs == 1);
	}
	std::vector<Mesh> many(1000, Mesh{'m', 0});
	for (unsigned i = 0; i < many.size(); ++i) { many[i].z = -float((i * 7) % 1000); assert(list.Add(many[i])); }
	float last = -1.0e9f;
	unsigned drawn = 0;
	list.Flush([](Mesh &m) { return m.z; }, [&](Mesh &m) { assert(m.z >= last); last = m.z; ++drawn; });
	assert(drawn == 1000);
	assert(list.Add(a));
	list.Release();
	assert(list.Count() == 0 && a.refs == 1);
}
'''


def compile_and_run(code, *include, sources=()):
    with tempfile.TemporaryDirectory() as directory:
        source = Path(directory) / 'case.cpp'
        source.write_text(code)
        exe = Path(directory) / 'case'
        subprocess.run(['g++', '-std=c++17', '-fpermissive', '-w', '-D_UNIX=1', '-DRENEGADE_VITA_PORT=1', '-D__cdecl=',
                        '-fsanitize=address,undefined', '-ffunction-sections',
                        '-Wl,--gc-sections', *(f'-I{path}' for path in include),
                        str(source), *map(str, sources), '-o', str(exe)], check=True)
        subprocess.run([str(exe)], check=True)


class MeshDrawOrderTests(unittest.TestCase):
    def test_camera_facing_transform(self):
        math = ROOT / 'staging/wwmath'
        compile_and_run(FACING, RENDERER, math, ROOT / 'staging/wwlib', ROOT / 'staging/wwdebug',
                        ROOT / 'port/compatibility/include', sources=[math / 'matrix3d.cpp'])

    def test_deferred_list_order_and_references(self):
        compile_and_run(ORDER, RENDERER)

    def test_flush_position_and_shared_transform(self):
        ww3d = (ROOT / 'staging/ww3d2/ww3d.cpp').read_text(errors='replace')
        flush = ww3d[ww3d.index('void WW3D::Flush(RenderInfoClass & rinfo)'):]
        calls = ('TheDX8MeshRenderer.Flush();', 'WW3D::Render_And_Clear_Static_Sort_Lists(rinfo);',
                 'RenegadeVitaRenderer::Flush_Sorted_Meshes(rinfo);', 'SortingRendererClass::Flush();')
        self.assertEqual(sorted(map(flush.index, calls)), list(map(flush.index, calls)))
        renderer = (RENDERER / 'ww3d_vita_renderer.cpp').read_text()
        # Drawing, face sorting and the host observation share one transform.
        self.assertIn('Matrix4(original_world_transform), vertices, vertex_count, triangles,', renderer)
        self.assertIn('g_mesh_matrices.Prepare(original_world_transform, original_view_transform,', renderer)

    def test_startup_enables_the_static_sort_lists(self):
        # Game_Init is not part of the port, so each startup makes its setting.
        setting = 'WW3D::Enable_Static_Sort_Lists'
        game_init = (ROOT / 'staging/commando/init.cpp').read_text(errors='replace')
        self.assertIn(setting + ' (true);', game_init)
        for path in ('port/platform/vita/a31_vita_runtime.cpp', 'port/validation/a30_world_runtime.cpp',
                     'tools/host_a30_definitions/a31_interactive_main.cpp'):
            source = (ROOT / path).read_text(errors='replace')
            start = source.index('ww3d_initialized = WW3D::Init(NULL, NULL,')
            self.assertLess(start, source.index(setting + '(true);', start), path)

    def test_original_engine(self):
        binary = os.environ.get('RENEGADE_HOST_RUNTIME')
        if not binary:
            self.skipTest('RENEGADE_HOST_RUNTIME does not name a built host engine')
        for case in ('order', 'facing', 'static-lights'):
            with self.subTest(case):
                run = subprocess.run([binary, '--sorting-selftest', 'mesh-' + case],
                                     capture_output=True, text=True, errors='replace', timeout=120)
                self.assertEqual(run.returncode, 0, run.stdout[-2000:] + run.stderr[-2000:])
                self.assertIn(f'mesh_draw.{case} passed=1', run.stdout)


if __name__ == '__main__':
    unittest.main()
