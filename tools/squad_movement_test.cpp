// Engine sections are inserted by test_squad_movement.py. Only the world,
// path solver, command routing and unrelated game state are test doubles.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#define WWASSERT assert
#define MIN std::min
constexpr float DONT_MOVE_ARRIVED_DIST=1000, RUN=1;
struct Vector3 {
    float x;
    Vector3(float value=0,float=0,float=0) : x(value) {}
    bool operator!=(Vector3 b) const { return x!=b.x; }
    Vector3 operator-(Vector3 b) const { return {x-b.x}; }
    float Length() const { return std::abs(x); }
};
struct GameObject {
    Vector3 pos;
    GameObject* Get_Defense_Object() { return this; }
    float Get_Health() { return 100; }
} player{{50}}, enemy{{72}}, unit{{12}};
using PhysicalGameObj=GameObject;
struct Reference {
    GameObject* p=nullptr;
    GameObject* Get_Ptr() const { return p; }
    void operator=(GameObject* target) { p=target; }
};
struct Params {
    Vector3 MoveLocation, MoveObjectOffset, AttackLocation;
    Reference MoveObjectRef, AttackObjectRef;
    GameObject* MoveObject=nullptr;
    int WaypathID=0;
    bool WaypathSplined=false;
    float MoveSpeed=1, MoveArrivedDistance=DONT_MOVE_ARRIVED_DIST;
    bool MoveBackup=false, MoveFollow=false, MoveCrouched=false, MovePathfind=true;
    bool ShutdownEngineOnArrival=false, AttackCrouched=false, AttackCheckBlocked=true;
    bool AttackErrorOverride=false, AttackPrimaryFire=true, AttackActive=true;
    bool AttackWanderAllowed=true, AttackFaceTarget=true, AttackForceFire=false;
    float AttackRange=20, AttackError=0;
    void Set_Basic(void*,int,int id) { assert(id==0); }
    void Set_Attack(GameObject* p,float range,float error,bool primary) {
        AttackObjectRef=p; AttackRange=range; AttackError=error; AttackPrimaryFire=primary;
    }
    void Set_Movement(GameObject* p,float speed,float dist,bool) {
        MoveObjectRef=p; MoveSpeed=speed; MoveArrivedDistance=dist;
    }
    void Set_Movement(Vector3 p,float speed,float dist,bool=false) {
        MoveLocation=p; MoveSpeed=speed; MoveArrivedDistance=dist;
    }
};
using SafeActionParamsStruct=Params;
using ActionParamsStruct=Params;
struct Owner { Params params; Params& Get_Parameters() { return params; } };
int _GotoActionCodeClassFactory, other;
struct Goto {
    Owner owner;
    Owner* Action=&owner;
    bool FirstCall=false, UseMoveObject=true, busy=false;
    int paths=0;
    int* factory=&_GotoActionCodeClassFactory;
    int& Get_Factory() { return *factory; }
    bool Is_Busy() { return busy; }
    void Initialize_Path() { ++paths; }
    void Update_Move_Location() { owner.params.MoveLocation=owner.params.MoveObjectRef.p->pos; }
    // MOVEMENT
    void step() {
        // STEP
    }
};
struct Attack : Goto {
    bool HasArrived=true, UseAttackObject=true, IsBlocked=true;
    float CheckBlockedTimer=2;
    // ATTACK
};
struct CombatSound { int Type; GameObject* Creator=nullptr; };
struct CommandsDouble {
    Goto go;
    int spawnID=0, attached=0;
    bool available=true;
    GameObject* Trigger_Spawner(int id) { spawnID=id; return available?&unit:nullptr; }
    void Attach_Script(GameObject* obj,const char* name,const char* params) {
        assert(obj==&unit && !strcmp(name,"M02_Nod_Soldier") && !strcmp(params,"3,0,-1"));
        ++attached;
    }
    float Get_Health(GameObject*) { return 100; }
    Vector3 Get_Position(GameObject* obj) { return obj->pos; }
    void Set_Innate_Soldier_Home_Location(GameObject*,Vector3 p,float) { assert(p.x==12); }
    void Enable_Hibernation(GameObject*,int) {}
    void Start_Timer(GameObject*,void*,float,int) {}
    void Grant_Key(GameObject*,int,bool) {}
    GameObject* Get_A_Star(Vector3) { return &player; }
    void Action_Goto(GameObject*,Params p) { go.owner.params=p; }
    void Innate_Disable(GameObject*) {}
    void Send_Custom_Event(GameObject*,GameObject*,int,int) {}
    void Modify_Action(GameObject*,int id,Params p,bool move,bool attack) {
        assert(!id && move && !attack);
        go.Modify_Parameters(p,move,attack);
    }
} commands;
struct Reinforcements {
    CommandsDouble* Commands=&commands;
    int spawner_rotator=0;
    // SPAWN
};
struct TankCommands {
    Attack action;
    int timers=0;
    void Start_Timer(GameObject*,void*,float t,int id) {
        assert(t==10 && id==1);
        ++timers;
    }
    void Action_Attack(GameObject*,const Params& p) { action.owner.params=p; }
    void Modify_Action(GameObject*,int id,const Params& p) {
        assert(id==0);
        action.Modify_Parameters(p,true,true);
    }
};
struct Tank {
    TankCommands world;
    TankCommands* Commands=&world;
    enum { WAYPATH, ATTACK_OVER, INITIAL, INNATE_PRIORITY_ENEMY_SEEN };
    bool attacking=true;
    // TANK
};
struct Script {
    CommandsDouble* Commands=&commands;
    Vector3 my_home_point{-999};
    int officeranimcounter;
    bool no_return_home,enemy_seen,initial_damage;
    float initial_health;
    int Get_Int_Parameter(const char* key) { return !strcmp(key,"Area_Number") ? 3 : 0; }
    // SCRIPT
};
struct CoverEntryClass {
    Vector3 pos;
    bool used=false, safe=true;
    bool Get_In_Use() { return used; }
    void Set_In_Use(bool b) { used=b; }
    CoverEntryClass& Get_Transform() { return *this; }
    Vector3 Get_Translation() { return pos; }
};
struct {
    CoverEntryClass cells[3]={{{1},true},{{2},false,false},{{4.5f}}};
    int Count() { return 3; }
    CoverEntryClass* operator[](int i) { return cells+i; }
} CoverPositions;
struct { int Get_Int() { return 0; } } FreeRandom;
struct CoverManager {
    static CoverEntryClass* Request_Cover(const Vector3&,const Vector3&,float);
    static void Release_Cover(CoverEntryClass*);
    static bool Is_Cover_Safe(CoverEntryClass* p,const Vector3&) { return p->safe; }
};
// COVER
enum ActionCompleteReason { ACTION_COMPLETE_NORMAL,ACTION_COMPLETE_PATH_BAD_START,
                            ACTION_COMPLETE_PATH_BAD_DEST,ACTION_COMPLETE_MOVE_NO_PROGRESS_MADE };
enum { SOLDIER_AI_ALERT_IDLE, SOLDIER_AI_ENEMY_SEEN, INNATE_ACTION_ID };
namespace WWMath { float Random_Float(float low,float) { return low; } }
struct SoldierObserverClass {
    Reference EnemyObject;
    std::string SubStateString;
    int State=SOLDIER_AI_ENEMY_SEEN,StateTimer=0;
    float ActionTimer=15;
    bool CoveredAttack=true;
    CoverEntryClass* CoverPosition=nullptr;
    void Release_Cover_Position();
    void Killed(GameObject*,GameObject*);
    void Action_Complete(GameObject*,int,ActionCompleteReason);
};
// RELEASE
// KILLED
// COMPLETE
int main() {
    Reinforcements reinforcements;
    for (int id : {400243,400244,400242}) {
        assert(reinforcements.Use_Spawners(3));
        assert(commands.spawnID==id);
    }
    commands.available=false;
    assert(!reinforcements.Use_Spawners(3) && commands.attached==3);
    Tank tank;
    tank.Timer_Expired(&unit,Tank::INITIAL);
    auto& vehicle=tank.world.action;
    auto& orderNow=vehicle.owner.params;
    assert(orderNow.WaypathID==100437 && orderNow.WaypathSplined && orderNow.MoveSpeed==RUN);
    tank.Enemy_Seen(&unit,&enemy);
    tank.Enemy_Seen(&unit,&player);
    assert(orderNow.MoveSpeed==0 && orderNow.AttackObjectRef.p==&enemy && tank.world.timers==1);
    tank.Timer_Expired(&unit,Tank::ATTACK_OVER);
    assert(!vehicle.UseAttackObject && !vehicle.FirstCall && orderNow.MoveSpeed==RUN);
    assert(orderNow.WaypathID==100437 && orderNow.WaypathSplined);
    Script squad;
    squad.Created(&unit);
    unit.pos={31};
    auto& go=commands.go;
    assert(go.owner.params.MoveObjectRef.p==&player);
    squad.no_return_home=true;
    squad.Sound_Heard(&unit,{1053});
    assert(go.owner.params.MoveObjectRef.p==&player && !go.FirstCall);
    squad.no_return_home=false;
    squad.Sound_Heard(&unit,{1052});
    assert(go.owner.params.MoveObjectRef.p==&player);
    go.owner.params.WaypathID=100437;
    squad.Sound_Heard(&unit,{1053});
    assert(go.owner.params.WaypathID==100437 && !go.FirstCall && go.UseMoveObject);
    go.owner.params.WaypathID=0;
    squad.Sound_Heard(&unit,{1053});
    go.busy=true;
    go.step();
    assert(!go.paths);
    go.busy=false;
    go.step();
    assert(go.paths==FIXED && go.owner.params.MoveLocation.x==(FIXED?12:50));
    squad.Sound_Heard(&unit,{1053});
    go.step();
    assert(go.paths==FIXED);
    Attack escort;
    Params order;
    auto& p=escort.owner.params;
    p.MoveObjectRef=&player;
    p.AttackObjectRef=&enemy;
    order.Set_Movement(&enemy,1,5,false);
    escort.Modify_Parameters(order,true,false);
    assert(escort.UseAttackObject==FIXED && escort.IsBlocked==FIXED);
    assert(escort.CheckBlockedTimer==(FIXED?2:0) && p.AttackObjectRef.p==&enemy);
    escort.step();
    assert(p.MoveLocation.x==(FIXED?72:50) && escort.HasArrived==!FIXED);
    order.AttackObjectRef=&player;
    escort.Modify_Parameters(order,false,true);
    assert(p.AttackObjectRef.p==&player && escort.UseAttackObject && !escort.IsBlocked);
    p.WaypathID=100437;
    order.MoveLocation={99};
    order.MoveObjectRef=nullptr;
    escort.Modify_Parameters(order,true,true);
    assert(!escort.FirstCall && p.MoveLocation.x!=99);
    p.WaypathID=0;
    escort.Modify_Parameters(order,true,false);
    escort.step();
    assert(p.MoveLocation.x==(FIXED?99:50));
    assert(escort.UseMoveObject==!FIXED);
    order.Set_Movement(&enemy,1,5,false);
    escort.Modify_Parameters(order,true,false);
    escort.step();
    assert(p.MoveLocation.x==(FIXED?72:50) && escort.UseMoveObject);
    go.factory=&other;
    go.Modify_Parameters(order,true,false);
    assert(!go.FirstCall);
    auto* spot=CoverManager::Request_Cover({0},{10},4.75f);
    assert(spot==(FIXED?CoverPositions[2]:nullptr));
    if (spot) CoverManager::Release_Cover(spot);
    for (auto reason : {ACTION_COMPLETE_MOVE_NO_PROGRESS_MADE,
                        ACTION_COMPLETE_PATH_BAD_START,ACTION_COMPLETE_PATH_BAD_DEST}) {
        SoldierObserverClass bot;
        bot.CoverPosition=CoverManager::Request_Cover({0},{10},6);
        assert(bot.CoverPosition==CoverPositions[2]);
        bot.Action_Complete(&unit,99,reason);
        assert(bot.CoverPosition);
        bot.Action_Complete(&unit,INNATE_ACTION_ID,reason);
        assert(bot.CoveredAttack==!FIXED && CoverPositions[2]->used==!FIXED);
        if (FIXED) assert(bot.ActionTimer<=2 && bot.StateTimer==100000);
        bot.Release_Cover_Position();
    }
    SoldierObserverClass fallen;
    fallen.CoverPosition=CoverManager::Request_Cover({0},{10},6);
    fallen.Killed(&unit,&enemy);
    assert(CoverPositions[2]->used==!FIXED);
    fallen.Release_Cover_Position();
    printf("fixed=%d home=%g destination=%g escort=%g paths=%d\n",FIXED,
           squad.my_home_point.x,go.owner.params.MoveLocation.x,p.MoveLocation.x,go.paths);
}
