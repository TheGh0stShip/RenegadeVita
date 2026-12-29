#pragma once

// Vita arithmetic kernels and optional draw optimizations.
//
// The game thread runs with FPSCR 0x03000010: denormals are flushed to zero,
// every NaN is the default NaN, and rounding is to nearest. Those are the
// fixed rules of Advanced SIMD, so an add, subtract, multiply, chained
// multiply-accumulate or compare gives the same bits there as in the scalar
// unit. Each kernel performs the operations of the scalar code it replaces,
// in the same order; nothing is estimated and nothing is reassociated.
//
// Every kernel has a bit in the mask of config/kernels-v1.flag ("RVKN1 <m>\n",
// two hexadecimal digits). A cleared bit runs the original code.

#include <stddef.h>
#include <stdint.h>

#if defined(__ARM_NEON) || defined(RENEGADE_VITA_KERNELS_HOST_MODEL)
#define RENEGADE_VITA_KERNELS 1
#else
#define RENEGADE_VITA_KERNELS 0
#endif

enum RenegadeVitaKernelBit {
	RENEGADE_KERNEL_MATRIX = 0x01,       // Matrix3D and Matrix3 products
	RENEGADE_KERNEL_SKIN = 0x02,         // skin positions and normals
	RENEGADE_KERNEL_LIGHT = 0x04,        // material colours of a mesh pass
	RENEGADE_KERNEL_SEGMENT_BOX = 0x08,  // line segment against an aligned box
	RENEGADE_KERNEL_SKIN_COLOR = 0x10,   // opt-in white textured skins, original alpha
	RENEGADE_KERNEL_WEATHER = 0x20,      // opt-in per-draw camera data for precipitation
	RENEGADE_KERNEL_SEQUENTIAL = 0x40,   // opt-in contiguous unlit triangle records
	RENEGADE_KERNEL_BATCH_COLOR = 0x80,  // opt-in colour reuse within the array batch only
	RENEGADE_KERNEL_ALL = 0xff,
	// The box test computes every axis, the scalar code leaves at the first one
	// that separates. Which of them wins depends on the scene, so it stays off
	// until a console run has decided.
	RENEGADE_KERNEL_DEFAULT = 0x07
};

#if RENEGADE_VITA_KERNELS

// Zero until the start-up check has passed, so static constructors and any
// code that runs earlier use the scalar originals.
extern unsigned g_renegade_vita_kernels;

#if defined(__vita__)
// Defined only in development builds. Count SIMD groups, including padded and
// overlapping tails. The profiler samples only between frame boundaries.
struct RenegadeNormalGroups { unsigned tested, near_unit; };
extern RenegadeNormalGroups g_renegade_normal_groups;
#endif

inline bool Renegade_Kernel_Enabled(unsigned bit)
{
	return __builtin_expect((g_renegade_vita_kernels & bit) != 0U, 1);
}

// out = a * b for 3x4 matrices stored by rows. out may be a or b.
void Renegade_Kernel_Matrix3D_Multiply(const float *a, const float *b, float *out);

// out = a * b for the 3x3 parts. Rows of a are a_stride floats apart (4 for
// Matrix3D, 3 for Matrix3); b and out are packed. out may be a or b.
void Renegade_Kernel_Matrix3_Multiply(const float *a, unsigned a_stride,
	const float *b, float *out);

// Positions by the full 3x4 matrix, normals by its 3x3 part plus the zero
// translation the original adds. Sources and destinations must not overlap.
void Renegade_Kernel_Skin_Run(float *positions, float *normals,
	const float *source_positions, const float *source_normals,
	const float *matrix, unsigned count);

struct RenegadeKernelLight {
	// Inverse transpose of the world rotation: rows times the determinant.
	float normal_rows[9];
	float determinant;
	bool identity;
	unsigned lights;            // 0 to 4; 0 leaves the normals unread
	float direction[4][3];
	float light_diffuse[4][3];
	float diffuse[3];
	float alpha;
	float ambient[3];
	float ambient_light[3];
	float emissive[3];
	float base[3];              // ambient * ambient_light + emissive
	bool lighting;
	// Per-vertex ARGB sources, NULL where the constant above applies.
	const unsigned *diffuse_colors;
	const unsigned *ambient_colors;
	const unsigned *emissive_colors;
};

// Compare every admitted squared length with the original sqrt and divide.
bool Renegade_Kernel_Check_Normal_Scale();

// Writes count RGBA colours, four floats each, clamped to 0..1.
void Renegade_Kernel_Light(const RenegadeKernelLight &light, const float *normals,
	unsigned count, float *colors);

// White modulation for a textured skin. A missing vertex source uses opacity.
void Renegade_Kernel_Skin_Colors(const unsigned *argb, float opacity,
	unsigned count, float *colors);

// 0 = segment outside the box, 1 = overlapping, 2 = both ends inside.
// box: centre and extent; line: P0, P1, DP, Dir (three floats each).
int Renegade_Kernel_Segment_Box(const float *box, const float *line);

#else

inline bool Renegade_Kernel_Enabled(unsigned) { return false; }

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
