// Runs the original Phys3Class contact code from two source trees side by side:
// the untouched release and the staged port. The world is made of axis-aligned
// boxes and slanted walls; only the scene query is a stand-in.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

struct Vector3 {
	float X, Y, Z;
	Vector3() : X(0), Y(0), Z(0) {}
	Vector3(float x, float y, float z) : X(x), Y(y), Z(z) {}
	void Set(float x, float y, float z) { X = x; Y = y; Z = z; }
	float Length2() const { return X * X + Y * Y + Z * Z; }
	float Length() const { return std::sqrt(Length2()); }
	void Normalize() { float l = Length2(); if (l != 0.0f) { l = 1.0f / std::sqrt(l); X *= l; Y *= l; Z *= l; } }
	Vector3 &operator+=(const Vector3 &v) { X += v.X; Y += v.Y; Z += v.Z; return *this; }
	Vector3 &operator-=(const Vector3 &v) { X -= v.X; Y -= v.Y; Z -= v.Z; return *this; }
	Vector3 &operator*=(float f) { X *= f; Y *= f; Z *= f; return *this; }
	static float Dot_Product(const Vector3 &a, const Vector3 &b) { return a.X * b.X + a.Y * b.Y + a.Z * b.Z; }
	static void Subtract(const Vector3 &a, const Vector3 &b, Vector3 *c) { c->Set(a.X - b.X, a.Y - b.Y, a.Z - b.Z); }
};
inline Vector3 operator+(Vector3 a, const Vector3 &b) { return a += b; }
inline Vector3 operator-(Vector3 a, const Vector3 &b) { return a -= b; }
inline Vector3 operator*(Vector3 a, float f) { return a *= f; }
inline Vector3 operator*(float f, Vector3 a) { return a *= f; }
inline Vector3 operator/(Vector3 a, float f) { return a *= 1.0f / f; }

struct WWMath {
	static float Sqrt(float f) { return std::sqrt(f); }
	static float Min(float a, float b) { return a < b ? a : b; }
};
#define WWMATH_EPSILON 0.0001f
#define WWPROFILE(x)
#define VERBOSE_LOG(x)
#define WWASSERT(x) assert(x)
#define DEBUG_RENDER_VECTOR(a, b, c)
#define W3D_MESH_FLAG_SHATTERABLE 1

struct Box { Vector3 Center, Extent; };
typedef Box AABoxClass;
typedef int CollisionReactionType;
enum { COLLISION_REACTION_DEFAULT = 0, COLLISION_REACTION_NO_BOUNCE = 1, COLLISION_TYPE_PHYSICAL = 1, ASLEEP = 1 };
struct RenderObjClass { enum { CLASSID_MESH = 1 }; int Class_ID() { return 0; } };
struct MeshClass : RenderObjClass { int Get_W3D_Flags() { return 0; } int Is_Not_Hidden_At_All() { return 0; } };

#define BODY \
struct Phys3Class; \
struct PhysClass { virtual ~PhysClass() {} virtual Phys3Class *As_Phys3Class() { return nullptr; } \
	virtual int Collision_Occurred(const struct CollisionEventClass &) { return 0; } }; \
struct CollisionEventClass { PhysClass *OtherObj; }; \
struct Obstacle : PhysClass { Box box; bool slope = false; Vector3 normal; float distance = 0; }; \
struct CastResultStruct { float Fraction = 1; Vector3 Normal; bool StartBad = false; int SurfaceType = 0; \
	void Reset() { *this = CastResultStruct(); } }; \
struct PhysAABoxCollisionTestClass { Box box; Vector3 move; CastResultStruct *Result; PhysClass *CollidedPhysObj = nullptr; \
	RenderObjClass *CollidedRenderObj = nullptr; \
	PhysAABoxCollisionTestClass(const Box &b, const Vector3 &m, CastResultStruct *r, int, int = 0) : box(b), move(m), Result(r) {} \
	void Translate(const Vector3 &t) { box.Center += t; } }; \
struct PhysicsSceneClass { std::vector<Obstacle> solid; std::vector<Phys3Class *> bodies; \
	static PhysicsSceneClass *Get_Instance() { static PhysicsSceneClass scene; return &scene; } \
	void Cast_AABox(PhysAABoxCollisionTestClass &test); \
	void Shatter_Mesh(MeshClass *, const Vector3 &, const Vector3 &, const Vector3 &) {} }; \
struct ObserverStub { void Object_Shattered_Something(PhysClass *, PhysClass *, int) {} }; \
enum { USER_OVERRIDE, BALLISTIC_MOVE, SLIDE_MOVE, NORMAL_MOVE, COLLIDE_MOVE }; \
struct Phys3Class : PhysClass { \
	struct { Vector3 Position, Velocity; } State; \
	struct GroundStateStruct { bool OnGround = true; Vector3 Normal = Vector3(0, 0, 1); \
		void Init_From_Collision_Result(const PhysAABoxCollisionTestClass &test, float) { \
			OnGround = test.Result->Fraction < 1.0f; if (OnGround) Normal = test.Result->Normal; } } GroundState; \
	bool OnGround = true, InCollision = false, JustJumped = false, asleep = false; int ignore = 0, MoveMode = NORMAL_MOVE; \
	float Mass = 1, SlideNormalZ = std::cos(0.7853982f), SlideAngleTan = 1.0f; ObserverStub *Observer = nullptr; \
	int Controller = 1; Vector3 speed; \
	Phys3Class *As_Phys3Class() override { return this; } \
	const Vector3 &Get_Position() const { return State.Position; } float Get_Mass() { return Mass; } \
	int Get_Collision_Group() { return 0; } void Set_Flag(int, bool on) { asleep = on; } bool Get_Flag(int) { return asleep; } \
	void Inc_Ignore_Counter() { ++ignore; } void Dec_Ignore_Counter() { --ignore; } \
	void Invalidate_Ground_State() {} void Add_Animation_Move(const Vector3 &) {} void Update_Transform(bool) {} \
	void Update_Cull_Box() {} void Link_To_Carrier(PhysClass *, RenderObjClass * = nullptr) {} \
	void Compute_WS_Collision_Box(decltype(State) &s, Box *box) { *box = Bounds(s.Position); } \
	static Box Bounds(const Vector3 &p) { return Box{p + Vector3(0, 0, 0.9f), Vector3(0.275f, 0.275f, 0.9f)}; } \
	void Compute_Desired_Move_Vector(const GroundStateStruct &, float dt, Vector3 *move) { *move = speed * dt; } \
	bool Collide_Move(const Vector3 &, float); bool Normal_Move(const GroundStateStruct &, float); \
	bool Apply_Move(const Vector3 &, float, bool allow_sliding = true, bool allow_stepping = false, bool stop_on_walkable = false); \
	void Snap_To_Ground(const Vector3 &, bool); void Clip_Move(const Vector3 *, int, Vector3 *); }; \
typedef Phys3Class HumanPhysClass; \
void PhysicsSceneClass::Cast_AABox(PhysAABoxCollisionTestClass &test) { \
	auto check = [&test](const Box &b, PhysClass *obj) { \
		float enter = -1e9f, leave = 1e9f; Vector3 normal; \
		const float c[3] = {b.Center.X - test.box.Center.X, b.Center.Y - test.box.Center.Y, b.Center.Z - test.box.Center.Z}; \
		const float e[3] = {b.Extent.X + test.box.Extent.X, b.Extent.Y + test.box.Extent.Y, b.Extent.Z + test.box.Extent.Z}; \
		const float m[3] = {test.move.X, test.move.Y, test.move.Z}; \
		for (int axis = 0; axis < 3; ++axis) { \
			if (m[axis] == 0) { if (std::fabs(c[axis]) >= e[axis]) return; continue; } \
			float t0 = (c[axis] - e[axis]) / m[axis], t1 = (c[axis] + e[axis]) / m[axis]; if (t0 > t1) std::swap(t0, t1); \
			if (t0 > enter) { enter = t0; const float s = m[axis] > 0 ? -1.0f : 1.0f; \
				normal = Vector3(axis == 0 ? s : 0, axis == 1 ? s : 0, axis == 2 ? s : 0); } \
			if (t1 < leave) leave = t1; } \
		if (enter >= leave || leave <= 0 || enter >= 1) return; \
		if (enter < 0) { test.Result->StartBad = true; test.CollidedPhysObj = obj; return; } \
		if (enter < test.Result->Fraction) { test.Result->Fraction = enter; test.Result->Normal = normal; test.CollidedPhysObj = obj; } }; \
	auto check_slope = [&test](Obstacle &o) { \
		const float reach = std::fabs(o.normal.X) * test.box.Extent.X + std::fabs(o.normal.Y) * test.box.Extent.Y + \
			std::fabs(o.normal.Z) * test.box.Extent.Z; \
		const float height = Vector3::Dot_Product(o.normal, test.box.Center) - o.distance - reach; \
		const float fall = -Vector3::Dot_Product(o.normal, test.move); \
		if (height < 0) { test.Result->StartBad = true; test.CollidedPhysObj = &o; return; } \
		if (fall > 0 && height < fall * test.Result->Fraction) { \
			test.Result->Fraction = height / fall; test.Result->Normal = o.normal; test.CollidedPhysObj = &o; } }; \
	for (Obstacle &o : solid) if (o.slope) check_slope(o); else check(o.box, &o); \
	for (Phys3Class *b : bodies) if (!b->ignore) check(Phys3Class::Bounds(b->State.Position), b); }

namespace release {
BODY
#include "release_phys3.inc"
#include "scenarios.inc"
}
namespace port {
BODY
#include "port_phys3.inc"
#include "scenarios.inc"
}

int main(int argc, char **argv)
{
	const bool report = argc > 1 && !std::strcmp(argv[1], "report");
	// 16 and 17 ms steps must stay bit-identical to the release.
	for (float dt : {0.016f, 0.017f, 1.0f / 60.0f, 0.001f}) {
		std::mt19937 a(7), b(7);
		for (int n = 0; n < 60; ++n) assert(release::Random_Run(a, dt) == port::Random_Run(b, dt));
	}
	for (int ms : {16, 25, 33, 40, 50, 66}) {
		const float dt = ms / 1000.0f;
		const float old_gap = release::Worst_Wall_Gap(dt), gap = port::Worst_Wall_Gap(dt);
		const int old_climbed = release::Stairs_Climbed(dt), climbed = port::Stairs_Climbed(dt);
		const int old_stuck = release::Escorts_Stuck(dt), stuck = port::Escorts_Stuck(dt);
		std::printf("%2d ms: wall gap %.3f -> %.3f m, stair runs finished %d -> %d of 40, escorts stuck %d -> %d of 121\n",
			ms, old_gap, gap, old_climbed, climbed, old_stuck, stuck);
		if (report) continue;
		if (ms == 16) {
			assert(old_gap == gap && old_climbed == climbed && old_stuck == stuck);
			assert(climbed == 40);
		} else {
			assert(gap < 0.115f && climbed == 40);
			// Some places hold an escort at 60 fps too. Long steps may add few to those.
			assert(stuck < old_stuck && stuck * 2 <= std::max(old_stuck, 24));
		}
	}
	if (!report) {
		// The release loses the reach that a slow frame should not cost.
		assert(release::Worst_Wall_Gap(0.050f) > 0.25f);
		assert(release::Stairs_Climbed(0.066f) == 0);
	}
	std::puts("long-step contact PASS");
}
