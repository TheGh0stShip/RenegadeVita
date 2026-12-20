"""Exercise staged visible lists and first-person preparation with host doubles."""
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def function(path, start):
    text = (ROOT / path).read_text(encoding="latin1")
    pos = text.index(start)
    return text[pos:text.index('\n}', pos)+2]


class CampaignTests(unittest.TestCase):
    def test_visible_order_and_saved_inventory(self):
        src = r"""
#include <cassert>
#include <vector>
#include <string>
#include <cstdint>
#define RENEGADE_VITA_PORT 1
#define WWPROFILE(...)
#define A30_Vita_Log(...)
struct RenderInfoClass {};
struct ShaderClass {
    enum {DEPTH_WRITE_DISABLE=0, ALPHATEST_DISABLE=0, SRCBLEND_SRC_ALPHA=2,
          DSTBLEND_ONE_MINUS_SRC_ALPHA=5};
    int depth=0, test=0, src=2, dst=5;
    int Get_Depth_Mask() const{return depth;}
    int Get_Alpha_Test() const{return test;}
    int Get_Src_Blend_Func() const{return src;}
    int Get_Dst_Blend_Func() const{return dst;}
};
struct MeshModelClass {
    ShaderClass shader;
    int passes=1;
    bool mixed=false;
    int Get_Pass_Count(){return passes;}
    bool Has_Shader_Array(int){return mixed;}
    ShaderClass Get_Single_Shader(int){return shader;}
};
struct RenderObjClass {
    enum {CLASSID_MESH=0};
    int type=1;
    bool translucent=false;
    int Class_ID(){return type;}
    bool Is_Translucent(){return translucent;}
};
struct MeshClass : RenderObjClass {
    MeshModelClass model;
    MeshModelClass *Peek_Model(){return &model;}
};
struct PhysClass {
    int id,kind,refs=1;
    MeshClass mesh;
    PhysClass(int i,int k,bool t):id(i),kind(k){mesh.translucent=t;}
    RenderObjClass *Peek_Model(){return &mesh;}
    bool As_DoorPhysClass(){return kind==1;}
    bool As_ElevatorPhysClass(){return kind==2;}
    PhysClass *As_StaticPhysClass(){return this;}
    bool Is_Occluder(){return true;}
    void Add_Ref(){++refs;}
    void Release_Ref(){--refs;}
};
using RefPhysListClass=std::vector<PhysClass*>;
struct RefPhysListIterator {
    RefPhysListClass *items;
    size_t i=0;
    RefPhysListIterator(RefPhysListClass *a):items(a){}
    void First(RefPhysListClass *a){ items=a; i=0; }
    bool Is_Done(){return i==items->size();}
    void Next(){++i;}
    PhysClass *Peek_Obj(){return items->at(i);}
};
int mode=1;
namespace WW3D { int Get_Mesh_Draw_Mode(){return mode;} enum { MESH_DRAW_MODE_NONE }; }
namespace RenegadeVitaRenderer {
    bool open;
    void Begin_Opaque_Sort_Window(){assert(!open); open=true;}
    void End_Opaque_Sort_Window(){assert(open); open=false;}
}
struct PhysicsSceneClass {
    bool debug=false;
    std::vector<int> draws;
    bool Is_Backface_Occluder_Debug_Enabled(){return debug;}
    void Render_Object(RenderInfoClass&, PhysClass *obj){draws.push_back(obj->id);}
    void Render_Objects(RenderInfoClass&,RefPhysListClass*,RefPhysListClass*,RefPhysListClass*);
};
struct WeaponClass {
    const char *name;
    bool Get_Definition(){return true;}
    const char *Get_First_Person_Model_Name(){return name;}
};
struct WeaponBagClass {
    int index=0;
    std::vector<WeaponClass*> items;
    int Get_Count(){return int(items.size());}
    int Get_Index(){return index;}
    WeaponClass *Peek_Weapon(int i){assert(i>0); return items.at(i);}
} bag;
struct SoldierGameObj { WeaponBagClass *Get_Weapon_Bag(){return &bag;} } player;
namespace CombatManager { SoldierGameObj *star; SoldierGameObj *Get_The_Star(){return star;} }
struct A31VitaLoadingPresenter { int refreshes=0; void Render_Original_Progress(const char*){++refreshes;} };
uint64_t now, cost;
bool floor_hit;
uint64_t sceKernelGetProcessTimeWide(){return now;}
bool Level_Preload_Memory_Floor_Reached(){return floor_hit;}
std::string warmed;
void Warm_First_Person_Weapon(const char *n,unsigned&,unsigned&,unsigned&){ warmed+=n; now+=cost; }
struct C4ViewPlan {
    const char *model[3] = {"T", nullptr, "R"};
    void Collect() {}
};
"""
        src += function("staging/wwphys/pscene.cpp","void PhysicsSceneClass::Render_Objects(")
        src += '\n'+function("port/platform/vita/a31_vita_runtime.cpp","static void Warm_Campaign_Weapon_Views(")
        src += '\n'+function("port/platform/vita/a31_vita_runtime.cpp","static void Warm_Multiplayer_C4_Views(")
        src += r"""
int main(){
    PhysicsSceneClass scene;
    RenderInfoClass info;
    PhysClass world(1,0,false),door(2,1,true),wall(3,0,false),lift(4,2,true),npc(5,0,true),solid(6,1,false);
    RefPhysListClass ws{&world},objects{&door,&wall,&lift,&solid},dyn{&npc};
    auto expect=[&](std::vector<int> order){
        scene.draws.clear();
        scene.Render_Objects(info,&ws,&objects,&dyn);
        assert(order==scene.draws && !RenegadeVitaRenderer::open);
        assert(door.refs==1 && lift.refs==1);
    };
    expect({1,3,6,5,2,4});
    PhysClass cat(7,0,true),cut(8,0,true),staticGlass(9,0,true);
    cat.mesh.type=cut.mesh.type=staticGlass.mesh.type=0;
    cut.mesh.model.shader={1,1,1,0};
    ws={&cat,&world,&cut};objects.push_back(&staticGlass);
    expect({1,8,3,6,5,7,9,2,4});
    assert(cat.refs==1 && staticGlass.refs==1);
    scene.debug=true;expect({7,1,8,2,3,4,6,9,5});scene.debug=false;
    cat.mesh.model.mixed=true;staticGlass.mesh.model.passes=2;
    expect({7,1,8,3,6,9,5,2,4});
    cat.mesh.model.mixed=false;objects.pop_back();
    ws.assign(65,&cat);
    std::vector<int> full{7,3,6,5};full.insert(full.end(),64,7);
    full.push_back(2);full.push_back(4);expect(full);assert(cat.refs==1);
    ws={&world};
    scene.debug=true;expect({1,2,3,4,6,5});
    scene.debug=false;mode=0;expect({5});
    mode=1;objects.assign(33,&door);
    std::vector<int> overflow(35,2);overflow[0]=1;overflow[2]=5;
    expect(overflow);
    WeaponClass rifle{"R"},sniper{"S"},empty{""};
    A31VitaLoadingPresenter presenter;
    bool pending=false;
    auto run=[&](){ warmed.clear();Warm_Campaign_Weapon_Views(presenter,"M02",&pending); };
    run(); assert(warmed.empty() && pending);
    CombatManager::star=&player;
    bag.items={nullptr};
    run();assert(warmed.empty() && pending);
    bag.items={nullptr,&rifle,nullptr,&empty,&sniper};bag.index=4;
    if(pending) run();
    assert(!pending && warmed=="SR" && bag.index==4 && presenter.refreshes==2);
    if(pending) run();
    assert(presenter.refreshes==2);
    cost=1500000;run();assert(warmed=="S" && !pending);
    floor_hit=true;run();assert(warmed.empty() && !pending);
    cost=0;floor_hit=false;bag.index=-1;run();assert(warmed=="RS");
    bag.items.assign(12,&rifle);run();assert(warmed.size()==8);
    auto c4=[&](){warmed.clear(); presenter.refreshes=0; Warm_Multiplayer_C4_Views(presenter);};
    floor_hit=true;c4();assert(warmed.empty() && !presenter.refreshes);
    floor_hit=false;cost=1000000;c4();assert(warmed=="T" && presenter.refreshes==1);
    cost=1;c4();assert(warmed=="TR" && presenter.refreshes==2);
}
"""
        with tempfile.TemporaryDirectory() as temp:
            exe = Path(temp)/'test'
            subprocess.run(['g++','-std=c++17','-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all','-O1','-x','c++','-','-o',exe],
                           input=src, text=True, check=True)
            subprocess.run([exe], check=True, timeout=10)
