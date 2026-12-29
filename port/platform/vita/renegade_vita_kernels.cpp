#include "renegade_vita_kernels.h"

#if RENEGADE_VITA_KERNELS

#include <arm_neon.h>
#include <math.h>

unsigned g_renegade_vita_kernels = 0U;
#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT
RenegadeNormalGroups g_renegade_normal_groups = {};
#endif

namespace {

// Without -funsafe-math-optimizations the compiler turns the compare
// intrinsics into four scalar compares, because Advanced SIMD flushes
// denormals. The game thread does so too; see the header.
#if defined(__arm__)
inline uint32x4_t Greater(float32x4_t left, float32x4_t right)
{
	uint32x4_t mask;
	__asm__("vcgt.f32 %q0, %q1, %q2" : "=w"(mask) : "w"(left), "w"(right));
	return mask;
}
inline uint32x4_t Above_Zero(float32x4_t value)
{
	uint32x4_t mask;
	__asm__("vcgt.f32 %q0, %q1, #0" : "=w"(mask) : "w"(value));
	return mask;
}
inline uint32x4_t Below_Zero(float32x4_t value)
{
	uint32x4_t mask;
	__asm__("vclt.f32 %q0, %q1, #0" : "=w"(mask) : "w"(value));
	return mask;
}
inline uint32x4_t Not_Below_Zero(float32x4_t value)
{
	uint32x4_t mask;
	__asm__("vcge.f32 %q0, %q1, #0" : "=w"(mask) : "w"(value));
	return mask;
}
#else
inline uint32x4_t Greater(float32x4_t left, float32x4_t right) { return vcgtq_f32(left, right); }
inline uint32x4_t Above_Zero(float32x4_t value) { return vcgtq_f32(value, vdupq_n_f32(0.0f)); }
inline uint32x4_t Below_Zero(float32x4_t value) { return vcgtq_f32(vdupq_n_f32(0.0f), value); }
inline uint32x4_t Not_Below_Zero(float32x4_t value) { return vcgeq_f32(value, vdupq_n_f32(0.0f)); }
#endif

inline uint32x4_t Fourth_Lane()
{
	static const uint32_t bits[4] = { 0U, 0U, 0U, 0xffffffffU };
	return vld1q_u32(bits);
}

inline float32x4_t Load3(const float *values)
{
	return vcombine_f32(vld1_f32(values), vld1_dup_f32(values + 2));
}

inline void Store3(float *out, float32x4_t value)
{
	vst1_f32(out, vget_low_f32(value));
	vst1q_lane_f32(out + 2, value, 2);
}

} // namespace

void Renegade_Kernel_Matrix3D_Multiply(const float *a, const float *b, float *out)
{
	const float32x4_t a0 = vld1q_f32(a);
	const float32x4_t a1 = vld1q_f32(a + 4);
	const float32x4_t a2 = vld1q_f32(a + 8);
	const float32x4_t b0 = vld1q_f32(b);
	const float32x4_t b1 = vld1q_f32(b + 4);
	const float32x4_t b2 = vld1q_f32(b + 8);
	float32x4_t r0 = vmulq_lane_f32(b0, vget_low_f32(a0), 0);
	float32x4_t r1 = vmulq_lane_f32(b0, vget_low_f32(a1), 0);
	float32x4_t r2 = vmulq_lane_f32(b0, vget_low_f32(a2), 0);
	r0 = vmlaq_lane_f32(r0, b1, vget_low_f32(a0), 1);
	r1 = vmlaq_lane_f32(r1, b1, vget_low_f32(a1), 1);
	r2 = vmlaq_lane_f32(r2, b1, vget_low_f32(a2), 1);
	r0 = vmlaq_lane_f32(r0, b2, vget_high_f32(a0), 0);
	r1 = vmlaq_lane_f32(r1, b2, vget_high_f32(a1), 0);
	r2 = vmlaq_lane_f32(r2, b2, vget_high_f32(a2), 0);
	// Only the fourth column gets a's translation. Adding zero to the others
	// would turn a negative zero into a positive one.
	const uint32x4_t fourth = Fourth_Lane();
	r0 = vbslq_f32(fourth, vaddq_f32(r0, a0), r0);
	r1 = vbslq_f32(fourth, vaddq_f32(r1, a1), r1);
	r2 = vbslq_f32(fourth, vaddq_f32(r2, a2), r2);
	vst1q_f32(out, r0);
	vst1q_f32(out + 4, r1);
	vst1q_f32(out + 8, r2);
}

void Renegade_Kernel_Matrix3_Multiply(const float *a, unsigned a_stride,
	const float *b, float *out)
{
	const float32x4_t a0 = Load3(a);
	const float32x4_t a1 = Load3(a + a_stride);
	const float32x4_t a2 = Load3(a + 2U * a_stride);
	const float32x4_t b0 = Load3(b);
	const float32x4_t b1 = Load3(b + 3);
	const float32x4_t b2 = Load3(b + 6);
	float32x4_t r0 = vmulq_lane_f32(b0, vget_low_f32(a0), 0);
	float32x4_t r1 = vmulq_lane_f32(b0, vget_low_f32(a1), 0);
	float32x4_t r2 = vmulq_lane_f32(b0, vget_low_f32(a2), 0);
	r0 = vmlaq_lane_f32(r0, b1, vget_low_f32(a0), 1);
	r1 = vmlaq_lane_f32(r1, b1, vget_low_f32(a1), 1);
	r2 = vmlaq_lane_f32(r2, b1, vget_low_f32(a2), 1);
	r0 = vmlaq_lane_f32(r0, b2, vget_high_f32(a0), 0);
	r1 = vmlaq_lane_f32(r1, b2, vget_high_f32(a1), 0);
	r2 = vmlaq_lane_f32(r2, b2, vget_high_f32(a2), 0);
	Store3(out, r0);
	Store3(out + 3, r1);
	Store3(out + 6, r2);
}

namespace {

struct SkinMatrix {
	float32x4_t row0, row1, row2;
};

// The three sums side by side: each waits for its previous step, and two
// others fill that time.
inline float32x4x3_t Rotate(const SkinMatrix &m, const float32x4x3_t &v)
{
	float32x4_t x = vmulq_lane_f32(v.val[0], vget_low_f32(m.row0), 0);
	float32x4_t y = vmulq_lane_f32(v.val[0], vget_low_f32(m.row1), 0);
	float32x4_t z = vmulq_lane_f32(v.val[0], vget_low_f32(m.row2), 0);
	x = vmlaq_lane_f32(x, v.val[1], vget_low_f32(m.row0), 1);
	y = vmlaq_lane_f32(y, v.val[1], vget_low_f32(m.row1), 1);
	z = vmlaq_lane_f32(z, v.val[1], vget_low_f32(m.row2), 1);
	x = vmlaq_lane_f32(x, v.val[2], vget_high_f32(m.row0), 0);
	y = vmlaq_lane_f32(y, v.val[2], vget_high_f32(m.row1), 0);
	z = vmlaq_lane_f32(z, v.val[2], vget_high_f32(m.row2), 0);
	const float32x4x3_t out = { { x, y, z } };
	return out;
}

inline float32x4x3_t Transform_Positions(const SkinMatrix &m, const float32x4x3_t &v)
{
	float32x4x3_t out = Rotate(m, v);
	out.val[0] = vaddq_f32(out.val[0], vdupq_lane_f32(vget_high_f32(m.row0), 1));
	out.val[1] = vaddq_f32(out.val[1], vdupq_lane_f32(vget_high_f32(m.row1), 1));
	out.val[2] = vaddq_f32(out.val[2], vdupq_lane_f32(vget_high_f32(m.row2), 1));
	return out;
}

inline float32x4x3_t Transform_Normals(const SkinMatrix &m, const float32x4x3_t &v)
{
	// The original transforms normals by a copy whose translation is zero;
	// that addition turns a negative zero into a positive one.
	const float32x4_t zero = vdupq_n_f32(0.0f);
	float32x4x3_t out = Rotate(m, v);
	out.val[0] = vaddq_f32(out.val[0], zero);
	out.val[1] = vaddq_f32(out.val[1], zero);
	out.val[2] = vaddq_f32(out.val[2], zero);
	return out;
}

// One to three vertices that do not fill a register.
inline float32x4x3_t Load_Few(const float *source, unsigned count)
{
	float32x4x3_t v = { { vdupq_n_f32(0.0f), vdupq_n_f32(0.0f), vdupq_n_f32(0.0f) } };
	v = vld3q_lane_f32(source, v, 0);
	if (count > 1U) v = vld3q_lane_f32(source + 3, v, 1);
	if (count > 2U) v = vld3q_lane_f32(source + 6, v, 2);
	return v;
}

inline void Store_Few(float *out, const float32x4x3_t &v, unsigned count)
{
	vst3q_lane_f32(out, v, 0);
	if (count > 1U) vst3q_lane_f32(out + 3, v, 1);
	if (count > 2U) vst3q_lane_f32(out + 6, v, 2);
}

} // namespace

void Renegade_Kernel_Skin_Run(float *positions, float *normals,
	const float *source_positions, const float *source_normals,
	const float *matrix, unsigned count)
{
	const SkinMatrix m = { vld1q_f32(matrix), vld1q_f32(matrix + 4), vld1q_f32(matrix + 8) };
	if (count < 4U) {
		if (count == 0U) return;
		Store_Few(positions, Transform_Positions(m, Load_Few(source_positions, count)), count);
		Store_Few(normals, Transform_Normals(m, Load_Few(source_normals, count)), count);
		return;
	}
	unsigned index = 0U;
	for (;;) {
		__builtin_prefetch(source_positions + 3U * index + 24U);
		__builtin_prefetch(source_normals + 3U * index + 24U);
		vst3q_f32(positions + 3U * index,
			Transform_Positions(m, vld3q_f32(source_positions + 3U * index)));
		vst3q_f32(normals + 3U * index,
			Transform_Normals(m, vld3q_f32(source_normals + 3U * index)));
		index += 4U;
		if (index == count) return;
		// The last block may repeat vertices; they get the same values again.
		if (index + 4U > count) index = count - 4U;
	}
}

namespace {

struct Colors4 {
	float32x4_t r, g, b;
};

inline Colors4 Splat(const float *color)
{
	const Colors4 out = { vdupq_n_f32(color[0]), vdupq_n_f32(color[1]), vdupq_n_f32(color[2]) };
	return out;
}

// value / 255.0f for 0..255. The first factor has nine significant bits, so
// that product is exact and only the last addition rounds.
inline float32x4_t Byte_To_Unit(uint32x4_t value)
{
	const float32x4_t v = vcvtq_f32_u32(value);
	return vmlaq_n_f32(vmulq_n_f32(v, 0x1.01p-8f), v, 0x1.010102p-24f);
}

inline Colors4 Decode_Color(uint32x4_t argb)
{
	const uint32x4_t byte = vdupq_n_u32(0xffU);
	const Colors4 out = { Byte_To_Unit(vandq_u32(vshrq_n_u32(argb, 16), byte)),
		Byte_To_Unit(vandq_u32(vshrq_n_u32(argb, 8), byte)),
		Byte_To_Unit(vandq_u32(argb, byte)) };
	return out;
}

// value >= 0 ? (value > 1 ? 1 : value) : 0. Compares and selects instead of
// minimum and maximum keep the sign of a zero and turn a NaN into zero.
inline float32x4_t Clamp_Unit(float32x4_t value)
{
	const float32x4_t one = vdupq_n_f32(1.0f);
	const float32x4_t upper = vbslq_f32(Greater(value, one), one, value);
	return vreinterpretq_f32_u32(vandq_u32(vreinterpretq_u32_f32(upper),
		Not_Below_Zero(value)));
}

inline float32x4_t Dot_Columns(const Colors4 &v, const float *row)
{
	float32x4_t sum = vmulq_f32(v.r, vld1q_dup_f32(row));
	sum = vmlaq_f32(sum, v.g, vld1q_dup_f32(row + 1));
	return vmlaq_f32(sum, v.b, vld1q_dup_f32(row + 2));
}

// Scalar steps on the lanes of a register. The compiler moves single lanes
// through integer registers, which stalls, so the lanes are named directly.
//
// value / determinant, correctly rounded: the reciprocal in double precision
// is off by less than 2^-52 of the value, and a quotient of two floats is
// never closer than 2^-49 to the middle between two floats.
inline void Divide_By_Constant(Colors4 &value, double reciprocal)
{
#if defined(__arm__)
	register float32x4_t r __asm__("q0") = value.r;
	register float32x4_t g __asm__("q1") = value.g;
	register float32x4_t b __asm__("q2") = value.b;
#define RENEGADE_DIVIDE_LANES(s0, s1, s2, s3) \
		"vcvt.f64.f32 d16, " s0 "\n\tvcvt.f64.f32 d17, " s1 "\n\t" \
		"vcvt.f64.f32 d18, " s2 "\n\tvcvt.f64.f32 d19, " s3 "\n\t" \
		"vmul.f64 d16, d16, %P[k]\n\tvmul.f64 d17, d17, %P[k]\n\t" \
		"vmul.f64 d18, d18, %P[k]\n\tvmul.f64 d19, d19, %P[k]\n\t" \
		"vcvt.f32.f64 " s0 ", d16\n\tvcvt.f32.f64 " s1 ", d17\n\t" \
		"vcvt.f32.f64 " s2 ", d18\n\tvcvt.f32.f64 " s3 ", d19\n\t"
	__asm__(RENEGADE_DIVIDE_LANES("s0", "s1", "s2", "s3")
		RENEGADE_DIVIDE_LANES("s4", "s5", "s6", "s7")
		RENEGADE_DIVIDE_LANES("s8", "s9", "s10", "s11")
		: "+w"(r), "+w"(g), "+w"(b) : [k] "w"(reciprocal) : "d16", "d17", "d18", "d19");
#undef RENEGADE_DIVIDE_LANES
	value.r = r;
	value.g = g;
	value.b = b;
#else
	float lanes[3][4];
	vst1q_f32(lanes[0], value.r);
	vst1q_f32(lanes[1], value.g);
	vst1q_f32(lanes[2], value.b);
	for (unsigned row = 0U; row < 3U; ++row) for (unsigned lane = 0U; lane < 4U; ++lane)
		lanes[row][lane] = (float)((double)lanes[row][lane] * reciprocal);
	value.r = vld1q_f32(lanes[0]);
	value.g = vld1q_f32(lanes[1]);
	value.b = vld1q_f32(lanes[2]);
#endif
}

// 1.0f / sqrtf(value), both steps rounded as in the original.
inline float32x4_t Inverse_Square_Root(float32x4_t value)
{
#if defined(__arm__)
	register float32x4_t v __asm__("q0") = value;
	__asm__("vsqrt.f32 s0, s0\n\tvsqrt.f32 s1, s1\n\t"
		"vsqrt.f32 s2, s2\n\tvsqrt.f32 s3, s3\n\t"
		"vdiv.f32 s0, %[one], s0\n\tvdiv.f32 s1, %[one], s1\n\t"
		"vdiv.f32 s2, %[one], s2\n\tvdiv.f32 s3, %[one], s3"
		: "+w"(v) : [one] "t"(1.0f));
	return v;
#else
	float lanes[4];
	vst1q_f32(lanes, value);
	for (unsigned lane = 0U; lane < 4U; ++lane) lanes[lane] = 1.0f / __builtin_sqrtf(lanes[lane]);
	return vld1q_f32(lanes);
#endif
}

// Correctly rounded 1.f / sqrtf(x) on a bounded binary32 interval.
// Let d be the signed distance in bit patterns from 1. For d >= 0
// sqrt rounds to 1+floor(d/2)*2^-23, reciprocal rounds to
// 1-2*floor(d/2)*2^-24. For d < 0 sqrt rounds to
// 1-ceil(-d/2)*2^-24 and the reciprocal to 1+ceil(-d/4)*2^-23.
// Both roundings are to nearest, as in the original. For all other
// inputs (including NaNs) retain the exact original four-lane path.
inline float32x4_t Normal_Scale(float32x4_t squared, unsigned &near_groups)
{
	const uint32x4_t one = vdupq_n_u32(0x3f800000U);
	const uint32x4_t bits = vreinterpretq_u32_f32(squared);
	const uint32x4_t offset = vsubq_u32(bits, vdupq_n_u32(0x3f800000U - 2048U));
	const uint32x2_t pair = vorr_u32(vget_low_u32(offset), vget_high_u32(offset));
	if (vget_lane_u32(vpmax_u32(pair, pair), 0) >= 4096U) return Inverse_Square_Root(squared);
	++near_groups;
	const uint32x4_t d = vsubq_u32(bits, one);
	const int32x4_t even = vreinterpretq_s32_u32(vandq_u32(d, vdupq_n_u32(~1U)));
	const int32x4_t quarter = vshrq_n_s32(vreinterpretq_s32_u32(d), 2);
	return vreinterpretq_f32_u32(vsubq_u32(one, vreinterpretq_u32_s32(vmaxq_s32(even, quarter))));
}


inline Colors4 World_Normals(const RenegadeKernelLight &light, bool divide,
	double reciprocal, const float32x4x3_t &source, unsigned &near_groups)
{
	Colors4 n = { source.val[0], source.val[1], source.val[2] };
	if (!light.identity) {
		const Colors4 s = n;
		const float *row = light.normal_rows;
		n.r = vmulq_f32(s.r, vld1q_dup_f32(row));
		n.g = vmulq_f32(s.r, vld1q_dup_f32(row + 3));
		n.b = vmulq_f32(s.r, vld1q_dup_f32(row + 6));
		n.r = vmlaq_f32(n.r, s.g, vld1q_dup_f32(row + 1));
		n.g = vmlaq_f32(n.g, s.g, vld1q_dup_f32(row + 4));
		n.b = vmlaq_f32(n.b, s.g, vld1q_dup_f32(row + 7));
		n.r = vmlaq_f32(n.r, s.b, vld1q_dup_f32(row + 2));
		n.g = vmlaq_f32(n.g, s.b, vld1q_dup_f32(row + 5));
		n.b = vmlaq_f32(n.b, s.b, vld1q_dup_f32(row + 8));
		if (divide) Divide_By_Constant(n, reciprocal);
	}
	float32x4_t squared = vmulq_f32(n.r, n.r);
	squared = vmlaq_f32(squared, n.g, n.g);
	squared = vmlaq_f32(squared, n.b, n.b);
	// Too short, infinite or NaN: the original falls back to +Z.
	const uint32x4_t usable = vandq_u32(Greater(squared, vdupq_n_f32(0.000001f)),
		Greater(vdupq_n_f32(__builtin_inff()), squared));
	const float32x4_t scale = Normal_Scale(squared, near_groups);
	// A zero for the first two components, 1.0f for the third.
	n.r = vreinterpretq_f32_u32(vandq_u32(vreinterpretq_u32_f32(vmulq_f32(n.r, scale)), usable));
	n.g = vreinterpretq_f32_u32(vandq_u32(vreinterpretq_u32_f32(vmulq_f32(n.g, scale)), usable));
	n.b = vbslq_f32(usable, vmulq_f32(n.b, scale), vdupq_n_f32(1.0f));
	return n;
}

template <bool VERTEX_COLORS>
inline void Light_Vertices(const RenegadeKernelLight &light, const float *normals,
	unsigned count, float *colors)
{
	const double reciprocal = 1.0 / (double)light.determinant;
	const bool directional = light.lighting && light.lights != 0U;
	const bool flat_normals = directional && light.determinant == 0.0f;
	const bool divide = light.determinant != 1.0f;
	const Colors4 constant_diffuse = Splat(light.diffuse);
	const Colors4 constant_start = Splat(light.lighting ? light.base : light.diffuse);
	const float32x4_t constant_alpha = Clamp_Unit(vdupq_n_f32(light.alpha));
	unsigned near_groups = 0U;
	unsigned index = 0U;
	for (;;) {
		Colors4 diffuse = constant_diffuse;
		Colors4 lit = constant_start;
		float32x4x4_t out;
		out.val[3] = constant_alpha;
		if (VERTEX_COLORS) {
			if (light.diffuse_colors != NULL) {
				const uint32x4_t argb = vld1q_u32((const uint32_t *)light.diffuse_colors + index);
				diffuse = Decode_Color(argb);
				out.val[3] = Byte_To_Unit(vshrq_n_u32(argb, 24));
				if (!light.lighting) lit = diffuse;
			}
			if (light.lighting && (light.ambient_colors != NULL || light.emissive_colors != NULL)) {
				const Colors4 ambient = light.ambient_colors == NULL ? Splat(light.ambient) :
					Decode_Color(vld1q_u32((const uint32_t *)light.ambient_colors + index));
				const Colors4 emissive = light.emissive_colors == NULL ? Splat(light.emissive) :
					Decode_Color(vld1q_u32((const uint32_t *)light.emissive_colors + index));
				lit.r = vaddq_f32(vmulq_n_f32(ambient.r, light.ambient_light[0]), emissive.r);
				lit.g = vaddq_f32(vmulq_n_f32(ambient.g, light.ambient_light[1]), emissive.g);
				lit.b = vaddq_f32(vmulq_n_f32(ambient.b, light.ambient_light[2]), emissive.b);
			}
		}
		if (directional) {
			Colors4 normal;
			if (flat_normals) {
				normal.r = normal.g = vdupq_n_f32(0.0f);
				normal.b = vdupq_n_f32(1.0f);
			} else {
				__builtin_prefetch(normals + 3U * index + 24U);
				normal = World_Normals(light, divide, reciprocal, vld3q_f32(normals + 3U * index), near_groups);
			}
			unsigned number = 0U;
			do {
				const float32x4_t dot = Dot_Columns(normal, light.direction[number]);
				const uint32x4_t facing = Above_Zero(dot);
				const float *color = light.light_diffuse[number];
				// The original adds diffuse * (light * dot), in this order.
				const float32x4_t red = vmulq_f32(dot, vld1q_dup_f32(color));
				const float32x4_t green = vmulq_f32(dot, vld1q_dup_f32(color + 1));
				const float32x4_t blue = vmulq_f32(dot, vld1q_dup_f32(color + 2));
				const float32x4_t lit_r = vmlaq_f32(lit.r, diffuse.r, red);
				const float32x4_t lit_g = vmlaq_f32(lit.g, diffuse.g, green);
				const float32x4_t lit_b = vmlaq_f32(lit.b, diffuse.b, blue);
				lit.r = vbslq_f32(facing, lit_r, lit.r);
				lit.g = vbslq_f32(facing, lit_g, lit.g);
				lit.b = vbslq_f32(facing, lit_b, lit.b);
			} while (++number < light.lights);
		}
		out.val[0] = Clamp_Unit(lit.r);
		out.val[1] = Clamp_Unit(lit.g);
		out.val[2] = Clamp_Unit(lit.b);
		vst4q_f32(colors + 4U * index, out);
		index += 4U;
		if (index == count) break;
		if (index + 4U > count) index = count - 4U;
	}
#if defined(__vita__) && RENEGADE_VITA_DEVELOPMENT_CHECKPOINT
	if (directional && !flat_normals) {
		g_renegade_normal_groups.tested += (count + 3U) / 4U;
		g_renegade_normal_groups.near_unit += near_groups;
	}
#endif
}

} // namespace

bool Renegade_Kernel_Check_Normal_Scale()
{
	// Check the console's actual FP mode and generated instructions once at
	// renderer startup. The caller falls back to scalar lighting on failure.
	unsigned hits = 0U;
	for (unsigned first = 0x3f800000U - 2048U; first < 0x3f800000U + 2048U; first += 4U) {
		const uint32_t values[4] = { first, first + 1U, first + 2U, first + 3U };
		const float32x4_t input = vreinterpretq_f32_u32(vld1q_u32(values));
		const float32x4_t scale = Normal_Scale(input, hits);
		const float32x4_t reference = Inverse_Square_Root(input);
		if (__builtin_memcmp(&reference, &scale, sizeof(scale)) != 0) return false;
	}
	return hits == 1024U;
}

void Renegade_Kernel_Skin_Colors(const unsigned *argb, float opacity,
	unsigned count, float *colors)
{
	const float32x4_t one = vdupq_n_f32(1.0f);
	float32x4x4_t rgba;
	rgba.val[0] = rgba.val[1] = rgba.val[2] = one;
	rgba.val[3] = Clamp_Unit(vdupq_n_f32(opacity));
	unsigned index = 0U;
	for (; count - index >= 4U; index += 4U) {
		if (argb != NULL)
			rgba.val[3] = Byte_To_Unit(vshrq_n_u32(vld1q_u32(argb + index), 24));
		vst4q_f32(colors + 4U * index, rgba);
	}
	// Never read padding after the last source colour.
	for (; index < count; ++index) {
		float *out = colors + 4U * index;
		out[0] = out[1] = out[2] = 1.0f;
		out[3] = argb != NULL ? static_cast<float>(argb[index] >> 24U) / 255.0f :
			(opacity >= 0.0f ? (opacity > 1.0f ? 1.0f : opacity) : 0.0f);
	}
}

void Renegade_Kernel_Light(const RenegadeKernelLight &light, const float *normals,
	unsigned count, float *colors)
{
	if (count < 4U) {
		// Complete the few vertices to one register and use the same code.
		if (count == 0U) return;
		RenegadeKernelLight four = light;
		float four_normals[12] = {}, four_colors[16];
		unsigned argb[3][4] = {};
		const bool directional = light.lighting && light.lights != 0U;
		for (unsigned index = 0U; index < count; ++index) {
			if (directional) for (unsigned axis = 0U; axis < 3U; ++axis)
				four_normals[3U * index + axis] = normals[3U * index + axis];
			if (light.diffuse_colors != NULL) argb[0][index] = light.diffuse_colors[index];
			if (light.ambient_colors != NULL) argb[1][index] = light.ambient_colors[index];
			if (light.emissive_colors != NULL) argb[2][index] = light.emissive_colors[index];
		}
		if (light.diffuse_colors != NULL) four.diffuse_colors = argb[0];
		if (light.ambient_colors != NULL) four.ambient_colors = argb[1];
		if (light.emissive_colors != NULL) four.emissive_colors = argb[2];
		Renegade_Kernel_Light(four, four_normals, 4U, four_colors);
		for (unsigned index = 0U; index < 4U * count; ++index) colors[index] = four_colors[index];
		return;
	}
	if (light.diffuse_colors != NULL || light.ambient_colors != NULL ||
		light.emissive_colors != NULL) Light_Vertices<true>(light, normals, count, colors);
	else Light_Vertices<false>(light, normals, count, colors);
}

namespace {

// The two rotations of x, y, z; the fourth lane is not used.
inline float32x4_t Rotate_YZX(float32x4_t v)
{
	return vcombine_f32(vext_f32(vget_low_f32(v), vget_high_f32(v), 1), vget_low_f32(v));
}

inline float32x4_t Rotate_ZXY(float32x4_t v)
{
	const float32x2_t zx = vreinterpret_f32_u32(vext_u32(
		vreinterpret_u32_f32(vdup_lane_f32(vget_high_f32(v), 0)),
		vreinterpret_u32_f32(vget_low_f32(v)), 1));
	return vcombine_f32(zx, vdup_lane_f32(vget_low_f32(v), 1));
}

} // namespace

int Renegade_Kernel_Segment_Box(const float *box, const float *line)
{
	const float32x4_t center = Load3(box);
	const float32x4_t extent = Load3(box + 3);
	const float32x4_t start = vsubq_f32(Load3(line), center);
	const float32x4_t end = vsubq_f32(Load3(line + 3), center);
	const float32x4_t delta = Load3(line + 6);
	const float32x4_t direction = Load3(line + 9);
	const float32x4_t zero = vdupq_n_f32(0.0f);

	const float32x4_t start_size = vabsq_f32(start);
	const uint32x4_t start_out = Greater(start_size, extent);
	const uint32x4_t end_out = Greater(vabsq_f32(end), extent);

	// Face axes: the direction counts only where it points to the centre.
	const uint32x4_t positive = Above_Zero(start);
	const float32x4_t lower = vbslq_f32(Below_Zero(delta), delta, zero);
	const float32x4_t upper = vbslq_f32(Above_Zero(delta), delta, zero);
	const float32x4_t limit = vbslq_f32(positive, vsubq_f32(extent, lower),
		vaddq_f32(extent, upper));
	const uint32x4_t face_out = Greater(vbslq_f32(positive, start, vnegq_f32(start)), limit);

	// Cross products of the axes with the direction.
	const float32x4_t dir_yzx = Rotate_YZX(direction);
	const float32x4_t dir_zxy = Rotate_ZXY(direction);
	float32x4_t reach = vabsq_f32(vmulq_f32(dir_zxy, Rotate_YZX(extent)));
	reach = vaddq_f32(reach, vabsq_f32(vmulq_f32(dir_yzx, Rotate_ZXY(extent))));
	float32x4_t distance = vmulq_f32(dir_yzx, Rotate_ZXY(start));
	distance = vmlsq_f32(distance, dir_zxy, Rotate_YZX(start));
	// The original multiplies the third component by zero, which matters
	// only for an infinite coordinate.
	distance = vmlaq_f32(distance, start, zero);
	const uint32x4_t cross_out = Greater(vabsq_f32(distance), reach);

	// One transfer to the integer side: three lanes of three masks.
	const uint32x4_t separated = vorrq_u32(face_out, cross_out);
	const uint32x2_t s = vorr_u32(vget_low_u32(start_out),
		vdup_lane_u32(vget_high_u32(start_out), 0));
	const uint32x2_t e = vorr_u32(vget_low_u32(end_out),
		vdup_lane_u32(vget_high_u32(end_out), 0));
	const uint32x2_t o = vorr_u32(vget_low_u32(separated),
		vdup_lane_u32(vget_high_u32(separated), 0));
	const uint32x2_t bits = vorr_u32(
		vand_u32(vpmax_u32(s, e), vcreate_u32(0x0000000200000001ULL)),
		vand_u32(vpmax_u32(o, o), vcreate_u32(0x0000000000000004ULL)));
	// 1: start outside, 2: end outside, 4: a separating axis exists.
	const uint32_t state = vget_lane_u32(vpadd_u32(bits, bits), 0);
	return (int)((0x01121112U >> (state * 4U)) & 3U);
}

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
