// Compare the live renderer check to the original capture-and-compare path.
#include "ww3d_vita_static_mesh_cache.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>
using namespace RenegadeVitaRenderer;

struct Vector3 { float X, Y, Z; };
struct LightEnvironmentClass {
	Vector3 ambient, direction[4], diffuse[4];
	int count;
	const Vector3 &Get_Equivalent_Ambient() const { return ambient; }
	int Get_Light_Count() const { return count; }
	const Vector3 &Get_Light_Direction(int i) const { return direction[i]; }
	const Vector3 &Get_Light_Diffuse(int i) const { return diffuse[i]; }
};
struct RenderInfoClass { const LightEnvironmentClass *light_environment; };
using Matrix3D = float[3][4];
static uint32_t g_dx8_ambient_color;
#include "lighting.inc"

int main()
{
	std::mt19937 rng(279);
	auto value = [&]() { return static_cast<float>(rng() % 512) / 256.f; };
	for (unsigned trial = 0; trial < 50000; ++trial) {
		LightEnvironmentClass env = {};
		env.count = static_cast<int>(rng() % 9) - 2;
		env.ambient = {value(), value(), value()};
		for (unsigned i = 0; i < 4; ++i) {
			env.direction[i] = {value(), value(), value()};
			env.diffuse[i] = {value(), value(), value()};
		}
		Matrix3D world;
		for (auto &row : world) for (auto &v : row) v = value();
		g_dx8_ambient_color = rng();
		RenderInfoClass info = {rng() % 5 ? &env : nullptr};
		auto cached = Capture_Static_Mesh_Lighting(info, world);
		auto check = [&]() {
			const auto expected = Static_Mesh_Lighting_Difference(cached,
				Capture_Static_Mesh_Lighting(info, world));
			assert(Compare_Static_Mesh_Lighting(cached, info, world) == expected);
		};
		check();
		const unsigned i = rng() % 4, c = rng() % 3;
		switch (trial % 12) {
			case 0: cached.has_environment ^= 1; break;
			case 1: ++g_dx8_ambient_color; break;
			case 2: cached.ambient[c] += 1; break;
			case 3: ++env.count; break;
			case 4: cached.light_direction[i][c] += 1; break;
			case 5: cached.light_diffuse[i][c] += 1; break;
			case 6: world[c][i] += 1; break;
			case 7: cached.world[c * 4 + i] = NAN; break;
			case 8: env.ambient.X = NAN; break;
			case 9: env.direction[i].Z = NAN; break;
			case 10: cached.world[3] = -0.f; break;
			case 11: cached.uses_lighting = 0; break;
		}
		check();
		world[c][0] += 1;
		++env.count;
		check();
	}
	std::puts("Live lighting matches 150000 reference comparisons");
	return 0;
}
