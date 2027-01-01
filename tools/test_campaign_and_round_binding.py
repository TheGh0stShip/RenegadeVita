"""Execute staged mission and Practice callbacks and the direct client wait branch."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def run_cpp(source):
    with tempfile.TemporaryDirectory() as tmp:
        binary = Path(tmp) / 'probe'
        subprocess.run(['g++', '-std=c++17', '-O1', '-fsanitize=address,undefined',
                        '-fno-sanitize-recover=all', '-I', ROOT / 'port/platform',
                        '-x', 'c++', '-', '-o', binary], input=source, text=True, check=True)
        subprocess.run([binary], check=True, timeout=10)


def script(file, name):
    source = (ROOT / 'staging/scripts' / file).read_text(encoding='latin1')
    start = re.search(r'DECLARE_SCRIPT\s*\(\s*' + name + r'\s*,', source).start()
    return source[start:source.index('\n};', start)+3]


class CampaignAndRoundBinding(unittest.TestCase):
    def test_m11_first_floor_sound(self):
        self.check_m11_floor(False)

    def test_m11_first_floor_obelisk(self):
        self.check_m11_floor(True)

    def check_m11_floor(self, obelisk):
        sounds = ['M11_ExternalSound_Controller_' + side + '_JDG'
                  for side in ('NodTanks', 'GDITanks', 'NodTroops', 'GDITroops')]
        battle = 'M11_ObeliskBattle_Contoller_JDG'
        names = [battle] if obelisk else sounds
        bodies = [script('Mission11.cpp', name) for name in names]
        run_cpp(r"""
#include <cassert>
#include <cstddef>
struct GameObject {} obj;
struct Vector3 { float X, Y, Z; } m11ObeliskExplosionLocs[13];
enum { M01_GOTO_IDLE_JDG=1, M01_START_ACTING_JDG, M01_START_ATTACKING_01_JDG };
struct Base { void Timer_Expired(GameObject*, int) {} };
#define DECLARE_SCRIPT(name,desc) struct name : Base
#define REGISTER_VARIABLES() void Register()
#define SAVE_VARIABLE(field,id)
struct Recorder {
    int timers=0, events=0, effects=0, choice=0;
    void Enable_Hibernation(GameObject*,bool) {}
    float Get_Random(float a,float b) { return (a+b)/2; }
    int Get_Random_Int(int,int) { return choice++ % 13; }
    Vector3 Get_Position(GameObject*) { return {}; }
    void Start_Timer(GameObject*, Base*, float, int) { ++timers; }
    void Send_Custom_Event(GameObject*, GameObject*, int, int p, float delay) {
        assert(p==M01_START_ATTACKING_01_JDG && delay>0); ++events;
    }
    void Create_Sound(const char*, Vector3, GameObject*) { ++effects; }
    void Create_Explosion(const char*, Vector3, GameObject*) { ++effects; }
} queue, *Commands=&queue;
""" + '\n'.join(bodies) + r"""
template<class T> void exercise() {
    queue={};
    T script{};
    script.Created(&obj);
    auto expire=[&] {
        assert(queue.timers + queue.events == 1);
        if (queue.timers) { --queue.timers; script.Timer_Expired(&obj,0); }
        else { --queue.events; script.Custom(&obj,0,M01_START_ATTACKING_01_JDG,&obj); }
    };
    script.Custom(&obj,0,M01_GOTO_IDLE_JDG,&obj);
    expire();
    assert(!queue.effects && !queue.timers && !queue.events);
    script.Custom(&obj,0,M01_START_ACTING_JDG,&obj);
    expire();
    assert(queue.effects==1);
    for(int i=0;i<32;++i) {
        script.Custom(&obj,0,M01_GOTO_IDLE_JDG,&obj);
        script.Custom(&obj,0,M01_START_ACTING_JDG,&obj);
    }
    expire();
    assert(queue.effects==2 && queue.timers+queue.events==1);
}
int main() {
""" + ''.join('exercise<' + name + '>();\n' for name in names) + '}')

    def test_win_event_while_waiting_for_replication(self):
        code = (ROOT / 'port/platform/a31_client_connect_boundary.cpp').read_text()
        start = code.index('    const State observed_state = Active->Poll();',
                           code.index('bool A31ClientConnect::Observe_Round_Identity'))
        stop = code.index('    Active->HaveRoundIdentity = true;', start)
        runtime = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()
        begin = runtime.index('joined_during_intermission =\n')
        end = runtime.index(';', begin)
        run_cpp(r"""
#include <cassert>
#include <cstdio>
#include <string>
struct A31ClientConnect {
    enum State {WaitingOptions, LoadingWorld, WaitingPlayer, WaitingRoundPlayer,
                InGame, WaitingRoundResources, RoundReady, ResourceFailed, ConnectionLost};
    struct Peer {
        bool Present;
        Peer &Get_TT_Server_Info(){return *this;}
    } *Connection;
    State Status;
    bool HaveRoundIdentity=false;
    unsigned RoundMapCRC=42, RoundModCRC=0;
    int RoundHostedGame=8;
    std::string RoundMap="C&C_Test.mix";
    State Poll(){return Status;}
    const char *Round_Map(){return RoundMap.c_str();}
    bool new_round(unsigned map_crc, unsigned mod_crc, int hosted_game) {
        auto *Active=this;
        std::string selected_map;
""" + code[start:stop] + r"""
        return false; // fell through to resource lookup
    }
};
struct Game {
    struct Flag {bool value; bool Is_True(){return value;}} IsIntermission;
} game;
Game *The_Game(){return &game;}
bool cancel;
bool Is_Start_Pressed(){return cancel;}
bool scoreboard(A31ClientConnect &remote_join){
    const auto binding_state=remote_join.Poll();
    bool """ + runtime[begin:end] + r""";
    return joined_during_intermission;
}
int main(){
    using C=A31ClientConnect;
    C::Peer peer{true};
    C client{&peer,C::WaitingPlayer};
    for(auto state:{C::WaitingPlayer,C::WaitingRoundPlayer,C::InGame}){
        client.Status=state;
        assert(!client.new_round(42,0,8) && client.Status==state);
    }
    peer.Present=false;
    client.Status=C::WaitingPlayer;
    assert(client.new_round(42,0,8) && client.Status==C::ResourceFailed);
    peer.Present=true;
    for(auto state:{C::WaitingOptions,C::LoadingWorld,C::ConnectionLost}){
        client.Status=state;
        assert(client.new_round(42,0,8) && client.Status==C::ResourceFailed);
    }
    client.Status=C::RoundReady;
    client.HaveRoundIdentity=true;
    assert(client.new_round(42,0,8) && client.Status==C::RoundReady);
    assert(client.new_round(41,0,8) && client.Status==C::ResourceFailed);
    for(auto state:{C::WaitingPlayer,C::WaitingRoundResources,C::RoundReady,C::ResourceFailed}){
        client.Status=state;
        for(int i=0;i<8;++i){
            cancel=i&1;
            game.IsIntermission.value=i&2;
            client.RoundMap=i&4?"C&C_Test.mix":"";
            assert(scoreboard(client)==(i==6 && (state==C::WaitingRoundResources || state==C::RoundReady)));
        }
    }
}
""")

    def test_damage_repeat_timer_and_clock_reset(self):
        source = (ROOT / "staging/combat/basecontroller.cpp").read_text()
        timer = source[source.index("static void Announce_Damage("):
                       source.index("void BaseControllerClass::On_Building_Damaged(")]
        run_cpp(r"""
#include <cassert>
static float now = 0;
struct TimeManager { static float Get_Total_Seconds() { return now; } };
struct BaseControllerClass {
    int last = -1, calls = 0;
    void Play_Announcement(int report) { last=report; ++calls; }
};
""" + timer + r"""
int main() {
    BaseControllerClass base;
    float building = -1, vehicle = -1;
    Announce_Damage(base, 0, 30, building);
    Announce_Damage(base, 1, 0, building);
    assert(base.calls == 0 && building == -1);
    Announce_Damage(base, 1, 30, building);
    now = 7;
    Announce_Damage(base, 1, 30, building);
    Announce_Damage(base, 2, 30, vehicle);
    assert(base.calls == 2 && base.last == 2);
    now = 29.99f;
    Announce_Damage(base, 1, 30, building);
    assert(base.calls == 2);
    now = 30;
    Announce_Damage(base, 1, 30, building);
    Announce_Damage(base, 2, 30, vehicle);
    assert(base.calls == 3 && base.last == 1);
    now = 0;
    Announce_Damage(base, 2, 30, vehicle);
    assert(base.calls == 4 && base.last == 2);
}
""")

    def test_results_camera_and_layout(self):
        source = (ROOT / "staging/commando/dlgcncwinscreen.cpp").read_text()
        camera = source[source.index("if (CameraClass *camera = WinScreenBackdrop."):].split("\n\t}", 1)[0] + "}"
        labels = source[source.index("const int labels[]"):].split("\n\t}", 1)[0] + "}"
        run_cpp(r"""
#include <cassert>
#include <cmath>
#define DEG_TO_RAD(x) ((x)*3.14159265f/180.f)
struct CameraClass {
    float x=0, y=0;
    void Set_View_Plane(float a,float b) { x=a; y=b; }
};
struct Backdrop {
    CameraClass cam;
    CameraClass *Peek_Camera() { return &cam; }
} WinScreenBackdrop;
using DWORD=unsigned;
enum { IDC_TITLE_TEXT_1, IDC_TITLE_TEXT_2, IDC_MENU_TEXT_NEXT_MAP, SS_CENTER=1, SS_TYPEMASK=31 };
struct RectClass {
    float Left, Top, Right, Bottom;
    float Width() const { return Right-Left; }
} rect;
struct DialogControlClass {
    RectClass box{90,24,192,50};
    DWORD style=0x200;
    auto Get_Style() { return style; }
    void Set_Style(DWORD s) { style=s; }
    auto Get_Window_Rect() { return box; }
    void Set_Window_Rect(RectClass b) { box=b; }
} controls[3];
auto Get_Rect() { return rect; }
auto Get_Dlg_Item(int id) { assert(id>=0 && id<3); return &controls[id]; }
void Layout() {
""" + camera + "\n" + labels + r"""
}
int main() {
    RectClass sizes[]={{0,0,960,544},{0,0,800,600},{88,30,728,510}};
    for (auto box:sizes) {
        rect=box;
        Layout();
        assert(fabs(WinScreenBackdrop.cam.y-DEG_TO_RAD(33.75f))<0.0001f);
        for (auto control:controls) {
            assert(control.style==0x201);
            assert(fabs(control.box.Left+control.box.Right-rect.Left-rect.Right)<0.01f);
            assert(control.box.Left>rect.Left+rect.Width()*62.f/400.f);
            assert(control.box.Top==24 && control.box.Bottom==50);
        }
    }
}
""")

    def test_win_before_teams(self):
        def body(file, signature):
            src = (ROOT / 'staging/commando' / file).read_text(encoding='latin1')
            start = src.index(signature)
            return src[start:src.index('\n}', start)+2]

        name = body('teammanager.cpp', 'WideStringClass cTeamManager::Get_Team_Name(')
        score = body('dlgcncwinscreen.cpp', 'static void Format_Win_Score(')
        win = body('winevent.cpp', 'cWinEvent::Act(void)')
        self.assertIn('Get_Team_Name(Winner).Peek_Buffer()', win)
        self.assertIn('Get_Team_Word().Peek_Buffer()', win)
        self.assertIn('champ_text.Peek_Buffer()', win)
        run_cpp(r"""
#include <cassert>
#include <string>
struct WideStringClass : std::wstring {
    using std::wstring::wstring;
    using std::wstring::operator=;
    void Format(const wchar_t *s, int score) { assign(s); append(std::to_wstring(score)); }
};
enum { PLAYERTYPE_NOD=0, PLAYERTYPE_GDI=1, IDS_MP_TEAMNAME_MISSIONS_TEAM_0=2,
       IDS_MP_TEAMNAME_MISSIONS_TEAM_1=3 };
const wchar_t *TRANSLATION(int id) { return id==2 ? L"Nod" : L"GDI"; }
const wchar_t *TRANSLATE(int) { return L"Score "; }
struct cTeam {
    WideStringClass Get_Name() const { return L"Replicated name"; }
    float Get_Score() const { return 24.9f; }
};
cTeam *teams[2]={};
struct cTeamManager {
    static cTeam *Find_Team(int i) { assert(i>=0 && i<2); return teams[i]; }
    static WideStringClass Get_Team_Name(int);
};
""" + name + "\n" + score + r"""
int main() {
    assert(cTeamManager::Get_Team_Name(-1).empty());
    assert(cTeamManager::Get_Team_Name(2).empty());
    cTeam actual;
    for(int id=0;id<2;++id) {
        assert(cTeamManager::Get_Team_Name(id)==(id ? L"GDI" : L"Nod"));
        WideStringClass text(L"stale");
        Format_Win_Score(text,id,10);
        assert(text.empty());
        teams[id]=&actual;
        assert(cTeamManager::Get_Team_Name(id)==L"Replicated name");
        Format_Win_Score(text,id,10);
        assert(text==L"Score 24");
        teams[id]=nullptr;
        Format_Win_Score(text,id,10);
        assert(text.empty());
    }
}
""")

    def test_delayed_player_and_round(self):
        code = (ROOT / 'port/platform/a31_client_connect_boundary.cpp').read_text()
        begin = code.index('    if (Status == WaitingPlayer || Status == WaitingRoundPlayer)')
        branch = code[begin:code.index('    return Status;', begin)]
        run_cpp(r"""
#include <cassert>
#include "a31_player_binding.h"
struct Flag { bool value; bool Is_True(){return value;} };
struct cPlayer;
struct SoldierGameObj {
    int owner;
    cPlayer *data;
    cPlayer *Get_Player_Data(){return data;}
    int Get_Control_Owner(){return owner;}
} soldier, other;
struct cPlayer {
    SoldierGameObj *body;
    Flag active, ingame;
    SoldierGameObj *Get_GameObj(){return body;}
    Flag Get_Is_Active(){return active;}
    Flag Get_Is_In_Game(){return ingame;}
} me, stranger;
namespace cNetwork {
    cPlayer *local;
    cPlayer *Get_My_Player_Object(){return local;}
    int Get_My_Id(){assert(local);return 9;}
}
namespace CombatManager {
    SoldierGameObj *star;
    SoldierGameObj *Get_The_Star(){return star;}
}
enum State {WaitingPlayer,WaitingRoundPlayer,InGame};
State step(State Status){
""" + branch + r"""
    return Status;
}
int main(){
    for(int m=0; m<128; ++m){
        cNetwork::local=m&1?&me:nullptr;
        CombatManager::star=m&2?&soldier:nullptr;
        me.body=m&4?&soldier:&other;
        soldier.data=m&8?&me:&stranger;
        soldier.owner=m&16?9:10;
        me.active.value=m&32;
        me.ingame.value=m&64;
        assert((step(WaitingPlayer)==InGame)==((m&31)==31));
        assert((step(WaitingRoundPlayer)==InGame)==(m==127));
    }
    soldier.data=nullptr;
    State status=step(WaitingPlayer);
    assert(status==WaitingPlayer);
    soldier.data=&me;
    assert(step(status)==InGame);
}
""")

    def test_tank_targets_and_base_defenses(self):
        code = r"""
#include <cassert>
#include <cmath>
#include <cstring>
#include <initializer_list>
#define DECLARE_SCRIPT(name,args) struct name : Base
#define REGISTER_VARIABLES() void Save()
#define SAVE_VARIABLE(...)
enum {SCRIPT_PLAYERTYPE_NOD,INNATE_PRIORITY_ENEMY_SEEN};
using ActionCompleteReason=int;
int ids[3], draw;
struct Base { int Get_Int_Parameter(const char *s){return ids[s[9]-'0'];} };
struct Vector3 {float X,Y,Z;};
struct GameObject {int id; Vector3 pos;} tower{4,{1,2,45}}, enemy{1,{31,2,45}}, second{2}, third{3};
struct ActionParamsStruct {
    GameObject *target;
    bool AttackCheckBlocked;
    void Set_Basic(Base*,int,int){}
    void Set_Attack(GameObject *p,float,float,bool){assert(p);target=p;}
    void Set_Attack(Vector3,float,float,bool){}
};
int Get_Int_Random(int,int){return draw;}
struct Calls {
    GameObject *target=nullptr;
    bool missing=false;
    int timers=0,sounds=0;
    float sound_z=0;
    int Get_Random_Int(int a,int b){assert(a==0 && b>0 && b<=3);return draw%b;}
    GameObject *Find_Object(int id){
        if(id==1 && !missing)return &enemy;
        if(id==2)return &second;
        if(id==3)return &third;
        return nullptr;
    }
    void Action_Attack(GameObject*,ActionParamsStruct &p){target=p.target;}
    void Start_Timer(GameObject*,Base*,float,int){++timers;}
    void Create_Sound(const char*,Vector3 pos,GameObject*){++sounds;sound_z=pos.Z;}
    Vector3 Get_Position(GameObject *p){return p->pos;}
    float Get_Distance(Vector3 a,Vector3 b){return std::hypot(a.X-b.X,a.Y-b.Y,a.Z-b.Z);}
    int Get_ID(GameObject *p){return p->id;}
    GameObject *Create_Object(const char*,Vector3){return nullptr;}
    float Get_Facing(GameObject*){return 0;}
    void Set_Facing(...){}
    void Set_Player_Type(...){}
    void Set_Is_Rendered(...){}
    void Set_Animation_Frame(...){}
    void Set_Shield_Type(...){}
    void Enable_Enemy_Seen(...){}
    void Enable_Hibernation(...){}
    void Innate_Enable(...){}
    void Send_Custom_Event(...){}
    void Action_Reset(...){}
} calls,*Commands=&calls;
"""
        code += script('Mission07.cpp','M07_Nod_Light_Tank_Dec')
        for name in ('M00_Nod_Turret', 'M00_Obelisk_Weapon_CNC', 'M00_Obelisk_Weapon'):
            code += '\n' + script('Toolkit.cpp', name)
        run_cpp(code + r"""
template<class Weapon> void check_sound(){
    for(float z : {-40.f,45.f,115.f}){
        tower.pos.Z=enemy.pos.Z=z;
        Weapon w;
        calls={};w.Created(&tower);
        enemy.pos.X=10;
        w.Custom(&tower,2,1,&tower);
        assert(!calls.sounds);
        enemy.pos.X=31;
        w.Custom(&tower,2,1,&tower);
        assert(calls.sounds==1 && calls.sound_z==z-20);
    }
}
int main(){
    for(int mask=0;mask<8;++mask)for(draw=0;draw<3;++draw){
        for(int i=0;i<3;++i)ids[i]=(mask&(1<<i))?i+1:0;
        calls={};
        M07_Nod_Light_Tank_Dec t;
        t.Created(&tower);
        if(!mask){assert(!calls.target && !calls.timers);continue;}
        assert(calls.target && (mask&(1<<(calls.target->id-1))));
        if(mask==7)assert(calls.target->id==draw+1);
        calls.target=nullptr;calls.missing=true;
        t.Timer_Expired(&tower,t.ATTACK_LOC);
        assert(calls.timers==2 && bool(calls.target)==bool(mask&6));
        t.Enemy_Seen(&tower,&second);
        t.Timer_Expired(&tower,t.ATTACK_LOC);
        assert(calls.target==&second && calls.timers==4);
        t.Timer_Expired(&tower,t.ATTACK_OVER);
        calls.missing=false;
        t.Timer_Expired(&tower,t.ATTACK_LOC);
        assert(calls.target && calls.timers==5);
    }
    M00_Nod_Turret turret;
    turret.token_01_id=turret.token_02_id=turret.token_03_id=99;
    turret.Created(&tower);
    assert(!turret.token_01_id && !turret.token_02_id && !turret.token_03_id);
    check_sound<M00_Obelisk_Weapon_CNC>();
    check_sound<M00_Obelisk_Weapon>();
}
""")
