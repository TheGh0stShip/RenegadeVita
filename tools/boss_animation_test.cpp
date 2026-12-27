// The included methods come from the staged engine. Record engine calls only.
#include <cassert>
#include <string>

struct Vector3 {
    float Z;
    Vector3(float=0,float=0,float z=0): Z(z) {}
    void Set(float,float,float) {}
    void Normalize() {}
    Vector3 operator-(Vector3 v) const { return {0,0,Z-v.Z}; }
    Vector3 operator*(float v) const { return {0,0,Z*v}; }
};
struct Matrix3D {
    float z=0;
    Vector3 Get_Translation() const { return {0,0,z}; }
};
struct Tree {
    Matrix3D pivots[2]={{1},{2}};
    int Num_Pivots() const { return 2; }
    const Matrix3D &Get_Transform(int i) { assert(i>=0 && i<2); return pivots[i]; }
    bool Simple_Evaluate_Pivot(int i, Matrix3D, Matrix3D *tm) {
        *tm=Get_Transform(i); return true;
    }
    bool Simple_Evaluate_Pivot(int,int i,float frame,Matrix3D,Matrix3D *tm) {
        *tm=Get_Transform(i); tm->z+=frame; return true;
    }
};
struct CastResultStruct { bool ComputeContactPoint; };
struct AABoxClass { Vector3 Center,Extent; };
struct AABoxCollisionTestClass {
    struct Mesh { const char *Get_Name() { return "mesh"; } } *CollidedRenderObj=nullptr;
    AABoxCollisionTestClass(AABoxClass,Vector3,CastResultStruct*,int) {}
};
enum {NONE,BASE_POSE,SINGLE_ANIM,BLEND,COLLISION_TYPE_PROJECTILE,
      HAVOC_STATE_FLYING, RAVESHAW_STATE_NOTHING, ATTACK_STATE_MELEE};
struct Animatable3DObjClass {
    Tree *HTree=nullptr;
    int index=1, CurMotionMode=SINGLE_ANIM;
    struct { int Motion=1; } ModeAnim;
    Matrix3D Transform{99};
    void Validate_Transform() {}
    bool Is_Hierarchy_Valid() { return true; }
    void Update_Sub_Object_Transforms() {}
    void Validate_Pose() { if (!Is_Hierarchy_Valid()) Update_Sub_Object_Transforms(); }
    float Compute_Current_Frame() const { return 50; }
    const Matrix3D &Get_Transform() const { return Transform; }
    Tree *Get_HTree() { return HTree; }
    int Get_Num_Bones() { return HTree->Num_Pivots(); }
    int Get_Bone_Index(const char*) { return index; }
    bool hit=true;
    bool Cast_AABox(AABoxCollisionTestClass&) { return hit; }
    const Matrix3D &Get_Bone_Transform(const char*) { return Transform; }
    const Matrix3D &Get_Bone_Transform(int);
    bool Simple_Evaluate_Bone(int,Matrix3D*) const;
    bool Simple_Evaluate_Bone(int,float,Matrix3D*) const;
};
using RenderObjClass=Animatable3DObjClass;
using StringClass=std::string;
struct OffenseObjectClass { float value; OffenseObjectClass(float v,int): value(v) {} };
struct SoldierGameObj;
SoldierGameObj *COMBAT_STAR=nullptr;
struct SoldierGameObj {
    RenderObjClass *model=nullptr;
    bool vanish=false, physical=true, remove_on_contact=false;
    float damage=0;
    int collisions=0, impulses=0;
    RenderObjClass *Peek_Model() { return model; }
    SoldierGameObj *Peek_Physical_Object() { return physical ? this : nullptr; }
    SoldierGameObj *As_Phys3Class() { return this; }
    void Collide(Vector3) { ++collisions; if(remove_on_contact) COMBAT_STAR=nullptr; }
    void Apply_Impulse(Vector3) { ++impulses; }
    void Apply_Damage_Extended(OffenseObjectClass o,float,Vector3,StringClass) {
        damage+=o.value;
        if (vanish) COMBAT_STAR=nullptr;
    }
};
std::string events;
struct DefinitionClass { int Get_ID() { return 1; } };
struct DefinitionMgrClass {
    static DefinitionClass *Find_Named_Definition(const char*) {
        static DefinitionClass d; return &d;
    }
};
struct ExplosionManager {
    static void Create_Explosion_At(int,Vector3,void*) { events+='E'; }
};
struct State { void Set_State(int s) { if(s==HAVOC_STATE_FLYING) events+='F'; } };
struct HumanAnimControlClass {
    float frame=0;
    bool Is_Complete() { return false; }
    float Get_Current_Frame() { return frame; }
    float Get_Target_Frame() { return 174; }
    void Set_Target_Frame(float) {}
    void Set_Anim_Speed_Scale(float v) { assert(v==1); events+='S'; }
};
struct Boss {
    HumanAnimControlClass anim;
    State AttackState,RaveshawState,HavocState;
    Vector3 StarPos;
    RenderObjClass *model=nullptr;
    float LastMeleeAnimFrame=0;
    bool HasMeleeAttackHit=false;
    const char *AttackingBoneName="";
    HumanAnimControlClass *Get_Anim_Control() { return &anim; }
    RenderObjClass *Peek_Model() { return model; }
    Boss *Peek_Human_Phys() { return this; }
    void Jump_To_Point(Vector3) { events+='J'; }
    float Get_Distance_From_Ground() { return 2; }
    void Determine_New_Overall_State() {}
    void Attach_Sound(const char*,const char*) { events+='A'; }
    bool Apply_Bone_Collision_Damage(const char*);
    bool Apply_Bone_Collision_Damage(float,const char*);
    void punch();
    void grab();
    void slam();
};
#include "callbacks.inc"

int main(int argc,char **argv) {
    assert(argc==2);
    const std::string test=argv[1];
    Tree tree;
    RenderObjClass model;
    model.HTree=&tree;
    Boss b;
    b.model=&model;
    SoldierGameObj star;
    star.model=&model;
    COMBAT_STAR=&star;
    if(test=="punch") {
        for(int prev=0;prev<45;prev++) for(int now=prev;now<45;now++) {
            b.LastMeleeAnimFrame=prev;
            b.anim.frame=now;
            b.AttackingBoneName="previous";
            std::string hand="previous";
            for(int f : {10,13,21,30,42})
                if(prev<f && f<=now) hand=f==30 ? "C L HAND" : "C R HAND";
            b.punch();
            assert(hand==b.AttackingBoneName);
        }
    } else if(test=="grab" || test=="slam") {
        for(int step=1;step<=100;step++) {
            events.clear();
            b.LastMeleeAnimFrame=0;
            b.model=&model;
            model.hit=false;
            // Isolate animation events with a live player outside melee range.
            for(int f=step; f<101+step; f+=step) {
                b.anim.frame=f>100 ? 100 : f;
                if(test=="grab") b.grab(); else b.slam();
            }
            assert(events==(test=="grab" ? "SF" : "JE"));
        }
    } else if(test=="collision") {
        for(int i : {-1,0,2}) {
            model.index=i;
            assert(!b.Apply_Bone_Collision_Damage("missing"));
            assert(!b.Apply_Bone_Collision_Damage(500,"missing"));
        }
        model.index=1;
        assert(b.Apply_Bone_Collision_Damage("hand"));
        assert(star.damage==5 && star.collisions==1);
        star.vanish=true;
        assert(b.Apply_Bone_Collision_Damage(500,"pelvis"));
        assert(star.damage==505 && star.collisions==1 && !COMBAT_STAR);
        assert(!b.Apply_Bone_Collision_Damage("hand"));
        COMBAT_STAR=&star;
        star.vanish=false;
        assert(b.Apply_Bone_Collision_Damage(500,"pelvis"));
        assert(star.damage==1005 && star.collisions==2 && star.impulses==1);
        star.remove_on_contact=true;
        assert(b.Apply_Bone_Collision_Damage(500,"pelvis"));
        assert(star.damage==1505 && star.collisions==3 && star.impulses==1 && !COMBAT_STAR);
        COMBAT_STAR=&star;
        star.physical=false;
        assert(b.Apply_Bone_Collision_Damage("hand"));
        assert(star.damage==1510 && star.collisions==3);
        star.model=nullptr;
        assert(!b.Apply_Bone_Collision_Damage("hand"));
        star.model=&model;
        assert(!b.Apply_Bone_Collision_Damage(nullptr));
        model.HTree=nullptr;
        assert(!b.Apply_Bone_Collision_Damage("hand"));
        model.HTree=&tree;
        b.model=nullptr;
        assert(!b.Apply_Bone_Collision_Damage(500,"pelvis"));
    } else if(test=="hierarchy") {
        Matrix3D tm;
        assert(model.Get_Bone_Transform(1).z==2);
        model.CurMotionMode=BLEND;
        model.Simple_Evaluate_Bone(1,&tm);
        assert(tm.z==2);
        for(int i : {-1,2,65000}) {
            assert(model.Get_Bone_Transform(i).z==99);
            model.Simple_Evaluate_Bone(i,&tm);
            assert(tm.z==99);
        }
        model.HTree=nullptr;
        model.Simple_Evaluate_Bone(1,&tm);
        assert(tm.z==99 && !model.Simple_Evaluate_Bone(1,nullptr));
        assert(!model.Simple_Evaluate_Bone(1,1,nullptr));
    } else assert(false);
}
