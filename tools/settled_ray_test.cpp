// A ray that ends once its question is settled gives the original answer.
#include "always.h"
#include "coltest.h"
#include "colmathaabox.h"
#include "colmathline.h"
#include "sphere.h"
#include "renegade_ray_options.h"
#include <cfloat>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

unsigned int g_renegade_ray_options = RAY_OPTIONS_ALL;

// The parts of a model as far as the ray box asks them.
struct RenderObjClass {
	enum { CLASSID_MESH = 0, CLASSID_HLOD = 1, CLASSID_OBBOX = 2, CLASSID_AABOX = 3, CLASSID_OTHER = 4 };
	virtual ~RenderObjClass() {}
	virtual int Class_ID() const = 0;
	int Get_Collision_Type() const { return type; }
	const Matrix3D &Get_Transform_No_Validity_Check(bool &identity) { identity = false; return tm; }
	int type = COLLISION_TYPE_0;
	Matrix3D tm = Matrix3D(1);
};
struct OBBoxRenderObjClass : RenderObjClass {
	int Class_ID() const override { return CLASSID_OBBOX; }
	const OBBoxClass &Peek_Cached_Box() const { return box; }
	OBBoxClass box;
};
struct AABoxRenderObjClass : RenderObjClass {
	int Class_ID() const override { return CLASSID_AABOX; }
	const AABoxClass &Peek_Cached_Box() const { return box; }
	AABoxClass box;
};
struct MeshModelClass {
	enum { ALIGNED = 1, ORIENTED = 2, SKIN = 4 };
	int Get_Flag(int flag) const { return flags & flag; }
	void Get_Bounding_Sphere(SphereClass *out) const { *out = sphere; }
	int flags = 0;
	SphereClass sphere;
};
struct MeshClass : RenderObjClass {
	int Class_ID() const override { return CLASSID_MESH; }
	MeshModelClass *Peek_Model() { return &model; }
	MeshModelClass model;
	std::vector<Vector3> points;
};
struct OtherClass : RenderObjClass {
	int Class_ID() const override { return CLASSID_OTHER; }
};
struct Part { RenderObjClass *Model; };
struct PartList {
	std::vector<Part> parts;
	int Count() const { return static_cast<int>(parts.size()); }
	Part &operator[](int i) { return parts[i]; }
};
struct HLodClass : RenderObjClass {
	int Class_ID() const override { return CLASSID_HLOD; }
	bool Are_Sub_Object_Transforms_Dirty() const { return dirty; }
		bool Add_Ray_Box(int collision_type, Vector3 &min, Vector3 &max);
	bool dirty = false;
	int LodCount = 1;
	PartList Lod[1], AdditionalModels;
};

#include "ray_box_under_test.inc"

static std::mt19937 random_bits(4711);
static float Range(float low, float high) { return std::uniform_real_distribution<float>(low, high)(random_bits); }
static Vector3 Point(float size) { return Vector3(Range(-size, size), Range(-size, size), Range(-size, size)); }
static Matrix3D Pose(float size, float skew)
{
	Matrix3D tm(1);
	tm.Set_Translation(Point(size));
	tm.Rotate_X(Range(-4, 4)); tm.Rotate_Y(Range(-4, 4)); tm.Rotate_Z(Range(-4, 4));
	for (int row = 0; row < 3; ++row) for (int column = 0; column < 3; ++column) tm[row][column] += Range(-skew, skew);
	return tm;
}

static bool Hits(RenderObjClass *part, const LineSegClass &ray, CastResultStruct *result)
{
	if (part->Class_ID() == RenderObjClass::CLASSID_OBBOX) return CollisionMath::Collide(ray, ((OBBoxRenderObjClass *)part)->box, result);
	if (part->Class_ID() == RenderObjClass::CLASSID_AABOX) return CollisionMath::Collide(ray, ((AABoxRenderObjClass *)part)->box, result);
	if (part->Class_ID() != RenderObjClass::CLASSID_MESH) return false;
	MeshClass *mesh = (MeshClass *)part;
	Matrix3D inverse;
	part->tm.Get_Orthogonal_Inverse(inverse);
	const LineSegClass local(ray, inverse);
	bool hit = false;
	for (size_t i = 0; i + 2 < mesh->points.size(); i += 3) {
		Vector3 normal;
		TriClass triangle;
		for (int c = 0; c < 3; ++c) triangle.V[c] = &mesh->points[i + c];
		triangle.N = &normal;
		triangle.Compute_Normal();
		hit |= CollisionMath::Collide(local, triangle, result);
	}
	return hit;
}

static RenderObjClass *Make_Part(int kind, float size)
{
	const float skew = (kind & 4) ? 0.0004f : 0.0f;
	const Vector3 extent(Range(0.01f, 0.6f), Range(0.01f, 0.6f), Range(0.01f, 3.0f));
	const Matrix3D tm = Pose(size, skew);
	switch (kind & 3) {
	case 0: {
		AABoxRenderObjClass *part = new AABoxRenderObjClass;
		part->box = AABoxClass(tm.Get_Translation(), extent);
		return part;
	}
	case 1: {
		MeshClass *part = new MeshClass;
		part->tm = tm;
		const Vector3 center = Point(1.0f);
		float radius = 0;
		for (int i = 0; i < 24; ++i) {
			part->points.push_back(center + Point(1.0f));
			radius = WWMath::Max(radius, (part->points.back() - center).Length());
		}
		part->model.sphere = SphereClass(center, radius);
		return part;
	}
	default: {
		OBBoxRenderObjClass *part = new OBBoxRenderObjClass;
		part->box = OBBoxClass(tm.Get_Translation(), extent, Matrix3(tm));
		return part;
	}
	}
}

int main()
{
	// The box holds every hit of every part, whatever the pose.
	unsigned hits = 0, entered = 0, missed = 0, started_inside = 0;
	for (int round = 0; round < 60000; ++round) {
		HLodClass model;
		HLodClass inner;
		std::vector<RenderObjClass *> all;
		for (int i = 0; i < 5; ++i) {
			all.push_back(Make_Part(round + i, 1.5f));
			PartList &list = i == 4 ? inner.Lod[0] : i == 3 ? model.AdditionalModels : model.Lod[0];
			list.parts.push_back({ all.back() });
		}
		if (round & 1) model.AdditionalModels.parts.push_back({ &inner });
		else all.resize(4);
		Vector3 low(FLT_MAX, FLT_MAX, FLT_MAX), high(-FLT_MAX, -FLT_MAX, -FLT_MAX);
		CHECK(model.Add_Ray_Box(COLLISION_TYPE_0, low, high));
		if (round < 4) {  // a pose that is not up to date has no box yet
			Vector3 unused_low = low, unused_high = high;
			((round & 1) ? inner : model).dirty = true;
			CHECK(!model.Add_Ray_Box(COLLISION_TYPE_0, unused_low, unused_high));
			((round & 1) ? inner : model).dirty = false;
		}
		for (int i = 0; i < 40; ++i) {
			const float size = (i & 1) ? 6.0f : 120.0f;
			const Vector3 from = Point(size), to = Point(3.0f) + ((i & 2) ? Vector3(0, 0, 0) : from * -Range(0, 1));
			const LineSegClass ray(from, to);
			CastResultStruct result;
			RayCollisionTestClass test(ray, &result);
			const float entry = test.Entry_Fraction(low, high);
			CHECK(entry >= 0.0f && entry <= 1.0f);
			if (entry == 1.0f) ++missed;
			else if (entry > 0.0f) ++entered;
			else ++started_inside;
			for (RenderObjClass *part : all) {
				CastResultStruct own;
				if (!Hits(part, ray, &own)) continue;
				++hits;
				CHECK(own.Fraction > entry || entry == 0.0f);
				CHECK(!own.StartBad || entry == 0.0f);
			}
		}
		for (RenderObjClass *part : all) delete part;
	}

	// The question itself: is the way free, or is the target the first thing in it?
	unsigned answers[2] = { 0, 0 }, settled = 0;
	for (int round = 0; round < 400000; ++round) {
		HLodClass target;
		const Vector3 from = Point(60.0f), to = Point(1.0f);
		const LineSegClass ray(from, to);
		RenderObjClass *body = Make_Part(2, 0.3f);
		target.Lod[0].parts.push_back({ body });
		std::vector<RenderObjClass *> walls;
		for (int i = 0; i < 4; ++i) {
			OBBoxRenderObjClass *wall = (OBBoxRenderObjClass *)Make_Part(2, 0.0f);
			wall->box.Center = (i & 1) ? Point(60.0f) : from + Range(0.0f, 1.05f) * ray.Get_DP() + Point(2.0f);
			walls.push_back(wall);
		}
		const int place = round % 5;
		walls.insert(walls.begin() + place, body);

		bool answer[2];
		for (int way = 0; way < 2; ++way) {
			CastResultStruct result;
			RayCollisionTestClass test(ray, &result);
			if (way) {
				Vector3 low(FLT_MAX, FLT_MAX, FLT_MAX), high(-FLT_MAX, -FLT_MAX, -FLT_MAX);
				CHECK(target.Add_Ray_Box(COLLISION_TYPE_0, low, high));
				test.EnoughBelow = test.Entry_Fraction(low, high);
			}
			RenderObjClass *first = NULL;
			for (RenderObjClass *object : walls) {
				if (test.Is_Enough()) { ++settled; break; }
				if (Hits(object, ray, &result)) first = object;
				if (result.StartBad) break;
			}
			answer[way] = result.Fraction == 1.0f || first == body;
		}
		CHECK(answer[0] == answer[1]);
		++answers[answer[0]];
		for (RenderObjClass *object : walls) delete object;
	}
	std::printf("counts part_hits=%u entered=%u missed=%u started_inside=%u blocked=%u seen=%u settled=%u\n",
		hits, entered, missed, started_inside, answers[0], answers[1], settled);
	CHECK(hits > 100000 && entered > 100000 && missed > 10000 && started_inside > 10000);
	CHECK(answers[0] > 20000 && answers[1] > 20000 && settled > 20000);

	// Parts without a proven box keep the original search.
	{
		HLodClass model;
		MeshClass mesh;
		mesh.points.assign(3, Vector3(0, 0, 0));
		model.Lod[0].parts.push_back({ &mesh });
		Vector3 low(FLT_MAX, FLT_MAX, FLT_MAX), high(-FLT_MAX, -FLT_MAX, -FLT_MAX);
		CHECK(model.Add_Ray_Box(COLLISION_TYPE_0, low, high));
		for (int flag : { MeshModelClass::ALIGNED, MeshModelClass::ORIENTED, MeshModelClass::SKIN }) {
			mesh.model.flags = flag;
			CHECK(!model.Add_Ray_Box(COLLISION_TYPE_0, low, high));
		}
		CHECK(model.Add_Ray_Box(COLLISION_TYPE_1, low, high));  // no such part is asked
		mesh.model.flags = 0;
		mesh.tm[0][0] = 2.0f;
		CHECK(!model.Add_Ray_Box(COLLISION_TYPE_0, low, high));
		OBBoxRenderObjClass box;
		box.box = OBBoxClass(Vector3(0, 0, 0), Vector3(1, 1, 1));
		box.box.Basis[0][1] = 0.5f;
		model.Lod[0].parts[0].Model = &box;
		CHECK(!model.Add_Ray_Box(COLLISION_TYPE_0, low, high));
		OtherClass other;
		model.Lod[0].parts[0].Model = &other;
		CHECK(!model.Add_Ray_Box(COLLISION_TYPE_0, low, high));
	}

	// The switch.
	for (unsigned digit = 0; digit <= RAY_OPTIONS_ALL; ++digit) {
		const char value[9] = { 'R', 'V', 'R', 'Y', '1', ' ', static_cast<char>('0' + digit), '\n', 0 };
		CHECK(Renegade_Ray_Options_Parse(value, 8, RAY_OPTIONS_ALL) == digit);
	}
	for (const char *value : { "", "RVRY1 0", "RVRY1 0\r\n", "RVRY1 9\n", "RVRY1 x\n", "RVRY2 0\n", "RVRY1 00\n" })
		CHECK(Renegade_Ray_Options_Parse(value, strlen(value), RAY_OPTIONS_ALL) == RAY_OPTIONS_ALL);
	CHECK(Renegade_Ray_Options_Read("no-such-file.flag", RAY_OPTIONS_ALL) == RAY_OPTIONS_ALL);
	std::puts("PASS");
	return 0;
}
