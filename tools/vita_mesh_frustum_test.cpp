// Differential test against the original, separately compiled WWMath overload.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include "vector2.h"
#include "ww3d_vita_frustum.h"

static unsigned tested, rejected;

static bool Check(const FrustumClass &frustum, const AABoxClass &box)
{
	const bool reference = CollisionMath::Overlap_Test(frustum, box) == CollisionMath::OUTSIDE;
	const bool actual = RenegadeVitaRenderer::Mesh_Outside_Frustum(frustum, box);
	if (reference != actual) {
		std::fprintf(stderr, "different mesh decision at case %u\n", tested);
		std::abort();
	}
	++tested;
	rejected += actual;
	return actual;
}

// Exercise the real WWMath camera setup as well as individual plane cases.
// The same boxes must cross different planes when the camera pans.
static void Check_Camera_Views()
{
	AABoxClass boxes[4096];
	std::mt19937 rng(495);
	auto sample = [&]() { return (static_cast<int>(rng() % 32769U) - 16384) / 16384.f; };
	for (auto &box : boxes) {
		box.Center.X = sample() * 150.f;
		box.Center.Y = sample() * 90.f;
		box.Center.Z = sample() * 180.f - 120.f;
		box.Extent.X = std::fabs(sample()) * 15.f;
		box.Extent.Y = std::fabs(sample()) * 15.f;
		box.Extent.Z = std::fabs(sample()) * 15.f;
	}
	for (int i = 0; i < 12; ++i) {
		Matrix3D camera(true);
		camera.Rotate_Y(i * .115f - .62f);
		camera.Rotate_X(i * .021f - .14f);
		camera.Set_Translation(Vector3(i * 2.f, -10.f, 4.f));
		FrustumClass frustum;
		frustum.Init(camera, Vector2(-1.f, -.567f), Vector2(1.f, .567f), .2f, 320.f);
		unsigned hidden = 0;
		for (const auto &box : boxes) hidden += Check(frustum, box);
		if (hidden == 0 || hidden == 4096) std::abort();
	}
}

int main()
{
	FrustumClass frustum;
	const Vector3 zero(0.f, 0.f, 0.f);
	const float eps = 1.e-6f;
	// Only one plane can reject. At the positive threshold itself a box
	// touching that plane must still draw. Try signed zero on the other axes.
	for (int i = 0; i < 6; ++i) {
		for (auto &plane : frustum.Planes) {
			plane.N = Vector3(0.f, 1.f, 0.f);
			plane.D = 100.f;
		}
		auto &plane = frustum.Planes[i];
		for (float sign : {-1.f, 1.f}) {
			plane.N = Vector3(sign, -0.f, 0.f);
			plane.D = 0.f;
			for (float x : {0.f, -0.f, -eps, std::nextafter(-eps, -1.f),
					std::nextafter(-eps, 0.f), std::nextafter(eps, 0.f),
					eps, std::nextafter(eps, 1.f)}) {
				const AABoxClass point(Vector3(x * sign, 0.f, 0.f), zero);
				if (Check(frustum, point) != (x > eps)) return 1;
			}
			// The positive endpoint is outside but the negative one is inside.
			if (Check(frustum, AABoxClass(zero, Vector3(2.f, 0.f, 0.f)))) return 2;
		}
	}
	std::mt19937 rng(495);
	auto sample = [&]() { return (static_cast<int>(rng() % 65537U) - 32768) / 32768.f; };
	for (unsigned i = 0; i < 160000; ++i) {
		const float scale = std::ldexp(1.f, static_cast<int>(i % 33) - 16);
		const Vector3 center(sample() * scale, sample() * scale, sample() * scale);
		const Vector3 extent(std::fabs(sample()) * scale, std::fabs(sample()) * scale,
			i % 5 == 0 ? 0.f : std::fabs(sample()) * scale);
		for (auto &plane : frustum.Planes) {
			plane.N = Vector3(sample(), sample(), sample());
			plane.D = sample() * scale;
		}
		Check(frustum, AABoxClass(center, extent));
	}
	Check_Camera_Views();
	std::printf("mesh frustum PASS cases=%u rejected=%u visible=%u\n",
		tested, rejected, tested - rejected);
}
