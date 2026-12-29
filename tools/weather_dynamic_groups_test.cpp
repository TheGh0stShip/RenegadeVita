// Exercise the production batch lifetime and scene cast ordering with a
// static model that can change dynamic eligibility in the middle of a ray.
#include <cassert>
#include <cstddef>
#include <vector>
#define RENEGADE_COUNT_PHYS_CAST(a,b) ((void)0)
#include "proof.inc"

struct PhysRayCollisionTestClass {
    struct ResultType { float Fraction = 1; bool StartBad = false; } hit;
    ResultType *Result = &hit;
    int CollisionGroup = 5;
    bool CheckStaticObjs = true, CheckDynamicObjs = true, NearestFirst = true;
    void *CollidedPhysObj = nullptr;
};
struct Grid {
    int count = 0, calls = 0;
    void (*on_cast)() = nullptr;
    int Get_Object_Count() const { return count; }
    bool Cast_Ray(PhysRayCollisionTestClass &) {
        ++calls;
        if (on_cast) on_cast();
        return false;
    }
};
struct PhysClass {
    Grid *owner;
    unsigned Flags;
    enum { COLLISION_MASK = 15 };
    Grid *Get_Culling_System() const { return owner; }
    bool Is_Ignore_Me() const { return true; }
    bool Cast_Ray(PhysRayCollisionTestClass &) { return false; }
#include "group.inc"
};
using Objects = std::vector<PhysClass *>;
struct RefPhysListIterator {
    Objects *objects;
    size_t at = 0;
    RefPhysListIterator(Objects *o) : objects(o) {}
    bool Is_Done() { return at == objects->size(); }
    void Next() { ++at; }
    PhysClass *Peek_Obj() { return (*objects)[at]; }
};
using NonRefPhysListIterator = RefPhysListIterator;
struct PhysicsSceneClass {
    enum { MAX_COLLISION_GROUP = 15, COLLISION_FLAG_SHIFT = 4 };
    bool AllowCollisionFlags[256] = {};
    Grid fixed, dynamic;
    Grid *StaticCullingSystem = &fixed, *DynamicCullingSystem = &dynamic;
    Objects objects, CollisionRegionList;
    RefPhysListIterator Get_Dynamic_Object_Iterator() { return &objects; }
    bool Cast_Ray(PhysRayCollisionTestClass &, bool region=false);
    bool Do_Groups_Collide(int,int);
    void Enable_Collision_Detection(int,int);
    void Disable_Collision_Detection(int,int);
    void Enable_All_Collision_Detections(int);
    void Disable_All_Collision_Detections(int);
};
#include "scene.inc"

static PhysicsSceneClass scene;
static PhysClass obj{&scene.dynamic, 2};
static void check(PhysicsSceneClass &s, bool visit, int group=5, bool nearest=true, bool dynamic=true) {
    int before = s.dynamic.calls;
    PhysRayCollisionTestClass ray;
    ray.CollisionGroup = group;
    ray.NearestFirst = nearest;
    ray.CheckDynamicObjs = dynamic;
    s.Cast_Ray(ray);
    assert(s.dynamic.calls == before + visit);
}
int main() {
    static PhysicsSceneClass other;
    scene.objects.push_back(&obj);
    scene.dynamic.count = 1;
    scene.Enable_Collision_Detection(5, 3);
    for (int trial=0; trial<8; ++trial) {
        WeatherRayBatch batch(&scene,5,true);
        check(scene,false);
        check(scene,true,4);
        check(scene,true,5,false);
        check(other,true);
        switch (trial) {
            case 0: scene.fixed.on_cast = [] { obj.Set_Collision_Group(3); }; break;
            case 1: scene.fixed.on_cast = [] { scene.Enable_Collision_Detection(2,5); }; break;
            case 2: scene.fixed.on_cast = [] { scene.Enable_All_Collision_Detections(2); }; break;
            case 3: scene.fixed.on_cast = [] { scene.Disable_All_Collision_Detections(2); }; break;
            case 4: scene.fixed.on_cast = [] { scene.Disable_Collision_Detection(2,5); }; break;
            case 5: scene.fixed.on_cast = [] { WeatherRayBatch::Invalidate(); }; break;
            case 6: scene.fixed.on_cast = [] { WeatherRayBatch nested(&other,5,true); }; break;
            default: scene.fixed.on_cast = [] { obj.Set_Collision_Group(0x12); }; break;
        }
        check(scene,trial != 7);
        scene.fixed.on_cast = nullptr;
        check(scene,false,5,true,false);
        obj.Set_Collision_Group(2);
        scene.Disable_Collision_Detection(2,5);
    }
    check(scene,true);
    // Eligible (even if ignored), foreign or missing members, and small
    // batches must all take the original path.
    for (int i=0; i<4; ++i) {
        obj.owner = i==1 ? &other.dynamic : &scene.dynamic;
        obj.Set_Collision_Group(i==0 ? 3 : 2);
        scene.dynamic.count = i==2 ? 2 : 1;
        WeatherRayBatch batch(&scene,5,i!=3);
        check(scene,true);
    }
    { WeatherRayBatch batch(&scene,5,true); check(scene,false); }
    check(scene,true);
}
