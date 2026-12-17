// The Python runner inserts the engine's sight and damage callbacks and
// state transition, decision gates and attack guard here.
#include <cassert>
#include <cstdio>
#include <initializer_list>
#define Debug_Say(x) ((void)0)
#define WWASSERT assert
#define WWPROFILE(x) ((void)0)
enum { SOLDIER_INNATE_EVENT_ENEMY_SEEN, SOLDIER_INNATE_EVENT_BULLET_HEARD,
       SOLDIER_INNATE_ACTIONS };
enum { SOLDIER_AI_RELAXED_IDLE, SOLDIER_AI_ALERT_IDLE, SOLDIER_AI_CONDITIONAL_IDLE,
       SOLDIER_AI_FOOTSTEPS_HEARD, SOLDIER_AI_GUNSHOT_HEARD, SOLDIER_AI_BULLET_HEARD,
       SOLDIER_AI_ENEMY_SEEN };
enum { DIALOG_STATE_FROM_IDLE_TO_SEARCH, DIALOG_STATE_FROM_IDLE_TO_COMBAT,
       DIALOG_STATE_FROM_COMBAT_TO_SEARCH, DIALOG_STATE_FROM_COMBAT_TO_IDLE,
       DIALOG_STATE_FROM_SEARCH_TO_COMBAT, DIALOG_STATE_FROM_SEARCH_TO_IDLE };
namespace WWMath { float Random_Float(float a,float) { return a; } }
const int StatePriorities[]={0,1,2,3,4,5,6};
struct Duration { int StateDuration=100, NextState=0; } StateData[7];
struct Vector3 {
    float x;
    Vector3(float x=0, float=0, float=0) : x(x) {}
    void operator-=(Vector3 p) { x -= p.x; }
    Vector3 operator-(Vector3 p) const { return Vector3(x-p.x); }
    float Length() const { return x < 0 ? -x : x; }
    float Length2() const { return x*x; }
};
struct { float Get_Float() { return 0.5f; } } FreeRandom;
struct GameObject {
    float pos, health;
    bool hostile=true, sleeping=false, enabled=true, physical=true;
    bool Is_Hibernating() { return sleeping; }
    GameObject* As_SmartGameObj() { return this; }
    GameObject* As_SoldierGameObj() { return this; }
    GameObject* As_PhysicalGameObj() { return physical ? this : nullptr; }
    GameObject* Get_Defense_Object() { return this; }
    float Get_Health() { return health; }
    void Get_Position(Vector3* out) { out->x=pos; }
    bool Is_Enemy(GameObject*) { return hostile; }
    bool busy=false, actions=true;
    int dialogue=0;
    GameObject* Get_Action() { return this; }
    bool Is_Busy() { return busy; }
    void Reset_Loiter_Delay() {}
    void Say_Dialogue(int) { ++dialogue; }
    bool Is_Innate_Enabled(int event) {
        return event==SOLDIER_INNATE_ACTIONS ? actions :
               enabled && event==SOLDIER_INNATE_EVENT_ENEMY_SEEN;
    }
};
using SmartGameObj=GameObject;
using SoldierGameObj=GameObject;
using PhysicalGameObj=GameObject;
struct Ref {
    GameObject* value;
    operator GameObject*() { return value; }
    GameObject* Get_Ptr() { return value; }
    void operator=(GameObject* p) { value=p; }
};
struct SoldierObserverClass {
    Ref EnemyObject;
    int State=SOLDIER_AI_ENEMY_SEEN, ActionTimer=7, StateTimer=0;
    int alerts=0, seen=0, issued=0;
    void Enemy_Seen(GameObject*,GameObject*);
    void Damaged(GameObject*,GameObject*,float);
    void attack();
    int LastEvent=0;
    float ConversationTimer=0;
    bool IsAlerted=false;
    Vector3 AlertPosition;
    void State_Changed(GameObject*) { ActionTimer=0; }
    void Action_Reset(GameObject*) { assert(false); }
    void State_Act(GameObject*,bool) { ++seen; ActionTimer=5; }
    bool Set_State(GameObject*,int,const Vector3&,GameObject* enemy=nullptr);
    void Think(GameObject*,bool);
    void Notify_Neighbors_Enemy(GameObject*,GameObject*) { ++alerts; }
};
// OBSERVER_CALLBACKS

int main() {
    GameObject soldier{0,100}, corpse{1,0}, live{12,100}, other{-12,100}, near{2,100};
    SoldierObserverClass sight{{&corpse}};
    sight.Enemy_Seen(&soldier,&live);
    assert(sight.seen==FIXED && sight.alerts==0 && sight.ActionTimer==(FIXED?5:7));
    assert(sight.EnemyObject.value==(FIXED?&live:&corpse));
    SoldierObserverClass damage{{&corpse}};
    damage.Damaged(&soldier,&live,5);
    assert(damage.EnemyObject.value==(FIXED?&live:&corpse));
    assert(damage.ActionTimer==(FIXED?0:7));
    SoldierObserverClass late{{&live}};
    late.Damaged(&soldier,&corpse,5);
    assert(late.EnemyObject.value==(FIXED?&live:&corpse));
    SoldierObserverClass stale{{&corpse}};
    stale.attack();
    assert(stale.issued==!FIXED && stale.StateTimer==(FIXED?100000:0));
    SoldierObserverClass missing{{nullptr}};
    missing.Enemy_Seen(&soldier,&live);
    assert(missing.seen==FIXED && missing.ActionTimer==(FIXED?5:6));
    SoldierObserverClass guard{{&near}};
    guard.Enemy_Seen(&soldier,&live);
    guard.Enemy_Seen(&soldier,&corpse);
    guard.Damaged(&soldier,&live,5);
    assert(!guard.seen && guard.EnemyObject.value==&near && guard.ActionTimer==7);
    SoldierObserverClass active{{&live}};
    active.Enemy_Seen(&soldier,&live);
    active.Enemy_Seen(&soldier,&other);
    assert(!active.seen && active.EnemyObject.value==&other && active.ActionTimer==5);
    active.attack();
    assert(active.issued==1);
    near.hostile=false;
    active.Damaged(&soldier,&near,1);
    assert(active.EnemyObject.value==&other);
    near.hostile=true;
    active.Damaged(&soldier,&near,1);
    assert(active.EnemyObject.value==&near && active.ActionTimer==0);
    assert(soldier.dialogue==0);
    for (int mode : {0,1}) {
        SoldierObserverClass deferred{{&corpse}};
        soldier.busy=mode==0;
        soldier.actions=mode==0;
        deferred.Enemy_Seen(&soldier,&live);
        assert(!deferred.seen && deferred.ActionTimer==(FIXED?0:7));
        soldier.busy=false;
        soldier.actions=true;
        deferred.Think(&soldier,false);
        assert(deferred.seen==FIXED);
    }
    SoldierObserverClass idle{{nullptr}};
    idle.State=SOLDIER_AI_RELAXED_IDLE;
    idle.Enemy_Seen(&soldier,&live);
    assert(idle.alerts==1 && soldier.dialogue==1 && idle.seen==1);
    SoldierObserverClass disabled{{&corpse}};
    soldier.enabled=false;
    disabled.Enemy_Seen(&soldier,&live);
    assert(!disabled.seen && disabled.ActionTimer==7);
    soldier.enabled=true;
    soldier.sleeping=true;
    disabled.Enemy_Seen(&soldier,&live);
    disabled.Damaged(&soldier,&live,5);
    assert(!disabled.seen && disabled.EnemyObject.value==&corpse);
    printf("fixed=%d sight=%d timer=%d stale attacks=%d\n",FIXED,sight.seen,sight.ActionTimer,stale.issued);
}
