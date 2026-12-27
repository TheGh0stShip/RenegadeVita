#pragma once

// An oriented box made ready for many tests against aligned boxes, as a tree of
// bounds asks them: how far the box reaches along the world axes is worked out
// once. Only gaps along the six face axes are looked for, with the sums of the
// full test, so a gap found here is one the full test finds too. Two boxes that
// pass one another edge to edge count as near.

#include "aabox.h"
#include "obbox.h"
#include "wwmath.h"

class RenegadeBoxFaces
{
public:
	explicit RenegadeBoxFaces(const OBBoxClass & box) : Box(box)
	{
		for (int i = 0; i < 3; i++) {
			Reach[i] = WWMath::Fabs(box.Extent.X*box.Basis[i][0]) + WWMath::Fabs(box.Extent.Y*box.Basis[i][1]) +
				WWMath::Fabs(box.Extent.Z*box.Basis[i][2]);
		}
		Low = box.Center - Reach;
		High = box.Center + Reach;
	}

	bool Apart(const AABoxClass & other) const
	{
		const Vector3 d = other.Center - Box.Center;
		if ((other.Extent.X > 0.0f) && (WWMath::Fabs(d.X) > Reach.X + other.Extent.X)) return true;
		if ((other.Extent.Y > 0.0f) && (WWMath::Fabs(d.Y) > Reach.Y + other.Extent.Y)) return true;
		if ((other.Extent.Z > 0.0f) && (WWMath::Fabs(d.Z) > Reach.Z + other.Extent.Z)) return true;
		return Apart_Along_Own_Axes(d,other.Extent);
	}

	bool Apart(const Vector3 & min,const Vector3 & max) const
	{
		if ((Low.X > max.X) || (High.X < min.X) || (Low.Y > max.Y) || (High.Y < min.Y) ||
			(Low.Z > max.Z) || (High.Z < min.Z)) return true;
		return Apart_Along_Own_Axes(0.5f*(max + min) - Box.Center,0.5f*(max - min));
	}

private:
	bool Apart_Along_Own_Axes(const Vector3 & d,const Vector3 & extent) const
	{
		const Matrix3 & basis = Box.Basis;
		for (int i = 0; i < 3; i++) {
			const float reach = WWMath::Fabs(extent.X*basis[0][i]) + WWMath::Fabs(extent.Y*basis[1][i]) +
				WWMath::Fabs(extent.Z*basis[2][i]);
			const float u = d.X*basis[0][i] + d.Y*basis[1][i] + d.Z*basis[2][i];
			if ((Box.Extent[i] > 0.0f) && (WWMath::Fabs(u) > Box.Extent[i] + reach)) return true;
		}
		return false;
	}

	const OBBoxClass & Box;
	Vector3 Reach, Low, High;
};

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
