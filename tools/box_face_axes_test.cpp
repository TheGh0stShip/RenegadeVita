// An oriented and an aligned box: the short test beside the general test of two oriented boxes.
#include <math.h>
#include <float.h>
#include <stdio.h>
#include <random>
#include "colmath.h"
#include "aabox.h"
#include "obbox.h"
#include "matrix3.h"

extern bool g_renegade_box_face_axes_first;

static std::mt19937 Random(20261224);
static float Between(float low, float high) { return low + (high - low) * (float)(Random() / 4294967296.0); }

static float Odd_Value(void)
{
	static const float values[] = {0.0f, -0.0f, 1.0e-42f, FLT_MIN, 1.0f, -1.0f, 1.0e19f, FLT_MAX, -FLT_MAX,
		INFINITY, -INFINITY, NAN};
	return values[Random() % 12];
}

int main(void)
{
	unsigned long pairs = 0, hits = 0, gaps = 0, touching = 0;
	for (unsigned step = 0; step < 6000000; step++) {
		const int kind = step % 6;
		Matrix3 basis(1);
		if (kind != 1) {
			// Zones and doors are turned about the vertical axis, the rest in all directions.
			basis.Rotate_Z(Between(-3.2f, 3.2f));
			if (kind != 0) { basis.Rotate_X(Between(-3.2f, 3.2f)); basis.Rotate_Y(Between(-3.2f, 3.2f)); }
		}
		const float place = kind == 2 ? 900.0f : 0.0f;
		Vector3 extent(Between(0.05f, 8.0f), Between(0.05f, 8.0f), Between(0.05f, 4.0f));
		Vector3 center(place + Between(-10, 10), place + Between(-10, 10), Between(-5, 5));
		Vector3 other_extent(Between(0.05f, 3.0f), Between(0.05f, 3.0f), Between(0.05f, 2.0f));
		Vector3 other_center(center.X + Between(-14, 14), center.Y + Between(-14, 14), center.Z + Between(-8, 8));
		if (kind == 3) other_extent[Random() % 3] = 0.0f;
		if (kind == 4) {
			// Faces that touch: the last bit of the sums decides.
			const int axis = Random() % 3;
			float reach = 0.0f;
			for (int i = 0; i < 3; i++) reach += fabsf(extent[i] * basis[axis][i]);
			other_center[axis] = center[axis] + (Random() % 2 ? 1.0f : -1.0f) * (reach + other_extent[axis]);
			const int off = (int)(Random() % 5) - 2;
			for (int i = 0; i < abs(off); i++) other_center[axis] = nextafterf(other_center[axis], off < 0 ? -1.0e9f : 1.0e9f);
			touching++;
		}
		if (kind == 5) for (int count = 1 + Random() % 2; count > 0; count--) {
			const float odd = Odd_Value();
			switch (Random() % 5) {
			case 0: extent[Random() % 3] = odd; break;
			case 1: center[Random() % 3] = odd; break;
			case 2: other_extent[Random() % 3] = odd; break;
			case 3: other_center[Random() % 3] = odd; break;
			default: basis[Random() % 3][Random() % 3] = odd; break;
			}
		}
		const OBBoxClass oriented(center, extent, basis);
		const AABoxClass aligned(other_center, other_extent);
		const OBBoxClass turned(other_center, other_extent);
		const bool expected = CollisionMath::Intersection_Test(oriented, turned);
		const bool expected_swapped = CollisionMath::Intersection_Test(turned, oriented);
		for (int option = 0; option < 2; option++) {
			g_renegade_box_face_axes_first = option != 0;
			if (CollisionMath::Intersection_Test(oriented, aligned) != expected ||
				CollisionMath::Intersection_Test(aligned, oriented) != expected_swapped) {
				printf("FAIL step %u kind %d option %d expected %d %d\n", step, kind, option, expected, expected_swapped);
				return 1;
			}
		}
		pairs++; if (expected) hits++; else gaps++;
	}
	printf("PASS pairs=%lu hits=%lu gaps=%lu touching=%lu\n", pairs, hits, gaps, touching);
	return hits > 300000 && gaps > 300000 ? 0 : 1;
}
