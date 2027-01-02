"""Small offline regressions from the Practice and LAN bot runs."""
import unittest

from tools.test_campaign_and_round_binding import ROOT, run_cpp
from tools.test_remote_world import driver_updates, witnessed
from tools.run_match_bot_matrix import result


class MatchBotRegressions(unittest.TestCase):
    def test_two_round_evidence(self):
        def cycle(number):
            return (f"a31.hardware_equivalent_cycle={number}\n"
                    "a31.bots frame=15000 active=12 nod=6 gdi=6\n"
                    "a31.bot_economy=PASS earned=3 paid=3 drove=3 moved=12\n"
                    "a31.bots_server=PASS full=1 valid=1 orders=1 moved=12\n")
        first, second = cycle(1), cycle(2)
        self.assertTrue(result(first + second, "economy", 0)["passed"])
        self.assertFalse(result(first + second, "economy", 1)["passed"])
        for bad in [first, first + first, first + second.replace("15000", "3600"),
                    first + second.replace("PASS", "FAIL"), first + second.replace("active=12", "active=2")]:
            self.assertFalse(result(bad, "economy", 0)["passed"])

    def test_meeting_waypaths(self):
        # Mesa joins two different authored routes. Exercise the staged
        # conversion itself, including the next point after the junction.
        source = (ROOT / "staging/wwphys/Path.cpp").read_text("latin1")
        start = source.index("} else if (waypath_portal != NULL) {")
        end = source.index("} else if (portal->Is_Two_Way_Portal", start)
        run_cpp(r"""
#include <cassert>
#include <cstddef>
#include <vector>

struct WaypathPositionClass {
    int id;
    int Get_Waypath_ID() const { return id; }
};
struct PathfindWaypathPortalClass {
    WaypathPositionClass pos;
    const WaypathPositionClass &Get_Waypath_Pos() { return pos; }
    PathfindWaypathPortalClass *As_PathfindWaypathPortalClass() { return this; }
};
using PathfindPortalClass = PathfindWaypathPortalClass;
struct WaypathClass {
    int count;
    WaypathClass(const WaypathPositionClass &a, const WaypathPositionClass &b)
        : count(a.id && a.id == b.id ? 3 : 0) {}
    int Get_Point_Count() const { return count; }
};
#define REF_PTR_RELEASE(p) delete (p)
void Add_Waypath_Data(std::vector<int> &list, WaypathClass *path, int start, int end) {
    assert(path->count > 0 && start == 0 && end == 2);
    list.push_back(99);
}
struct Point { PathfindPortalClass *m_Portal; };
struct Raw : std::vector<Point> {
    using std::vector<Point>::vector;
    int Count() const { return size(); }
};
std::vector<int> expand(Raw raw_path) {
    std::vector<int> node_list;
    for (int index = 0; index < raw_path.Count(); ++index) {
        bool is_valid = true;
        auto *waypath_portal = raw_path[index].m_Portal;
        if (!waypath_portal) {
""" + source[start:end] + r"""
        }
        if (is_valid) node_list.push_back(index);
    }
    return node_list;
}
int main() {
    PathfindWaypathPortalClass a{{1500020}}, b{{1500032}}, missing{{0}};
    using V = std::vector<int>;
    assert(expand({{&a}, {&b}, {&b}, {nullptr}}) == V({0,99,3}));
    assert(expand({{&a}, {nullptr}, {&b}}) == V({0,1,2}));
    assert(expand({{&missing}, {&missing}}) == V({0,1}));
    assert(expand({{&b}, {&b}, {&a}, {&a}}) == V({99,99}));
}
""")

    def test_dispatch_and_repairs(self):
        # Compile the actual decision functions. Positions are last-review
        # samples. There is no mock navigation or world simulation here.
        source = (ROOT / "port/platform/renegade_match_bots.cpp").read_text()

        def part(first, after):
            start = source.index(first)
            return source[start:source.index(after, start)]

        run_cpp(r"""
#include <cassert>
#include <initializer_list>
struct Vector3 {
    float X, Y, Z;
    Vector3 operator-(Vector3 v) const { return {X-v.X, Y-v.Y, Z-v.Z}; }
    float Length2() const { return X*X + Y*Y + Z*Z; }
};
namespace BC {
    enum Kind { TYPE_NONE=-1, TYPE_SOLDIER_FACTORY, TYPE_VEHICLE_FACTORY, TYPE_REFINERY,
                TYPE_POWER_PLANT, TYPE_BASE_DEFENSE, TYPE_COUNT };
}
using Kind = BC::Kind;
struct Trail {};
""" + part("enum class Role", "// Some purchase rooms") +
                part("struct Member {", "bool Regular(") + part("void Consider(", "void Announce(") + r"""
struct Director {
    Member members[24];
    Team teams[2];
    void Dispatch(int, float);
    const Goal *Repair(Member &, float);
};
""" + part("void Director::Dispatch(", "bool Director::Visit(") +
                part("const Goal *Director::Repair(", "\n}\n") + r"""
}
int main() {
    Status health;
    assert(!health.Hit(12, 500, 1));
    assert(health.Hit(12, 460, 2));
    assert(health.Hit(12, 500, 4));
    assert(!health.Hit(12, 500, 11));
    assert(!health.Hit(13, 80, 12));
    Director d;
    auto &t = d.teams[0];
    auto &m = d.members;
    for (int i = 0; i < 10; ++i) {
        m[i].team = i == 8 ? 1 : 0;
        m[i].seen = i == 9 ? 0 : 10;
        m[i].available = i != 1;
        m[i].position.X = i > 7 ? 0.0f : float(i * 5);
    }
    m[0].role = Role::Engineer;
    Goal one{37, BC::TYPE_VEHICLE_FACTORY, {0,0,0}, 0.3f, 0.3f};
    Goal two{62, BC::TYPE_REFINERY, {40,0,0}, 0.2f, 0.2f};
    t.damaged = 2;
    t.repairs[0] = one;
    t.repairs[1] = two;
    Alarm(t, two, 3);
    Alarm(t, one, 4);
    d.Dispatch(0, 10);
    assert(!m[0].duty && !m[1].duty && !m[8].duty && !m[9].duty);
    assert(m[2].duty == 37 && m[3].duty == 37);
    assert(!m[4].duty && !m[5].duty && m[6].duty == 62 && m[7].duty == 62);
    t.defend.loss = .8f;
    d.Dispatch(0, 11);
    for (int i = 2; i < 6; ++i) assert(m[i].duty == 37);
    assert(!m[6].duty && !m[7].duty);
    t.defend = t.other = Goal{};
    d.Dispatch(0, 12);
    for (const auto &bot : m) assert(!bot.duty);
    assert(d.Repair(m[0], 10)->id == 37);
    assert(d.Repair(m[1], 11)->id == 62);
    t.repairs[0].urgency = .1f;
    assert(d.Repair(m[0], 13)->id == 37);
    assert(d.Repair(m[0], 24)->id == 62);
}
""")

    def test_urgent_calls_do_not_increase_long_term_rate(self):
        source = (ROOT / "port/platform/renegade_match_bots.cpp").read_text()

        def part(first, after):
            start = source.index(first)
            return source[start:source.index(after, start)]

        run_cpp(r"""
#include <cassert>
struct Vector3 { float X, Y, Z; };
namespace BC {
    enum Kind { TYPE_NONE=-1, TYPE_SOLDIER_FACTORY, TYPE_VEHICLE_FACTORY,
                TYPE_REFINERY, TYPE_POWER_PLANT, TYPE_BASE_DEFENSE, TYPE_COUNT };
}
using Kind = BC::Kind;
namespace WWMath { float Max(float a, float b) { return a > b ? a : b; } }
struct WideStringClass { void Format(const wchar_t *, const wchar_t *, const wchar_t *) {} };
enum { TEXT_MESSAGE_TEAM = 2 };
int sent;
struct cScTextObj {
    void Init(WideStringClass &, int type, bool admin, int sender) {
        assert(type == TEXT_MESSAGE_TEAM && !admin && sender == -2);
        ++sent;
        delete this;
    }
};
""" + part("enum Order", "// SoldierObserver") +
                part("struct Goal {", "// Some purchase rooms") +
                part("void Announce(", "bool Engaged(") + r"""
int main() {
    Team t;
    Goal goal{9, BC::TYPE_POWER_PLANT};
    Announce(t, -2, Assault, goal, 0);
    assert(sent == 0);
    t.listeners = true;
    Announce(t, -2, Assault, goal, 0);
    Announce(t, -2, Maintain, goal, 4);
    assert(sent == 1);
    Announce(t, -2, Maintain, goal, 5);
    assert(sent == 2);
    Announce(t, -2, Protect, goal, 29);
    assert(sent == 2);
    Announce(t, -2, Protect, goal, 30);
    assert(sent == 3);
    Announce(t, -2, Assault, goal, 59);
    assert(sent == 3);
    Announce(t, -2, Assault, goal, 60);
    assert(sent == 4);
    goal.kind = BC::TYPE_NONE;
    Announce(t, -2, Protect, goal, 65);
    assert(sent == 5);
    goal.kind = BC::TYPE_COUNT;
    Announce(t, -2, Protect, goal, 150);
    assert(sent == 5);
}
""")

    def test_driver_motion_matches_owner_and_continues(self):
        def sample(side, frame, imports, owner=None):
            return (f"a31.bot_driver frame={frame} team={side} vehicle={50 + side} "
                    f"owner={owner or -5 - side} seat=1 active=1 pos=0,0,0 "
                    f"distance=300 imports={imports} priority=0.0 ms={frame * 1000 // 60}\n")
        host = "".join(sample(side, frame, 0) for side in range(2)
                       for frame in range(30, 841, 30))
        peer = "".join(sample(side, frame, frame // 60) for side in range(2)
                       for frame in range(30, 841, 30))
        self.assertTrue(driver_updates(host, peer)[0])
        self.assertFalse(driver_updates(host, peer.replace("owner=-6", "owner=-8"))[0])
        self.assertFalse(driver_updates(host, peer.replace("seat=1", "seat=0"))[0])
        self.assertFalse(driver_updates(host, peer + sample(0, 1110, 14))[0])
        self.assertFalse(driver_updates(host, peer.split(sample(1, 660, 11))[0])[0])
        self.assertFalse(driver_updates(host, peer + sample(0, 840, 14))[0])
        self.assertFalse(driver_updates(host, peer.replace("imports=14", "imports=12"))[0])
        stale = "".join(sample(side, frame, min(8, frame // 60)) for side in range(2)
                        for frame in range(30, 841, 30))
        self.assertFalse(driver_updates(host, stale)[0])
        self.assertFalse(driver_updates(host, peer + sample(1, 960, 1))[0])

    def test_one_verdict_per_process(self):
        passed = "a31.bot_teamplay=PASS upgraded=3\n"
        self.assertTrue(witnessed(passed, "bot_teamplay", "PASS"))
        for log in ("", passed * 2, "noise " + passed, passed + "a31.bot_teamplay=FAIL\n"):
            self.assertFalse(witnessed(log, "bot_teamplay", "PASS"))
