// Compare the two staged MeshClass paths at the model boundary and on return.
#include "always.h"
#include "coltest.h"
#include "sphere.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

class RenderObjClass {};

struct MeshModelClass {
	enum { ALIGNED = 1, ORIENTED = 2 };
	int flags;
	Vector3 BoundSphereCenter;
	float BoundSphereRadius;
	bool called;
	LineSegClass received;
	void Get_Bounding_Sphere(SphereClass *set_sphere);
	bool Get_Flag(int flag) const { return (flags & flag) != 0; }
	bool Cast_Ray(RayCollisionTestClass &ray)
	{
		CHECK(!called);
		called = true;
		received = ray.Ray;
		if (ray.Result->Fraction <= 0.4f) return false;
		ray.Result->Fraction = 0.4f;
		ray.Result->Normal.Set(0, 1, 0);
		if (ray.Result->ComputeContactPoint)
			ray.Result->ContactPoint = received.Get_P0() + received.Get_DP() * 0.4f;
		return true;
	}
};

struct MeshClass : RenderObjClass {
	MeshModelClass *Model;
	Matrix3D world;
	int type, validated;
	bool translucent, hidden;
	int Get_Collision_Type() const { return type; }
	bool Is_Translucent() const { return translucent; }
	bool Is_Animation_Hidden() const { return hidden; }
	const Matrix3D &Get_Transform() { ++validated; return world; }
	bool Cast_Ray(RayCollisionTestClass &raytest);
	bool Reference(RayCollisionTestClass &raytest);
};

#include "mesh_ray_under_test.inc"

int main()
{
	std::mt19937 rng(543);
	auto sample = [&]() { return static_cast<float>(int(rng() % 1001) - 500) / 64; };
	MeshClass mesh;
	MeshModelClass model;
	RenderObjClass previous;
	mesh.Model = &model;
	int hit_modes[4][2] = {};
	int hits = 0, culled = 0, misses = 0;
	for (int i = 0; i < 32768; ++i) {
		mesh.world.Make_Identity();
		mesh.world.Rotate_Z(sample());
		mesh.world.Set_Translation(Vector3(sample(), sample(), sample()));
		mesh.hidden = i % 17 == 0;
		mesh.translucent = i % 7 == 0;
		mesh.type = i % 19 ? COLLISION_TYPE_ALL | COLLISION_TYPE_PROJECTILE : 0;
		model.flags = i % 8 < 4 ? 0 : i % 4;
		model.BoundSphereCenter.Set(sample(), sample(), sample());
		model.BoundSphereRadius = i % 3 ? 0.75f : 16.0f;
		LineSegClass line(Vector3(sample(), sample(), 15), Vector3(sample(), sample(), -14));
		CastResultStruct old, now;
		old.StartBad = now.StartBad = i % 23 == 0;
		old.ComputeContactPoint = now.ComputeContactPoint = (i / 8) % 2;
		old.Fraction = now.Fraction = i % 5 ? 1.0f : 0.25f;
		int type = i % 11 ? COLLISION_TYPE_PROJECTILE : COLLISION_TYPE_ALL;
		RayCollisionTestClass before(line, &old, type, i % 2);
		RayCollisionTestClass after(line, &now, type, i % 2);
		if (old.Fraction < 1.0f) {
			before.CollidedRenderObj = after.CollidedRenderObj = &previous;
			old.Normal.Set(1, 0, 0);
			old.ContactPoint.Set(1, 2, 3);
			now.Normal = old.Normal;
			now.ContactPoint = old.ContactPoint;
		}
		model.called = false;
		mesh.validated = 0;
		bool hit = mesh.Reference(before);
		bool called = model.called;
		int validated = mesh.validated;
		LineSegClass received;
		if (called) received = model.received;
		model.called = false;
		mesh.validated = 0;
		CHECK(mesh.Cast_Ray(after) == hit);
		CHECK(model.called == called && mesh.validated == validated);
		if (called) CHECK(!std::memcmp(&received, &model.received, sizeof(received)));
		CHECK(before.CollidedRenderObj == after.CollidedRenderObj);
		CHECK(old.Fraction == now.Fraction && old.StartBad == now.StartBad);
		CHECK(!std::memcmp(&old.Normal, &now.Normal, sizeof(Vector3)));
		CHECK(!std::memcmp(&old.ContactPoint, &now.ContactPoint, sizeof(Vector3)));
		hits += hit;
		if (hit) ++hit_modes[model.flags][old.ComputeContactPoint];
		culled += validated && !called;
		misses += called && !hit;
	}
	CHECK(hits > 1000 && culled > 1000 && misses > 1000);
	for (auto &mode : hit_modes) CHECK(mode[0] && mode[1]);
	std::printf("PASS hits=%d culled=%d misses=%d\n", hits, culled, misses);
}
