"""Exercise the staged HLOD flat walk against its original accessors and real WWMath."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PROGRAM = r'''
#include "aabox.h"
#include "sphere.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
namespace Test {
#define WWASSERT(c) CHECK(c)
#define CHECK(c) do {if(!(c)){fprintf(stderr,"line %d: %s\n",__LINE__,#c);abort();}}while(0)
struct Scene;
struct RenderObjClass {
    Scene *scene;
    int id,refs;
    void event(int);
    void Add_Ref(){++refs;event(1);}
    void Release_Ref(){CHECK(refs>0);event(4);--refs;}
    int Num_Refs(){return refs;}
    void Get_Obj_Space_Bounding_Sphere(SphereClass &);
    void Get_Obj_Space_Bounding_Box(AABoxClass &);
};
struct ModelNodeClass {RenderObjClass* Model;int BoneIndex;};
struct ModelArrayClass:std::vector<ModelNodeClass> {int Count() const{return int(size());}};
struct Scene {
    const int LodCount=4;
    ModelArrayClass Lod[4],AdditionalModels;
    RenderObjClass objects[90];
    std::vector<int> trace;
    Matrix3D bones[8];
    mutable int scans=0;
    int change=0;
    Scene(){
        for(int i=0;i<90;++i)objects[i]={this,i,0};
        for(int i=0;i<8;++i){
            bones[i].Make_Identity();
            bones[i].Set_Translation(Vector3(i?i*15.f:-0.f,i?i*0.25f:-0.f,-0.f));
        }
    }
    void add(int lod,int obj,int bone){
        (lod==4?AdditionalModels:Lod[lod]).push_back({objects+obj,bone});
        ++objects[obj].refs;
    }
    const Matrix3D &Get_Transform(int b){CHECK(b>=0&&b<8);trace.push_back(-1-b);return bones[b];}
    ACCESSORS
    void walk(bool fast, SphereClass &sphere,MinMaxAABoxClass &box) {
        if(!Get_Num_Sub_Objects())return;
        RenderObjClass *robj=nullptr;
        Scene *HTree=this;
        AABoxClass obj_aabox;
        int i;
        if(fast) {
            PRODUCTION
        } else {
            for(i=0;i<Get_Num_Sub_Objects();++i){
                robj=Get_Sub_Object(i);
                const Matrix3D &tm=Get_Transform(Get_Sub_Object_Bone_Index(robj));
                SphereClass s;
                robj->Get_Obj_Space_Bounding_Sphere(s);
                s.Transform(tm);
                if(i)sphere.Add_Sphere(s);else sphere=s;
                AABoxClass b;
                robj->Get_Obj_Space_Bounding_Box(b);
                if(i){b.Transform(tm);box.Add_Box(b);}else{box.Init(b);box.Transform(tm);}
                robj->Release_Ref();
            }
        }
    }
};
void RenderObjClass::event(int op){scene->trace.push_back(id*1000+op*100+refs);}
void RenderObjClass::Get_Obj_Space_Bounding_Sphere(SphereClass&s){
    event(2);s.Init(Vector3(id?float(id%9):-0.f,-0.f,0.f),id?0.25f:-0.f);
    if(id==2 && scene->change) {
        int change=scene->change;
        scene->change=0;
        if(change==1)scene->add(0,7,4);
        if(change==2){auto &g=scene->Lod[0];--g.back().Model->refs;g.pop_back();}
        if(change==3)scene->add(4,2,6);
        if(change==4){auto &g=scene->Lod[2];--g[0].Model->refs;g.clear();}
    }
}
void RenderObjClass::Get_Obj_Space_Bounding_Box(AABoxClass&b){
    event(3);b.Center=Vector3(id?-float(id):0.f,-0.f,0.f);
    b.Extent=Vector3(id?0.5f:-0.f,1.f,0.f);
}
void run(int which){
    Scene a,b;
    for(Scene*s:{&a,&b}){
        if(which==1)s->add(4,0,0);
        if(which==2){s->add(0,0,0);s->add(2,0,7);s->add(4,0,6);s->add(4,2,4);s->add(4,2,6);}
        if(which==3){s->add(2,0,0);s->add(4,2,7);++s->objects[2].refs;}
        if(which>=4&&which<=7){s->add(0,1,1);s->add(2,2,2);s->add(4,3,3);s->change=which-3;}
        if(which==8)for(int i=0;i<87;++i)s->add(i%5,i,i%8);
        if(which>=9)for(int i=0;i<which%47;++i)s->add((which*i+i/2)%5,(13*i+which)%17,(which+3*i)%8);
    }
    SphereClass x,y;MinMaxAABoxClass bx,by;
    a.walk(false,x,bx);b.walk(true,y,by);
    CHECK(a.trace==b.trace);
    if(!a.trace.empty()){CHECK(!memcmp(&x,&y,sizeof x));CHECK(!memcmp(&bx,&by,sizeof bx));}
    if(which==1){const float negative_zero=-0.0f;CHECK(!memcmp(&x.Radius,&negative_zero,sizeof(float)));}
    for(int i=0;i<90;++i)CHECK(a.objects[i].refs==b.objects[i].refs);
    if(which==2)CHECK(b.scans==5);
    if(which==3)CHECK(b.scans==1);
    if(which==8)CHECK(a.scans==87 && b.scans==0);
}
}
int main(){for(int i=0;i<2048;++i)Test::run(i);}
'''

class BoundsTest(unittest.TestCase):
    def test_flattened_bone_selection(self):
        source = (ROOT / 'staging/ww3d2/hlod.cpp').read_text(encoding='latin1')
        def accessor(sig):
            start = source.index(sig)
            end = source.index('\n}', start) + 2
            return source[start:end].replace('HLodClass::', '').replace('const\n{','const\n{ ++scans;' if 'Bone_Index' in sig else 'const\n{')
        helpers = '\n'.join(accessor(s) for s in (
            'int HLodClass::Get_Num_Sub_Objects(void) const',
            'RenderObjClass * HLodClass::Get_Sub_Object(int index) const',
            'int HLodClass::Get_Sub_Object_Bone_Index(RenderObjClass * subobj) const'))
        begin = source.index('HTree->Update_Bounds_Pose();') + len('HTree->Update_Bounds_Pose();')
        end = source.index('ObjSphere = sphere;', begin)
        text = PROGRAM.replace('ACCESSORS', helpers).replace('PRODUCTION', source[begin:end])
        with tempfile.TemporaryDirectory() as temp:
            d = Path(temp)
            (d/'test.cpp').write_text(text, encoding='latin1')
            cmd = ['g++','-std=gnu++17','-O1','-no-pie','-fsanitize=address,undefined','-fno-sanitize-recover=all',
                   '-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-fno-strict-aliasing',
                   '-D_UNIX=1','-DRENEGADE_HOST_ABI_TEST=1','-DRENEGADE_VITA_PORT=1','-DNDEBUG=1','-w',
                   '-include',str(ROOT/'port/compatibility/include/msvc_compat.h')]
            for inc in ('port/platform','port/compatibility/include','staging/ww3d2','staging/wwmath',
                        'staging/wwlib','staging/wwsaveload','upstream/CnC_Renegade/Code/wwdebug'):
                cmd.extend(['-I',str(ROOT/inc)])
            maths = [str(ROOT/'staging/wwmath'/m) for m in ('matrix3d.cpp','quat.cpp','wwmath.cpp')]
            subprocess.run(cmd+['test.cpp',*maths,'-o','test'], cwd=d, check=True)
            subprocess.run(['./test'],cwd=d,check=True,timeout=20)

if __name__ == '__main__':
    unittest.main()
