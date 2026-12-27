// What a shadow projector asks of its surroundings: triangles, bounds and objects near an oriented
// box. The staged code beside the published one.
#include <algorithm>
#include <math.h>
#include <random>
#include <stdio.h>
#include <vector>
#include "aabox.h"
#include "aabtreecull.h"
#include "castres.h"
#include "colmath.h"
#include "obbox.h"
#include "simplevec.h"
#include "tri.h"
#include "vector3i.h"
#include "vector4.h"
#include "renegade_box_faces.h"

// The published functions under names of their own.
bool Published_Box_Triangle(const OBBoxClass &box, const TriClass &tri);
bool Published_Collide(const OBBoxClass &box, const Vector3 &move, const TriClass &tri, const Vector3 &trimove,
	CastResultStruct *result);
extern unsigned long g_staged_cross_axes, g_published_cross_axes;

typedef Vector3i16 TriIndex; // as in the engine

static std::mt19937 Random(20261224);
static float Between(float low, float high) { return low + (high - low) * (float)(Random() / 4294967296.0); }
static Vector3 Anywhere(float reach) { return Vector3(Between(-reach, reach), Between(-reach, reach), Between(-reach, reach)); }

static Matrix3 Turned(int kind)
{
	Matrix3 basis(1);
	if (kind != 0) basis.Rotate_Z(Between(-3.2f, 3.2f));
	if (kind > 1) { basis.Rotate_X(Between(-3.2f, 3.2f)); basis.Rotate_Y(Between(-3.2f, 3.2f)); }
	return basis;
}

static int Fail(const char *what, unsigned step, bool expected)
{
	printf("FAIL %s step %u expected %d\n", what, step, expected);
	return 1;
}

static int Check_Triangles(void)
{
	unsigned long hits = 0, gaps = 0;
	for (unsigned step = 0; step < 4000000; step++) {
		const int kind = step % 8;
		const Matrix3 basis = Turned(Random() % 3);
		const OBBoxClass box(Anywhere(kind == 7 ? 400.0f : 60.0f), Vector3(Between(0.02f, 5), Between(0.02f, 5), Between(0.02f, 9)), basis);
		const float size = kind < 3 ? 3.0f : kind < 6 ? 25.0f : 150.0f;
		Vector3 local[3], corner[3];
		for (Vector3 &p : local) p = Anywhere(size);
		if (kind == 1 || kind == 4) {
			// One corner about as deep in a face as the tolerance.
			static const float depths[] = {0.0f, 0.0005f, 0.001f, 0.002f, 0.005f, 0.0099f, 0.01f, 0.011f, -0.0005f, -0.001f};
			const int axis = Random() % 3;
			local[0] = Vector3(Between(-1, 1) * box.Extent.X, Between(-1, 1) * box.Extent.Y, Between(-1, 1) * box.Extent.Z);
			local[0][axis] = (box.Extent[axis] - depths[Random() % 10]) * (Random() % 2 ? 1.0f : -1.0f);
			for (int i = 1; i < 3; i++) local[i][axis] = local[0][axis] * Between(1, 4);
		}
		if (kind == 2 || kind == 5) {
			// An edge along an axis of the box, exactly or nearly.
			const int axis = Random() % 3;
			local[1] = local[0];
			local[1][axis] += Between(-size, size);
			if (Random() % 2) local[1] += Anywhere(1.0e-4f);
		}
		if (kind == 3) local[2] = local[0] + Between(-1, 2) * (local[1] - local[0]) + Anywhere(powf(10.0f, Between(-6, -1))); // a sliver
		if (kind == 6 && Random() % 2) {
			// A long edge almost along an axis of the box, from a corner a little inside a face. The
			// axis it makes with the box is so short that rounding decides what the tests say.
			const int axis = Random() % 3, face = (axis + 1 + Random() % 2) % 3;
			local[0] = Vector3(Between(-1, 1) * box.Extent.X, Between(-1, 1) * box.Extent.Y, Between(-1, 1) * box.Extent.Z);
			local[0][face] = (box.Extent[face] - Between(0.0101f, 0.012f)) * (Random() % 2 ? 1.0f : -1.0f);
			local[1] = local[0] + Anywhere(powf(10.0f, Between(-4, -1)));
			local[1][axis] += Between(50, 400) * (Random() % 2 ? 1.0f : -1.0f);
			local[2][face] = local[0][face] * Between(1, 40);
		}
		for (int i = 0; i < 3; i++) { Matrix3::Rotate_Vector(basis, local[i], &corner[i]); corner[i] += box.Center; }
		Vector3 normal;
		Vector3::Cross_Product(corner[1] - corner[0], corner[2] - corner[0], &normal);
		normal.Normalize();
		TriClass tri;
		tri.N = &normal;
		for (int i = 0; i < 3; i++) tri.V[i] = &corner[i];
		const bool expected = Published_Box_Triangle(box, tri);
		if (CollisionMath::Intersection_Test(box, tri) != expected) return Fail("triangle", step, expected);
		// A sweep that does not move starts bad for the same triangles.
		CastResultStruct still, published;
		CollisionMath::Collide(box, Vector3(0, 0, 0), tri, Vector3(0, 0, 0), &still);
		if (still.StartBad != expected) return Fail("sweep", step, expected);
		Published_Collide(box, Vector3(0, 0, 0), tri, Vector3(0, 0, 0), &published);
		if (published.StartBad != expected) return Fail("published sweep", step, expected);
		++(expected ? hits : gaps);
	}
	printf("triangles hits=%lu gaps=%lu\n", hits, gaps);
	return hits > 300000 && gaps > 300000 ? 0 : 1;
}

// A mesh tree with the two staged traversals and the two published ones.
#include "published_and_staged_trees.inc"

struct Ground {
	enum { SIDE = 48, LEAF = 4 };
	std::vector<Vector3> points;
	std::vector<TriIndex> faces;
	std::vector<Vector4> planes;
	std::vector<unsigned> order;
	std::vector<TreeUnderTest::CullNodeStruct> nodes;

	Ground(void)
	{
		for (int y = 0; y <= SIDE; y++) for (int x = 0; x <= SIDE; x++)
			points.push_back(Vector3(x * 1.7f, y * 1.7f, 1.5f * sinf(x * 0.4f) * cosf(y * 0.3f) + Between(0, 0.4f)));
		for (int y = 0; y < SIDE; y++) for (int x = 0; x < SIDE; x++) {
			const int a = y * (SIDE + 1) + x, b = a + 1, c = a + SIDE + 1, d = c + 1;
			faces.push_back(TriIndex(a, b, d));
			faces.push_back(TriIndex(a, d, c));
		}
		for (const TriIndex &face : faces) {
			Vector3 n;
			Vector3::Cross_Product(points[face[1]] - points[face[0]], points[face[2]] - points[face[0]], &n);
			n.Normalize();
			planes.push_back(Vector4(n.X, n.Y, n.Z, 0));
		}
		for (unsigned i = 0; i < faces.size(); i++) order.push_back(i);
		nodes.reserve(4 * faces.size());
		Split(0, unsigned(faces.size()));
	}

	unsigned Split(unsigned first, unsigned count)
	{
		const unsigned index = unsigned(nodes.size());
		nodes.push_back(TreeUnderTest::CullNodeStruct());
		Vector3 low(1e9f, 1e9f, 1e9f), high(-1e9f, -1e9f, -1e9f);
		for (unsigned i = first; i < first + count; i++) for (int k = 0; k < 3; k++) {
			const Vector3 &p = points[faces[order[i]][k]];
			for (int a = 0; a < 3; a++) { low[a] = std::min(low[a], p[a]); high[a] = std::max(high[a], p[a]); }
		}
		nodes[index].Min = low;
		nodes[index].Max = high;
		if (count <= LEAF) {
			nodes[index].leaf = true;
			nodes[index].first = first;
			nodes[index].count = count;
			return index;
		}
		const int axis = high.X - low.X > high.Y - low.Y ? 0 : 1;
		std::sort(order.begin() + first, order.begin() + first + count,
			[&](unsigned a, unsigned b) { return points[faces[a][0]][axis] != points[faces[b][0]][axis] ? points[faces[a][0]][axis] < points[faces[b][0]][axis] : a < b; });
		const unsigned front = Split(first, count / 2), back = Split(first + count / 2, count - count / 2);
		nodes[index].leaf = false;
		nodes[index].front = front;
		nodes[index].back = back;
		return index;
	}
};

static OBBoxClass Shadow_Box(void)
{
	// Mostly the size of a soldier's or a vehicle's blob, some as large as a tree's shadow.
	const float wide = Random() % 4 ? Between(0.4f, 2.2f) : Between(3, 8);
	return OBBoxClass(Vector3(Between(-2, 84), Between(-2, 84), Between(-3, 4)), Vector3(wide, wide * Between(1, 1.6f), Between(1, 6)),
		Turned(1 + Random() % 2));
}

static int Check_Mesh_Tree(void)
{
	Ground ground;
	TreeUnderTest tree(ground.nodes.data(), ground.points.data(), ground.faces.data(), ground.planes.data(), ground.order.data());
	unsigned long triangles = 0;
	g_staged_cross_axes = g_published_cross_axes = 0;
	for (unsigned step = 0; step < 60000; step++) {
		const OBBoxClass box = Shadow_Box();
		Vector3 view;
		box.Basis.Get_Z_Vector(&view);
		view = -view;
		SimpleDynVecClass<uint32> expected, found;
		for (int with_view = 0; with_view < 2; with_view++) {
			expected.Delete_All(false);
			found.Delete_All(false);
			if (with_view) { tree.Published_APT(box, view, expected); tree.Staged_APT(box, view, found); }
			else { tree.Published_APT(box, expected); tree.Staged_APT(box, found); }
			if (expected.Count() != found.Count()) return Fail("mesh tree count", step, true);
			for (int i = 0; i < found.Count(); i++) if (expected[i] != found[i]) return Fail("mesh tree order", step, true);
			triangles += found.Count();
		}
	}
	printf("mesh tree triangles=%lu box_tests=%lu/%lu triangle_tests=%lu/%lu cross_axes=%lu/%lu\n", triangles, TreeUnderTest::staged_boxes,
		TreeUnderTest::published_boxes, TreeUnderTest::staged_triangles, TreeUnderTest::published_triangles, g_staged_cross_axes, g_published_cross_axes);
	// The point of the change: no full box test for a node, few axes for a triangle, hardly more triangles.
	return triangles > 500000 && TreeUnderTest::staged_boxes == 0 && TreeUnderTest::published_boxes > 0 &&
		10 * TreeUnderTest::staged_triangles < 12 * TreeUnderTest::published_triangles && 4 * g_staged_cross_axes < g_published_cross_axes ? 0 : 1;
}

struct Thing : public CullableClass {};
struct Things : public AABTreeCullSystemClass {
	void Put(Thing *thing) { Add_Object_Internal(thing); }
	void Take(Thing *thing) { Remove_Object_Internal(thing); }
	std::vector<const Thing *> Collected(void)
	{
		std::vector<const Thing *> list;
		for (CullableClass *it = Get_First_Collected_Object_Internal(); it != NULL; it = Get_Next_Collected_Object_Internal(it))
			list.push_back(static_cast<const Thing *>(it));
		return list;
	}
};

static int Check_Objects(void)
{
	Things things;
	std::vector<Thing *> all;
	for (int i = 0; i < 700; i++) {
		Thing *thing = new Thing;
		Vector3 extent(Between(0.1f, 6), Between(0.1f, 6), Between(0.1f, 3));
		if (i % 9 == 0) extent[Random() % 3] = 0.0f; // flat ground
		thing->Set_Cull_Box(AABoxClass(Vector3(Between(0, 90), Between(0, 90), Between(-3, 6)), extent));
		things.Put(thing);
		all.push_back(thing);
	}
	things.Re_Partition();
	unsigned long exact = 0, near = 0;
	for (unsigned step = 0; step < 60000; step++) {
		const OBBoxClass box = Shadow_Box();
		things.Reset_Collection();
		things.Collect_Objects(box);
		const std::vector<const Thing *> expected = things.Collected();
		things.Reset_Collection();
		things.Collect_Objects_Near(box);
		std::vector<const Thing *> found = things.Collected();
		near += found.size();
		found.erase(std::remove_if(found.begin(), found.end(), [&](const Thing *thing) {
			return !CollisionMath::Intersection_Test(box, thing->Get_Cull_Box()); }), found.end());
		if (found != expected) return Fail("objects", step, true);
		exact += expected.size();
	}
	things.Reset_Collection();
	for (Thing *thing : all) { things.Take(thing); thing->Release_Ref(); }
	printf("objects exact=%lu near=%lu\n", exact, near);
	return exact > 100000 && near < 2 * exact ? 0 : 1;
}

int main(void)
{
	if (Check_Triangles() != 0 || Check_Mesh_Tree() != 0 || Check_Objects() != 0) return 1;
	puts("PASS");
	return 0;
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
