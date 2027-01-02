"""Small offline regressions from the Practice and LAN bot runs."""
import unittest

from tools.test_campaign_and_round_binding import ROOT, run_cpp
from tools.test_remote_world import driver_updates, witnessed
from tools.run_match_bot_matrix import result


class MatchBotRegressions(unittest.TestCase):
    def test_regroup_budget_contact_and_lost_runner(self):
        run_cpp(r"""
#include <cassert>
#include "renegade_bot_squad.h"
using namespace RenegadeMatchBots;
int main(){
    Squad squad;
    SquadPoint marker, goal{0,0,0};
    bool open=true;
    auto report=[&](int slot,float distance,float t,int target=21){
        return squad.Hold(slot,-2-slot,120+slot,target,{distance,0,0},goal,180,t,marker,[&]{return open;});
    };
    auto prime=[&](){
        squad=Squad{};
        assert(!report(0,95,1) && !report(1,120,1.2f));
        assert(report(0,87,2) && marker.x==87 && squad.Waiting(3));
        assert(report(1,117,2.2f) && marker.x==87);
    };
    prime(); assert(!report(1,91,2.6f) && !squad.Waiting(3));
    prime(); squad.Leave(0,true); assert(!squad.Waiting(3));
    prime(); assert(!report(0,87,2.5f,20) && !squad.Waiting(3));
    prime(); assert(!report(0,87,5.6f) && !squad.Waiting(6));
    prime(); assert(!squad.Waiting(15));
    prime(); assert(!report(0,85,0) && !squad.Waiting(1));
    squad=Squad{};
    open=false; assert(!report(0,94,5) && !report(1,115,5.1f));
    assert(!report(0,85,5.2f) && !squad.Waiting(5.3f));
    open=true; assert(report(0,80,5.4f) && marker.x==80);
    squad.Leave(1,false); assert(!report(0,80,5.8f));
}
""")

    def test_two_round_evidence(self):
        def cycle(number):
            return (f"a31.hardware_equivalent_cycle={number}\n"
                    "a31.practice_team_dialog_confirmed=true\n"
                    "a31.bots frame=15000 active=12 nod=6 gdi=6\n"
                    "a31.bot_economy=PASS earned=3 paid=3 drove=3 moved=12\n"
                    "a31.bots_server=PASS full=1 valid=1 orders=1 moved=12\n")
        first, second = cycle(1), cycle(2)
        self.assertTrue(result(first + second, "economy", 0)["passed"])
        self.assertFalse(result(first + second, "economy", 1)["passed"])
        for bad in [first, first + first, first + second.replace("15000", "3600"),
                    first + second.replace("PASS", "FAIL"), first + second.replace("active=12", "active=2"),
                    first + second.replace("nod=6 gdi=6", "nod=7 gdi=5"),
                    first + second.replace("confirmed=true", "confirmed=false"),
                    first + second.replace("a31.practice_team_dialog_confirmed=true\n", ""),
                    first.split("a31.bots frame=")[0] + second + "a31.bots frame=" + first.split("a31.bots frame=")[1]]:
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

    def test_human_radio_orders(self):
        run_cpp(r"""
#include "renegade_bot_radio.h"
#include <cassert>
using namespace RenegadeMatchBots::Radio;
int main() {
    Caller one{1,103,0,false}, two{2,104,0,false}, changed{1,105,0,false};
    assert(Heard(one, 0, FollowMe) && Heard(one, 0, DefendBase) && Heard(one, 0, NeedsRepairs));
    assert(!Heard(one, 1, FollowMe) && !Heard(one, 0, Affirmative));
    assert(!Heard({-2,55,0,false}, 0, CoverMe));
    assert(!Heard({1,0,0,false}, 0, StandClear) && !Heard(one, 0, CommandCount));
    Escort e[8];
    Listener members[8];
    for (int i=0; i<8; ++i) members[i] = {i < 6, i != 1, float(100 - 10*i), e+i};
    members[3].distance2 = 8100;
    auto result = Follow(members, 8, one, 10, false);
    assert(result.speaker == 5 && result.answer == Affirmative);
    assert(e[4].Of(one) && e[5].Of(one) && !e[2].Active());
    result = Follow(members, 8, one, 20, true);
    assert(e[5].cover && e[4].cover && !e[2].Active());
    assert(Follow(members, 8, two, 21, false).speaker == 2);
    assert(!e[0].Active() && !e[1].Active() && !e[6].Active());
    assert(e[5].Keeps(one, 0, 500, 139) && !e[5].Keeps(one, 0, 500, 140));
    assert(!e[5].Keeps(one, 1, 1, 21) && !e[5].Keeps(changed, 0, 1, 21));
    assert(!e[5].Keeps(one, 0, 151*151, 21));
    assert(Release(members, 8, changed).speaker < 0);
    assert(Release(members, 8, one).speaker == 5 && !e[4].Active() && e[2].Of(two));
    one.flying = true;
    assert(Follow(members, 8, one, 22, false).answer == Negative);
    Gate gate;
    assert(gate.Allow(1, FollowMe, Affirmative, 1));
    assert(!gate.Allow(1, FollowMe, Affirmative, 6));
    assert(!gate.Allow(2, StandClear, Affirmative, 3));
    assert(gate.Allow(2, StandClear, Affirmative, 5));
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
#include "renegade_bot_radio.h"
using namespace RenegadeMatchBots;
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
    m[0].repositionAt = 16;
    assert(d.Repair(m[0], 12)->id == 37 && m[0].repositionAt == 16);
    t.repairs[0].urgency = .1f;
    assert(d.Repair(m[0], 13)->id == 37 && !m[0].repositionAt);
    // Fresh damage followed by partial repair is progress, even below
    // the historical high water mark for this job.
    m[0].repositionAt = 20;
    t.repairs[0].urgency = .25f;
    assert(d.Repair(m[0], 14)->id == 37 && m[0].repositionAt == 20);
    t.repairs[0].urgency = .20f;
    assert(d.Repair(m[0], 15)->id == 37 && !m[0].repositionAt);
    m[0].repositionAt = 25;
    assert(d.Repair(m[0], 24)->id == 62 && !m[0].repositionAt);
    Member driver;
    driver.role = Role::Driver;
    driver.shopUntil = 31;
    driver.terminal = 5;
    driver.Skip_Station(5);
    driver.Allow_Detour(19, 2500);
    assert(driver.shopUntil == 31 && !driver.terminal);
    driver.Skip_Station(6);
    assert(driver.priorTerminal == 5 && driver.skipTerminal == 6);
    driver.Allow_Detour(20, 400);
    assert(driver.shopUntil == 31);
    driver.Allow_Detour(22, 2500);
    assert(driver.shopUntil == 39);
    driver.Skip_Station(7);
    driver.Allow_Detour(26, 2500);
    assert(driver.shopUntil == 39);
    m[0].Skip_Station(3);
    m[0].Skip_Station(4);
    assert(!m[0].priorTerminal && m[0].skipTerminal == 4);
}
""")

    def test_urgent_calls_do_not_increase_long_term_rate(self):
        source = (ROOT / "port/platform/renegade_match_bots.cpp").read_text()

        def part(first, after):
            start = source.index(first)
            return source[start:source.index(after, start)]

        run_cpp(r"""
#include <cassert>
#include "renegade_bot_radio.h"
using namespace RenegadeMatchBots;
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
                part("void Announce(", "bool Doing(") + r"""
int main() {
    Team t;
    Goal goal{9, BC::TYPE_POWER_PLANT};
    Announce(t, -2, Assault, goal, true, 0);
    assert(sent == 0);
    t.listeners = true;
    Announce(t, -2, Assault, goal, true, 0);
    Announce(t, -2, Maintain, goal, true, 4);
    assert(sent == 1);
    Announce(t, -2, Maintain, goal, true, 5);
    assert(sent == 2);
    Announce(t, -2, Protect, goal, true, 29);
    assert(sent == 2);
    Announce(t, -2, Protect, goal, true, 30);
    assert(sent == 3);
    Announce(t, -2, Assault, goal, true, 59);
    assert(sent == 3);
    Announce(t, -2, Assault, goal, true, 60);
    assert(sent == 4);
    goal.kind = BC::TYPE_NONE;
    Announce(t, -2, Protect, goal, true, 65);
    assert(sent == 5);
    goal.kind = BC::TYPE_COUNT;
    Announce(t, -2, Protect, goal, true, 150);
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
