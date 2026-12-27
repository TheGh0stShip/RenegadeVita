// Runs the original HumanPhysClass::Ballistic_Move from two source trees: the
// untouched release and the staged port. Nothing is in the way of the jump.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>

struct Vector3 {
	float X, Y, Z;
	Vector3(float x = 0, float y = 0, float z = 0) : X(x), Y(y), Z(z) {}
	float Length2() const { return X * X + Y * Y + Z * Z; }
	float Length() const { return std::sqrt(Length2()); }
	void Rotate_Z(float a) {
		const float x = X, y = Y;
		X = std::cos(a) * x - std::sin(a) * y;
		Y = std::sin(a) * x + std::cos(a) * y;
	}
};
struct PhysicsConstants { static Vector3 GravityAcceleration; };
Vector3 PhysicsConstants::GravityAcceleration(0, 0, -9.8f);
struct ControllerStub { Vector3 move; const Vector3 &Get_Move_Vector() const { return move; } };
#define WWPROFILE(x)
#define VERBOSE_LOG(x)

#define BODY \
struct HumanPhysClass { \
	struct { Vector3 Position, Velocity; } State; \
	ControllerStub stick; ControllerStub *Controller = &stick; \
	float GravScale = 1, NormSpeed = 6, Heading = 0.4f; bool IsAIControlledJump = false; \
	bool Is_In_Contact() { return false; } \
	bool Apply_Move(const Vector3 &m, float) { \
		State.Position.X += m.X; State.Position.Y += m.Y; State.Position.Z += m.Z; return true; } \
	bool Ballistic_Move(float dt); }; \
/* Ground covered by a jump from a standstill with the stick held, 5 m/s upwards. */ \
inline float Standing_Jump(float dt, float stick = 1, bool scripted = false) { \
	HumanPhysClass man; man.State.Velocity.Z = 5; man.stick.move = Vector3(stick, 0, 0); man.IsAIControlledJump = scripted; \
	Vector3 before; \
	do { before = man.State.Position; man.Ballistic_Move(dt); \
		assert(std::hypot(man.State.Velocity.X, man.State.Velocity.Y) < 6.001f); } while (man.State.Position.Z > 0); \
	const float part = before.Z / (before.Z - man.State.Position.Z); \
	return std::hypot(before.X + part * (man.State.Position.X - before.X), before.Y + part * (man.State.Position.Y - before.Y)); }

namespace release {
#include "release_air.inc"
}
namespace port {
#include "port_air.inc"
}

int main(int argc, char **)
{
	for (float dt : {0.001f, 0.016f, 1.0f / 60.0f, 0.017f})
		for (float stick : {1.0f, 0.5f, -0.3f}) assert(release::Standing_Jump(dt, stick) == port::Standing_Jump(dt, stick));
	const float reference = release::Standing_Jump(1.0f / 60.0f);
	for (int ms : {16, 25, 33, 40, 50, 66}) {
		const float dt = ms / 1000.0f, before = release::Standing_Jump(dt), after = port::Standing_Jump(dt);
		std::printf("%2d ms: jump from a standstill %.2f -> %.2f m\n", ms, before, after);
		if (argc == 1) assert(std::fabs(after - reference) < 0.1f * reference);
		assert(port::Standing_Jump(dt, 1, true) == 0);	// a path jump keeps its own arc
	}
	assert(release::Standing_Jump(0.050f) < 0.85f * reference);
	std::puts("air steering PASS");
}
