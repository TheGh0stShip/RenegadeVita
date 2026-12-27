"""The tutorial's hidden tour: every station once, and nothing left behind."""
from __future__ import annotations

import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOUR = ROOT / "port/platform/a35_hidden_tour.h"
HOOKS = ROOT / "port/compatibility/include"
RENDERER = ROOT / "port/renderer/vita/ww3d_vita_renderer.cpp"

STUBS = {
    "camera.h": """
#pragma once
#include <cstdint>
struct Vector3 { float X, Y, Z; Vector3(float x = 0, float y = 0, float z = 0) : X(x), Y(y), Z(z) {}
	Vector3 operator+(const Vector3 &v) const { return Vector3(X + v.X, Y + v.Y, Z + v.Z); } };
struct Matrix3D {
	Vector3 from, to;
	explicit Matrix3D(int = 0) {}
	Vector3 Get_Translation() const { return from; }
	Vector3 Get_X_Vector() const { return Vector3(0, 1, 0); }
	void Look_At(const Vector3 &p, const Vector3 &t, float) { from = p; to = t; }
};
struct CameraClass {
	Matrix3D pose;
	unsigned moves = 0;
	const Matrix3D &Get_Transform() const { return pose; }
	void Set_Transform(const Matrix3D &m) { pose = m; ++moves; }
};
""",
    "ww3d_vita_renderer.h": """
#pragma once
#include <cstdint>
namespace RenegadeVitaRenderer { uint32_t Set_Static_Mesh_Upload_Limit(uint32_t); }
""",
}

MAIN = r"""
#include "a35_hidden_tour.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <stdexcept>
static uint32_t limit = 2000;
uint32_t RenegadeVitaRenderer::Set_Static_Mesh_Upload_Limit(uint32_t us) { const uint32_t old = limit; limit = us; return old; }
int main()
{
	CameraClass camera;
	camera.pose.from = Vector3(1, 2, 3);
	camera.pose.to = Vector3(4, 5, 6);
	const auto home = [&] {
		return camera.pose.from.X == 1 && camera.pose.from.Z == 3 && camera.pose.to.Y == 5 && limit == 2000;
	};
	unsigned calls = 0;
	{
		A35HiddenTour tour(camera);
		const unsigned drawn = tour.Run([&](const char *name) {
			const auto &place = RenegadeVitaTutorialBench::kViewpoints[calls++];
			assert(!strcmp(name, place.name) && limit == 0);
			assert(camera.pose.from.X == place.position[0] && camera.pose.to.Z == place.target[2]);
			return true;
		});
		assert(drawn == A35HiddenTour::Stops && calls == drawn);
	}
	assert(home());
	{
		A35HiddenTour tour(camera);
		calls = 0;
		assert(tour.Run([&](const char *) { return ++calls < 3; }) == 2 && calls == 3);
	}
	assert(home());
	{
		A35HiddenTour tour(camera);
		Matrix3D player;
		player.from = Vector3(10, 20, 30);
		assert(tour.Show_Start(player, [&](const char *) {
			return camera.pose.from.X == 10 && camera.pose.from.Z > 31 && camera.pose.to.Y == 21;
		}));
	}
	assert(home());
	// An unlimited cache stays unlimited.
	limit = 0;
	{ A35HiddenTour tour(camera); }
	assert(limit == 0);
	puts("ok");
}
"""


class HiddenTourTests(unittest.TestCase):
    def test_visits_every_station_and_restores_on_every_exit(self):
        compiler = shutil.which("g++") or shutil.which("clang++")
        if compiler is None:
            self.skipTest("no host compiler")
        with tempfile.TemporaryDirectory() as folder:
            work = Path(folder)
            for name, text in STUBS.items():
                (work / name).write_text(text)
            (work / "main.cpp").write_text(MAIN)
            subprocess.run([compiler, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-g",
                            "-fsanitize=address,undefined", "-I", str(work), "-I", str(TOUR.parent), "-I", str(HOOKS),
                            str(work / "main.cpp"), "-o", str(work / "tour")], check=True)
            self.assertEqual(subprocess.run([str(work / "tour")], check=True, capture_output=True,
                                            text=True).stdout, "ok\n")

    def test_upload_limit_is_the_one_play_uses(self):
        source = RENDERER.read_text(encoding="latin1")
        setter = source[source.index("uint32_t Set_Static_Mesh_Upload_Limit("):]
        setter = setter[:setter.index("\n}\n")]
        self.assertIn("previous = g_static_mesh_statistics.admission_budget_us;", setter)
        self.assertIn("g_static_mesh_statistics.admission_budget_us = microseconds;", setter)
        self.assertIn("return previous;", setter)
        # Zero has to mean no limit where the limit is applied.
        cache = (ROOT / "port/renderer/vita/ww3d_vita_static_mesh_cache.h").read_text(encoding="latin1")
        spent = cache[cache.index("inline bool Static_Mesh_Budget_Spent("):]
        self.assertRegex(spent[:spent.index("}")], r"admission_budget_us != 0U &&")

    def test_tour_only_moves_the_camera(self):
        text = re.sub(r"//[^\n]*", "", TOUR.read_text())
        self.assertNotIn("Set_View_Plane", text)
        self.assertNotIn("Simulation", text)
        self.assertNotIn("camera_armed", text)


if __name__ == "__main__":
    unittest.main()
