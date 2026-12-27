#include "renegade_vita_kernel_start.h"

#include "renegade_vita_kernels.h"

#if RENEGADE_VITA_KERNELS

#include "a30_vita_runtime.h"
#include "aabox.h"
#include "colmath.h"
#include "lineseg.h"
#include "matrix3.h"
#include "matrix3d.h"
#include "vector3.h"
#include "vp.h"

#include <psp2/kernel/processmgr.h>
#include <stdio.h>
#include <string.h>

namespace {

const char *const kFlagPath = "ux0:data/renegade/user/config/kernels-v1.flag";

int Hex_Digit(char value)
{
	if (value >= '0' && value <= '9') return value - '0';
	return value >= 'a' && value <= 'f' ? value - 'a' + 10 : -1;
}

// "RVKN1 <two hexadecimal digits>\n"; anything else keeps the default.
unsigned Requested_Kernels()
{
	FILE *file = fopen(kFlagPath, "rb");
	if (file == NULL) return RENEGADE_KERNEL_DEFAULT;
	char value[10] = {};
	const size_t size = fread(value, 1U, sizeof(value), file);
	const bool read_ok = ferror(file) == 0;
	fclose(file);
	if (!read_ok || size != 9U || memcmp(value, "RVKN1 ", 6U) != 0 || value[8] != '\n' ||
		Hex_Digit(value[6]) < 0 || Hex_Digit(value[7]) < 0) return RENEGADE_KERNEL_DEFAULT;
	return static_cast<unsigned>(Hex_Digit(value[6]) * 16 + Hex_Digit(value[7])) & RENEGADE_KERNEL_ALL;
}

uint32_t g_state;

float Next(float range)
{
	g_state ^= g_state << 13;
	g_state ^= g_state >> 17;
	g_state ^= g_state << 5;
	return range * static_cast<float>(static_cast<int>(g_state & 0xffffU) - 0x8000) / 32768.0f;
}

struct Result {
	unsigned differences;
	uint64_t us[2];
};

void Add_Differences(Result &result, const void *left, const void *right, size_t bytes)
{
	const uint32_t *a = static_cast<const uint32_t *>(left), *b = static_cast<const uint32_t *>(right);
	for (size_t index = 0U; index < bytes / 4U; ++index) result.differences += a[index] != b[index] ? 1U : 0U;
}

enum { MATRICES = 32, REPEATS = 16, VERTICES = 131, SEGMENTS = 512 };
Matrix3D g_matrices[2][MATRICES];
Matrix3 g_rotations[2][MATRICES];
Vector3 g_vectors[2][VERTICES], g_skin[2][2][VERTICES];
AABoxClass g_boxes[SEGMENTS];
LineSegClass g_segments[SEGMENTS];
uint32_t g_overlap[2][SEGMENTS];

Result Check_Matrices()
{
	Result result = {};
	for (int index = 0; index < MATRICES; ++index) for (int row = 0; row < 3; ++row) {
		for (int column = 0; column < 4; ++column)
			g_matrices[0][index][row][column] = Next(column == 3 ? 400.0f : 1.0f);
	}
	g_matrices[0][1].Make_Identity();
	g_matrices[0][2][0][0] = -0.0f;
	static Matrix3D products[2][MATRICES];
	for (unsigned kernel = 0U; kernel < 2U; ++kernel) {
		g_renegade_vita_kernels = kernel != 0U ? RENEGADE_KERNEL_MATRIX : 0U;
		const uint64_t start = sceKernelGetProcessTimeWide();
		for (int repeat = 0; repeat < REPEATS; ++repeat) for (int index = 0; index < MATRICES; ++index)
			Matrix3D::Multiply(g_matrices[0][index], g_matrices[0][(index * 7 + repeat) % MATRICES],
				&products[kernel][index]);
		result.us[kernel] = sceKernelGetProcessTimeWide() - start;
		for (int index = 0; index < MATRICES; ++index) {
			const Matrix3 rotation(g_matrices[0][(index + 3) % MATRICES]);
			Matrix3::Multiply(g_matrices[0][index], rotation, &g_rotations[kernel][index]);
			Matrix3::Multiply(g_rotations[kernel][index], rotation, &g_rotations[kernel][index]);
		}
	}
	Add_Differences(result, products[0], products[1], sizeof(products[0]));
	Add_Differences(result, g_rotations[0], g_rotations[1], sizeof(g_rotations[0]));
	return result;
}

Result Check_Skin()
{
	Result result = {};
	for (int index = 0; index < VERTICES; ++index) {
		g_vectors[0][index].Set(Next(2.0f), Next(2.0f), Next(2.0f));
		g_vectors[1][index].Set(Next(1.0f), Next(1.0f), Next(1.0f));
	}
	g_vectors[1][5].Set(0.0f, -0.0f, 0.0f);
	// Runs of 1 to 25 vertices, as bones have them.
	for (int repeat = 0; repeat < REPEATS; ++repeat) {
		for (unsigned kernel = 0U; kernel < 2U; ++kernel) {
			const uint64_t start = sceKernelGetProcessTimeWide();
			for (int first = 0, bone = 0, count = 0; first < VERTICES; first += count, ++bone) {
				count = 1 + (bone * 11 + repeat) % 25;
				if (first + count > VERTICES) count = VERTICES - first;
				const Matrix3D &matrix = g_matrices[0][bone % MATRICES];
				if (kernel != 0U) {
					Renegade_Kernel_Skin_Run(&g_skin[1][0][first].X, &g_skin[1][1][first].X,
						&g_vectors[0][first].X, &g_vectors[1][first].X, &matrix[0][0],
						static_cast<unsigned>(count));
				} else {
					Matrix3D copy = matrix;
					VectorProcessorClass::Transform(&g_skin[0][0][first], &g_vectors[0][first], copy, count);
					copy.Set_Translation(Vector3(0.0f, 0.0f, 0.0f));
					VectorProcessorClass::Transform(&g_skin[0][1][first], &g_vectors[1][first], copy, count);
				}
			}
			result.us[kernel] += sceKernelGetProcessTimeWide() - start;
		}
		Add_Differences(result, g_skin[0], g_skin[1], sizeof(g_skin[0]));
	}
	return result;
}

Result Check_Segments()
{
	Result result = {};
	for (int index = 0; index < SEGMENTS; ++index) {
		g_boxes[index].Center.Set(Next(20.0f), Next(20.0f), Next(20.0f));
		g_boxes[index].Extent.Set(8.0f + Next(8.0f), 8.0f + Next(8.0f), 8.0f + Next(8.0f));
		g_segments[index].Set(Vector3(Next(30.0f), Next(30.0f), Next(30.0f)),
			Vector3(Next(30.0f), Next(30.0f), Next(30.0f)));
	}
	for (unsigned kernel = 0U; kernel < 2U; ++kernel) {
		g_renegade_vita_kernels = kernel != 0U ? RENEGADE_KERNEL_SEGMENT_BOX : 0U;
		const uint64_t start = sceKernelGetProcessTimeWide();
		for (int index = 0; index < SEGMENTS; ++index)
			g_overlap[kernel][index] = static_cast<uint32_t>(
				CollisionMath::Overlap_Test(g_boxes[index], g_segments[index]));
		result.us[kernel] = sceKernelGetProcessTimeWide() - start;
	}
	Add_Differences(result, g_overlap[0], g_overlap[1], sizeof(g_overlap[0]));
	return result;
}

} // namespace

void Renegade_Kernels_Start()
{
	const unsigned requested = Requested_Kernels();
	uint32_t fpscr = 0U;
	__asm__ volatile("vmrs %0, fpscr" : "=r"(fpscr));
	// Flush to zero, default NaN, round to nearest: the mode of the vector unit.
	const bool same_mode = (fpscr & 0x03c00000U) == 0x03000000U;
	g_state = 0x6b8b4567U;
	const Result matrix = Check_Matrices();
	const Result skin = Check_Skin();
	const Result segment = Check_Segments();
	unsigned usable = same_mode ? requested : 0U;
	if (matrix.differences != 0U) usable &= ~static_cast<unsigned>(RENEGADE_KERNEL_MATRIX);
	if (skin.differences != 0U) usable &= ~static_cast<unsigned>(RENEGADE_KERNEL_SKIN);
	if (segment.differences != 0U) usable &= ~static_cast<unsigned>(RENEGADE_KERNEL_SEGMENT_BOX);
	g_renegade_vita_kernels = usable;
	A30_Vita_Log("A4 kernels: version=1 mask=%02x requested=%02x default=%02x fpscr=%08X differences matrix=%u skin=%u segment_box=%u flag=kernels-v1.flag\n",
		usable, requested, static_cast<unsigned>(RENEGADE_KERNEL_DEFAULT),
		static_cast<unsigned>(fpscr), matrix.differences, skin.differences, segment.differences);
	A30_Vita_Log("A4 kernels: scalar_us/kernel_us matrix=%llu/%llu per=%u skin=%llu/%llu per=%u segment_box=%llu/%llu per=%u\n",
		static_cast<unsigned long long>(matrix.us[0]), static_cast<unsigned long long>(matrix.us[1]),
		static_cast<unsigned>(MATRICES * REPEATS),
		static_cast<unsigned long long>(skin.us[0]), static_cast<unsigned long long>(skin.us[1]),
		static_cast<unsigned>(VERTICES * REPEATS),
		static_cast<unsigned long long>(segment.us[0]), static_cast<unsigned long long>(segment.us[1]),
		static_cast<unsigned>(SEGMENTS));
}

#else

void Renegade_Kernels_Start() {}

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
