#pragma once
// Lane-exact model of the Advanced SIMD operations used by
// port/platform/vita/renegade_vita_kernels.cpp, for host tests only. Run it
// with flush-to-zero and denormals-are-zero set, the host counterpart of the
// fixed arithmetic mode of that unit. NaN results carry the default pattern.
#include <math.h>
#include <stdint.h>
#include <string.h>

template <typename T, int N> struct NeonModel { T v[N]; };
typedef NeonModel<float, 2> float32x2_t;
typedef NeonModel<float, 4> float32x4_t;
typedef NeonModel<uint32_t, 2> uint32x2_t;
typedef NeonModel<uint32_t, 4> uint32x4_t;
template <typename Q, int N> struct NeonModelSet { Q val[N]; };
typedef NeonModelSet<float32x4_t, 3> float32x4x3_t;
typedef NeonModelSet<float32x4_t, 4> float32x4x4_t;

inline float Neon_Model_Result(float value)
{
	if (value == value) return value;
	const uint32_t bits = 0x7fc00000U;
	memcpy(&value, &bits, sizeof(value));
	return value;
}
template <typename To, typename From> inline To Neon_Model_Bits(const From &from)
{
	static_assert(sizeof(To) == sizeof(From), "register width");
	To to;
	memcpy(&to, &from, sizeof(to));
	return to;
}
#define NEON_MODEL_EACH(type, n, expression) \
	type r; for (int i = 0; i < n; ++i) r.v[i] = (expression); return r

inline float32x4_t vld1q_f32(const float *p) { NEON_MODEL_EACH(float32x4_t, 4, p[i]); }
inline float32x2_t vld1_f32(const float *p) { NEON_MODEL_EACH(float32x2_t, 2, p[i]); }
inline uint32x4_t vld1q_u32(const uint32_t *p) { NEON_MODEL_EACH(uint32x4_t, 4, p[i]); }
inline float32x2_t vld1_dup_f32(const float *p) { NEON_MODEL_EACH(float32x2_t, 2, *p); }
inline float32x4_t vld1q_dup_f32(const float *p) { NEON_MODEL_EACH(float32x4_t, 4, *p); }
inline void vst1q_f32(float *p, float32x4_t a) { for (int i = 0; i < 4; ++i) p[i] = a.v[i]; }
inline void vst1_f32(float *p, float32x2_t a) { for (int i = 0; i < 2; ++i) p[i] = a.v[i]; }
#define vst1q_lane_f32(p, a, lane) (*(p) = (a).v[lane])
inline float32x4_t vdupq_n_f32(float a) { NEON_MODEL_EACH(float32x4_t, 4, a); }
inline uint32x4_t vdupq_n_u32(uint32_t a) { NEON_MODEL_EACH(uint32x4_t, 4, a); }
#define vdup_lane_f32(a, lane) Neon_Model_Dup2((a), (lane))
#define vdupq_lane_f32(a, lane) vdupq_n_f32((a).v[lane])
#define vdup_lane_u32(a, lane) Neon_Model_Dup2((a), (lane))
template <typename D> inline D Neon_Model_Dup2(D a, int lane) { D r; r.v[0] = r.v[1] = a.v[lane]; return r; }
inline float32x2_t vget_low_f32(float32x4_t a) { NEON_MODEL_EACH(float32x2_t, 2, a.v[i]); }
inline float32x2_t vget_high_f32(float32x4_t a) { NEON_MODEL_EACH(float32x2_t, 2, a.v[i + 2]); }
inline uint32x2_t vget_low_u32(uint32x4_t a) { NEON_MODEL_EACH(uint32x2_t, 2, a.v[i]); }
inline uint32x2_t vget_high_u32(uint32x4_t a) { NEON_MODEL_EACH(uint32x2_t, 2, a.v[i + 2]); }
inline float32x4_t vcombine_f32(float32x2_t a, float32x2_t b) { NEON_MODEL_EACH(float32x4_t, 4, i < 2 ? a.v[i] : b.v[i - 2]); }
template <typename D> inline D Neon_Model_Ext(D a, D b, int n) { D r; for (int i = 0; i < 2; ++i) r.v[i] = i + n < 2 ? a.v[i + n] : b.v[i + n - 2]; return r; }
#define vext_f32(a, b, n) Neon_Model_Ext((a), (b), (n))
#define vext_u32(a, b, n) Neon_Model_Ext((a), (b), (n))

inline float32x4_t vaddq_f32(float32x4_t a, float32x4_t b) { NEON_MODEL_EACH(float32x4_t, 4, Neon_Model_Result(a.v[i] + b.v[i])); }
inline float32x4_t vsubq_f32(float32x4_t a, float32x4_t b) { NEON_MODEL_EACH(float32x4_t, 4, Neon_Model_Result(a.v[i] - b.v[i])); }
inline float32x4_t vmulq_f32(float32x4_t a, float32x4_t b) { NEON_MODEL_EACH(float32x4_t, 4, Neon_Model_Result(a.v[i] * b.v[i])); }
inline float32x4_t vmlaq_f32(float32x4_t a, float32x4_t b, float32x4_t c) { return vaddq_f32(a, vmulq_f32(b, c)); }
inline float32x4_t vmlsq_f32(float32x4_t a, float32x4_t b, float32x4_t c) { return vsubq_f32(a, vmulq_f32(b, c)); }
inline float32x4_t vmulq_n_f32(float32x4_t a, float b) { return vmulq_f32(a, vdupq_n_f32(b)); }
inline float32x4_t vmlaq_n_f32(float32x4_t a, float32x4_t b, float c) { return vmlaq_f32(a, b, vdupq_n_f32(c)); }
#define vmulq_lane_f32(a, b, lane) vmulq_n_f32((a), (b).v[lane])
#define vmlaq_lane_f32(a, b, c, lane) vmlaq_n_f32((a), (b), (c).v[lane])

inline uint32x4_t vreinterpretq_u32_f32(float32x4_t a) { return Neon_Model_Bits<uint32x4_t>(a); }
inline float32x4_t vreinterpretq_f32_u32(uint32x4_t a) { return Neon_Model_Bits<float32x4_t>(a); }
inline uint32x2_t vreinterpret_u32_f32(float32x2_t a) { return Neon_Model_Bits<uint32x2_t>(a); }
inline float32x2_t vreinterpret_f32_u32(uint32x2_t a) { return Neon_Model_Bits<float32x2_t>(a); }
typedef NeonModel<int32_t, 4> int32x4_t;
inline uint32x4_t vsubq_u32(uint32x4_t a, uint32x4_t b) { NEON_MODEL_EACH(uint32x4_t, 4, a.v[i] - b.v[i]); }
inline int32x4_t vreinterpretq_s32_u32(uint32x4_t a) { return Neon_Model_Bits<int32x4_t>(a); }
inline uint32x4_t vreinterpretq_u32_s32(int32x4_t a) { return Neon_Model_Bits<uint32x4_t>(a); }
inline int32x4_t vmaxq_s32(int32x4_t a, int32x4_t b) { NEON_MODEL_EACH(int32x4_t, 4, a.v[i] > b.v[i] ? a.v[i] : b.v[i]); }
inline int32x4_t vshrq_n_s32(int32x4_t a, int n) { NEON_MODEL_EACH(int32x4_t, 4, a.v[i] >> n); }

inline uint32x4_t vandq_u32(uint32x4_t a, uint32x4_t b) { NEON_MODEL_EACH(uint32x4_t, 4, a.v[i] & b.v[i]); }
inline uint32x4_t vorrq_u32(uint32x4_t a, uint32x4_t b) { NEON_MODEL_EACH(uint32x4_t, 4, a.v[i] | b.v[i]); }
inline uint32x4_t veorq_u32(uint32x4_t a, uint32x4_t b) { NEON_MODEL_EACH(uint32x4_t, 4, a.v[i] ^ b.v[i]); }
inline uint32x2_t vand_u32(uint32x2_t a, uint32x2_t b) { NEON_MODEL_EACH(uint32x2_t, 2, a.v[i] & b.v[i]); }
inline uint32x2_t vorr_u32(uint32x2_t a, uint32x2_t b) { NEON_MODEL_EACH(uint32x2_t, 2, a.v[i] | b.v[i]); }
#define vshrq_n_u32(a, n) Neon_Model_Shift((a), (n))
inline uint32x4_t Neon_Model_Shift(uint32x4_t a, int n) { NEON_MODEL_EACH(uint32x4_t, 4, a.v[i] >> n); }
inline float32x4_t vcvtq_f32_u32(uint32x4_t a) { NEON_MODEL_EACH(float32x4_t, 4, (float)a.v[i]); }
inline float32x4_t vabsq_f32(float32x4_t a) { return vreinterpretq_f32_u32(vandq_u32(vreinterpretq_u32_f32(a), vdupq_n_u32(0x7fffffffU))); }
inline float32x4_t vnegq_f32(float32x4_t a) { return vreinterpretq_f32_u32(veorq_u32(vreinterpretq_u32_f32(a), vdupq_n_u32(0x80000000U))); }
inline uint32x4_t vcgtq_f32(float32x4_t a, float32x4_t b) { NEON_MODEL_EACH(uint32x4_t, 4, a.v[i] > b.v[i] ? 0xffffffffU : 0U); }
inline uint32x4_t vcgeq_f32(float32x4_t a, float32x4_t b) { NEON_MODEL_EACH(uint32x4_t, 4, a.v[i] >= b.v[i] ? 0xffffffffU : 0U); }
inline float32x4_t vbslq_f32(uint32x4_t mask, float32x4_t a, float32x4_t b)
{
	const uint32x4_t x = vreinterpretq_u32_f32(a), y = vreinterpretq_u32_f32(b);
	uint32x4_t r;
	for (int i = 0; i < 4; ++i) r.v[i] = (x.v[i] & mask.v[i]) | (y.v[i] & ~mask.v[i]);
	return vreinterpretq_f32_u32(r);
}
inline uint32x2_t vpmax_u32(uint32x2_t a, uint32x2_t b)
{
	const uint32x2_t r = { { a.v[0] > a.v[1] ? a.v[0] : a.v[1], b.v[0] > b.v[1] ? b.v[0] : b.v[1] } };
	return r;
}
inline uint32x2_t vpadd_u32(uint32x2_t a, uint32x2_t b)
{
	const uint32x2_t r = { { a.v[0] + a.v[1], b.v[0] + b.v[1] } };
	return r;
}
inline uint32x2_t vcreate_u32(uint64_t a)
{
	const uint32x2_t r = { { (uint32_t)a, (uint32_t)(a >> 32) } };
	return r;
}
#define vget_lane_u32(a, lane) ((a).v[lane])

inline float32x4x3_t vld3q_f32(const float *p)
{
	float32x4x3_t r;
	for (int lane = 0; lane < 4; ++lane) for (int k = 0; k < 3; ++k) r.val[k].v[lane] = p[3 * lane + k];
	return r;
}
inline void vst3q_f32(float *p, float32x4x3_t a)
{
	for (int lane = 0; lane < 4; ++lane) for (int k = 0; k < 3; ++k) p[3 * lane + k] = a.val[k].v[lane];
}
inline void vst4q_f32(float *p, float32x4x4_t a)
{
	for (int lane = 0; lane < 4; ++lane) for (int k = 0; k < 4; ++k) p[4 * lane + k] = a.val[k].v[lane];
}
inline float32x4x3_t vld3q_lane_f32(const float *p, float32x4x3_t a, int lane)
{
	for (int k = 0; k < 3; ++k) a.val[k].v[lane] = p[k];
	return a;
}
inline void vst3q_lane_f32(float *p, float32x4x3_t a, int lane)
{
	for (int k = 0; k < 3; ++k) p[k] = a.val[k].v[lane];
}
