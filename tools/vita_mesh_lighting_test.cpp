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

// Exercise the loader's actual eligibility, placement and lifetime code.
// Stub only the device upload and the WW3D geometry/material inputs here.
struct TriIndex {};
struct MeshGeometryClass { enum { SKIN, ALIGNED, ORIENTED }; };
struct MeshModelClass {
	bool skin = false;
	Vector3 vertices[3] = {};
	TriIndex indices[1];
	bool Get_Flag(int flag) const { return skin && flag == MeshGeometryClass::SKIN; }
	int Get_Vertex_Count() const { return 3; }
	int Get_Polygon_Count() const { return 1; }
	int Get_Pass_Count() const { return 1; }
	const Vector3 *Get_Vertex_Array() const { return vertices; }
	const Vector3 *Get_Vertex_Normal_Array() const { return NULL; }
	const TriIndex *Get_Polygon_Array() const { return indices; }
	bool Is_Alternate_Material_Description_Enabled() const { return false; }
};
struct MeshClass {
	MeshModelClass *model;
	const void *lighting;
	Matrix3D world = {};
	MeshModelClass *Peek_Model() { return model; }
	const void *Get_User_Lighting_Array(bool) { return lighting; }
	const Matrix3D &Get_Transform() { return world; }
};
struct MeshMatDescClass { enum { MAX_TEX_STAGES = 2 }; };
struct { bool initialized; } g_statistics = {true};
static const bool g_static_mesh_cache_enabled = true;
static const unsigned STATIC_MESH_CACHE_BUDGET_BYTES = 4096;
static const unsigned STATIC_MESH_CACHE_STALE_FRAMES = 1800;
static StaticMeshCacheTable g_static_mesh_cache;
static StaticMeshCacheStatistics g_static_mesh_statistics = {};
struct StreamSizes {
	uint32_t Count() const { return 3; }
	StreamSizes &Vertices() { return *this; }
	StreamSizes &Indices() { return *this; }
} g_static_mesh_builder;
static uint32_t Shown_Frame() { return 7; }
static bool lit_material = true;
static bool Build_Static_Mesh_Streams(MeshClass &, MeshModelClass *, RenderInfoClass &,
	const Vector3 *, const Vector3 *, const TriIndex *, int, int, int, const Matrix3D &, bool &lit)
{
	lit = lit_material;
	return true;
}
static void Apply_Original_Texture_Coordinate_State(void *) {}
static void Reset_Texture_Matrix_Stage(unsigned) {}
static StaticMeshUploadResult upload = STATIC_MESH_UPLOAD_OK;
static StaticMeshUploadResult Upload_Static_Mesh_Entry(StaticMeshEntry &entry, uint32_t)
{
	if (upload == STATIC_MESH_UPLOAD_OK) g_static_mesh_cache.Account(entry, 102);
	return upload;
}
#include "prebuild.inc"

static void Test_Preparation()
{
	auto &cache = g_static_mesh_cache;
	MeshModelClass model;
	unsigned colours[3] = {};
	MeshClass mesh = {&model, colours}, other = {&model, colours};
	LightEnvironmentClass white = {};
	white.ambient = {1.f, 1.f, 1.f};
	RenderInfoClass info = {NULL};
	uint32_t bytes = 91;
	assert(Prebuild_Static_Mesh(mesh, info, bytes) == STATIC_MESH_PREBUILD_SKIPPED);
	assert(!bytes && !cache.Live());
	info.light_environment = &white;
	model.skin = true;
	assert(Prebuild_Static_Mesh(mesh, info, bytes) == STATIC_MESH_PREBUILD_SKIPPED);
	model.skin = false;
	assert(Prebuild_Static_Mesh(mesh, info, bytes) == STATIC_MESH_PREBUILD_BUILT);
	auto marker = cache.Find(&model, colours);
	auto entry = cache.Find(&model, colours, &mesh);
	assert(marker && marker->state == STATIC_MESH_ENTRY_PER_INSTANCE && !marker->bytes);
	assert(entry && entry->family == marker->family && entry->state == STATIC_MESH_ENTRY_READY);
	assert(bytes == 102 && cache.Bytes() == bytes && entry->last_used_frame == Shown_Frame());
	assert(!cache.Find(&model, colours, &other));
	assert(Prebuild_Static_Mesh(other, info, bytes) == STATIC_MESH_PREBUILD_SKIPPED);
	assert(!bytes && cache.Live() == 2);
	assert(Compare_Static_Mesh_Lighting(entry->lighting, info, mesh.world) == STATIC_MESH_REBUILD_NONE);
	white.count = 1;
	assert(Compare_Static_Mesh_Lighting(entry->lighting, info, mesh.world) == STATIC_MESH_REBUILD_LIGHTS);
	white.count = 0;
	white.ambient.Y = .25f;
	assert(Compare_Static_Mesh_Lighting(entry->lighting, info, mesh.world) == STATIC_MESH_REBUILD_AMBIENT);
	white.ambient.Y = 1.f;
	assert(cache.Forget_User_Lighting(&model, colours) == 1U);
	assert(Prebuild_Static_Mesh(mesh, info, bytes) == STATIC_MESH_PREBUILD_BUILT);
	assert(g_static_mesh_statistics.stale_instances == 1 && cache.Bytes() == bytes);
	assert(cache.Forget_Instance(&model, colours, &mesh) == 1 && !cache.Bytes());
	cache.Clear();
	for (bool lit : {true, false}) {
		lit_material = lit;
		for (auto result : {STATIC_MESH_UPLOAD_FAILED, STATIC_MESH_UPLOAD_OVERSIZE}) {
			upload = result;
			const auto status = Prebuild_Static_Mesh(mesh, info, bytes);
			assert(status == (result == STATIC_MESH_UPLOAD_FAILED ?
				STATIC_MESH_PREBUILD_BUDGET_FULL : STATIC_MESH_PREBUILD_SKIPPED));
			assert(!bytes && !cache.Bytes() && !cache.Find(&model, colours, &mesh));
			assert(cache.Live() == (lit ? 1U : 0U)); // Only an empty marker can remain.
			cache.Clear();
		}
	}
	upload = STATIC_MESH_UPLOAD_OK;
	info.light_environment = NULL;
	assert(Prebuild_Static_Mesh(mesh, info, bytes) == STATIC_MESH_PREBUILD_BUILT);
	assert(cache.Live() == 1 && cache.Find(&model, colours)->state == STATIC_MESH_ENTRY_READY);
	cache.Clear();
}

int main()
{
	Test_Preparation();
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
