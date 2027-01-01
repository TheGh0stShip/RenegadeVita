// A ray that searches the nearer branch first finds what the original order finds.
#include "always.h"
#include "coltest.h"
#include "colmathaabox.h"
#include "colmathline.h"
#include "sphere.h"
#include <math.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <random>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

struct PhysClass;
struct PhysRayCollisionTestClass;

struct RenderObjClass {
	enum { CLASSID_MESH = 0, CLASSID_HLOD = 1 };
	int Class_ID() const { return id; }
	int id = CLASSID_MESH;
};

#include "ray_class_under_test.inc"

static size_t g_triangles;

struct PhysClass {
	RenderObjClass *Peek_Model() { return &model; }
	int Get_Collision_Group() const { return group; }
	bool Is_Ignore_Me() const { return ignored; }
	bool Cast_Ray(PhysRayCollisionTestClass &raytest)
	{
		++visits;
		if (raytest.Cull_Geometry(sphere.Center, sphere.Radius)) return false;
		bool hit = false;
		for (size_t i = 0; i < points.size(); i += 3) {
			Vector3 normal;
			TriClass triangle;
			for (int c = 0; c < 3; ++c) triangle.V[c] = &points[i + c];
			triangle.N = &normal;
			triangle.Compute_Normal();
			++g_triangles;
			hit |= CollisionMath::Collide(raytest.Ray, triangle, raytest.Result);
		}
		if (hit) raytest.CollidedPhysObj = this;
		return hit;
	}
	RenderObjClass model;
	int group = 0, visits = 0;
	bool ignored = false;
	SphereClass sphere;
	std::vector<Vector3> points;
	PhysClass *next = NULL;
};

struct AABTreeNodeClass {
	AABoxClass Box;
	PhysClass *Object = NULL;
	AABTreeNodeClass *Front = NULL, *Back = NULL;
};
static PhysClass *get_first_object(AABTreeNodeClass *node) { return node->Object; }
static PhysClass *get_next_object(PhysClass *object) { return object->next; }
struct SceneClass { bool Do_Groups_Collide(int a, int b) const { return a == b; } };
using PhysicsSceneClass = SceneClass;
struct PhysAABTreeCullClass {
	bool Cast_Ray_Recursive(AABTreeNodeClass *node, PhysRayCollisionTestClass &raytest);
	SceneClass *Scene;
};

#include "ray_search_under_test.inc"

// Keep the original full classifier and back-before-front recursion as the
// reference. A traversal can return the right distance but lose a tied object.
static bool Reference(SceneClass *scene, AABTreeNodeClass *node, PhysRayCollisionTestClass &ray)
{
	if (ray.Cull(node->Box)) return false;
	bool hit = Cast_Node_Objects(scene, node, ray);
	if (node->Back) hit |= Reference(scene, node->Back, ray);
	if (node->Front) hit |= Reference(scene, node->Front, ray);
	return hit;
}

static std::mt19937 random_bits(20011);
static float Range(float low, float high) { return std::uniform_real_distribution<float>(low, high)(random_bits); }
static int Pick(int count) { return std::uniform_int_distribution<int>(0, count - 1)(random_bits); }

struct Level {
	std::vector<std::unique_ptr<PhysClass>> objects;
	std::vector<std::unique_ptr<AABTreeNodeClass>> nodes;
	AABTreeNodeClass *root;
	bool sorted;	// divided along the longest side, as a level is; else near and far are mixed

	static AABoxClass Bounds(const PhysClass &object)
	{
		Vector3 low = object.points[0], high = object.points[0];
		for (const Vector3 &p : object.points) { low.Update_Min(p); high.Update_Max(p); }
		return AABoxClass((low + high) * 0.5f, (high - low) * 0.5f + Vector3(0.01f, 0.01f, 0.01f));
	}
	void Add(std::vector<Vector3> points)
	{
		objects.emplace_back(new PhysClass);
		PhysClass &object = *objects.back();
		object.points = std::move(points);
		const AABoxClass box = Bounds(object);
		object.sphere = SphereClass(box.Center, box.Extent.Length() * 1.001f + 0.02f);
		object.group = Pick(12) == 0;
		object.ignored = Pick(20) == 0;
		object.model.id = Pick(4) == 0 ? RenderObjClass::CLASSID_HLOD : RenderObjClass::CLASSID_MESH;
	}
	AABTreeNodeClass *Build(std::vector<PhysClass *> list)
	{
		nodes.emplace_back(new AABTreeNodeClass);
		AABTreeNodeClass *node = nodes.back().get();
		Vector3 low(1e9f, 1e9f, 1e9f), high(-1e9f, -1e9f, -1e9f);
		for (PhysClass *object : list) {
			const AABoxClass box = Bounds(*object);
			low.Update_Min(box.Center - box.Extent);
			high.Update_Max(box.Center + box.Extent);
		}
		node->Box = AABoxClass((low + high) * 0.5f, (high - low) * 0.5f);
		const size_t here = list.size() < 4 ? list.size() : Pick(3) == 0;
		for (size_t i = 0; i < here; ++i) {
			list.back()->next = node->Object;
			node->Object = list.back();
			list.pop_back();
		}
		if (list.empty()) return node;
		const Vector3 &size = node->Box.Extent;
		const int longest = size.X >= size.Y && size.X >= size.Z ? 0 : size.Y >= size.Z ? 1 : 2;
		const int axis = sorted ? longest : Pick(4);
		std::shuffle(list.begin(), list.end(), random_bits);
		if (axis < 3) std::stable_sort(list.begin(), list.end(), [axis](PhysClass *a, PhysClass *b) {
			return a->sphere.Center[axis] < b->sphere.Center[axis]; });
		if (Pick(2)) std::reverse(list.begin(), list.end());
		const size_t half = list.size() / 2;
		if (half > 0) node->Back = Build(std::vector<PhysClass *>(list.begin(), list.begin() + half));
		if (Pick(30) || half == 0) node->Front = Build(std::vector<PhysClass *>(list.begin() + half, list.end()));
		return node;
	}
};

static std::vector<Vector3> Floor(float x, float y, float z, float size, float tilt)
{
	const Vector3 a(x, y, z), b(x + size, y, z + tilt), c(x + size, y + size, z + tilt), d(x, y + size, z);
	return { a, b, c, a, c, d };
}

static void Fill(Level &level)
{
	// Floors above each other on round numbers, some of them twice and some with a back.
	const int floors = level.sorted ? 500 + Pick(500) : 40 + Pick(120);
	for (int i = 0; i < floors; ++i) {
		std::vector<Vector3> points = Floor(Pick(10) * 4.0f - 20, Pick(10) * 4.0f - 20, Pick(12) * 2.5f - 10,
			4.0f * (1 + Pick(3)), Pick(3) == 0 ? Range(-2, 2) : 0.0f);
		level.Add(points);
		if (Pick(3) == 0) {
			if (Pick(2)) for (size_t p = 0; p < points.size(); p += 3) std::swap(points[p + 1], points[p + 2]);
			level.Add(points);
		}
	}
	const int pieces = Pick(80);
	for (int i = 0; i < pieces; ++i) {
		std::vector<Vector3> points;
		const Vector3 center(Range(-20, 20), Range(-20, 20), Range(-10, 20));
		for (int p = 3 * (1 + Pick(6)); p > 0; --p) points.push_back(center + Vector3(Range(-2, 2), Range(-2, 2), Range(-2, 2)));
		level.Add(points);
	}
	std::vector<PhysClass *> list;
	for (auto &object : level.objects) list.push_back(object.get());
	level.root = level.Build(list);
}

struct Answer { float fraction; Vector3 normal; PhysClass *object; bool hit; std::vector<int> visits; size_t triangles; };

static Answer Cast(Level &level, const LineSegClass &line, bool nearest_first, bool reference = false)
{
	SceneClass scene;
	PhysAABTreeCullClass tree;
	tree.Scene = &scene;
	CastResultStruct result;
	PhysRayCollisionTestClass raytest(line, &result, 0, COLLISION_TYPE_PROJECTILE);
	CHECK(!raytest.NearestFirst);
	raytest.NearestFirst = nearest_first;
	for (auto &object : level.objects) object->visits = 0;
	g_triangles = 0;
	Answer answer;
	answer.hit = reference ? Reference(&scene, level.root, raytest) : tree.Cast_Ray_Recursive(level.root, raytest);
	answer.fraction = result.Fraction;
	answer.normal = result.Fraction < 1.0f ? result.Normal : Vector3(0, 0, 0);
	answer.object = raytest.CollidedPhysObj;
	for (auto &object : level.objects) answer.visits.push_back(object->visits);
	answer.triangles = g_triangles;
	return answer;
}

static void Check_Single_Children()
{
	SceneClass scene;
	PhysAABTreeCullClass tree{&scene};
	AABTreeNodeClass parent, child, leaf;
	parent.Back = &child;
	child.Front = &leaf;
	const Vector3 center(0, 0, 0);
	parent.Box = child.Box = leaf.Box = AABoxClass(center, Vector3(2, 2, 2));
	PhysClass first, last;
	parent.Object = &first;
	leaf.Object = &last;
	first.sphere = last.sphere = SphereClass(center, 2);
	first.points = last.points = Floor(-1, -1, 0, 2, 0);
	LineSegClass line(Vector3(0, 0, 1), Vector3(0, 0, -4));
	CastResultStruct result;
	PhysRayCollisionTestClass ray(line, &result, 0, COLLISION_TYPE_PROJECTILE);
	CHECK(tree.Cast_Ray_Recursive(&parent, ray));
	CHECK(first.visits == 1 && last.visits == 1);
}

// A settled query skips plain meshes but still refreshes animated poses.
// Exercise both dispatch paths with the same three objects in one leaf.
static void Check_Settled_Poses(bool nearest_first, bool settled)
{
	SceneClass scene;
	PhysAABTreeCullClass tree;
	tree.Scene = &scene;
	const Vector3 center(0, 0, 3);
	AABTreeNodeClass node;
	node.Box = AABoxClass(center, Vector3(0.25f, 0.25f, 0.25f));
	PhysClass mesh, pose, ignored;
	node.Object = &mesh;
	mesh.next = &pose;
	pose.next = &ignored;
	pose.model.id = ignored.model.id = RenderObjClass::CLASSID_HLOD;
	ignored.ignored = true;
	mesh.sphere = pose.sphere = ignored.sphere = SphereClass(center, 0.5f);
	LineSegClass line(Vector3(0, 0, 4), Vector3(0, 0, -4));
	CastResultStruct result;
	PhysRayCollisionTestClass raytest(line, &result, 0, COLLISION_TYPE_PROJECTILE);
	raytest.NearestFirst = nearest_first;
	raytest.EnoughBelow = 0.5f;
	result.Fraction = settled ? 0.25f : 0.5f;
	CHECK(raytest.Is_Enough() == settled);
	CHECK(!tree.Cast_Ray_Recursive(&node, raytest));
	CHECK(mesh.visits == (settled ? 0 : 1));
	CHECK(pose.visits == 1);
	CHECK(ignored.visits == 0);
}

// Compare the node culler directly against CollisionMath before
// any hit is allowed to mask a wrong node decision. Use a local generator
// so the original traversal corpus and tie cases remain identical.
static void Check_Box_Sweeps()
{
	std::mt19937 rng(0xa01c47U);
	const auto coordinate = [&]() { return float(int(rng() % 33U) - 16) * 0.25f; };
	for (int i = 0; i < 4096; ++i) {
		Vector3 p0, p1;
		for (int j = 0; j < 3; ++j) {
			p0[j] = coordinate();
			p1[j] = i % 7 == 0 ? p0[j] : coordinate();
		}
		LineSegClass line(p0, p1);
		CastResultStruct result;
		RayCollisionTestClass ray(line, &result);
		for (int k = 0; k < 32; ++k) {
			AABoxClass box;
			for (int j = 0; j < 3; ++j) {
				box.Center[j] = coordinate();
				box.Extent[j] = std::fabs(coordinate());
			}
			const int axis = k % 3;
			switch (k % 8) {
				case 0: box.Extent[axis] *= -1.0f; break;
				case 1: box.Extent[axis] = -0.0f; break;
				case 2: box.Center[axis] = p0[axis] - box.Extent[axis]; break;
				case 3: box.Center[axis] = p1[axis] + box.Extent[axis]; break;
				case 4: box.Center[axis] = nextafterf(p0[axis] + box.Extent[axis], INFINITY); break;
				case 5: box.Center[axis] = nextafterf(p1[axis] - box.Extent[axis], -INFINITY); break;
			}
			result.Fraction = k % 2 ? 1.0f : 0.25f;
			CHECK(ray.Cull_Box(box) == ray.Cull(box));
			CHECK(CollisionMath::Segment_Outside(box, line) == ray.Cull(box));
		}
	}
}

int main()
{
	Check_Box_Sweeps();
	Check_Single_Children();
	for (bool nearest_first : {false, true})
		for (bool settled : {false, true}) Check_Settled_Poses(nearest_first, settled);
	size_t rays = 0, hits = 0, level_rays = 0, original = 0, nearer = 0, ties = 0;
	for (int round = 0; round < 120; ++round) {
		Level level;
		level.sorted = round % 2 == 0;
		Fill(level);
		for (int i = 0; i < 200; ++i) {
			Vector3 from(Range(-22, 22), Range(-22, 22), 30), to(from.X, from.Y, -20);
			const bool falling = i % 4 != 3;
			if (i % 4 == 1) { to.X += Range(-15, 15); to.Y += Range(-15, 15); }
			if (i % 4 == 2) { from.X = to.X = float(Pick(41) - 20); from.Y = to.Y = float(Pick(41) - 20); }
			if (!falling) {
				from.Set(Range(-25, 25), Range(-25, 25), Range(-15, 25));
				to.Set(Range(-25, 25), Range(-25, 25), Range(-15, 25));
			}
			const LineSegClass line(from, to);
			const Answer a = Cast(level, line, false), b = Cast(level, line, true);
			const Answer ref = Cast(level, line, false, true);
			CHECK(a.hit == ref.hit && a.object == ref.object);
			CHECK(std::memcmp(&a.fraction, &ref.fraction, sizeof(float)) == 0);
			CHECK(std::memcmp(&a.normal, &ref.normal, sizeof(Vector3)) == 0);
			CHECK(a.visits == ref.visits && a.triangles == ref.triangles);
			CHECK(std::memcmp(&a.fraction, &b.fraction, sizeof(float)) == 0);
			CHECK(std::memcmp(&a.normal, &b.normal, sizeof(Vector3)) == 0);
			CHECK(a.object == b.object);
			CHECK(a.hit == b.hit);
			CHECK(a.visits == b.visits);		// every pose is asked for as before
			++rays;
			hits += a.hit;
			if (falling && level.sorted) { ++level_rays; original += a.triangles; nearer += b.triangles; }
			if (a.object != NULL) {
				// The same distance on another object, which the order has to decide.
				for (auto &object : level.objects) {
					if (object.get() == a.object || object->group != 0 || object->ignored) continue;
					CastResultStruct alone;
					PhysRayCollisionTestClass raytest(line, &alone, 0, COLLISION_TYPE_PROJECTILE);
					if (object->Cast_Ray(raytest) && alone.Fraction == a.fraction) { ++ties; break; }
				}
			}
		}
	}
	std::printf("rays %zu hits %zu ties %zu triangles of %zu falling rays %zu -> %zu\n", rays, hits, ties, level_rays, original, nearer);
	CHECK(hits > rays / 3);
	CHECK(ties > rays / 20);
	CHECK(nearer * 10 < original * 8);	// the floors of one height lie over each other and are all tested
	std::puts("PASS");
	return 0;
}
