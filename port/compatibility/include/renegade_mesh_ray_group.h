#pragma once

// A conservative bound for the individual MeshClass::Cast_Ray sphere tests.
// Only direct mesh children of the top LOD can take part. No model ownership,
// collision state or scene pointers are cached here.
#include <atomic>
#include <cstring>
#include "vector3.h"

namespace RenegadeMeshRays {

// Set once at startup in a development build. A normal install retains
// ordinary per-part traversal until the comparison on both devices passes.
inline bool Enabled = false;

inline bool Requested(const char *value, size_t size)
{
	return value && size == 8 && std::memcmp(value, "RVMR1 1\n", 8) == 0;
}

// A mesh model can be shared between several hierarchies. Geometry changes
// are rare compared to pose changes. Invalidate all groups on a shape change
// instead of maintaining another list of model owners. Saturation disables
// reuse. As with the individual casts, edits must finish before traversal.
inline std::atomic<unsigned> &Shape_Revision()
{
	static std::atomic<unsigned> revision{1};
	return revision;
}

inline unsigned Revision()
{
	return Shape_Revision().load(std::memory_order_relaxed);
}

inline void Shape_Changed()
{
	unsigned old = Revision();
	while (old != ~0u && !Shape_Revision().compare_exchange_weak(
		old, old + 1u, std::memory_order_relaxed)) {}
}

struct Group
{
	Vector3 low, high;
	float radius = 0.0f;
	unsigned mask = 0;
	unsigned revision = 0;
	unsigned pose = 0;
	int count = 0;

	void Begin(int parts)
	{
		mask = 0;
		radius = 0.0f;
		count = parts;
		++pose;
		revision = Revision();
	}

	bool Current(int parts) const
	{
		return count == parts && revision != ~0u && revision == Revision();
	}

	void Include(int index, const Vector3 &center, float r)
	{
		// Unusual geometry always goes through its own tests. Bounds on the
		// inputs keep all products and squared distances finite.
		if (index < 0 || index >= 32 || !(r >= 0 && r <= 65536.0f)) return;
		for (int axis = 0; axis < 3; ++axis) {
			if (!(WWMath::Fabs(center[axis]) <= 65536.0f)) return;
		}
		if (!mask) {
			low = high = center;
		} else {
			for (int axis = 0; axis < 3; ++axis) {
				low[axis] = WWMath::Min(low[axis], center[axis]);
				high[axis] = WWMath::Max(high[axis], center[axis]);
			}
		}
		radius = WWMath::Max(radius, r);
		mask |= 1u << index;
	}

	bool Misses(const Vector3 &origin, const Vector3 &dir, float distance) const
	{
		if (!mask || !(distance >= 0 && distance <= 262144.0f)) return false;
		// Use the same dot product and clamp as the leaf. Choosing endpoints
		// by the sign of the direction bounds *every* projected distance,
		// including a ray shortened by an earlier hit.
		const Vector3 lo = low - origin;
		const Vector3 hi = high - origin;
		Vector3 first(lo), last(hi);
		for (int axis = 0; axis < 3; ++axis) {
			if (!(WWMath::Fabs(origin[axis]) <= 65536.0f &&
				WWMath::Fabs(dir[axis]) <= 2.0f)) return false;
			if (dir[axis] < 0.0f) {
				first[axis] = hi[axis];
				last[axis] = lo[axis];
			}
		}
		const float a = WWMath::Clamp(Vector3::Dot_Product(first, dir), 0.0f, distance);
		const float b = WWMath::Clamp(Vector3::Dot_Product(last, dir), 0.0f, distance);
		// Bound offset - along * dir component by component. The point
		// nearest zero in these intervals cannot be farther than any leaf.
		Vector3 gap;
		for (int axis = 0; axis < 3; ++axis) {
			const float lower = lo[axis] - (dir[axis] < 0.0f ? a : b) * dir[axis];
			const float upper = hi[axis] - (dir[axis] < 0.0f ? b : a) * dir[axis];
			gap[axis] = lower > 0.0f ? lower : (upper < 0.0f ? upper : 0.0f);
		}
		return gap.Length2() > radius * radius;
	}
};

} // namespace RenegadeMeshRays
