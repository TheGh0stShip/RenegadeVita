// Sweeps of boxes that touch, overlap or stand apart, through the original
// CollisionMath box-box code.  Linked once with the release source and once with
// the port's source:
//   touching-boxes write FILE     run the sweeps and save every result
//   touching-boxes compare FILE   check the results against the saved ones
#include "colmath.h"
#include "aabox.h"
#include "obbox.h"
#include "matrix3.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

namespace {
struct Sweep {
	int kind; bool hit, bad; float fraction; Vector3 normal, point;
	float gap;		// between the boxes along the normal, where the move stops
	float reach;	// from the contact point to the centre of the still box, over the size of both boxes
};

// The normal is of unit length and has the boxes on its two sides, the fraction
// is inside the move and the contact point is on the boxes.
bool Defined(const Sweep &s)
{
	return !s.hit || s.bad || (std::fabs(s.normal.Length() - 1.0f) < 0.001f && s.fraction >= 0.0f && s.fraction <= 1.0f &&
		std::fabs(s.gap) < 0.002f && s.reach <= 1.0f);
}

bool Same(const Sweep &a, const Sweep &b)
{
	return a.hit == b.hit && a.bad == b.bad && !std::memcmp(&a.fraction, &b.fraction, sizeof a.fraction) &&
		!std::memcmp(&a.normal, &b.normal, sizeof a.normal) && !std::memcmp(&a.point, &b.point, sizeof a.point);
}

float Reach(const OBBoxClass &box, const Vector3 &axis)
{
	float reach = 0;
	for (int i = 0; i < 3; ++i)
		reach += box.Extent[i] * std::fabs(box.Basis[0][i] * axis.X + box.Basis[1][i] * axis.Y + box.Basis[2][i] * axis.Z);
	return reach;
}

std::vector<Sweep> Run()
{
	std::mt19937 random(20021);
	auto range = [&](float low, float high) { return low + (high - low) * float(random() % 100001U) / 100000.0f; };
	std::vector<Sweep> sweeps;
	for (int i = 0; i < 400000; ++i) {
		const bool aligned = i % 2;
		const int kind = i / 2 % 4;	// 0 touching, 1 near, 2 anywhere, 3 touching and sliding along the face
		Matrix3 basis[2] = {Matrix3(1), Matrix3(1)};
		if (!aligned) for (auto &b : basis) { b.Rotate_Z(range(-3.1f, 3.1f)); b.Rotate_X(range(-0.2f, 0.2f)); }
		const Vector3 centre(range(-500, 500), range(-500, 500), range(-60, 60));
		OBBoxClass moving(centre, Vector3(range(0.2f, 1.5f), range(0.2f, 1.5f), range(0.2f, 1)), basis[0]);
		OBBoxClass still(centre, Vector3(range(0.5f, 4), range(0.5f, 4), range(0.5f, 2)), basis[1]);
		const int face = random() % 3;
		const float side = random() % 2 ? 1.0f : -1.0f;
		const Vector3 axis(side * still.Basis[0][face], side * still.Basis[1][face], side * still.Basis[2][face]);
		// Touching: from the tolerance of 0.1 mm inside the face up to level with it.
		const float start = kind == 0 || kind == 3 ? range(-0.0001f, 0.0f) : kind == 1 ? range(-0.01f, 0.05f) : range(-2, 2);
		moving.Center = still.Center + axis * (still.Extent[face] + Reach(moving, axis) + start);
		Vector3 move(range(-0.1f, 0.1f), range(-0.1f, 0.1f), range(-0.1f, 0.1f));
		if (kind == 3) move -= axis * Vector3::Dot_Product(axis, move);

		CastResultStruct result;
		bool hit;
		if (aligned) {
			hit = CollisionMath::Collide(AABoxClass(moving.Center, moving.Extent), move,
				AABoxClass(still.Center, still.Extent), &result);
		} else {
			result.ComputeContactPoint = true;
			hit = CollisionMath::Collide(moving, move, still, Vector3(0, 0, 0), &result);
		}
		const Vector3 apart = moving.Center + move * result.Fraction - still.Center;
		const float gap = Vector3::Dot_Product(apart, result.Normal) - Reach(moving, result.Normal) - Reach(still, result.Normal);
		const float reach = aligned || !hit ? 0.0f : (result.ContactPoint - still.Center).Length() /
			(2 * moving.Extent.Length() + still.Extent.Length());
		sweeps.push_back({kind + (aligned ? 4 : 0), hit, result.StartBad, result.Fraction, result.Normal, result.ContactPoint,
			gap, reach});
	}
	return sweeps;
}
}

int main(int argc, char **argv)
{
	if (argc != 3) return 2;
	const bool write = !std::strcmp(argv[1], "write");
	std::vector<Sweep> now = Run(), saved(now.size());
	FILE *file = std::fopen(argv[2], write ? "wb" : "rb");
	if (!file) return 2;
	const size_t done = write ? std::fwrite(now.data(), sizeof(Sweep), now.size(), file)
		: std::fread(saved.data(), sizeof(Sweep), saved.size(), file);
	std::fclose(file);
	if (done != now.size()) return 2;

	int undefined[8] = {}, hits[8] = {}, changed = 0, repaired = 0, nowBad = 0, nowClear = 0;
	for (size_t i = 0; i < now.size(); ++i) {
		hits[now[i].kind] += now[i].hit;
		undefined[now[i].kind] += !Defined(now[i]);
		if (write) continue;
		if (Defined(saved[i])) { changed += !Same(saved[i], now[i]); continue; }
		++repaired;
		nowBad += now[i].hit && now[i].bad;
		nowClear += !now[i].hit;
	}
	const char *names[8] = {"turned touching", "turned near", "turned anywhere", "turned sliding",
		"aligned touching", "aligned near", "aligned anywhere", "aligned sliding"};
	int total = 0;
	for (int k = 0; k < 8; ++k) {
		std::printf("%-17s hits=%d undefined=%d\n", names[k], hits[k], undefined[k]);
		total += undefined[k];
	}
	if (write) std::printf("undefined results %d\n", total);
	else std::printf("undefined results %d; repaired %d (overlap %d, no contact %d); defined results changed %d\n",
		total, repaired, nowBad, nowClear, changed);
	if (!write && !total && !changed && repaired) std::puts("touching box sweep PASS");
	return 0;
}
