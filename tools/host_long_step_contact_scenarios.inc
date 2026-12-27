// Included once per source tree, after that tree's Phys3Class contact code.
inline void Solid(float x0, float y0, float z0, float x1, float y1, float z1)
{
	Obstacle o;
	o.box = Box{Vector3((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2), Vector3((x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2)};
	PhysicsSceneClass::Get_Instance()->solid.push_back(o);
}

inline void Slope(const Vector3 &normal, float distance)
{
	Obstacle o;
	o.slope = true;
	o.normal = normal;
	o.distance = distance;
	PhysicsSceneClass::Get_Instance()->solid.push_back(o);
}

inline void Reset_World(std::vector<Phys3Class *> bodies)
{
	PhysicsSceneClass::Get_Instance()->solid.clear();
	PhysicsSceneClass::Get_Instance()->bodies = bodies;
	Solid(-50, -50, -1, 50, 50, 0);
}

inline void Walk(Phys3Class &body, float dt)
{
	body.Normal_Move(body.GroundState, dt);
	body.MoveMode = NORMAL_MOVE;
}

// Farthest distance from a wall at which a 6 m/s character ends its approach.
inline float Worst_Wall_Gap(float dt)
{
	float worst = 0;
	for (int n = 0; n < 100; ++n) {
		Phys3Class walker;
		Reset_World({&walker});
		Solid(3, -5, 0, 4, 5, 3);
		walker.State.Position = Vector3(n * 0.01f, 0, 0.02f);
		walker.speed = Vector3(6, 0, 0);
		for (float t = 0; t < 2; t += dt) Walk(walker, dt);
		worst = std::max(worst, 3 - 0.275f - walker.State.Position.X);
	}
	return worst;
}

// 0.2 m risers and 0.28 m treads, both within the 0.25 m step height.
inline int Stairs_Climbed(float dt)
{
	int finished = 0;
	for (int n = 0; n < 40; ++n) {
		Phys3Class walker;
		Reset_World({&walker});
		for (int s = 0; s < 15; ++s) Solid(2 + s * 0.28f, -5, 0, 20, 5, (s + 1) * 0.2f);
		walker.State.Position = Vector3(n * 0.025f, 0, 0.02f);
		walker.speed = Vector3(6, 0, 0);
		for (float t = 0; t < 4; t += dt) Walk(walker, dt);
		finished += walker.State.Position.X > 7;
	}
	return finished;
}

// The second M11 silo lift as measured in the running mission: the idle player has
// been pushed up to the wall and the escort steers past him. Counts the escorts out
// of 121 nearby places that are still beside him after six seconds.
inline int Escorts_Stuck(float dt)
{
	int stuck = 0;
	for (int n = 0; n < 121; ++n) {
		Phys3Class player, escort;
		Reset_World({&player, &escort});
		Slope(Vector3(0.70710678f, -0.70710678f, 0), -34.118f);
		Solid(-9, 30, 0, -6.983f, 50, 3);
		Solid(-9, 41.143f, 0, -6.80f, 50, 3);
		player.State.Position = Vector3(-6.5997f, 40.8578f, 0.008f);
		escort.State.Position = Vector3(-6.0011f + (n % 11) * 0.02f, 40.4278f + (n / 11) * 0.02f, 0.020f);
		escort.speed = Vector3(-3.502f, -4.872f, 0);
		for (float t = 0; t < 6 && escort.State.Position.Y > 39.5f; t += dt) Walk(escort, dt);
		stuck += escort.State.Position.Y > 39.5f;
	}
	return stuck;
}

inline std::vector<float> Random_Run(std::mt19937 &random, float dt)
{
	auto pick = [&random](float a, float b) { return a + (b - a) * (random() % 100000) / 100000.0f; };
	Phys3Class one, two;
	Reset_World({&one, &two});
	for (int n = 0; n < 8; ++n) {
		const float x = pick(-3, 3), y = pick(-3, 3);
		if (std::fabs(x) < 0.9f && std::fabs(y) < 0.9f) continue;
		Solid(x - 0.4f, y - 0.4f, 0, x + 0.4f, y + 0.4f, pick(0.1f, 2));
	}
	one.State.Position = Vector3(-0.3f, 0, 0.02f);
	two.State.Position = Vector3(0.3f, 0, 0.02f);
	std::vector<float> path;
	for (int n = 0; n < 200; ++n) {
		if (n % 20 == 0) {
			one.speed = Vector3(pick(-8, 8), pick(-8, 8), 0);
			two.speed = Vector3(pick(-8, 8), pick(-8, 8), 0);
		}
		for (Phys3Class *body : {&one, &two}) {
			Walk(*body, dt);
			path.insert(path.end(), {body->State.Position.X, body->State.Position.Y, body->State.Position.Z});
		}
	}
	return path;
}
