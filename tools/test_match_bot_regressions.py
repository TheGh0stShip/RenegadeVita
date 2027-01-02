"""Small offline regressions from the Practice and LAN bot runs."""
import unittest

from tools.test_campaign_and_round_binding import ROOT, run_cpp
from tools.test_remote_world import driver_updates, witnessed
from tools.run_match_bot_matrix import result


class MatchBotRegressions(unittest.TestCase):
    def test_harvester_backout_only_uses_supported_clear_lanes(self):
        src = (ROOT / "port/platform/renegade_match_bots.cpp").read_text()
        back = src[src.index("bool Back_Out("):src.index("// A slow-moving friendly harvester")]
        run_cpp(r"""
#include <cassert>
#include <cmath>
#include <initializer_list>
struct Vector3 {
    float x, y, z;
    Vector3 operator+(Vector3 a) const { return {x+a.x, y+a.y, z+a.z}; }
    Vector3 operator-(Vector3 a) const { return {x-a.x, y-a.y, z-a.z}; }
    Vector3 operator*(float a) const { return {x*a, y*a, z*a}; }
};
struct VehicleGameObj { unsigned clear, calls; Vector3 tested[3]; };
bool Clear_Lane(VehicleGameObj &car, const Vector3 &pos, const Vector3 &end) {
    assert(car.calls < 3 && pos.x == 12 && pos.y == 8 && pos.z == 6);
    car.tested[car.calls] = end;
    return car.clear & (1u << car.calls++);
}
""" + back + r"""
int main() {
    for (int queued : {0,1}) for(int side : {-1,0,1}) for(unsigned mask=0;mask<8;++mask) {
        VehicleGameObj car{mask,0,{}};
        const Vector3 here{12,8,6}, forward{0,.8f,.6f}, left{-1,0,0};
        Vector3 end{};
        bool ok = Back_Out(car,here,forward,left,float(side),queued,end);
        const unsigned n = queued ? 3 : 2;
        const float dx = side < 0 ? -5.0f : 5.0f;
        const float step = queued ? 9 : 8;
        const float expected[3] = {dx,queued ? -dx : 0,0};
        unsigned first=0;
        while(first<n && !(mask & (1u<<first))) ++first;
        assert(ok == (first<n) && car.calls == first+ok);
        for(unsigned i=0;i<car.calls;++i) {
            const auto &a = car.tested[i];
            assert(a.x == here.x+expected[i]);
            assert(std::fabs((here.y-a.y)-step*.8f)<.0001f);
            assert(std::fabs((here.z-a.z)-step*.6f)<.0001f);
        }
        if(ok) assert(end.x == car.tested[first].x && end.y == car.tested[first].y &&
                      end.z == car.tested[first].z);
    }
}
""")

    def test_live_host_reloads_human_slots_without_losing_or_doubling_bots(self):
        source = (ROOT / "port/platform/renegade_match_bots.cpp").read_text()
        begin = source.index("Session *Session::Host =")
        end = source.index("SoldierGameObj *Session::Body", begin)
        run_cpp(r"""
#include <cassert>
#include <climits>
#include "renegade_match_bots.h"
struct NetworkObjectClass { enum { MAX_CLIENT_COUNT = 128 }; };
struct cNetwork { static bool I_Am_Server() { return true; } };
struct cGameData {
    int slots;
    bool Is_Cnc() const { return true; }
    bool Is_Skirmish() const { return false; }
    int Get_Max_Players() const { return slots; }
    bool Set_Max_Players(int n) { slots = n; return n >= 0 && n < 128; }
};
cGameData *PTheGameData;
cGameData *The_Game() { return PTheGameData; }
namespace RenegadeMatchBots {
class Director {};
""" + source[begin:end] + r"""
}
int main() {
    using namespace RenegadeMatchBots;
    cGameData preview{16};
    for (int peers = 1; peers < 128; ++peers) {
        for (int bots = 0; bots <= MaxExtra; ++bots) {
            cGameData live{peers};
            PTheGameData = &live;
            Session session;
            const bool fits = peers + bots < 128;
            assert(session.Start(bots) == fits);
            assert(live.slots == (fits ? peers + bots : peers));
            assert(Session::Config_Limit(live) == peers);
            assert(Session::Config_Limit(preview) == 16);
            assert(Session::Roster_Limit(preview, 6) == 6);
            if (!fits || bots == 0) {
                assert(!Session::Active() && Session::Roster_Limit(live, 33) == 33);
                continue;
            }
            for (int round = 0; round < 4; ++round) {
                live.slots = Session::Roster_Limit(live, Session::Config_Limit(live));
                assert(live.slots == peers + bots);
            }
            live.slots = Session::Roster_Limit(live, 1);
            assert(live.slots == 1 + bots && Session::Config_Limit(live) == 1);
            assert(Session::Roster_Limit(live, -1) == 1 + bots);
            assert(Session::Roster_Limit(live, 0) == 1 + bots);
            assert(Session::Roster_Limit(live, INT_MAX) == peers + bots);
        }
    }
    assert(!Session::Active());
}
""")

    def test_only_new_rounds_from_the_same_bot_vehicle_and_seat_count(self):
        run_cpp(r"""
#include <cassert>
#include "renegade_bot_observation.h"
int main() {
    RenegadeMatchBots::DriverSample s;
    assert(!s.Observe(30,30,2,3,4,52));
    assert(s.Observe(60,30,2,3,4,55)==3);
    assert(!s.Observe(90,30,2,3,4,55));
    assert(!s.Observe(120,30,2,3,4,2));
    assert(!s.Observe(150,30,3,3,4,65));
    assert(!s.Observe(180,30,3,4,4,70));
    assert(!s.Observe(210,30,3,4,5,80));
    assert(!s.Observe(270,30,3,4,5,83));
    assert(!s.Observe(300,30,0,0,0,0));
    assert(!s.Observe(330,30,3,4,5,110));
    assert(!s.Observe(30,30,3,4,5,185));
    assert(s.Observe(60,30,3,4,5,189)==4);
}
""")

    def test_bot_seats_yield_to_humans_and_leave_script_orders_alone(self):
        source = (ROOT / "port/platform/renegade_match_bots.cpp").read_text()

        def part(first, after):
            start = source.index(first)
            return source[start:source.index(after, start)]

        run_cpp(r"""
#include <cassert>
struct Vector3 {
    float x, y, z;
    Vector3 operator-(Vector3 p) const { return {x-p.x, y-p.y, z-p.z}; }
    static float Dot_Product(Vector3 v, Vector3 w) { return v.x*w.x + v.y*w.y + v.z*w.z; }
    float Length2() const { return Dot_Product(*this, *this); }
};
struct Matrix {
    Vector3 Get_Translation() const { return {3,2,1}; }
    Vector3 Get_X_Vector() const { return {0,1,0}; }
};
struct ActionParamsStruct {
    int ObserverID=-1, ActionID=0, Priority=0;
    bool AttackActive=true;
};
struct Action {
    ActionParamsStruct params;
    bool acting=true;
    int cancelled=0, changed=0;
    bool Is_Acting() const { return acting; }
    const ActionParamsStruct &Get_Parameters() const { return params; }
    void Reset(int p) { assert(p == params.Priority); ++cancelled; acting=false; }
    void Modify(ActionParamsStruct &plan, bool move, bool attack) {
        assert(!move && attack && !plan.AttackActive);
        ++changed;
        params.AttackActive = plan.AttackActive;
    }
};
struct SmartGameObj {
    Action *action=nullptr;
    Action *Get_Action() { return action; }
};
struct Soldier { bool bot=false; };
struct Item {
    int PrimaryAmmoDefID = 1;
    Item *Get_Definition() { return this; }
};
namespace WeaponManager {
    struct Ammo { bool IsTracking=true; } ammo;
    Ammo *Find_Ammo_Definition(int id) { return id==1 ? &ammo : nullptr; }
}
struct VehicleGameObj : SmartGameObj {
    Soldier *driver=nullptr, *gunner=nullptr;
    Item *item=nullptr;
    Soldier *Get_Driver() { return driver; }
    Soldier *Get_Actual_Gunner() { return gunner; }
    Item *Get_Weapon() { return item; }
    Matrix Get_Transform() { return {}; }
};
struct Session {
    static inline bool enabled=true;
    static bool Active() { return enabled; }
    static bool Owns(Soldier *driver) { return driver && driver->bot; }
    static bool Tracking_Aim(VehicleGameObj &, const Vector3 &);
    static void Change_Seat(VehicleGameObj &);
};
""" + part("enum Order {", "enum class Role") + part("bool Doing(", "// Describe a human") +
                part("void Cancel(", "// Choose an outdoor") + part("static bool Driving_Order(",
                "Session *Session::Host =") + r"""
int main() {
    VehicleGameObj v;
    Soldier bot{true}, user{}, other{true};
    Item item;
    Action a;
    v.item=&item;
    v.driver=v.gunner=&bot;
    auto aims=[&](){ return Session::Tracking_Aim(v, {3,10,1}); };
    auto untouched=[&](){
        assert(!aims());
        Session::Change_Seat(v);
        assert(!a.cancelled && !a.changed);
    };
    untouched();
    v.action=&a;
    a.params={-1, Advance, Priority(Advance)};
    Session::enabled=false;
    untouched();
    Session::enabled=true;
    a.acting=false;
    untouched();
    a.acting=true;
    a.params.ObserverID=15;
    untouched();
    a.params.ObserverID=-1;
    a.params.Priority++;
    untouched();
    a.params={-1, Shop, Priority(Shop)};
    untouched();
    a.params={-1, Advance, Priority(Advance)};
    assert(aims());
    assert(!Session::Tracking_Aim(v,{3,2,1}));
    assert(!Session::Tracking_Aim(v,{3,-8,1}));
    assert(!Session::Tracking_Aim(v,{20,9,1}));
    v.item=nullptr;
    untouched();
    v.item=&item;
    item.PrimaryAmmoDefID=0;
    untouched();
    item.PrimaryAmmoDefID=1;
    WeaponManager::ammo.IsTracking=false;
    untouched();
    WeaponManager::ammo.IsTracking=true;
    v.gunner=&user;
    assert(!aims());
    Session::Change_Seat(v);
    assert(a.changed==1 && !a.cancelled && a.acting && !a.params.AttackActive);
    a=Action{};
    a.params={-1, Assault, Priority(Assault)};
    v.gunner=&other;
    Session::Change_Seat(v);
    assert(a.cancelled==1 && !a.changed);
    a=Action{};
    a.params={-1, Protect, Priority(Protect)};
    v.driver=v.gunner=&user;
    assert(!aims());
    Session::Change_Seat(v);
    assert(a.cancelled==1 && !a.changed);
    a=Action{};
    a.params={-1, Advance, Priority(Advance)};
    v.driver=v.gunner=nullptr;
    Session::Change_Seat(v);
    assert(a.cancelled==1 && !a.changed);
}
""")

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
                    "a31.bot_roles drivers=1/2 classes=3/4 paid=2/3 fired=4/10 shots=5/13 close=3 slow=2\n"
                    "a31.bots_server=PASS full=1 valid=1 orders=1 moved=12\n")
        first, second = cycle(1), cycle(2)
        self.assertTrue(result(first + second, "economy", 0)["passed"])
        self.assertFalse(result(first + second, "economy", 1)["passed"])
        for bad in [first, first + first, first + second.replace("bot_roles ", "missing "),
                    first + second.replace("fired=4/10", "fired=4/6"),
                    first + second.replace("classes=3", "classes=7"),
                    first + second.replace("paid=2", "paid=8"),
                    first + second.replace("fired=4/10", "fired=4096/10"),
                    first + second.replace("shots=5/13", "shots=0/13"),
                    first + second.replace("shots=5/13", "shots=5/1"),
                    first + second.replace("close=3", "close=501"),
                    first + second.replace("slow=2", "slow=3"),
                    first + second.replace("drivers=1/2", "drivers=0/2"),
                    first + second.replace("bot_roles ", "bot_roles malformed\na31.bot_roles "),
                    first + second.replace("15000", "3600"),
                    first + second.replace("PASS", "FAIL"), first + second.replace("active=12", "active=2"),
                    first + second.replace("nod=6 gdi=6", "nod=7 gdi=5"),
                    first + second.replace("confirmed=true", "confirmed=false"),
                    first + second.replace("a31.practice_team_dialog_confirmed=true\n", ""),
                    first.split("a31.bots frame=")[0] + second + "a31.bots frame=" + first.split("a31.bots frame=")[1]]:
            self.assertFalse(result(bad, "economy", 0)["passed"])

    def test_practice_driving_checks_depend_on_real_shots_and_complete_rounds(self):
        def cycle(i):
            return (f"a31.hardware_equivalent_cycle={i}\n"
                    "a31.practice_team_dialog_confirmed=true\n"
                    "a31.bots frame=7200 active=24 nod=12 gdi=12\n"
                    "a31.bot_teamplay=PASS upgraded=3 repaired=15 drove=3\n"
                    "a31.bot_roles drivers=2/3 classes=3/4 paid=2/5 fired=13/32 shots=48/1 close=4 slow=1\n"
                    "a31.bots_server=PASS full=1 valid=1 orders=1 moved=24\n")

        log = cycle(1) + cycle(2)
        row = result(log, "multi", 0, "Practice")
        self.assertTrue(row["passed"])
        self.assertEqual([r["fired"] for r in row["roles"]], [[3, 1], [3, 1]])
        for bad in (log.replace("drivers=2", "drivers=1", 1), log.replace("paid=2", "paid=0", 1),
                    log.replace("classes=3", "classes=2"), log.replace("close=4", "close=31", 1)):
            self.assertFalse(result(bad, "multi", 0, "Practice")["passed"])
        quiet = log.replace("fired=13/32 shots=48/1", "fired=13/0 shots=48/0")
        self.assertFalse(result(quiet, "multi", 0, "Practice")["passed"])
        self.assertTrue(result(quiet, "multi", 0, "Field")["passed"])
        self.assertTrue(result(quiet.split("a31.hardware_equivalent_cycle=2")[0] + cycle(2),
                               "multi", 0, "Practice")["passed"])

    def test_stock_practice_counts_both_teams_and_detects_slow_traffic(self):
        log = "".join(f"a31.hardware_equivalent_cycle={i}\n"
                      "a31.practice_team_dialog_confirmed=true\n"
                      "a31.bots frame=15000 active=8 nod=4 gdi=4\n"
                      "a31.bot_economy=PASS earned=3 paid=3 drove=3 moved=8\n"
                      "a31.bot_roles drivers=1/1 classes=3/4 paid=2/3 fired=4/2 shots=5/6 close=46 slow=2\n"
                      "a31.bots_server=PASS full=1 valid=1 orders=1 moved=8\n" for i in (1, 2))
        self.assertTrue(result(log, "natural", 0, "Practice")["passed"])
        for bad in (log.replace("4/2 shots=5/6", "0/2 shots=0/6", 1),
                    log.replace("4/2 shots=5/6", "4/0 shots=5/0", 1),
                    log.replace("slow=2", "slow=21", 1),
                    log.replace("paid=2/3", "paid=1/3", 1)):
            self.assertFalse(result(bad, "natural", 0, "Practice")["passed"])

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
