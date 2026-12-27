// RayCollisionTestClass::Cull_Geometry against the original culling.
#include "always.h"
#include "coltest.h"
#include "colmathaabox.h"
#include "colmathline.h"
#include "sphere.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

static std::mt19937 random_bits(4711);
static float Range(float low, float high)
{
	return std::uniform_real_distribution<float>(low, high)(random_bits);
}
// Whole numbers make rays start on, end on and run along box faces.
static Vector3 Point(float size, bool whole)
{
	Vector3 p(Range(-size, size), Range(-size, size), Range(-size, size));
	if (whole) p.Set(floorf(p.X), floorf(p.Y), floorf(p.Z));
	return p;
}

struct Item { Vector3 v[3], normal, min, max; };

int main()
{
	unsigned kept = 0, dropped = 0, shortened = 0, hits = 0, spared = 0;
	for (int i = 0; i < 1000000; ++i) {
		const bool whole = (i & 1) != 0;
		const float size = (i & 2) ? 4.0f : 200.0f;
		const LineSegClass ray(Point(size, whole), Point(size, whole));
		Vector3 a = Point(size, whole), b = a + Vector3(fabsf(Range(0, size / 4)), fabsf(Range(0, size / 4)), fabsf(Range(0, size / 4)));
		if (i & 4) {  // half of the boxes near the ray
			const Vector3 move = ray.Get_P0() + Range(0, 1) * ray.Get_DP() + Point(size / 8, false) - a;
			a += move;
			b += move;
			if (whole) a.Set(floorf(a.X), floorf(a.Y), floorf(a.Z));
		}
		if (whole) b.Set(ceilf(b.X), ceilf(b.Y), ceilf(b.Z));
		CastResultStruct result;
		RayCollisionTestClass test(ray, &result);
		const bool original = CollisionMath::Overlap_Test(a, b, ray) == CollisionMath::POS;
		CHECK(test.Cull_Geometry(a, b) == original);
		original ? ++dropped : ++kept;
		result.Fraction = Range(0, 1);
		const bool shorter = test.Cull_Geometry(a, b);
		CHECK(shorter || !original);  // never keeps what the original drops
		if (shorter && !original) ++shortened;
		result.Fraction = 1.0f;
		CHECK(test.Cull_Geometry(a, b) == original);
	}

	// Lists of boxed triangles, cast in the same order with both cullings.
	for (int round = 0; round < 60000; ++round) {
		const float size = (round & 1) ? 3.0f : 150.0f;
		const LineSegClass ray(Point(size, false), Point(size, false));
		CastResultStruct before, after;
		before.ComputeContactPoint = after.ComputeContactPoint = true;
		RayCollisionTestClass test(ray, &after);
		int last[2] = { -1, -1 };
		for (int n = 0; n < 24; ++n) {
			Item item;
			const Vector3 center = (n & 1) ? Point(size, false) :
				ray.Get_P0() + Range(0, 1) * ray.Get_DP();
			const float spread = size * Range(0.001f, 0.4f);
			for (Vector3 &v : item.v) v = center + Point(spread, false);
			if (n % 5 == 0) item.v[2].Z = item.v[1].Z = item.v[0].Z;
			item.min = item.max = item.v[0];
			for (const Vector3 &v : item.v) { item.min.Update_Min(v); item.max.Update_Max(v); }
			TriClass triangle;
			for (int c = 0; c < 3; ++c) triangle.V[c] = &item.v[c];
			triangle.N = &item.normal;
			triangle.Compute_Normal();
			const Vector3 middle = (item.min + item.max) * 0.5f;
			const float radius = (item.max - middle).Length();
			if (CollisionMath::Overlap_Test(item.min, item.max, ray) != CollisionMath::POS &&
				CollisionMath::Collide(ray, triangle, &before)) { last[0] = n; ++hits; }
			if (test.Cull_Geometry(middle, radius * 1.001f + 0.02f) || test.Cull_Geometry(item.min, item.max)) ++spared;
			else if (CollisionMath::Collide(ray, triangle, &after)) last[1] = n;
			CHECK(last[0] == last[1] && before.Fraction == after.Fraction);
			CHECK(memcmp(&before.Normal, &after.Normal, sizeof(Vector3)) == 0);
			CHECK(memcmp(&before.ContactPoint, &after.ContactPoint, sizeof(Vector3)) == 0);
		}
	}
	// A triangle accepts points a little outside its edges. A ray that comes
	// down beside such an edge and drifts over the box only behind the hit
	// must not lose it because something farther away was hit before.
	unsigned edge_hits = 0;
	for (int round = 0; round < 600000; ++round) {
		Item item;
		const Vector3 center = Point(60.0f, false);
		for (Vector3 &v : item.v) v = center + Point((round & 1) ? 0.05f : 0.5f, false);
		if (round & 2) item.v[1].Z = item.v[2].Z = item.v[0].Z;
		// The corner on one side of the box, and a point just outside of it.
		int corner = 0;
		for (int c = 1; c < 3; ++c) if (item.v[c].X > item.v[corner].X) corner = c;
		Vector3 target = item.v[corner];
		target.X += powf(10.0f, Range(-6, -2));
		const float drift = (round & 4) ? Range(0, 0.02f) : Range(0, 0.0005f);
		// Every axis is the side once.
		const auto turned = [round](Vector3 v) {
			for (int turn = round % 3; turn > 0; --turn) v = Vector3(v.Z, v.X, v.Y);
			return v;
		};
		const LineSegClass ray(turned(target + Vector3(drift, 0, 40.0f)), turned(target - Vector3(drift, 0, 40.0f)));
		for (Vector3 &v : item.v) v = turned(v);
		item.min = item.max = item.v[0];
		for (const Vector3 &v : item.v) { item.min.Update_Min(v); item.max.Update_Max(v); }
		TriClass triangle;
		for (int c = 0; c < 3; ++c) triangle.V[c] = &item.v[c];
		triangle.N = &item.normal;
		triangle.Compute_Normal();
		CastResultStruct before, after;
		before.Fraction = after.Fraction = 0.5f + Range(0.001f, 0.1f);
		RayCollisionTestClass test(ray, &after);
		const bool expected = CollisionMath::Overlap_Test(item.min, item.max, ray) != CollisionMath::POS &&
			CollisionMath::Collide(ray, triangle, &before);
		const bool found = !test.Cull_Geometry(item.min, item.max) && CollisionMath::Collide(ray, triangle, &after);
		edge_hits += expected;
		CHECK(found == expected && before.Fraction == after.Fraction);
	}
	std::printf("edge_hits=%u\n", edge_hits);
	CHECK(edge_hits > 10000);
	std::printf("counts kept=%u dropped=%u dropped_for_nearer_hit=%u triangle_hits=%u spared=%u\n",
		kept, dropped, shortened, hits, spared);
	// Enough of every kind to mean something.
	CHECK(kept > 30000 && dropped > 100000 && shortened > 10000 && hits > 10000 && spared > 100000);
	std::puts("PASS");
	return 0;
}
