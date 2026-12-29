#pragma once

#include <cstring>
#include "matrix3d.h"
#include "matrix4.h"
#include "ww3d_vita_renderer.h"

namespace RenegadeVitaRenderer {

// Mesh submissions have two affine WWMath inputs. The generic DX8 indexed
// path also accepts projective matrices and keeps its full 4x4 multiply.
// Compare values, since a camera or mesh can move in place between draws.
class MeshMatrixCache {
	static_assert(sizeof(Matrix3D) == 12 * sizeof(float) &&
		sizeof(Matrix4) == 16 * sizeof(float), "WWMath matrix layout");
	Matrix3D world, view;
	Matrix4 projection;
	IndexedTransformMatrices matrices;
	bool has_modelview = false;
	bool has_projection = false;
	bool flip = false;

	static bool Empty(const Matrix4 &p)
	{
		for (int row = 0; row < 4; ++row)
			for (int col = 0; col < 4; ++col)
				if (p[row][col] != 0.0f) return false;
		return true;
	}

public:
	void Reset() { has_modelview = has_projection = false; }

	bool Prepare(const Matrix3D &w, const Matrix3D &v, const Matrix4 &p,
		bool flip_y, IndexedTransformMatrices &out)
	{
		// D3D depth 0..W becomes -W..W. Offscreen draws also invert clip Y.
		// Recheck the target even if the camera has not changed.
		if (!has_projection || flip != flip_y || std::memcmp(&projection, &p, sizeof(p))) {
			if (Empty(p)) return false;
			projection = p;
			flip = flip_y;
			has_projection = true;
			for (int i = 0; i < 4; ++i) {
				float *clip = &matrices.projection[i * 4];
				clip[0] = p[0][i];
				clip[1] = flip_y ? -p[1][i] : p[1][i];
				clip[2] = 2.0f * p[2][i] - p[3][i];
				clip[3] = p[3][i];
			}
		}
		if (!has_modelview || std::memcmp(&world, &w, sizeof(w)) ||
			std::memcmp(&view, &v, sizeof(v))) {
			world = w;
			view = v;
			has_modelview = true;
			// Form transpose(V * W) in the original accumulation order.
			// Each affine input has an implicit final row (0,0,0,1).
			for (int i = 0; i < 4; ++i) {
				const float x = w[0][i], y = w[1][i], z = w[2][i];
				const float last = i == 3 ? 1.0f : 0.0f;
				float *mv = &matrices.modelview[i * 4];
				for (int k = 0; k < 3; ++k) {
					float value = 0.0f;
					value += x * v[k][0];
					value += y * v[k][1];
					value += z * v[k][2];
					value += last * v[k][3];
					mv[k] = value;
				}
				// Retain the zero products for non-finite inputs.
				mv[3] = 0.0f + x * 0.0f + y * 0.0f + z * 0.0f + last;
			}
		}
		// The caller owns its snapshot across renderer callbacks and flushes.
		out = matrices;
		return true;
	}
};

} // namespace RenegadeVitaRenderer
