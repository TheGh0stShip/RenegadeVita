// Use the staged owner functions with observable parts. A mesh records a
// visit only when the original sphere test would pass it to its geometry.
#include "always.h"
#include "coltest.h"
#include "sphere.h"
#include "renegade_mesh_ray_group.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <random>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

static std::vector<int> geometry;
struct RenderObjClass {
	enum { CLASSID_MESH, CLASSID_OBBOX, CLASSID_AABOX, CLASSID_HLOD };
	enum { BOUNDING_VOLUMES_VALID = 0x2000, MESH_RAY_GROUP_VALID = 0x80000, MESH_RAY_TRACKED = 0x100000 };
	int id = 0;
	mutable unsigned Bits = 0;
	RenderObjClass *Container = nullptr;
	Matrix3D Transform{1};
	bool IsTransformIdentity = true;
	void Set_Container(RenderObjClass *);
	void Set_Transform(const Matrix3D &);
	void Set_Position(const Vector3 &);
	RenderObjClass *Get_Container() const { return Container; }
	const Matrix3D &Get_Transform_No_Validity_Check() const { return Transform; }
	virtual int Class_ID() const { return CLASSID_HLOD; }
	virtual bool Cast_Ray(RayCollisionTestClass &) { geometry.push_back(id); return false; }
#include "mesh_invalidate.inc"
};

struct MeshModelClass {
	enum FlagsType { ALIGNED = 0x200, ORIENTED = 0x800 };
	unsigned Flags = 0;
	SphereClass sphere{Vector3(0, 0, 0), 0.25f};
	bool Get_Flag(FlagsType flag) const { return (Flags & flag) != 0; }
	void Get_Bounding_Sphere(SphereClass *out) { *out = sphere; }
#include "mesh_flags.inc"
};

struct MeshClass : RenderObjClass {
	int calls = 0;
	MeshModelClass *model = nullptr;
	MeshModelClass *Peek_Model() const { return model; }
	int Class_ID() const override { return CLASSID_MESH; }
	bool Cast_Ray(RayCollisionTestClass &test) override
	{
		++calls;
		if (model && test.CollisionType != COLLISION_TYPE_ALL && !model->Flags) {
			Vector3 center;
			Matrix3D::Transform_Vector(Transform, model->sphere.Center, &center);
			if (test.Cull_Geometry(center, model->sphere.Radius * 1.001f + 0.02f)) return false;
		}
		geometry.push_back(id);
		if (test.Result->Fraction <= 0.5f) return false;
		test.Result->Fraction = 0.5f;
		return true;
	}
};

struct Parts {
	struct Node { RenderObjClass *Model; } nodes[40];
	int count = 0;
	Node &operator[](int i) { CHECK(i >= 0 && i < count); return nodes[i]; }
	int Count() const { return count; }
};

struct HLodClass : RenderObjClass {
	int LodCount = 2;
	Parts Lod[2], AdditionalModels;
	RenegadeMeshRays::Group TopMeshRays;
	bool dirty = false;
	unsigned updates = 0;
	bool Are_Sub_Object_Transforms_Dirty() const { return dirty; }
	void Update_Sub_Object_Transforms() { ++updates; dirty = false; Bits &= ~MESH_RAY_GROUP_VALID; }
	unsigned Missed_Mesh_Parts(RayCollisionTestClass &, int);
	bool Cast_Ray(RayCollisionTestClass &) override;
	bool Reference(RayCollisionTestClass &);
};

#include "mesh_group.inc"

static const Vector3 start(0, 0, 0), end(10, 0, 0);
struct Callback : RenderObjClass {
	HLodClass *owner = nullptr;
	MeshClass *target = nullptr;
	int change = 0;
	bool Cast_Ray(RayCollisionTestClass &test) override
	{
		geometry.push_back(id);
		if (change == 1 || change == 2) {
			target->Set_Position(Vector3(3, 0, 0));
			if (change == 2) {
				const unsigned mask = owner->Missed_Mesh_Parts(test, 1);
				// A settled ray ends at 1.03. Even the moved mesh at x=3
				// remains beyond it. The full ray must reach that same mesh.
				const int n = owner->Lod[1].Count();
				const bool short_ray = test.Result->Fraction == 0.1f;
				const unsigned expected = short_ray && n >= 4 && n <= 32
					? (0xffffffffu >> (32 - n)) & ~2u : 0u;
				CHECK(mask == expected);
			}
		} else if (change == 3) {
			target->model->Set_Flag(MeshModelClass::ORIENTED, true);
		} else if (change == 4) {
			owner->dirty = true;
		}
		return false;
	}
};

struct Fixture {
	HLodClass root;
	MeshModelClass shared;
	MeshClass mesh[34];
	Callback callback;
	RenderObjClass extra;
	Fixture(int count)
	{
		root.Lod[1].count = count;
		for (int i = 0; i < count; ++i) {
			mesh[i].id = i;
			mesh[i].model = &shared;
			mesh[i].Set_Container(&root);
			mesh[i].Set_Position(Vector3(2, 100, 0));
			root.Lod[1][i].Model = &mesh[i];
		}
		callback.id = 1;
		callback.owner = &root;
		callback.target = &mesh[count - 1];
		root.Lod[1][1].Model = &callback;
		mesh[1].Set_Container(nullptr);
		extra.id = 99;
		root.AdditionalModels.count = 1;
		root.AdditionalModels[0].Model = &extra;
	}
	std::vector<int> run(bool reference = false, int type = COLLISION_TYPE_0, bool settled = false)
	{
		geometry.clear();
		CastResultStruct result;
		const LineSegClass line(start, end);
		RayCollisionTestClass test(line, &result, type);
		if (settled) { test.EnoughBelow = 0.4f; result.Fraction = 0.1f; }
		const bool hit = reference ? root.Reference(test) : root.Cast_Ray(test);
		CHECK(hit == (result.Fraction == 0.5f));
		return geometry;
	}
};

static void Check_Traversal()
{
	CHECK(!RenegadeMeshRays::Enabled);
	CHECK(!RenegadeMeshRays::Requested(nullptr, 8));
	CHECK(!RenegadeMeshRays::Requested("RVMR1 1\n", 7));
	CHECK(!RenegadeMeshRays::Requested("RVMR1 1\n ", 9));
	CHECK(!RenegadeMeshRays::Requested("RVMR1 0\n", 8));
	CHECK(!RenegadeMeshRays::Requested("RVMR2 1\n", 8));
	CHECK(!RenegadeMeshRays::Requested("RVMR1 1 ", 8));
	Fixture baseline(32), disabled(32);
	CHECK(baseline.run(true) == disabled.run());
	CHECK(disabled.mesh[0].calls == 1 && disabled.mesh[31].calls == 1);
	CHECK(disabled.root.TopMeshRays.pose == 0);
	RenegadeMeshRays::Enabled = RenegadeMeshRays::Requested("RVMR1 1\n", 8);
	CHECK(RenegadeMeshRays::Enabled);
	for (int n : {3, 4, 7, 31, 32, 33}) {
		for (int change = 0; change <= 4; ++change) {
			Fixture ref(n), now(n);
			ref.callback.change = now.callback.change = change;
			CHECK(ref.run(true) == now.run());
			CHECK(now.mesh[0].calls == int(n < 4 || n > 32));
			CHECK(now.mesh[n - 1].calls == int(change != 0 || n < 4 || n > 32));
			CHECK(ref.run(true) == now.run());
			CHECK(ref.run(true, COLLISION_TYPE_ALL) == now.run(false, COLLISION_TYPE_ALL));
			CHECK(ref.run(true, COLLISION_TYPE_0, true) == now.run(false, COLLISION_TYPE_0, true));
			CHECK(ref.root.updates == now.root.updates);
		}
	}
	Fixture f(32);
	CHECK(f.run() == std::vector<int>({1, 99}));
	CHECK(f.mesh[31].calls == 0);
	const auto pose = f.root.TopMeshRays.pose;
	f.extra.Set_Container(&f.root);
	f.run();
	CHECK(f.root.TopMeshRays.pose == pose + 1);
	f.extra.Set_Position(start);
	CHECK(f.run() == std::vector<int>({1, 99}) && f.root.TopMeshRays.pose == pose + 1);
	Matrix3D tm(1);
	tm.Set_Translation(Vector3(4, 0, 0));
	f.mesh[31].Set_Transform(tm);
	CHECK(f.run() == std::vector<int>({1, 31, 99}));
	f.mesh[31].Set_Position(Vector3(4, 100, 0));
	CHECK(f.run() == std::vector<int>({1, 99}));
	f.mesh[31].Set_Container(nullptr);
	const int before = f.mesh[31].calls;
	CHECK(f.run() == std::vector<int>({1, 99}) && f.mesh[31].calls == before + 1);
	f.mesh[31].Set_Container(&f.root);
	f.root.Set_Container(&f.extra);
	f.run();
	CHECK(f.mesh[31].calls == before + 2);
	f.root.Set_Container(nullptr);
	f.shared.Set_Flag(MeshModelClass::ALIGNED, true);
	CHECK(f.run().size() == 33);
	f.shared.Set_Flag(MeshModelClass::ALIGNED, false);
	CHECK(f.run() == std::vector<int>({1, 99}));
	f.shared.sphere.Center.Set(0, -100, 0);
	RenegadeMeshRays::Shape_Changed();
	CHECK(f.run().size() == 33);
	f.root.dirty = true;
	f.run(false, COLLISION_TYPE_0, true);
	CHECK(f.root.updates == 1);
}

static void Check_Intervals()
{
	std::mt19937 random(548);
	auto value = [&](float width) { return std::uniform_real_distribution<float>(-width, width)(random); };
	auto vector = [&](float width) { return Vector3(value(width), value(width), value(width)); };
	unsigned missed = 0, passed = 0;
	for (int iteration = 0; iteration < 65536; ++iteration) {
		const Vector3 from = vector((iteration % 5 == 0) ? 50000.0f : 200.0f);
		const Vector3 to = (iteration % 9) ? from + vector(500) : from;
		const LineSegClass line(from, to);
		CastResultStruct result;
		RayCollisionTestClass test(line, &result);
		RenegadeMeshRays::Group group;
		const int n = 1 + random() % 32;
		group.Begin(n);
		Vector3 center[32];
		float radius[32];
		const Vector3 base = iteration % 2 ? from + vector(200) : from + (to - from) * 0.5f;
		for (int i = 0; i < n; ++i) {
			center[i] = base + vector(2);
			radius[i] = std::fabs(value(3));
			if (i == 0 && iteration % 11 == 0) center[i] = from;
			group.Include(i, center[i], radius[i]);
		}
		for (float fraction : {1.0f, 0.5f, std::fabs(value(1)), 0.0f}) {
			result.Fraction = fraction;
			bool reject = group.Misses(from, line.Get_Dir(), test.Useful_Distance());
			if (reject) ++missed;
			else ++passed;
			for (int i = 0; i < n; ++i) {
				bool leaf = test.Cull_Geometry(center[i], radius[i]);
				CHECK(!reject || leaf);
			}
		}
	}
	CHECK(missed > 50000 && passed > 25000);

	RenegadeMeshRays::Group edge;
	edge.Begin(32);
	edge.Include(31, Vector3(5, 1, 0), 1);
	CHECK(edge.mask == 0x80000000u);
	const Vector3 dir(1, 0, 0);
	CHECK(!edge.Misses(start, dir, 10));
	CHECK(edge.Misses(start, dir, 3));
	CHECK(!edge.Misses(start, dir, std::numeric_limits<float>::infinity()));
	CHECK(!edge.Misses(start, Vector3(1, NAN, 0), 1));
	edge.Include(0, start, -1);
	edge.Include(1, Vector3(NAN, 2, 3), 2);
	edge.Include(32, start, 1);
	CHECK(edge.mask == 0x80000000u);
	CHECK(edge.Current(32) && !edge.Current(31));
	RenegadeMeshRays::Shape_Changed();
	CHECK(!edge.Current(32));
	RenegadeMeshRays::Shape_Revision().store(~0u - 1);
	RenegadeMeshRays::Shape_Changed();
	RenegadeMeshRays::Shape_Changed();
	edge.Begin(4);
	CHECK(!edge.Current(4));
}

int main()
{
	Check_Traversal();
	Check_Intervals();
	std::puts("PASS conservative groups, updates and traversal");
}
