#pragma once

// Small copies of the arithmetic the engine does per object and per vertex, as
// plain C++ and four values at a time, for the console measurements only. The
// game does not use this file. The host test compares both forms.
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <arm_neon.h>
#define CONSOLE_BENCH_NEON 1
#else
#define CONSOLE_BENCH_NEON 0
#endif

namespace ConsoleBenchKernels {

struct Vertex { float x, y, z; };
// Three rows of four, like Matrix3D: the last column is the translation.
struct Matrix34 { float m[3][4]; };
struct Light { float direction[3]; float colour[3]; };

inline void Multiply_Scalar(float *out, const float *a, const float *b)
{
	for (unsigned column = 0U; column < 4U; ++column) {
		for (unsigned row = 0U; row < 4U; ++row) {
			float sum = a[row] * b[column * 4U];
			for (unsigned i = 1U; i < 4U; ++i) sum += a[i * 4U + row] * b[column * 4U + i];
			out[column * 4U + row] = sum;
		}
	}
}

// One bone per vertex, as in the original skins.
inline void Skin_Scalar(Vertex *position, Vertex *normal, const Vertex *source_position,
	const Vertex *source_normal, const uint16_t *bone, const Matrix34 *matrices, unsigned count)
{
	for (unsigned i = 0U; i < count; ++i) {
		const float (*m)[4] = matrices[bone[i]].m;
		const Vertex p = source_position[i];
		const Vertex n = source_normal[i];
		position[i].x = m[0][0] * p.x + m[0][1] * p.y + m[0][2] * p.z + m[0][3];
		position[i].y = m[1][0] * p.x + m[1][1] * p.y + m[1][2] * p.z + m[1][3];
		position[i].z = m[2][0] * p.x + m[2][1] * p.y + m[2][2] * p.z + m[2][3];
		normal[i].x = m[0][0] * n.x + m[0][1] * n.y + m[0][2] * n.z;
		normal[i].y = m[1][0] * n.x + m[1][1] * n.y + m[1][2] * n.z;
		normal[i].z = m[2][0] * n.x + m[2][1] * n.y + m[2][2] * n.z;
	}
}

inline uint32_t Colour_Byte(float value)
{
	if (value < 0.0f) value = 0.0f;
	if (value > 1.0f) value = 1.0f;
	return static_cast<uint32_t>(value * 255.0f);
}

inline void Light_Scalar(uint32_t *colour, const Vertex *normal, unsigned count,
	const float *ambient, const Light *lights, unsigned light_count)
{
	for (unsigned i = 0U; i < count; ++i) {
		float r = ambient[0], g = ambient[1], b = ambient[2];
		for (unsigned l = 0U; l < light_count; ++l) {
			const Light &light = lights[l];
			const float dot = normal[i].x * light.direction[0] + normal[i].y * light.direction[1] +
				normal[i].z * light.direction[2];
			if (dot > 0.0f) {
				r += dot * light.colour[0];
				g += dot * light.colour[1];
				b += dot * light.colour[2];
			}
		}
		colour[i] = Colour_Byte(r) | Colour_Byte(g) << 8 | Colour_Byte(b) << 16 | 0xFF000000U;
	}
}

#if CONSOLE_BENCH_NEON
inline void Multiply_Neon(float *out, const float *a, const float *b)
{
	const float32x4_t a0 = vld1q_f32(a), a1 = vld1q_f32(a + 4);
	const float32x4_t a2 = vld1q_f32(a + 8), a3 = vld1q_f32(a + 12);
	for (unsigned column = 0U; column < 4U; ++column) {
		const float32x4_t c = vld1q_f32(b + column * 4U);
		const float32x2_t low = vget_low_f32(c), high = vget_high_f32(c);
		float32x4_t sum = vmulq_lane_f32(a0, low, 0);
		sum = vmlaq_lane_f32(sum, a1, low, 1);
		sum = vmlaq_lane_f32(sum, a2, high, 0);
		sum = vmlaq_lane_f32(sum, a3, high, 1);
		vst1q_f32(out + column * 4U, sum);
	}
}

// Transposes the bone's rows once per vertex; runs of one bone would allow
// more, so this is the careful end of what four at a time can bring.
inline void Skin_Neon(Vertex *position, Vertex *normal, const Vertex *source_position,
	const Vertex *source_normal, const uint16_t *bone, const Matrix34 *matrices, unsigned count)
{
	for (unsigned i = 0U; i < count; ++i) {
		const float32x4x3_t r = {{vld1q_f32(matrices[bone[i]].m[0]),
			vld1q_f32(matrices[bone[i]].m[1]), vld1q_f32(matrices[bone[i]].m[2])}};
		const float32x4x2_t xy = vtrnq_f32(r.val[0], r.val[1]);	// 00 10 02 12 / 01 11 03 13
		const float32x4_t zero = vdupq_n_f32(0.0f);
		const float32x4x2_t zw = vtrnq_f32(r.val[2], zero);		// 20 0 22 0 / 21 0 23 0
		const float32x4_t c0 = vcombine_f32(vget_low_f32(xy.val[0]), vget_low_f32(zw.val[0]));
		const float32x4_t c1 = vcombine_f32(vget_low_f32(xy.val[1]), vget_low_f32(zw.val[1]));
		const float32x4_t c2 = vcombine_f32(vget_high_f32(xy.val[0]), vget_high_f32(zw.val[0]));
		const float32x4_t c3 = vcombine_f32(vget_high_f32(xy.val[1]), vget_high_f32(zw.val[1]));
		const Vertex &p = source_position[i];
		const Vertex &n = source_normal[i];
		float32x4_t pos = vmulq_n_f32(c0, p.x);
		pos = vmlaq_n_f32(pos, c1, p.y);
		pos = vmlaq_n_f32(pos, c2, p.z);
		pos = vaddq_f32(pos, c3);
		float32x4_t nor = vmulq_n_f32(c0, n.x);
		nor = vmlaq_n_f32(nor, c1, n.y);
		nor = vmlaq_n_f32(nor, c2, n.z);
		vst1_f32(&position[i].x, vget_low_f32(pos));
		vst1q_lane_f32(&position[i].z, pos, 2);
		vst1_f32(&normal[i].x, vget_low_f32(nor));
		vst1q_lane_f32(&normal[i].z, nor, 2);
	}
}

// count must be a multiple of four.
inline void Light_Neon(uint32_t *colour, const Vertex *normal, unsigned count,
	const float *ambient, const Light *lights, unsigned light_count)
{
	const float32x4_t zero = vdupq_n_f32(0.0f), one = vdupq_n_f32(1.0f);
	const float32x4_t scale = vdupq_n_f32(255.0f);
	for (unsigned i = 0U; i < count; i += 4U) {
		const float32x4x3_t n = vld3q_f32(&normal[i].x);
		float32x4_t r = vdupq_n_f32(ambient[0]), g = vdupq_n_f32(ambient[1]);
		float32x4_t b = vdupq_n_f32(ambient[2]);
		for (unsigned l = 0U; l < light_count; ++l) {
			const Light &light = lights[l];
			float32x4_t dot = vmulq_n_f32(n.val[0], light.direction[0]);
			dot = vmlaq_n_f32(dot, n.val[1], light.direction[1]);
			dot = vmlaq_n_f32(dot, n.val[2], light.direction[2]);
			dot = vmaxq_f32(dot, zero);
			r = vmlaq_n_f32(r, dot, light.colour[0]);
			g = vmlaq_n_f32(g, dot, light.colour[1]);
			b = vmlaq_n_f32(b, dot, light.colour[2]);
		}
		const uint32x4_t ri = vcvtq_u32_f32(vmulq_f32(vminq_f32(vmaxq_f32(r, zero), one), scale));
		const uint32x4_t gi = vcvtq_u32_f32(vmulq_f32(vminq_f32(vmaxq_f32(g, zero), one), scale));
		const uint32x4_t bi = vcvtq_u32_f32(vmulq_f32(vminq_f32(vmaxq_f32(b, zero), one), scale));
		uint32x4_t out = vorrq_u32(ri, vshlq_n_u32(gi, 8));
		out = vorrq_u32(out, vshlq_n_u32(bi, 16));
		vst1q_u32(colour + i, vorrq_u32(out, vdupq_n_u32(0xFF000000U)));
	}
}
#endif

} // namespace ConsoleBenchKernels

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
