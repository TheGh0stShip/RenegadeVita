"""Escorted people do not wait for a sleeping soldier for good.

A walking soldier lets another one with a lower number and an unfinished order
go first. Soldiers out of the player's sight sleep and never go, so an escorted
person who does not sleep stood beside them for the rest of the mission. The
staged Is_Soldier_Blocked is compiled here and walked through these meetings. It
is a deliberate difference from the original: enemies wait as they always did.
"""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'staging/combat/soldier.cpp'
HEADER = ROOT / 'staging/combat/soldier.h'

MOCK = r'''
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
#include "renegade_sleeping_blocker.h"
typedef uint32_t uint32;
struct Vector3 {
	float X, Y, Z;
	Vector3(float x = 0, float y = 0, float z = 0) : X(x), Y(y), Z(z) {}
	float Length() const { return std::sqrt(X * X + Y * Y + Z * Z); }
};
inline Vector3 operator+(const Vector3 &a, const Vector3 &b) { return Vector3(a.X + b.X, a.Y + b.Y, a.Z + b.Z); }
inline Vector3 operator-(const Vector3 &a, const Vector3 &b) { return Vector3(a.X - b.X, a.Y - b.Y, a.Z - b.Z); }
struct AABoxClass { Vector3 Center, Extent; AABoxClass(const Vector3 &c, const Vector3 &e) : Center(c), Extent(e) {} };
struct CollisionMath {
	enum { OUTSIDE, OVERLAPPED };
	static int Overlap_Test(const AABoxClass &a, const AABoxClass &b) {
		const Vector3 d = a.Center - b.Center;
		return std::fabs(d.X) > a.Extent.X + b.Extent.X || std::fabs(d.Y) > a.Extent.Y + b.Extent.Y ||
			std::fabs(d.Z) > a.Extent.Z + b.Extent.Z ? OUTSIDE : OVERLAPPED;
	}
};
struct TimeManager { static float Get_Frame_Seconds() { return Frame; } static float Frame; };
float TimeManager::Frame = 0.0f;
struct SoldierGameObj;
struct Parameters { Vector3 MoveLocation; float MoveArrivedDistance = 0.8f; };
struct ActionClass {
	Parameters Order;
	bool Active = true;
	bool Is_Acting() { return Active; }
	bool Is_Busy() { return false; }
	Parameters &Get_Parameters() { return Order; }
};
struct PhysicalGameObj {
	virtual ~PhysicalGameObj() {}
	SoldierGameObj *As_SoldierGameObj(); SoldierGameObj *As_SmartGameObj();
	virtual uint32 Get_ID() = 0; virtual void Get_Position(Vector3 *) = 0; virtual bool Is_Hibernating() = 0;
};
struct CombatPhysObserverClass { PhysicalGameObj *Object; PhysicalGameObj *As_PhysicalGameObj() { return Object; } };
struct PhysClass { CombatPhysObserverClass Observer; bool As_HumanPhysClass() { return true; } CombatPhysObserverClass *Get_Observer() { return &Observer; } };
struct NonRefPhysListClass { std::vector<PhysClass *> Items; };
struct NonRefPhysListIterator {
	NonRefPhysListClass *List; size_t At = 0;
	NonRefPhysListIterator(NonRefPhysListClass *list) : List(list) {}
	void First() { At = 0; } bool Is_Done() { return At >= List->Items.size(); } void Next() { ++At; }
	PhysClass *Peek_Obj() { return List->Items[At]; }
};
std::vector<PhysClass *> World;
struct PhysicsSceneClass {
	static PhysicsSceneClass *Get_Instance() { static PhysicsSceneClass scene; return &scene; }
	void Collect_Objects(const AABoxClass &, bool, bool, NonRefPhysListClass *list) { list->Items = World; }
};
#define IS_SOLOPLAY true
#define COMBAT_STAR Star
extern SoldierGameObj *Star;
struct SoldierGameObj : PhysicalGameObj {
	uint32 ID; Vector3 Position; bool Asleep = false, Human = false, Enemy = false; ActionClass Action; PhysClass Body;
	RenegadeSleepingBlocker SleepingBlocker;
	bool Extra = false;
	SoldierGameObj(uint32 id, const Vector3 &at, const Vector3 &goal) : ID(id), Position(at) {
		Action.Order.MoveLocation = goal; Body.Observer.Object = this; World.push_back(&Body);
	}
	ActionClass *Get_Action() { return &Action; }
	bool Is_Destroyed() { return false; } bool Is_Human_Controlled() { return Human; }
	uint32 Get_ID() { return ID; } void Get_Position(Vector3 *at) { *at = Position; }
	bool Is_Hibernating() { return Asleep; }
	bool Is_Enemy(SoldierGameObj *) { return Enemy; }
	bool Is_Soldier_Blocked(const Vector3 &curr_pos);
};
SoldierGameObj *Star = nullptr;
#define RENEGADE_A4_ORIGINAL_FRONTEND 1
#define RENEGADE_VITA_M00_DEMO 0
namespace RenegadeMatchBots {
struct Session {
	static bool Enabled;
	static bool Active() { return Enabled; }
	static bool Owns(SoldierGameObj *actor) { return actor->Extra; }
};
bool Session::Enabled = false;
}
SoldierGameObj *PhysicalGameObj::As_SoldierGameObj() { return static_cast<SoldierGameObj *>(this); }
SoldierGameObj *PhysicalGameObj::As_SmartGameObj() { return static_cast<SoldierGameObj *>(this); }
'''

PLAY = r'''
// Seconds until he may walk, or -1.
static float Wait(SoldierGameObj &walker, float limit) {
	for (float t = 0.0f; t < limit; t += TimeManager::Frame)
		if (!walker.Is_Soldier_Blocked(walker.Position)) return t;
	return -1.0f;
}

static void Walk_East(SoldierGameObj &walker, float metres) {
	for (float gone = 0.0f; gone < metres; gone += 0.2f) {
		assert(!walker.Is_Soldier_Blocked(walker.Position));
		walker.Position.X += 0.2f;
	}
}

static void Meetings(float frame) {
	TimeManager::Frame = frame;
	const Vector3 far_away(100, 0, 0);
	SoldierGameObj player(1, Vector3(0, 0, 50), Vector3(0, 0, 50));
	Star = &player;
	World.clear();
	SoldierGameObj escorted(2000010, Vector3(0, 0, 0), far_away);
	assert(!escorted.Is_Soldier_Blocked(escorted.Position));

	// Somebody awake goes first, for as long as it takes.
	SoldierGameObj guard(1101818, Vector3(1, 0, 0), Vector3(50, 0, 0));
	assert(Wait(escorted, 60.0f) < 0.0f);
	// He falls asleep there: the long wait already counts.
	guard.Asleep = true;
	assert(Wait(escorted, 60.0f) == 0.0f);
	// One pause is enough to get past him, and past a second sleeper.
	SoldierGameObj second(1101823, Vector3(3, 0, 0), Vector3(50, 0, 0));
	second.Asleep = true;
	Walk_East(escorted, 8.0f);

	// His way starts with a step out of the sleeper's reach and leads back in,
	// and each new order begins it again: he does not wait anew each time.
	SoldierGameObj stairs(1101826, Vector3(escorted.Position.X + 1.4f, 0, 0), Vector3(50, 0, 0));
	stairs.Asleep = true;
	for (int order = 0; order < 5; ++order) {
		assert(Wait(escorted, 60.0f) == 0.0f);
		escorted.Position.X -= 3.0f;
		assert(Wait(escorted, 60.0f) == 0.0f);
		escorted.Position.X += 3.0f;
	}
	stairs.Position = Vector3(-40, 0, 0);
	for (float t = 0.0f; t < 11.0f; t += frame) assert(!escorted.Is_Soldier_Blocked(escorted.Position));

	// Later a sleeper met on the way holds him for ten seconds again, not longer.
	SoldierGameObj third(1101824, Vector3(escorted.Position.X + 1, 0, 0), Vector3(50, 0, 0));
	third.Asleep = true;
	const float waited = Wait(escorted, 60.0f);
	assert(waited > 9.0f && waited < 11.0f);
	// Awake again he has the right of way back.
	third.Asleep = false;
	assert(Wait(escorted, 60.0f) < 0.0f);
	// With one sleeping and one awake in the way he waits for the second.
	SoldierGameObj fourth(1101825, third.Position, Vector3(50, 0, 0));
	fourth.Asleep = true;
	assert(Wait(escorted, 60.0f) < 0.0f);
	third.Position = Vector3(-40, 0, 0);
	assert(Wait(escorted, 60.0f) == 0.0f);

	// An enemy of the player, or anybody while there is no player, waits for a
	// sleeper as long as in the original.
	third.Position = fourth.Position;
	third.Asleep = true;
	escorted.Position.X += 0.5f;
	escorted.Enemy = true;
	assert(Wait(escorted, 60.0f) < 0.0f);
	escorted.Enemy = false;
	Star = nullptr;
	assert(Wait(escorted, 60.0f) < 0.0f);
	Star = &player;
	assert(Wait(escorted, 60.0f) == 0.0f);
	third.Position = Vector3(-40, 0, 0);

	// The lower number never waited, nor does anybody for the one who arrived.
	assert(!third.Is_Soldier_Blocked(third.Position));
	World.clear();
	SoldierGameObj other(2000010, Vector3(0, 0, 0), far_away);
	SoldierGameObj arrived(1101818, Vector3(1, 0, 0), Vector3(1, 0, 0));
	assert(!other.Is_Soldier_Blocked(other.Position));
}

static void Practice() {
	World.clear();
	const Vector3 goal(30, 0, 0);
	SoldierGameObj driver(20, Vector3(0, 0, 0), goal);
	SoldierGameObj idle(10, Vector3(1.7f, 0.4f, 0), goal);
	Star = &driver;
	driver.Extra = idle.Extra = true;
	idle.Action.Active = false;
	assert(driver.Is_Soldier_Blocked(driver.Position));
	RenegadeMatchBots::Session::Enabled = true;
	assert(!driver.Is_Soldier_Blocked(driver.Position));
	idle.Action.Active = true;
	assert(driver.Is_Soldier_Blocked(driver.Position));
	idle.Action.Active = false;
	idle.Extra = false;
	assert(driver.Is_Soldier_Blocked(driver.Position));
	idle.Extra = true;
	driver.Extra = false;
	assert(driver.Is_Soldier_Blocked(driver.Position));
	RenegadeMatchBots::Session::Enabled = false;
	Star = nullptr;
	World.clear();
}

static void Switch() {
	assert(Renegade_Sleeping_Blocker_Parse("RVSB1 0\n", 8) == 0);
	assert(Renegade_Sleeping_Blocker_Parse("RVSB1 1\n", 8) == 1);
	for (const char *bad : {"RVSB1 0", "RVSB1 2\n", "RVSB2 0\n", "RVSB1 0\n\n", ""})
		assert(Renegade_Sleeping_Blocker_Parse(bad, strlen(bad)) == -1);
	const char *source = "";
	assert(Renegade_Sleeping_Blocker_Read("none.flag", &source) && !strcmp(source, "default"));
	const struct { const char *text; bool on; const char *source; } files[] = {
		{"RVSB1 0\n", false, "file"}, {"RVSB1 1\n", true, "file"}, {"RVSB1 0\r\n", true, "malformed"}};
	for (const auto &entry : files) {
		FILE *file = fopen("one.flag", "wb");
		assert(file != nullptr);
		fputs(entry.text, file);
		fclose(file);
		assert(Renegade_Sleeping_Blocker_Read("one.flag", &source) == entry.on && !strcmp(source, entry.source));
	}
}

int main() {
	Switch();
	Meetings(0.016f);
	Meetings(0.033f);
	Meetings(0.05f);
	Practice();
	puts("ok");
}
'''


def blocked_rule():
    """The staged source without Is_Soldier_Blocked, and that function."""
    source = SOURCE.read_text(errors='replace')
    start = source.index('bool\tSoldierGameObj::Is_Soldier_Blocked')
    end = source.index('\n}\n', start) + 3
    return source[:start] + source[end:], source[start:end]


class SleepingSoldierInTheWayTest(unittest.TestCase):
    def test_meetings(self):
        body = blocked_rule()[1]
        with tempfile.TemporaryDirectory() as folder:
            unit = Path(folder) / 'meetings.cpp'
            unit.write_text(MOCK + body + PLAY)
            program = Path(folder) / 'meetings'
            subprocess.run(['g++', '-std=c++17', '-fsanitize=address,undefined', '-I',
                            str(ROOT / 'port/compatibility/include'), str(unit), '-o', str(program)], check=True)
            self.assertEqual(subprocess.run([str(program)], cwd=folder, check=True, capture_output=True, text=True).stdout, 'ok\n')

    def test_switch_stands_in_the_rule(self):
        # Without it "RVSB1 0" would not bring the original back.
        self.assertIn('!Renegade_Sleeping_Blocker_Enabled ()', blocked_rule()[1])
        self.assertIn('user/config/sleeping-blocker-v1.flag"', (ROOT / 'port/compatibility/include'
                      '/renegade_sleeping_blocker.h').read_text())

    def test_each_soldier_has_his_own_patience(self):
        self.assertEqual(HEADER.read_text(errors='replace').count('RenegadeSleepingBlocker\tSleepingBlocker;'), 1)
        # It is not saved: a loaded game starts the ten seconds again.
        self.assertNotIn('SleepingBlocker', blocked_rule()[0])


if __name__ == '__main__':
    unittest.main()
