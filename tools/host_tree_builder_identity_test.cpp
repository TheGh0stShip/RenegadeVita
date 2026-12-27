// Collision trees built from triangle extents must be the original ones, node by node.
#include <algorithm>
#include <random>
#include <vector>
#include <stdint.h>
#include <stdio.h>
#include "always.h"
#include "vector3i.h"
#include "aaplane.h"
#include <float.h>
#define private public
#include "aabtreebuilder.h"
#undef private
#include "aabtreebuilder.cpp"

typedef AABTreeBuilderClass::CullNodeStruct TreeNode;

static unsigned Nodes, Boxed;

static bool Same(const TreeNode *a, const TreeNode *b)
{
	if (!a || !b) return a == b;
	++Nodes;
	return a->Index == b->Index && a->PolyCount == b->PolyCount &&
		!memcmp(&a->Min, &b->Min, sizeof(a->Min)) && !memcmp(&a->Max, &b->Max, sizeof(a->Max)) &&
		(a->PolyIndices != 0) == (b->PolyIndices != 0) &&
		(!a->PolyIndices || !memcmp(a->PolyIndices, b->PolyIndices, a->PolyCount * sizeof(int))) &&
		Same(a->Front, b->Front) && Same(a->Back, b->Back);
}

static bool Check(std::vector<Vector3> &points, std::vector<Vector3i16> &polys, unsigned seed)
{
	AABTreeBuilderClass before, after;
	g_renegade_frame_savings = 0;
	srand(seed);
	before.Build_AABTree(int(polys.size()), polys.data(), int(points.size()), points.data());
	// Building a tree takes none of the game's random numbers.
	const int next = rand();
	srand(seed);
	if (rand() != next) return false;
	g_renegade_frame_savings = RENEGADE_SAVE_TREE_BOXES;
	after.VertCount = int(points.size()); after.Verts = points.data();
	after.PolyCount = int(polys.size()); after.Polys = polys.data();
	after.Compute_Poly_Boxes();
	Boxed += after.PolyBoxes != 0;
	delete[] after.PolyBoxes;
	after.PolyBoxes = 0; after.Verts = 0; after.Polys = 0;
	srand(seed + 1000U);	// whatever the game has drawn, the tree is the same
	const int other = rand();
	srand(seed + 1000U);
	after.Build_AABTree(int(polys.size()), polys.data(), int(points.size()), points.data());
	return rand() == other && after.PolyBoxes == 0 && Same(before.Root, after.Root);
}

int main()
{
	std::mt19937 random(1998);
	const unsigned meshes = 240;
	for (unsigned mesh = 0; mesh < meshes; ++mesh) {
		const unsigned kind = mesh % 6U;
		const unsigned count = 5U + random() % (mesh % 50U == 0U ? 2000U : 300U);
		std::vector<Vector3> points(count);
		std::uniform_real_distribution<float> any(-2.0f, 2.0f);
		for (Vector3 &p : points) {
			p.Set(any(random), any(random), any(random));
			if (kind == 1U) p.Set(floorf(p.X * 4) / 4, floorf(p.Y * 4) / 4, 0.0f);	// flat, on a grid
			if (kind == 2U) p.Set(p.X * 0.001f, p.Y * 0.002f, p.Z);	// about the size of the tolerance
			if (kind == 3U) p *= 90000.0f;	// beyond the limits the original starts with
			if (kind == 4U) p.Set(random() & 1 ? 0.0f : -0.0f, p.Y, random() & 1 ? 0.0f : -0.0f);
		}
		if (kind == 5U && mesh % 12U == 5U) points[count / 2U].Y = NAN;
		std::vector<Vector3i16> polys(count * 2U);
		for (Vector3i16 &poly : polys) {
			const unsigned first = random() % count;
			poly = Vector3i16(first, (first + random() % 5U) % count, (first + random() % 9U) % count);
		}
		polys[0].I = count / 2U;	// the bad point is part of the mesh
		if (!Check(points, polys, mesh + 1U)) { printf("mesh %u of kind %u differs\n", mesh, kind); return 1; }
	}
	if (Boxed != meshes - meshes / 12U) { printf("extents used for %u meshes\n", Boxed); return 1; }
	printf("trees identical: meshes=%u nodes=%u\n", meshes, Nodes);
	return 0;
}
