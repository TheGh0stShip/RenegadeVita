#pragma once

#include "frustum.h"
#include "colmath.h"
#include "colmathplane.h"

namespace RenegadeVitaRenderer {

// MeshClass::Render only rejects OUTSIDE. The other corner distinguishes
// INSIDE from OVERLAPPED, which tree traversal and plane masks still need.
inline bool Mesh_Outside_Frustum(const FrustumClass &frustum, const AABoxClass &box)
{
	for (int i = 0; i < 6; ++i) {
		const PlaneClass &plane = frustum.Planes[i];
		Vector3 extent;
		get_far_extent(plane.N, box.Extent, &extent);
		// Keep the original sign test, operation order and coincidence tolerance.
		Vector3 near_corner = -extent;
		near_corner += box.Center;
		if (CollisionMath::Overlap_Test(plane, near_corner) == CollisionMath::POS)
			return true;
	}
	return false;
}

} // namespace RenegadeVitaRenderer
