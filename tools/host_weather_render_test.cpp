// Run the original and staged draw loops against the same particle list.
// The test double records batches in place of sending them to the GPU.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <type_traits>
#include <vector>
#include <climits>
#include <cstddef>
#include "vector2.h"
#include "vector3.h"
#include "mempool.h"
#include "frustum.h"
#include "colmath.h"
#include "colmathplane.h"
#include "renegade_vita_kernels.h"
#include "weather_vertex.inc"

#undef WWASSERT
#define WWASSERT(x) do { if (!(x)) { fprintf(stderr, "failed at %d: %s\n", __LINE__, #x); abort(); } } while (0)
#define WEATHER_PARTICLE_SORT 0
enum { RENDER_MODE_AXIS_ALIGNED, RENDER_MODE_CAMERA_ALIGNED, RENDER_MODE_SURFACE_ALIGNED,
       VERTICES_PER_TRIANGLE = 3, MAX_IB_PARTICLE_COUNT = 2048, BUFFER_TYPE_DYNAMIC_DX8, dynamic_fvf_type };
unsigned g_renegade_vita_kernels;

// Compare the original pool and the paged storage during particle churn.
struct ListInputs {
	enum { GROWTH_STEP = 256 };
	unsigned ParticleCount = 0, _GlobalParticleCount = 0, PageCount = 4;
	unsigned RenderMode = RENDER_MODE_CAMERA_ALIGNED;
	bool StaticPageExists = true;
	Vector3 EmitterPosition = Vector3(0.f, 0.f, 8.f);
	struct { Vector2 Min, Max; } emitterbounds;
	float Age = 2.f, MinStaticTime = .05f, MaxStaticTime = .6f;
	std::mt19937 random{123456};
	unsigned _RandomNumber(unsigned lo, unsigned hi) { return lo + random() % (hi - lo + 1); }
};
#include "weather_lists.inc"
using ParticleStruct = OriginalList::ParticleStruct;
static_assert(sizeof(StagedList::ParticleStruct) == 72);
static_assert(offsetof(StagedList::ParticleStruct, CurrentPosition) == 0);

static void CheckPageLimits() {
	StagedList::ParticlePages pages;
	const unsigned limit = USHRT_MAX / (2 * VERTICES_PER_TRIANGLE);
	for (unsigned cycle = 0; cycle < 2; ++cycle) {
		for (unsigned i = 0; i < limit; ++i) pages.Append(i)->ElapsedTime = float(i);
		for (unsigned i = 0; i < limit; ++i) WWASSERT(pages[i].ElapsedTime == float(i));
		pages.Trim(257);
		for (unsigned i = 0; i < 257; ++i) WWASSERT(pages[i].ElapsedTime == float(i));
		for (unsigned i = 257; i < limit; ++i) pages.Append(i)->ElapsedTime = float(i);
		pages.Trim(0);
	}
}

template<class List>
static void Advance(List &list, unsigned frame) {
	typename List::RayStruct ray{};
	ray.ParticleVelocity.Set(.4f, -.7f, -4.f);
	ray.ValidSurfaceNormal = true;
	ray.SurfaceNormal.Set(0.f, 0.f, 1.f);
	list.StaticPageExists = frame % 2;
	list.RenderMode = frame % 2 ? RENDER_MODE_AXIS_ALIGNED : RENDER_MODE_CAMERA_ALIGNED;
	list.RayHead = list.RaySpawnPtr = &ray;
	for (unsigned i = 0; i < (frame ? 53U : 4100U); ++i) {
		ray.StartPosition.Set(float(i % 29) - 14.f, float(i % 23) - 11.f);
		ray.EndPosition.Set(ray.StartPosition.X, ray.StartPosition.Y, float(i % 8));
		WWASSERT(list.Spawn(i % 2 ? &ray : nullptr));
	}
	list.RaySpawnPtr = list.RayHead = nullptr;
	const float x = float(int(frame % 17) - 8) * .25f;
	list.emitterbounds.Min.Set(-13.f + x, -11.f);
	list.emitterbounds.Max.Set(13.f + x, 11.f);
	list.Step(frame % 3 == 0 ? .017f : .043f);
}

static void CheckPool() {
	OriginalList old;
	StagedList current;
	unsigned checked = 0, settled = 0;
	for (unsigned frame = 0; frame < 180; ++frame) {
		Advance(old, frame);
		Advance(current, frame);
		WWASSERT(old.random == current.random && old.ParticleCount == current.ParticleCount);
		auto *a = old.ParticleHead;
		unsigned live = 0;
		while (a) {
			WWASSERT(live < current.ParticleCount);
			auto *b = &current.Particles[current.ParticleCount - 1 - live];
			if (live) WWASSERT(a->Prev && a->Prev->Next == a);
			else WWASSERT(!a->Prev);
			WWASSERT(a->ElapsedTime == b->ElapsedTime && a->LifeTime == b->LifeTime);
			WWASSERT(a->CollisionTime == b->CollisionTime && a->CollisionPosition == b->CollisionPosition);
			WWASSERT(a->CurrentPosition == b->CurrentPosition && a->Velocity == b->Velocity);
			WWASSERT(a->UnitZVelocity == b->UnitZVelocity && a->SurfaceNormal == b->SurfaceNormal);
			WWASSERT(a->RenderMode == b->RenderMode && a->Page == b->Page);
			settled += b->RenderMode == RENDER_MODE_SURFACE_ALIGNED;
			a = a->Next;
			++live;
		}
		WWASSERT(!a && live == current.ParticleCount);
		WWASSERT(live == current._GlobalParticleCount && live == old._GlobalParticleCount);
		checked += live;
	}
	while (old.ParticleHead) old.Kill(old.ParticleHead);
	current.Step(1e6f);
	WWASSERT(!current._GlobalParticleCount);
	WWASSERT(!current.ParticleCount && !old.ParticleCount && checked && settled);
	printf("Live particle checks=%u settled=%u\n", checked, settled);
}
struct UV { float U, V; } TextureArray[12];
struct Basis {
	Vector3 x, y, z;
	Vector3 Get_X_Vector() const { return x; }
	Vector3 Get_Y_Vector() const { return y; }
	Vector3 Get_Z_Vector() const { return z; }
};
struct Result {
	std::vector<VertexFormatXYZNDUV2> vertices;
	std::vector<unsigned> batches;
	unsigned frusta = 0, transforms = 0;
};
static Result *output;
struct CameraStub {
	Vector3 Get_Position() const { return Vector3(0, 0, 0); }
	FrustumClass volume;
	Basis matrix;
	const Basis &Get_Transform() const { ++output->transforms; return matrix; }
	const FrustumClass &Get_Frustum() const { ++output->frusta; return volume; }
};
struct RenderInfoClass { CameraStub Camera; };

struct DynamicVBAccessClass {
	std::vector<VertexFormatXYZNDUV2> slots;
	DynamicVBAccessClass(int, int, unsigned count) : slots(count) {}
	struct WriteLockClass {
		DynamicVBAccessClass *vb;
		explicit WriteLockClass(DynamicVBAccessClass *v) : vb(v) {}
		VertexFormatXYZNDUV2 *Get_Formatted_Vertex_Array() { return vb->slots.data(); }
	};
};
#define WWPROFILE(name) ((void)0)
enum { D3DTS_WORLD, D3DRS_ZBIAS };
struct Matrix4 { explicit Matrix4(bool) {} };
namespace WW3D {
	static bool sorted;
	static unsigned queued;
	static bool Are_Static_Sort_Lists_Enabled() { return sorted; }
	static void Add_To_Static_Sort_List(void *, unsigned level) { WWASSERT(level == 31); ++queued; }
	static unsigned Get_Frame_Time() { return 40; }
}
namespace DX8Wrapper {
	static int bias;
	static void Set_DX8_Render_State(int, int value) { bias = value; }
	static void Set_Material(int) {}
	static void Set_Shader(int) {}
	static void Set_Index_Buffer(int, int) {}
	static void Set_Texture(int, int) {}
	static void Set_Transform(int, const Matrix4 &) {}
	static unsigned Convert_Color(Vector3, float) { return 0xffffff; }
	static const DynamicVBAccessClass *buffer;
	static void Set_Alpha(float alpha, unsigned &color) {
		reinterpret_cast<unsigned char *>(&color)[3] = 255.0f * alpha;
	}
	static void Set_Vertex_Buffer(const DynamicVBAccessClass &vb) { buffer = &vb; }
	static void Draw_Triangles(unsigned base, unsigned count, unsigned first, unsigned vertices) {
		WWASSERT(bias == 12);
		WWASSERT(!base && !first && vertices == 3 * count && count && vertices <= buffer->slots.size());
		output->batches.push_back(count);
		output->vertices.insert(output->vertices.end(), buffer->slots.begin(), buffer->slots.begin() + vertices);
		buffer = nullptr;
	}
}

struct Weather {
	StagedList::ParticlePages Particles;
	bool CameraPositionValid = true, DecayAfterCollision;
	Vector3 CameraPosition;
	float EmitterHeight = 20.f, HalfParticleWidth = .16f, HalfParticleHeight;
	int Material = 0, Shader = 0, Texture = 0, IndexBuffer = 0;
	unsigned ParticleCount;
	ParticleStruct *ParticleHead;
	void Original(RenderInfoClass &rinfo)
#include "weather_original.inc"
	void Staged(RenderInfoClass &rinfo)
#include "weather_staged.inc"
};

static Result Draw(RenderInfoClass &rinfo, std::vector<ParticleStruct> &particles, bool original,
                   unsigned mask, bool decay) {
	Result result;
	output = &result;
	g_renegade_vita_kernels = mask;
	Weather weather;
	weather.CameraPosition = Vector3(-.0008f, .04f, -.0244f);
	weather.HalfParticleHeight = decay ? .131f : .16f;
	weather.DecayAfterCollision = decay;
	weather.ParticleCount = particles.size();
	weather.ParticleHead = particles.empty() ? nullptr : particles.data();
	for (unsigned i = 0; !original && i < particles.size(); ++i) {
		const auto &src = particles[particles.size() - 1 - i];
		auto &dst = *weather.Particles.Append(i);
		dst.CurrentPosition = src.CurrentPosition;
		dst.Velocity = src.Velocity;
		dst.SurfaceNormal = src.SurfaceNormal;
		dst.ElapsedTime = src.ElapsedTime;
		dst.CollisionTime = src.CollisionTime;
		dst.LifeTime = src.LifeTime;
		dst.Page = src.Page;
		dst.RenderMode = src.RenderMode;
	}
	const auto render = original ? &Weather::Original : &Weather::Staged;
	WW3D::sorted = true;
	WW3D::queued = 0;
	(weather.*render)(rinfo);
	WWASSERT(WW3D::queued == 1 && output->batches.empty() && !output->transforms && !output->frusta);
	WW3D::sorted = false;
	(weather.*render)(rinfo);
	WWASSERT(DX8Wrapper::bias == 0 && WW3D::queued == 1);
	output = nullptr;
	return result;
}

static void Compare(const Result &a, const Result &b) {
	WWASSERT(a.batches == b.batches && a.vertices.size() == b.vertices.size());
	if (!a.vertices.empty()) {
		WWASSERT(!memcmp(a.vertices.data(), b.vertices.data(), a.vertices.size() * sizeof(VertexFormatXYZNDUV2)));
	}
}

int main() {
	CheckPageLimits();
	CheckPool();
	RenderInfoClass r;
	for (unsigned i = 0; i < 6; ++i) {
		auto &plane = r.Camera.volume.Planes[i];
		plane.N = Vector3(0.f, 0.f, 0.f);
		plane.N[i % 3] = i < 3 ? -1.f : 1.f;
		plane.D = 19.f;
	}
	for (unsigned i = 0; i < 12; ++i) TextureArray[i] = {(i % 3) * .5f, i * .07f};
	// The original plane test accepts a point exactly at its positive
	// tolerance. Exercise both adjacent floats on every face, including
	// oblique normals, before comparing the larger randomized draws.
	for (auto &plane : r.Camera.volume.Planes) {
		const auto saved = plane;
		plane.D = 0.f;
		for (const auto &normal : {saved.N, Vector3(.6f, -.8f, 0.f)}) {
			plane.N = normal;
			std::vector<ParticleStruct> edge(9);
			const float epsilon = .000001f;
			unsigned i = 0;
			for (float d : {-epsilon, 0.f, epsilon}) {
				for (float delta : {nextafterf(d, -INFINITY), d, nextafterf(d, INFINITY)}) {
					auto &p = edge[i++];
					p.CurrentPosition = normal * delta;
					p.Velocity = p.SurfaceNormal = Vector3(0.f, 0.f, 0.f);
					p.ElapsedTime = p.CollisionTime = p.LifeTime = 0.f;
					p.RenderMode = RENDER_MODE_CAMERA_ALIGNED;
					p.Page = i % 4;
					p.Next = i < edge.size() ? &edge[i] : nullptr;
				}
			}
			const auto reference = Draw(r, edge, true, 0, false);
			if (normal == saved.N) WWASSERT(reference.vertices.size() == 8 * 3);
			for (unsigned mask : {0x07U, 0x27U}) Compare(reference, Draw(r, edge, false, mask, false));
		}
		plane = saved;
	}
	std::mt19937 rng(4472);
	std::uniform_real_distribution<float> random(-1.f, 1.f);
	unsigned trials = 0, total = 0, vertices = 0, batches = 0, frusta = 0, transforms = 0, cached = 0;
	for (unsigned scene = 0; scene < 36; ++scene) {
		const float a = scene * .23f, b = (int(scene / 4) - 4) * .15f;
		r.Camera.matrix = {Vector3(cosf(a), sinf(a), 0), Vector3(-sinf(a)*cosf(b), cosf(a)*cosf(b), sinf(b)),
		                   Vector3(sinf(a)*sinf(b), -cosf(a)*sinf(b), cosf(b))};
		for (unsigned count : {0, 1, 3, 15, 199, 2047, 2048, 2049, 4097, 8000}) {
			std::vector<ParticleStruct> p(count);
			for (unsigned i = 0; i < count; ++i) {
				auto &part = p[i];
				part.CurrentPosition = Vector3(random(rng)*24, random(rng)*24, random(rng)*19.5f);
				if (scene >= 28) part.CurrentPosition.X += 90.f;
				else if (scene < 4) part.CurrentPosition *= .5f;
				part.Velocity = Vector3(random(rng), random(rng), -3.5f);
				part.SurfaceNormal = Vector3(.5f, .5f, i % 3 ? .7071f : -.7071f);
				part.ElapsedTime = random(rng) + .25f;
				part.CollisionTime = .25f;
				part.LifeTime = i % 4 ? 1.55f : .25f;
				part.Page = i % 4;
				part.RenderMode = scene % 4 == 3 ? i % 3 : scene % 4;
				part.Next = i + 1 < count ? &p[i + 1] : nullptr;
			}
			const auto reference = Draw(r, p, true, 0, scene & 4);
			const auto baseline = Draw(r, p, false, RENEGADE_KERNEL_DEFAULT, scene & 4);
			const auto shared = Draw(r, p, false, RENEGADE_KERNEL_DEFAULT | RENEGADE_KERNEL_WEATHER, scene & 4);
			Compare(reference, baseline);
			Compare(reference, shared);
			WWASSERT(baseline.frusta == count && baseline.transforms == reference.transforms);
			WWASSERT(shared.frusta == (count != 0) && shared.transforms == 1);
			total += count;
			vertices += reference.vertices.size();
			batches += reference.batches.size();
			frusta += shared.frusta;
			transforms += reference.transforms;
			cached += shared.transforms;
			++trials;
		}
	}
	printf("PASS scenes=%u particles=%u vertices=%u batches=%u frusta=%u/%u transforms=%u/%u\n",
	       trials, total, vertices, batches, total, frusta, transforms, cached);
}
