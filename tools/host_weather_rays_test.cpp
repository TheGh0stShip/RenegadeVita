// Exercise the production ray and particle methods with identical random
// requests and a scene that records each ordered segment and supplies hits.
#include <algorithm>
#include <chrono>
#include <cfloat>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>
#include "vector2.h"
#include "vector3.h"
#include "mempool.h"
#include "lineseg.h"

#undef WWASSERT
#define WWASSERT(x) do { if (!(x)) { std::fprintf(stderr, "weather mismatch %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)
#define WWPROFILE(x) ((void)0)
enum { RENDER_MODE_AXIS_ALIGNED, RENDER_MODE_CAMERA_ALIGNED, RENDER_MODE_SURFACE_ALIGNED,
       VERTICES_PER_TRIANGLE = 3, TERRAIN_ONLY_COLLISION_GROUP, COLLISION_TYPE_PROJECTILE };

struct WW3D { static unsigned Get_Frame_Time() { return 33; } };
struct WindClass {
	Vector2 value;
	Vector2 Get_Velocity() const { return value; }
};
struct PhysRayCollisionTestClass {
	const LineSegClass &segment;
	CastResultStruct *Result;
	bool NearestFirst = false;
	PhysRayCollisionTestClass(const LineSegClass &s, CastResultStruct *r, int, int) : segment(s), Result(r) {}
};
// The grid proof has its own scene fixture. This scene still receives
// every ray, including the same particle refreshes as upstream.
struct WeatherRayBatch { WeatherRayBatch(void *, int, bool) {} };
struct TestScene {
	unsigned calls = 0;
	bool trace = true;
	std::vector<Vector3> ends;
	void Cast_Ray(PhysRayCollisionTestClass &test) {
		if (trace) {
			ends.push_back(test.segment.Get_P0());
			ends.push_back(test.segment.Get_P1());
		}
		++calls;
		if (calls % 5) {
			test.Result->Fraction = (calls % 4 + 2) * .125f;
			test.Result->Normal.Set(.125f, 0.f, 1.f);
		}
	}
};
struct Inputs {
	enum { GROWTH_STEP = 256, MAX_AGE = 1000000 };
	TestScene scene, *Scene = &scene;
	unsigned RayCount = 0, ParticleCount = 0, _GlobalParticleCount = 0, PageCount = 4;
	unsigned RenderMode = RENDER_MODE_CAMERA_ALIGNED;
	bool StaticPageExists = false, edge = false;
	float EmitterSize = 40.f, EmitterHeight = 20.f, ParticleSpeed = 3.5f;
	float ParticlesPerUnitLength = .1f, ParticleDensity = 0.f;
	float Age = 0.f, MinStaticTime = .1f, MaxStaticTime = .2f, MinRayEndZ = FLT_MAX;
	float SpawnCountFraction = 0.f, HalfParticleWidth = .16f, HalfParticleHeight = .16f;
	Vector3 EmitterPosition{0.f, 0.f, 0.f}, ParticleVelocity, ObjectMin, ObjectMax;
	Vector3 SceneMin{-100.f, -100.f, -30.f}, SceneMax{100.f, 100.f, 64.f};
	void Invalidate_Cached_Bounding_Volumes() {}
	std::mt19937 gen{0x60486223};
	std::vector<unsigned> draws;
	unsigned _RandomNumber(unsigned lo, unsigned hi) {
		const unsigned value = edge && hi == 10000 ? hi : lo + gen() % (hi - lo + 1);
		if (scene.trace) draws.insert(draws.end(), {lo, hi, value});
		return value;
	}
};
#include "weather_rays.inc"

static_assert(sizeof(Original::RayStruct) == (sizeof(void *) == 8 ? 64 : 56));
static_assert(sizeof(Candidate::RayStruct) == sizeof(void *) + 48);
static_assert(offsetof(Candidate::RayStruct, StartPosition) == sizeof(void *) + 4);
static_assert(alignof(Candidate::RayStruct) == alignof(Original::RayStruct));

template<class T> bool same(const T &a, const T &b) { return !std::memcmp(&a, &b, sizeof(T)); }
static unsigned frames, rays, drops, calls, draws;
static void Check(Original &a, Candidate &b) {
	WWASSERT(a.gen == b.gen && a.draws == b.draws && a.scene.calls == b.scene.calls);
	WWASSERT(a.scene.ends.size() == b.scene.ends.size());
	for (size_t i = 0; i < a.scene.ends.size(); ++i) WWASSERT(same(a.scene.ends[i], b.scene.ends[i]));
	++frames;
	draws += a.draws.size() / 3;
	calls += a.scene.ends.size() / 2;
	a.draws.clear(); b.draws.clear(); a.scene.ends.clear(); b.scene.ends.clear();
	WWASSERT(same(a.MinRayEndZ, b.MinRayEndZ) && same(a.EmitterPosition, b.EmitterPosition));
	WWASSERT(same(a.SpawnCountFraction, b.SpawnCountFraction));
	WWASSERT(a.RayCount == b.RayCount && a.ParticleCount == b.ParticleCount);
	auto *r = a.RayHead;
	auto *s = b.RayHead;
	for (unsigned i = 0; i < a.RayCount; ++i) {
		WWASSERT(r && s && r->Initialized && s->Initialized && r->RayCast == s->RayCast);
		WWASSERT((a.RayUpdatePtr == r) == (b.RayUpdatePtr == s));
		WWASSERT((a.RaySpawnPtr == r) == (b.RaySpawnPtr == s));
		WWASSERT(same(r->StartPosition, s->StartPosition) && same(r->EndPosition, s->EndPosition));
		WWASSERT(same(r->ParticleVelocity, s->ParticleVelocity));
		WWASSERT(r->ValidSurfaceNormal == s->ValidSurfaceNormal);
		if (r->ValidSurfaceNormal) WWASSERT(same(r->SurfaceNormal, s->SurfaceNormal));
		++rays;
		r = r->Next; s = s->Next;
	}
	WWASSERT(!r && !s);
	auto *p = a.ParticleHead;
	WWASSERT(a._GlobalParticleCount == b._GlobalParticleCount);
	for (unsigned i = 0; i < a.ParticleCount; ++i) {
		auto *q = &b.Particles[b.ParticleCount - 1 - i];
		WWASSERT(p && same(p->CurrentPosition, q->CurrentPosition) && same(p->Velocity, q->Velocity));
		WWASSERT(same(p->UnitZVelocity, q->UnitZVelocity) && same(p->CollisionPosition, q->CollisionPosition));
		WWASSERT(same(p->LifeTime, q->LifeTime) && same(p->ElapsedTime, q->ElapsedTime));
		WWASSERT(same(p->CollisionTime, q->CollisionTime) && p->RenderMode == q->RenderMode && p->Page == q->Page);
		if (p->LifeTime > p->CollisionTime) WWASSERT(same(p->SurfaceNormal, q->SurfaceNormal));
		++drops;
		p = p->Next;
	}
	WWASSERT(!p);
}

static void Compare(int mode) {
	Original a;
	Candidate b;
	const float density = mode == 0 ? .3f : mode == 1 ? 10.f : .15f;
	for (Inputs *w : {static_cast<Inputs *>(&a), static_cast<Inputs *>(&b)}) {
		if (mode == 1) {
			w->EmitterSize = 20.f;
			w->ParticleSpeed = 15.f;
			w->ParticlesPerUnitLength = .2f;
			w->StaticPageExists = true;
			w->RenderMode = RENDER_MODE_AXIS_ALIGNED;
		}
		if (mode == 2) w->ParticleSpeed = 3.f;
	}
	WindClass wind;
	Vector3 camera(897.555f, 905.762f, 33.550f);
	for (int f = 0; f < 320; ++f) {
		if (f == 0 || f == 63 || f == 68 || f == 191 || f == 196) {
			const float d = f == 63 ? density * .5f : f == 191 ? 0.f : density;
			a.Set_Density(d); b.Set_Density(d);
		}
		if (f == 0 && !mode) {
			WWASSERT(a.RayCount == 1371 && b.RayCount == 1371);
			WWASSERT(uintptr_t(a.RayHead) - uintptr_t(a.RayHead->Next) == sizeof(Original::RayStruct));
			WWASSERT(uintptr_t(b.RayHead) - uintptr_t(b.RayHead->Next) == sizeof(Candidate::RayStruct));
		}
		if (f >= 80 && f < 140) camera += Vector3(.375f, -.0625f, .125f);
		if (f == 142) camera.Set(-40.48f, 20.f, 0.f);
		if (f == 274) a.EmitterSize = b.EmitterSize = 12.f;
		if (f == 283) a.EmitterSize = b.EmitterSize = 35.f;
		// At this X, min + (max - min) rounds just outside the emitter.
		a.edge = b.edge = f == 150;
		wind.value.Set((f % 13) * .12f, -.6f);
		auto *w = f >= 210 && f < 265 ? &wind : nullptr;
		WWASSERT(a.Update(w, camera) == b.Update(w, camera));
		WWASSERT(same(a.ObjectMin, b.ObjectMin) && same(a.ObjectMax, b.ObjectMax));
		Check(a,b);
	}
}

// Time the actual two ray loops with deterministic scene replies. Age stays
// zero here so moved rays cannot fill the particle pool during an isolated run.
template<class T> static double Block(T &system, bool moving) {
	using Clock = std::chrono::steady_clock;
	Vector3 camera(897.555f, 905.762f, 33.55f);
	const auto start = Clock::now();
	for (int i = 0; i < 256; ++i) {
		if (moving) camera.X += i < 128 ? .125f : -.125f;
		system.Update(nullptr, camera, true);
	}
	return std::chrono::duration<double, std::nano>(Clock::now() - start).count() / 256;
}

static void Measure(bool moving) {
	Original a;
	Candidate b;
	a.scene.trace = b.scene.trace = false;
	a.Set_Density(.3f); b.Set_Density(.3f);
	std::vector<double> times[2];
	for (int pair = 0; pair < 43; ++pair) {
		for (int i = 0; i < 2; ++i) {
			const int path = (pair + i) & 1;
			const double dt = path ? Block(b, moving) : Block(a, moving);
			if (pair >= 2) times[path].push_back(dt);
		}
		Check(a,b);
	}
	for (int path = 0; path < 2; ++path) {
		auto &t = times[path];
		std::sort(t.begin(), t.end());
		std::printf("%s %s ns/update median=%.2f p95=%.2f p99=%.2f worst=%.2f calls=%u\n",
			moving ? "moving" : "still", path ? "candidate" : "original", t[20], t[38], t[40], t.back(), a.scene.calls);
	}
}

int main(int argc, char **) {
	for (int mode = 0; mode < 3; ++mode) Compare(mode);
	std::printf("weather rays PASS frames=%u rays=%u particles=%u casts=%u draws=%u stride=%zu/%zu\n",
		frames, rays, drops, calls, draws, sizeof(Original::RayStruct), sizeof(Candidate::RayStruct));
	if (argc > 1) { Measure(false); Measure(true); }
}
