// Runs every arithmetic kernel of port/platform/vita/renegade_vita_kernels.cpp
// next to the scalar code it replaces and compares the results bit for bit.
//
// On the host the kernels are compiled against a lane-exact model of the
// vector unit, with denormals flushed as on the console. Built for the console
// (RENEGADE_KERNEL_TEST_VITA) the same file checks the real instructions.
//
// usage: test ROUNDS [DATA]   DATA: retail skins, normals and hierarchies

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#include "matrix3d.h"
#include "matrix3.h"
#include "vector3.h"
#include "vp.h"
#include "quat.h"
#include "colmath.h"
#include "aabox.h"
#include "lineseg.h"
#include "renegade_vita_kernels.h"
#include "normal_transform.h"

#if defined(RENEGADE_KERNEL_TEST_VITA)
#include <psp2/kernel/processmgr.h>
int sceUserMainThreadStackSize = 4 * 1024 * 1024;
#define OUTPUT_PATH "ux0:data/renegade-kernel-test.txt"
#else
#include <xmmintrin.h>
#include <pmmintrin.h>
#endif

#include "kernel_light_original.inc"

static FILE *g_output = stdout;
static uint64_t g_state = 0x9e3779b97f4a7c15ULL;
static uint64_t g_failures = 0U;

static uint32_t Random()
{
	g_state ^= g_state << 13;
	g_state ^= g_state >> 7;
	g_state ^= g_state << 17;
	return (uint32_t)(g_state >> 16);
}
static float From_Bits(uint32_t bits) { float value; memcpy(&value, &bits, 4); return value; }
static uint32_t Bits(float value)
{
#if !defined(RENEGADE_KERNEL_TEST_VITA)
	if (value != value) return 0x7fc00000U; // the console has one NaN pattern
#endif
	uint32_t bits;
	memcpy(&bits, &value, 4);
#if !defined(RENEGADE_KERNEL_TEST_VITA)
	// The host compiler clamps with minss, which flushes a denormal constant;
	// the console passes it on in both versions and is compared strictly.
	if ((bits & 0x7f800000U) == 0U) bits &= 0x80000000U;
#endif
	return bits;
}
static float Between(float low, float high)
{
	return low + (high - low) * ((float)(Random() & 0xffffffU) / 16777216.0f);
}

// kind 0: ordinary, 1: any bit pattern, 2: mostly ordinary with special values
static float Value(int kind, float range)
{
	static const uint32_t special[] = { 0U, 0x80000000U, 1U, 0x80000001U, 0x007fffffU,
		0x00800000U, 0x80800000U, 0x7f7fffffU, 0xff7fffffU, 0x7f800000U, 0xff800000U,
		0x7fc00000U, 0x3f800000U, 0xbf800000U, 0x5f000000U, 0x1f800000U, 0x9f800000U };
	if (kind == 1) return From_Bits(Random());
	if (kind == 2 && Random() % 5U == 0U)
		return From_Bits(special[Random() % (sizeof(special) / sizeof(special[0]))]);
	if (Random() % 16U == 0U) return (Random() & 1U) != 0U ? 0.0f : 1.0f;
	return Between(-range, range);
}
// A signalling NaN cannot result from arithmetic; keep quiet ones only.
static void Quiet(float *values, int count)
{
	for (int index = 0; index < count; ++index)
		if (values[index] != values[index]) values[index] = From_Bits(0x7fc00000U);
}

static bool Same(const char *name, const float *expected, const float *actual, int count,
	uint64_t test)
{
	for (int index = 0; index < count; ++index) if (Bits(expected[index]) != Bits(actual[index])) {
		if (++g_failures <= 20U) fprintf(g_output, "DIFFERENT %s test=%llu value=%d scalar=%08X kernel=%08X\n",
			name, (unsigned long long)test, index, (unsigned)Bits(expected[index]), (unsigned)Bits(actual[index]));
		return false;
	}
	return true;
}

static void Test_Skin_Colors()
{
	const unsigned saved_mask = g_renegade_vita_kernels;
	unsigned cases = 0U;
	MaterialLightDirections directions = {};
	directions.has_world_normals = true;
	const float opacity[] = {-1.0f, -0.0f, 0.0f, 0.375f, 1.0f, 2.0f,
		From_Bits(0x7fc00000U), From_Bits(0x7f800000U)};
	for (int count = 0; count <= 260; ++count) {
		std::vector<unsigned> source(count);
		for (int i = 0; i < count; ++i) source[i] = (unsigned(i) << 24U) | 0x00975432U;
		for (float alpha : opacity) for (unsigned varying = 0U; varying < 2U; ++varying) {
			RenderInfoClass info = {};
			info.prepared.alpha = alpha;
			info.prepared.diffuse_colors = varying ? source.data() : NULL;
			std::vector<float> expected(4U * count + 8U, 12345.0f);
			std::vector<float> actual = expected;
			for (int i = 0; i < count; ++i) {
				float *out = &expected[4U + 4U * i];
				out[0] = out[1] = out[2] = 1.0f;
				out[3] = varying ? Decode_DX8_ARGB_Alpha(source[i]) : Clamp01(alpha);
			}
			g_renegade_vita_kernels = RENEGADE_KERNEL_LIGHT | RENEGADE_KERNEL_SKIN_COLOR;
			g_skin_constant_vertices = g_skin_argb_vertices = g_material_skin_rgb_skips = 0U;
			bool opaque_white = true;
			const bool filled = Kernel_Pass_Colors(true, NULL, NULL, NULL, NULL,
				info, directions, true, count, actual.data() + 4U, &opaque_white);
			if (opaque_white != (filled && !varying && alpha == 1.0f)) ++g_failures;
			if (filled != (count >= 4) ||
				g_material_skin_rgb_skips != (filled ? unsigned(count) : 0U) ||
				g_skin_constant_vertices != (filled && !varying ? unsigned(count) : 0U) ||
				g_skin_argb_vertices != (filled && varying ? unsigned(count) : 0U)) ++g_failures;
			if (!filled) {
				// The caller keeps short passes scalar. Exercise the kernel
				// tail directly too, with exactly count readable colours.
				Renegade_Kernel_Skin_Colors(info.prepared.diffuse_colors, alpha,
					unsigned(count), actual.data() + 4U);
			}
			Same("skin colour", expected.data(), actual.data(), int(actual.size()), cases++);
		}
	}
	RenderInfoClass info = {};
	const unsigned argb[4] = {};
	info.prepared.diffuse_colors = argb;
	for (unsigned mask : {0U, unsigned(RENEGADE_KERNEL_LIGHT), unsigned(RENEGADE_KERNEL_SKIN_COLOR),
		unsigned(RENEGADE_KERNEL_ALL)}) {
		g_renegade_vita_kernels = mask;
		float out[16] = {};
		if (Kernel_Pass_Colors(mask != RENEGADE_KERNEL_ALL, NULL, NULL, NULL, NULL,
			info, directions, true, 4, out)) ++g_failures;
		++cases;
	}
	g_renegade_vita_kernels = saved_mask;
	fprintf(g_output, "skin colour cases=%u\n", cases);
}

static void Test_Matrices(uint64_t rounds)
{
	uint64_t compared = 0U;
	for (uint64_t round = 0U; round < rounds; ++round) {
		const int kind = (int)(round % 3U);
		Matrix3D a, b;
		for (int row = 0; row < 3; ++row) for (int column = 0; column < 4; ++column) {
			a[row][column] = Value(kind, column == 3 ? 500.0f : 1.5f);
			b[row][column] = Value(kind, column == 3 ? 500.0f : 1.5f);
		}
		Quiet(&a[0][0], 12);
		Quiet(&b[0][0], 12);
		for (int alias = 0; alias < 4; ++alias) {
			Matrix3D result[2];
			for (int kernel = 0; kernel < 2; ++kernel) {
				g_renegade_vita_kernels = kernel != 0 ? RENEGADE_KERNEL_ALL : 0U;
				Matrix3D x = a, y = b, z;
				memset(&z[0][0], 0x55, sizeof(z));
				if (alias == 0) { Matrix3D::Multiply(x, y, &z); result[kernel] = z; }
				if (alias == 1) { Matrix3D::Multiply(x, y, &x); result[kernel] = x; }
				if (alias == 2) { Matrix3D::Multiply(x, y, &y); result[kernel] = y; }
				if (alias == 3) result[kernel] = x * y;
			}
			Same("Matrix3D", &result[0][0][0], &result[1][0][0], 12, round * 4U + alias);
			compared += 12U;
		}
		Matrix3 a3(a), b3(b);
		for (int alias = 0; alias < 4; ++alias) {
			Matrix3 result[2];
			for (int kernel = 0; kernel < 2; ++kernel) {
				g_renegade_vita_kernels = kernel != 0 ? RENEGADE_KERNEL_ALL : 0U;
				Matrix3 x = a3, y = b3;
				struct { Matrix3 z; float after[4]; } guarded;
				memset(&guarded, 0x55, sizeof(guarded));
				if (alias == 0) { Matrix3::Multiply(x, y, &guarded.z); result[kernel] = guarded.z; }
				if (alias == 1) { Matrix3::Multiply(x, y, &x); result[kernel] = x; }
				if (alias == 2) { Matrix3::Multiply(a, y, &guarded.z); result[kernel] = guarded.z; }
				if (alias == 3) { Matrix3::Multiply(a, y, &y); result[kernel] = y; }
				for (int index = 0; index < 4; ++index) {
					uint32_t word;
					memcpy(&word, &guarded.after[index], 4);
					if (word != 0x55555555U) { ++g_failures; fprintf(g_output, "DIFFERENT Matrix3 writes past the end\n"); }
				}
			}
			Same("Matrix3", &result[0][0][0], &result[1][0][0], 9, round * 4U + alias);
			compared += 9U;
		}
	}
	fprintf(g_output, "matrix values=%llu differences=%llu\n", (unsigned long long)compared,
		(unsigned long long)g_failures);
}

// The loop of MeshModelClass::get_deformed_vertices for one bone.
static void Original_Skin_Run(Vector3 *vertices, Vector3 *normals, const Vector3 *source,
	const Vector3 *source_normals, const Matrix3D &matrix, int count)
{
	Matrix3D copy = matrix;
	VectorProcessorClass::Transform(vertices, source, copy, count);
	copy.Set_Translation(Vector3(0.0f, 0.0f, 0.0f));
	VectorProcessorClass::Transform(normals, source_normals, copy, count);
}

static uint64_t g_skin_values = 0U;
static void Compare_Skin_Run(const Vector3 *source, const Vector3 *source_normals,
	const Matrix3D &matrix, int count, uint64_t test)
{
	static std::vector<float> out[2][2];
	const size_t need = (size_t)count * 3U + 8U;
	for (int kernel = 0; kernel < 2; ++kernel) for (int stream = 0; stream < 2; ++stream) {
		if (out[kernel][stream].size() < need) out[kernel][stream].resize(need);
		for (size_t index = 0U; index < need; ++index) out[kernel][stream][index] = 12345.0f;
	}
	Original_Skin_Run((Vector3 *)&out[0][0][4], (Vector3 *)&out[0][1][4], source, source_normals, matrix, count);
	Renegade_Kernel_Skin_Run(&out[1][0][4], &out[1][1][4], &source->X, &source_normals->X,
		&matrix[0][0], (unsigned)count);
	Same("skin position", &out[0][0][0], &out[1][0][0], (int)need, test);
	Same("skin normal", &out[0][1][0], &out[1][1][0], (int)need, test);
	g_skin_values += (uint64_t)count * 6U;
}

static void Test_Skins(uint64_t rounds)
{
	Vector3 source[40], normals[40];
	for (uint64_t round = 0U; round < rounds; ++round) {
		const int kind = (int)(round % 3U), count = 1 + (int)(Random() % 39U);
		Matrix3D matrix;
		for (int row = 0; row < 3; ++row) for (int column = 0; column < 4; ++column)
			matrix[row][column] = Value(kind, column == 3 ? 500.0f : 1.5f);
		for (int index = 0; index < count; ++index) {
			source[index].Set(Value(kind, 3.0f), Value(kind, 3.0f), Value(kind, 3.0f));
			normals[index].Set(Value(kind, 1.0f), Value(kind, 1.0f), Value(kind, 1.0f));
		}
		Quiet(&matrix[0][0], 12);
		Quiet(&source[0].X, 3 * count);
		Quiet(&normals[0].X, 3 * count);
		Compare_Skin_Run(source, normals, matrix, count, round);
	}
	fprintf(g_output, "skin values=%llu differences=%llu\n", (unsigned long long)g_skin_values,
		(unsigned long long)g_failures);
}

static uint64_t g_light_values = 0U;
static uint64_t g_light_kinds[4] = {};
static void Random_Light(int kind, PreparedMaterialColor &prepared, MaterialLightDirections &directions,
	const Matrix3D &world)
{
	memset((void *)&prepared, 0, sizeof(prepared));
	float matrix[9];
	for (unsigned row = 0; row < 3U; ++row) for (unsigned column = 0; column < 3U; ++column)
		matrix[row * 3 + column] = world[row][column];
	directions.world_normals.Prepare(matrix);
	directions.has_world_normals = true;
	const auto color = [kind](float high) {
		Vector3 value(Value(kind, 1.0f), Value(kind, 1.0f), Value(kind, 1.0f));
		if (kind == 0) value.Set(Between(0.0f, high), Between(0.0f, high), Between(0.0f, high));
		Quiet(&value.X, 3);
		return value;
	};
	prepared.diffuse = color(1.0f);
	prepared.ambient = color(1.0f);
	prepared.emissive = color(0.3f);
	prepared.ambient_light = color(0.6f);
	prepared.base = Multiply_Color(prepared.ambient, prepared.ambient_light) + prepared.emissive;
	prepared.alpha = color(1.0f).X;
	prepared.lighting = Random() % 8U != 0U;
	prepared.directional_lights = (int)(Random() % 5U);
	prepared.light_count = (unsigned)prepared.directional_lights;
	for (int index = 0; index < 4; ++index) {
		Vector3 direction(Value(kind, 1.0f), Value(kind, 1.0f), Value(kind, 1.0f));
		Quiet(&direction.X, 3);
		directions.normalized[index] = Normalize_Or_Default(direction, Vector3(0.0f, 0.0f, 1.0f));
		prepared.light_diffuse[index] = color(1.0f);
	}
}

static void Compare_Light(const PreparedMaterialColor &prepared, const MaterialLightDirections &directions,
	const Vector3 *normals, int count, uint64_t test)
{
	static std::vector<float> out[2];
	const size_t need = (size_t)count * 4U + 8U;
	for (int kernel = 0; kernel < 2; ++kernel) {
		if (out[kernel].size() < need) out[kernel].resize(need);
		for (size_t index = 0U; index < need; ++index) out[kernel][index] = 12345.0f;
	}
	for (int index = 0; index < count; ++index) {
		const MaterialVertexColor color = Evaluate_Prepared_Material_Color(prepared,
			(unsigned)index, normals, directions);
		float *rgba = &out[0][4U + 4U * index];
		rgba[0] = Clamp01(color.final_color.X);
		rgba[1] = Clamp01(color.final_color.Y);
		rgba[2] = Clamp01(color.final_color.Z);
		rgba[3] = Clamp01(color.alpha);
	}
	RenegadeKernelLight light;
	Prepare_Kernel_Light(prepared, directions, light);
	Renegade_Kernel_Light(light, &normals->X, (unsigned)count, &out[1][4]);
	Same("light", &out[0][0], &out[1][0], (int)need, test);
	g_light_values += (uint64_t)count * 4U;
	++g_light_kinds[!prepared.lighting ? 0 : light.identity ? 1 : light.determinant == 0.0f ? 2 : 3];
}

static void Random_World(int kind, Matrix3D &world)
{
	if (kind == 0) {
		Quaternion q(Between(-1.0f, 1.0f), Between(-1.0f, 1.0f), Between(-1.0f, 1.0f), Between(-1.0f, 1.0f));
		q.Normalize();
		world = Build_Matrix3D(q);
	} else {
		for (int row = 0; row < 3; ++row) for (int column = 0; column < 4; ++column)
			world[row][column] = Value(kind, 1.5f);
		Quiet(&world[0][0], 12);
	}
	if (Random() % 4U == 0U) world.Make_Identity();
	if (Random() % 32U == 0U) for (int column = 0; column < 3; ++column) world[2][column] = world[1][column];
}

// Exercise the actual pass dispatcher as well as the filter. The untouched
// kernel supplies the reference, including alpha, exceptional normals and tails.
static void Test_Light_Pruning()
{
	const unsigned saved_mask = g_renegade_vita_kernels;
	g_renegade_vita_kernels = RENEGADE_KERNEL_LIGHT;
	const uint64_t saved_random = g_state;
	unsigned cases = 0;
	for (int count : {4, 31, 32, 33, 39}) for (unsigned lights = 1; lights <= 4; ++lights)
	for (unsigned mask = 0; mask < (1U << lights); ++mask) for (unsigned transform = 0; transform < 3; ++transform) {
		RenderInfoClass info = {};
		MaterialLightDirections directions = {};
		PreparedMaterialColor &material = info.prepared;
		Matrix3D world(true);
		if (transform == 1) { world[0][1] = 0.5f; world[1][1] = -1.5f; }
		if (transform == 2) world[2][2] = 0;
		Random_Light(0, material, directions, world);
		material.lighting = true;
		material.directional_lights = material.light_count = lights;
		material.diffuse.Set(1.0f, 1.0f, 1.0f);
		for (unsigned i = 0; i < 4; ++i) {
			if (!(mask & (1U << i))) material.light_diffuse[i].Set(0, 0, 0);
			else material.light_diffuse[i].Set(0.03125f * (i + 1), 0.0f, 0.0f);
		}
		Vector3 normals[40];
		unsigned argb[40];
		for (int i = 0; i < count; ++i) {
			normals[i].Set(Value(2, 1.0f), Value(2, 1.0f), Value(2, 1.0f));
			argb[i] = Random();
		}
		for (unsigned mode = 0; mode < 13; ++mode) {
			RenderInfoClass input = info;
			auto dirs = directions;
			auto &p = input.prepared;
			p.base.Set(0.125f, 0.25f, 0.5f);
			switch (mode) {
			case 1: p.base.Set(1.0f, 1.125f, 256.0f); break;
			case 2: p.base.X = From_Bits(0x80000000U); break;
			case 3: p.base.Z = From_Bits(0x357fffffU); break;
			case 4: p.diffuse.Y = From_Bits(0x3f7fffffU); break;
			case 5: p.light_diffuse[lights - 1].Y = -0.125f; break;
			case 6: p.light_diffuse[lights - 1].Z = From_Bits(0x7fc00000U); break;
			case 7: dirs.normalized[lights - 1].X = From_Bits(0x7f800000U); break;
			case 8: p.ambient_colors = argb; break;
			case 9: p.diffuse_colors = argb; break;
			case 10: p.emissive_colors = argb; break;
			case 11: p.lighting = false; break;
			case 12: p.base.Set(1.0f, 1.0f, 1.0f); p.light_diffuse[lights - 1].X = -1.0f; break;
			}
			RenegadeKernelLight reference = {};
			Prepare_Kernel_Light(p, dirs, reference);
			auto filtered = reference;
			Prune_Redundant_Lights(filtered, unsigned(count));
			const unsigned expected_mask = count < 32 || mode > 1 ? (1U << lights) - 1U : mode == 1 ? 0U : mask;
			unsigned kept = 0;
			for (unsigned i = 0; i < 4; ++i) {
				if (!(expected_mask & (1U << i))) continue;
				if (memcmp(filtered.direction[kept], reference.direction[i], sizeof(reference.direction[i])) ||
					memcmp(filtered.light_diffuse[kept], reference.light_diffuse[i], sizeof(reference.light_diffuse[i])))
					++g_failures;
				++kept;
			}
			if (filtered.lights != kept) ++g_failures;
			float expected[40 * 4] = {}, actual[40 * 4] = {};
			Renegade_Kernel_Light(reference, &normals->X, count, expected);
			if (!Kernel_Pass_Colors(true, NULL, NULL, NULL, normals, input, dirs, false, count, actual))
				++g_failures;
			Same("light filtering", expected, actual, 40 * 4, cases++);
		}
	}
	g_renegade_vita_kernels = saved_mask;
	g_state = saved_random;
	fprintf(g_output, "light filtering cases=%u\n", cases);
}

static void Test_Light(uint64_t rounds)
{
	Vector3 normals[40];
	unsigned colors[3][40];
	for (uint64_t round = 0U; round < rounds; ++round) {
		const int kind = (int)(round % 3U), count = 1 + (int)(Random() % 39U);
		Matrix3D world(true);
		Random_World(kind, world);
		PreparedMaterialColor prepared;
		MaterialLightDirections directions;
		Random_Light(kind, prepared, directions, world);
		for (int index = 0; index < count; ++index) {
			normals[index].Set(Value(kind, 1.0f), Value(kind, 1.0f), Value(kind, 1.0f));
			for (int source = 0; source < 3; ++source) colors[source][index] = Random() ^ (Random() << 16);
		}
		Quiet(&normals[0].X, 3 * count);
		if (Random() % 4U == 0U) prepared.diffuse_colors = colors[0];
		if (Random() % 4U == 0U) prepared.ambient_colors = colors[1];
		if (Random() % 4U == 0U) prepared.emissive_colors = colors[2];
		Compare_Light(prepared, directions, normals, count, round);
	}
	// Isolate the rounded-square-root boundary in each lane. The
	// half-intensity channel exposes a one-ulp error without clipping.
	{
		PreparedMaterialColor material;
		MaterialLightDirections lights;
		Random_Light(0, material, lights, Matrix3D(true));
		material.lighting = true;
		material.directional_lights = material.light_count = 1;
		material.base.Set(0.0f, 0.0f, 0.0f);
		material.diffuse.Set(0.5f, 0.5f, 0.5f);
		material.light_diffuse[0].Set(1.0f, 1.0f, 1.0f);
		lights.normalized[0].Set(1.0f, 0.0f, 0.0f);
		// Squared norm is four bit steps below one. Its rounded root
		// is two steps below, so the reciprocal is ONE step above.
		for (unsigned lane=0; lane<4; ++lane)
			normals[lane].Set(0x1.fffffcp-1f, 0.0f, 0.0f);
		Compare_Light(material, lights, normals, 4, rounds);
		for (unsigned pattern = 0; pattern < 256U; ++pattern) {
			for (unsigned lane = 0; lane < 4U; ++lane) {
				const unsigned kind = (pattern >> (lane * 2U)) & 3U;
				const float y[] = { 0.0f, 0x1.6a09e6p-12f, 0x1p-11f, 0.0f };
				normals[lane].Set(kind == 3U ? 0x1.fffffep-1f : 1.0f, y[kind], -0.0f);
			}
			Compare_Light(material, lights, normals, 4, rounds + 1U + pattern);
		}
	}
	// Every byte of a stored colour, in every channel.
	PreparedMaterialColor prepared;
	MaterialLightDirections directions;
	Random_Light(0, prepared, directions, Matrix3D(true));
	prepared.lighting = false;
	unsigned bytes[256];
	Vector3 unused[256];
	for (unsigned value = 0U; value < 256U; ++value) bytes[value] = value * 0x01010101U;
	prepared.diffuse_colors = bytes;
	Compare_Light(prepared, directions, unused, 256, rounds);
	fprintf(g_output, "light values=%llu differences=%llu passes unlit/identity/flat/general=%llu/%llu/%llu/%llu\n",
		(unsigned long long)g_light_values, (unsigned long long)g_failures,
		(unsigned long long)g_light_kinds[0], (unsigned long long)g_light_kinds[1],
		(unsigned long long)g_light_kinds[2], (unsigned long long)g_light_kinds[3]);
}

static void Test_Segment_Box(uint64_t rounds)
{
	uint64_t outcome[3] = {}, compared = 0U;
	for (uint64_t round = 0U; round < rounds; ++round) {
		const int kind = (int)(round % 4U);
		AABoxClass box;
		Vector3 p0, p1;
		if (kind == 3) {
			// Grazing cases on a coarse grid: many exact ties.
			const auto grid = [](int cells) { return (float)((int)(Random() % (2U * cells + 1U)) - cells) * 0.25f; };
			box.Center.Set(grid(4), grid(4), grid(4));
			box.Extent.Set(fabsf(grid(4)), fabsf(grid(4)), fabsf(grid(4)));
			p0.Set(grid(12), grid(12), grid(12));
			p1.Set(grid(12), grid(12), grid(12));
		} else {
			const float range = kind == 0 ? 20.0f : 300.0f;
			box.Center.Set(Value(kind, range), Value(kind, range), Value(kind, range));
			box.Extent.Set(Value(kind, range), Value(kind, range), Value(kind, range));
			if (kind == 0) box.Extent.Set(fabsf(box.Extent.X), fabsf(box.Extent.Y), fabsf(box.Extent.Z));
			p0.Set(Value(kind, range), Value(kind, range), Value(kind, range));
			p1.Set(Value(kind, range), Value(kind, range), Value(kind, range));
			Quiet(&box.Center.X, 6);
			Quiet(&p0.X, 3);
			Quiet(&p1.X, 3);
		}
		const LineSegClass line(p0, p1);
		g_renegade_vita_kernels = 0U;
		const int expected = CollisionMath::Overlap_Test(box, line);
		g_renegade_vita_kernels = RENEGADE_KERNEL_ALL;
		const int actual = CollisionMath::Overlap_Test(box, line);
		if (expected != actual && ++g_failures <= 20U) fprintf(g_output,
			"DIFFERENT segment box test=%llu kind=%d scalar=%d kernel=%d\n",
			(unsigned long long)round, kind, expected, actual);
		++outcome[expected == CollisionMath::OUTSIDE ? 0 : expected == CollisionMath::INSIDE ? 2 : 1];
		++compared;
	}
	fprintf(g_output, "segment box tests=%llu outside/overlap/inside=%llu/%llu/%llu differences=%llu\n",
		(unsigned long long)compared, (unsigned long long)outcome[0], (unsigned long long)outcome[1],
		(unsigned long long)outcome[2], (unsigned long long)g_failures);
}

static bool Test_Data(const char *path)
{
	FILE *file = fopen(path, "rb");
	if (file == NULL) return false;
	std::vector<Matrix3D> poses(1, Matrix3D(true));
	std::vector<Vector3> positions, normals;
	std::vector<uint16_t> bones;
	uint64_t skins = 0U, meshes = 0U, trees = 0U, runs = 0U;
	uint32_t header[2];
	g_skin_values = g_light_values = 0U;
	while (fread(header, 4U, 2U, file) == 2U && header[0] != 0U) {
		if (header[0] == 3U) {
			// A retail hierarchy, chained by both versions of the product.
			struct Pivot { uint32_t parent; float translation[3], rotation[4]; };
			std::vector<Pivot> pivots(header[1]);
			if (fread(pivots.data(), sizeof(Pivot), pivots.size(), file) != pivots.size()) break;
			std::vector<Matrix3D> chain[2];
			for (int kernel = 0; kernel < 2; ++kernel) {
				g_renegade_vita_kernels = kernel != 0 ? RENEGADE_KERNEL_ALL : 0U;
				chain[kernel].resize(pivots.size(), Matrix3D(true));
				for (size_t index = 0U; index < pivots.size(); ++index) {
					const Pivot &pivot = pivots[index];
					Matrix3D base = Build_Matrix3D(Quaternion(pivot.rotation[0], pivot.rotation[1],
						pivot.rotation[2], pivot.rotation[3]));
					base.Set_Translation(Vector3(pivot.translation[0], pivot.translation[1], pivot.translation[2]));
					Matrix3D root(true);
					root.Rotate_Z(0.7f);
					root.Set_Translation(Vector3(103.5f, -41.25f, 7.0f));
					Matrix3D::Multiply(pivot.parent < index ? chain[kernel][pivot.parent] : root,
						base, &chain[kernel][index]);
					chain[kernel][index] = chain[kernel][index] * base;
				}
			}
			for (size_t index = 0U; index < pivots.size(); ++index)
				Same("hierarchy", &chain[0][index][0][0], &chain[1][index][0][0], 12, trees);
			if (pivots.size() > 1U) poses = chain[0];
			++trees;
			continue;
		}
		const size_t count = header[1];
		positions.resize(count);
		normals.resize(count);
		if (fread(positions.data(), 12U, count, file) != count || fread(normals.data(), 12U, count, file) != count) break;
		if (header[0] == 1U) {
			bones.resize(count + (count & 1U));
			if (fread(bones.data(), 2U, bones.size(), file) != bones.size()) break;
			for (size_t first = 0U; first < count;) {
				size_t end = first + 1U;
				while (end < count && bones[end] == bones[first]) ++end;
				Compare_Skin_Run(&positions[first], &normals[first], poses[bones[first] % poses.size()],
					(int)(end - first), skins);
				first = end;
				++runs;
			}
			++skins;
		}
		Matrix3D world(true);
		Random_World(0, world);
		PreparedMaterialColor prepared;
		MaterialLightDirections directions;
		Random_Light(0, prepared, directions, world);
		prepared.lighting = true;
		if (count != 0U) Compare_Light(prepared, directions, normals.data(), (int)count, meshes);
		++meshes;
	}
	fclose(file);
	fprintf(g_output, "retail skins=%llu runs=%llu hierarchies=%llu lit meshes=%llu skin values=%llu light values=%llu differences=%llu\n",
		(unsigned long long)skins, (unsigned long long)runs, (unsigned long long)trees,
		(unsigned long long)meshes, (unsigned long long)g_skin_values,
		(unsigned long long)g_light_values, (unsigned long long)g_failures);
	return skins != 0U;
}

int main(int argc, char **argv)
{
	uint64_t rounds = argc > 1 ? strtoull(argv[1], NULL, 10) : 200000U;
	const char *data = argc > 2 ? argv[2] : NULL;
#if defined(RENEGADE_KERNEL_TEST_VITA)
	g_output = fopen(OUTPUT_PATH, "w");
	if (g_output == NULL) sceKernelExitProcess(1);
	rounds = 300000U;
	data = "app0:data.bin";
	uint32_t fpscr = 0U;
	__asm__ volatile("vmrs %0, fpscr" : "=r"(fpscr));
	fprintf(g_output, "fpscr at start %08X\n", (unsigned)fpscr);
	fpscr = 0x03000010U;
	__asm__ volatile("vmsr fpscr, %0" : : "r"(fpscr));
#else
	_MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
	_MM_SET_DENORMALS_ZERO_MODE(_MM_DENORMALS_ZERO_ON);
#endif
	Test_Matrices(rounds);
	Test_Skins(rounds);
	Test_Light(rounds);
	Test_Light_Pruning();
	Test_Skin_Colors();
	Test_Segment_Box(rounds * 4U);
	bool data_ok = true;
	if (data != NULL) data_ok = Test_Data(data);
	if (!data_ok) fprintf(g_output, "retail data missing: %s\n", data);
	fprintf(g_output, "%s failures=%llu\n", g_failures == 0U && data_ok ? "PASS" : "FAIL",
		(unsigned long long)g_failures);
#if defined(RENEGADE_KERNEL_TEST_VITA)
	fclose(g_output);
	sceKernelExitProcess(0);
#endif
	return g_failures == 0U && data_ok ? 0 : 1;
}
