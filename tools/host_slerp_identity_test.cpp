// Bone interpolation: the short path must give the bits of the original one.
#include <math.h>
#include <stdint.h>
#include <string.h>

/* acosf of the console's C library (fdlibm). It takes the place of the one in
   the library of the machine that runs this test. */
static unsigned Library_Calls;
extern "C" float acosf(float x) noexcept
{
	const float pio2_hi = 1.5707962513e+00f, pio2_lo = 7.5497894159e-08f, pi = 3.1415925026e+00f;
	++Library_Calls;
	int32_t hx;
	memcpy(&hx, &x, 4);
	const int32_t ix = hx & 0x7fffffff;
	if (ix == 0x3f800000) return hx > 0 ? 0.0f : pi + 2.0f * pio2_lo;
	if (ix > 0x3f800000) return (x - x) / (x - x);
	const float z = ix < 0x3f000000 ? x * x : hx < 0 ? (1.0f + x) * 0.5f : (1.0f - x) * 0.5f;
	if (ix <= 0x23000000) return pio2_hi + pio2_lo;
	const float p = z * (1.6666667163e-01f + z * (-3.2556581497e-01f + z * (2.0121252537e-01f +
		z * (-4.0055535734e-02f + z * (7.9153501429e-04f + z * 3.4793309169e-05f)))));
	const float q = 1.0f + z * (-2.4033949375e+00f + z * (2.0209457874e+00f +
		z * (-6.8828397989e-01f + z * 7.7038154006e-02f)));
	const float r = p / q;
	if (ix < 0x3f000000) return pio2_hi - (x - (pio2_lo - x * r));
	const float s = sqrtf(z);
	if (hx < 0) return pi - 2.0f * (s + (r * s - pio2_lo));
	float df = s;
	int32_t idf;
	memcpy(&idf, &df, 4);
	idf &= int32_t(0xfffff000);
	memcpy(&df, &idf, 4);
	const float c = (z - df * df) / (s + df);
	return 2.0f * (df + (r * s + c));
}

#include "quat.cpp"
#include <random>

float _FastAcosTable[ARC_TABLE_SIZE];
float _FastSinTable[SIN_TABLE_SIZE];

static uint32_t Bits(float value) { uint32_t bits; memcpy(&bits, &value, 4); return bits; }

static bool Same(const Quaternion &p, const Quaternion &q, float alpha)
{
	Quaternion before(0, 0, 0, 0), after(0, 0, 0, 0);
	g_renegade_frame_savings = 0;
	Fast_Slerp(before, p, q, alpha);
	g_renegade_frame_savings = RENEGADE_SAVE_SLERP;
	Fast_Slerp(after, p, q, alpha);
	if (!memcmp(&before, &after, sizeof(before))) return true;
	printf("different: p=%a,%a,%a,%a q=%a,%a,%a,%a alpha=%a\n", p.X, p.Y, p.Z, p.W, q.X, q.Y, q.Z, q.W, alpha);
	return false;
}

static int Check()
{
	// As WWMath::Init fills them.
	for (int a = 0; a < ARC_TABLE_SIZE; ++a) _FastAcosTable[a] = float(acos(float(a - ARC_TABLE_SIZE / 2) / float(ARC_TABLE_SIZE / 2)));
	for (int a = 0; a < SIN_TABLE_SIZE; ++a) _FastSinTable[a] = float(sin(float(a) * 2.0f * WWMATH_PI / float(SIN_TABLE_SIZE)));

	// Every angle the cosine can stand for, against the function it replaces.
	unsigned checked = 0;
	for (uint32_t bits = 1; bits < 0x3f800000U; bits += bits < 0x3f000000U ? 997U : 1U) {
		float value;
		memcpy(&value, &bits, 4);
		if (Bits(Slerp_Arc_Cosine(value)) != Bits(WWMath::Fast_Acos(value))) {
			printf("arc cosine of %a: %a, not %a\n", value, Slerp_Arc_Cosine(value), WWMath::Fast_Acos(value));
			return 1;
		}
		++checked;
	}

	if (Library_Calls < 419000U) return 1;	// all of 0.975 to 1

	// Neighbouring keys, far keys, equal and opposite ones, and every kind of ratio.
	std::mt19937 random(20020226);
	std::uniform_real_distribution<float> any(-1.0f, 1.0f), part(0.0f, 1.0f);
	const float edge[] = {0.0f, -0.0f, 1.0f, 0.5f, 1.0e-30f, -1.0e-6f, 1.000001f, -0.25f, 1.5f, NAN, INFINITY};
	for (unsigned i = 0; i < 4000000U; ++i) {
		Quaternion p(any(random), any(random), any(random), any(random));
		p.Normalize();
		const float step = i % 4U == 0U ? 2.0f : i % 4U == 1U ? 0.2f : i % 4U == 2U ? 0.01f : 0.0003f;
		Quaternion q(p.X + step * any(random), p.Y + step * any(random), p.Z + step * any(random), p.W + step * any(random));
		if (i % 5U) q.Normalize();
		if (i % 7U == 0U) q = Quaternion(-q.X, -q.Y, -q.Z, -q.W);
		if (i % 1001U == 0U) q = p;
		if (!Same(p, q, i % 50U == 0U ? edge[i / 50U % 11U] : part(random))) return 1;
	}
	const Quaternion zero(0, 0, 0, 0), one(0, 0, 0, 1), half(1, 0, 0, 0);
	for (float alpha : edge) {
		if (!Same(zero, one, alpha) || !Same(one, half, alpha) || !Same(half, half, alpha)) return 1;
	}
	printf("slerp identical: arc cosines=%u interpolations=4000000\n", checked);
	return 0;
}

int main()
{
	if (Check()) return 1;
#if defined(__SSE__)
	__builtin_ia32_ldmxcsr(__builtin_ia32_stmxcsr() | 0x8040U);	// denormals as zero, like the console
	if (Check()) return 1;
#endif
	return 0;
}
