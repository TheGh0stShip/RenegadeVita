// Compare the staged query volume with an independent floor-and-clamp
// calculation. The grid object's placement path is deliberately unchanged.
#include "gridcull.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

struct Bounds { Vector3 low, high; };

class VolumeGrid : public GridCullSystemClass {
public:
	unsigned checked = 0;

	void Check(const Bounds &b) {
		VolumeStruct v;
		init_volume(b.low, b.high, &v);
		for (int axis = 0; axis != 3; ++axis) {
			const auto expected = [&](float point) {
				const float scaled = (point - Origin[axis]) * OOCellDim[axis];
				// Clamp in double before converting. NaN maps to the first
				// cell, infinities to the corresponding boundary.
				const double index = std::floor(static_cast<double>(scaled));
				if (!(index > 0)) return 0;
				if (index >= CellCount[axis]) return CellCount[axis] - 1;
				return static_cast<int>(index);
			};
			if (v.Min[axis] != expected(b.low[axis] - MaxObjExtent) ||
				v.Max[axis] != expected(b.high[axis] + MaxObjExtent) + 1) {
				std::fprintf(stderr, "volume mismatch case=%u axis=%d\n", checked, axis);
				std::exit(1);
			}
		}
		++checked;
	}

	void Boundaries() {
		Vector3 outside = Origin;
		outside.X -= CellDim.X * 0.25f;
		int address = 0;
		if (map_point_to_address(outside, address) || address != UNGRIDDED_ADDRESS)
			std::exit(2);
		for (int axis = 0; axis != 3; ++axis) {
			for (int i = -1; i <= CellCount[axis] + 1; ++i) {
				const float edge = Origin[axis] + i * CellDim[axis];
				for (float point : {edge - MaxObjExtent, edge + MaxObjExtent}) {
					for (float value : {std::nextafter(point, -INFINITY), point,
										std::nextafter(point, INFINITY)}) {
						Vector3 v = Origin;
						v[axis] = value;
						Check({v, v});
					}
				}
			}
		}
		for (float value : {0.f, -0.f, -INFINITY, INFINITY, NAN, -0x1p31f, 0x1p31f,
							std::nextafter(0x1p31f, 0.f), -0x1p100f, 0x1p100f}) {
			Vector3 v(value, value, value);
			Check({v, v});
		}
	}

	// The original two calls and final clamp. Timed inputs are finite and
	// well inside the signed integer range, as required by the old casts.
	template<bool original>
	__attribute__((noinline)) unsigned Sweep(const std::vector<Bounds> &bounds) {
		unsigned sum = 0;
		for (const auto &b : bounds) {
			VolumeStruct v;
			if (original) {
				const Vector3 extent(MaxObjExtent, MaxObjExtent, MaxObjExtent);
				map_point_to_cell(b.low - extent, v.Min[0], v.Min[1], v.Min[2]);
				map_point_to_cell(b.high + extent, v.Max[0], v.Max[1], v.Max[2]);
				clamp_indices_to_grid(&v.Min[0], &v.Min[1], &v.Min[2]);
				clamp_indices_to_grid(&v.Max[0], &v.Max[1], &v.Max[2]);
				for (int i = 0; i < 3; ++i) ++v.Max[i];
			} else init_volume(b.low, b.high, &v);
			for (int i = 0; i < 3; ++i)
				sum += (v.Min[i] * 7U + v.Max[i]) * (i + 1U);
		}
		return sum;
	}
};

static void Time(VolumeGrid &grid, const std::vector<Bounds> &bounds) {
	using Clock = std::chrono::steady_clock;
	std::vector<double> times[2];
	const unsigned expected = grid.Sweep<true>(bounds);
	for (int pair = 0; pair < 43; ++pair) {
		for (int i = 0; i < 2; ++i) {
			const int path = (pair + i) & 1;
			const auto start = Clock::now();
			const unsigned result = path ? grid.Sweep<false>(bounds) : grid.Sweep<true>(bounds);
			const auto elapsed = std::chrono::duration<double, std::nano>(Clock::now() - start);
			if (result != expected) std::exit(3);
			if (pair >= 2) times[path].push_back(elapsed.count() / bounds.size());
		}
	}
	for (int path = 0; path < 2; ++path) {
		auto &t = times[path];
		std::sort(t.begin(), t.end());
		std::printf("%s ns/volume n=%zu pairs=%zu median=%.3f p95=%.3f p99=%.3f worst=%.3f checksum=%u\n",
			path ? "clamped" : "floor", bounds.size(), t.size(), t[20], t[38], t[40], t.back(), expected);
	}
}

int main(int argc, char **) {
	std::mt19937 rng(500);
	std::vector<Bounds> bounds;
	for (int i = 0; i < 65536; ++i) {
		Bounds b;
		for (int axis = 0; axis < 3; ++axis) {
			b.low[axis] = float(int(rng() % 100001U) - 50000) / (axis == 2 ? 800.f : 200.f);
			b.high[axis] = b.low[axis] + (i % 4 ? (rng() % 512U) / 32.f : 0.f);
		}
		bounds.push_back(b);
	}
	VolumeGrid grid;
	for (float extent : {0.f, 0.75f, 15.f}) {
		for (float side : {2.f, 32.f, 117.75f, 405.5f}) {
			grid.Re_Partition(Vector3(-side, -side * .75f, -side * .125f),
				Vector3(side, side * .6f, side * .18f), extent);
			grid.Boundaries();
			for (const auto &b : bounds) grid.Check(b);
		}
	}
	std::printf("grid volume PASS bounds=%u\n", grid.checked);
	if (argc > 1) Time(grid, bounds);
}
