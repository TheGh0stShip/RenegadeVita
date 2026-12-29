// Exercise the actual swept box / triangle test with the same geometry,
// comparing a precomputed mesh normal with the tree's deferred normal.
#include "aabox.h"
#include "colmath.h"
#include "tri.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::abort(); } } while (0)

template <class T> bool Equal(const T &a, const T &b)
{
	return std::memcmp(&a, &b, sizeof(T)) == 0;
}

int main()
{
	std::mt19937 random(1963);
	auto value = [&]() { return (int(random() % 257U) - 128) / 32.0f; };
	unsigned overlaps = 0, hits = 0, misses = 0, overrides = 0;
	for (unsigned i = 0; i < 100000; ++i) {
		const Vector3 origin(value() * 80, value() * 80, value() * 80);
		Vector3 points[] = {origin, origin + Vector3(value(), value(), value()),
			origin + Vector3(value(), value(), value())};
		if (i % 11 == 0) points[1] = points[2]; // degenerate
		if (i % 7 == 0) points[1].Z = points[2].Z = origin.Z;
		const Vector3 offset = i % 3 ? Vector3(value(), value(), value()) : Vector3(-0.0f, 0, 0);
		const AABoxClass box(origin + offset, Vector3(0.5f, 1.0f, 0.25f));
		const Vector3 move = i % 13 ? -offset : Vector3(0, 0, -0.0f);
		CastResultStruct original, deferred;
		original.StartBad = i % 17 == 0;
		original.Fraction = i % 5 ? 1.0f : 0.5f;
		original.ComputeContactPoint = i % 2;
		original.Normal.Set(-0.0f, 1, 0);
		original.SurfaceType = 117;
		original.ContactPoint.Set(-1, 3, -0.0f);
		deferred = original;

		Vector3 normal;
		TriClass tri = {&normal, {&points[0], &points[1], &points[2]}};
		tri.Compute_Normal();
		const bool hit = CollisionMath::Collide(box, move, tri, &original);
		tri.N = nullptr;
		CHECK(CollisionMath::Collide(box, move, tri, &deferred) == hit);
		CHECK(original.StartBad == deferred.StartBad && Equal(original.Fraction, deferred.Fraction));
		CHECK(original.ComputeContactPoint == deferred.ComputeContactPoint);
		CHECK(original.SurfaceType == deferred.SurfaceType);
		CHECK(Equal(original.Normal, deferred.Normal) && Equal(original.ContactPoint, deferred.ContactPoint));
		if (!hit) ++misses;
		else if (!original.StartBad) ++hits;
		else if (i % 17 != 0) {
			++overlaps;
			// Other callers can supply an authored normal. Do not replace it.
			const Vector3 supplied(0, -0.0f, -1);
			tri.N = &supplied;
			CastResultStruct alternate;
			CHECK(CollisionMath::Collide(box, move, tri, &alternate));
			CHECK(alternate.StartBad && Equal(alternate.Normal, supplied));
			if (!Equal(normal, supplied)) ++overrides;
		}
	}
	CHECK(overlaps && hits && misses && overrides);
	std::printf("AABox triangles PASS overlaps=%u hits=%u misses=%u overrides=%u\n",
		overlaps, hits, misses, overrides);
}
