#pragma once

#include "colmath.h"
#include "colmathfrustum.h"

namespace RenegadeVitaRenderer {

inline bool Mesh_Outside_Frustum(const FrustumClass &frustum, const AABoxClass &box)
{
	return CollisionMath::Box_Outside_Frustum(frustum, box);
}

} // namespace RenegadeVitaRenderer
