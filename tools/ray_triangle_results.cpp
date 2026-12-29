// Compile with each of the original and staged math owners. Output individual
// fields, including the previous hit when this candidate cannot replace it.
#include "always.h"
#include "coltest.h"
#include "colmathline.h"
#include "tri.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <random>

static void Record(const LineSegClass &line, const TriClass &triangle, float fraction, bool contact)
{
	CastResultStruct result;
	result.Fraction = fraction;
	result.ComputeContactPoint = contact;
	result.Normal.Set(-1, 2, -3);
	result.ContactPoint.Set(4, -5, 6);
	result.SurfaceType = 97;
	const bool hit = CollisionMath::Collide(line, triangle, &result);
	const unsigned flags[] = {hit, result.StartBad, result.SurfaceType, result.ComputeContactPoint};
	std::fwrite(flags, sizeof(flags), 1, stdout);
	std::fwrite(&result.Fraction, sizeof(float), 1, stdout);
	std::fwrite(&result.Normal, sizeof(Vector3), 1, stdout);
	std::fwrite(&result.ContactPoint, sizeof(Vector3), 1, stdout);
}

int main()
{
	std::mt19937 bits(41721);
	auto coordinate = [&] { return (int(bits() % 16385U) - 8192) / 128.0f; };
	for (unsigned i = 0; i < 4096; ++i) {
		Vector3 v[3], normal;
		for (Vector3 &point : v) point.Set(coordinate(), coordinate(), coordinate());
		Vector3 from(coordinate(), coordinate(), coordinate());
		Vector3 to(coordinate(), coordinate(), coordinate());
		if (i % 2 == 0) {
			const int axis = i % 3;
			v[0][axis] = v[1][axis] = v[2][axis] = 0.0f;
			Vector3 target = i % 4 ? v[0] : (v[0] + v[1] + v[2]) / 3.0f;
			if (i % 8 == 2) target[(axis + 1) % 3] += WWMATH_EPSILON;
			from = to = target;
			from[axis] = i % 10 ? 1.0f : -0.0f;
			to[axis] = i % 14 ? -1.0f : 0.0f;
		}
		if (i % 19 == 0) v[2] = v[1];
		if (i % 23 == 0) to = from;
		TriClass triangle;
		triangle.N = &normal;
		for (int j = 0; j < 3; ++j) triangle.V[j] = &v[j];
		triangle.Compute_Normal();
		const LineSegClass line(from, to);
		for (const float limit : {0.0f, -0.0f, 1.0f, 0.5f, std::nextafter(0.5f, 0.0f),
				std::nextafter(0.5f, 1.0f), 2.0f, std::numeric_limits<float>::quiet_NaN()}) {
			Record(line, triangle, limit, false);
			Record(line, triangle, limit, true);
		}
	}
	return std::ferror(stdout) ? 1 : 0;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
