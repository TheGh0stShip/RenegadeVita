"""Exercise the original loader's guarded middle-LOD material correction."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.original_owner_source_replay import replay_to_patch


class MediumGunMaterial(unittest.TestCase):
    def test_exact_stock_bindings_only(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            replay_to_patch(root, 'ww3d2', ('meshmdlio.cpp',), 'ww3d2-a36-medium-gun.patch')
            source = (root / 'meshmdlio.cpp').read_text(encoding='latin1')
            start = source.index('// Both stock archives')
            fix = source[start:source.index('install_materials(context);', start)]
            program = r"""
#include <cassert>
#include <cstddef>
#include <strings.h>
#define stricmp strcasecmp
struct TextureClass {
    const char *name;
    const char *Get_Texture_Name() { return name; }
};
struct ShaderClass {
    enum { DSTBLEND_ZERO=0 };
    int bits;
    int Get_Bits() const { return bits; }
    int Get_Dst_Blend_Func() const { return bits; }
};
struct Context {
    TextureClass textures[3]={{"v_gdi_medtnk.tga"},{"18_medt_basket.tga"},{"gdilogo.tga"}};
    int Texture_Count(){ return 3; }
    int Shader_Count(){ return 2; }
    TextureClass *Peek_Texture(int i){ return &textures[i]; }
    ShaderClass Peek_Shader(int i){ return {i}; }
};
struct Mesh {
    Context ctx, *context=&ctx;
    Mesh *DefMatDesc=this, *AlternateMatDesc=nullptr;
    int ids[78], shaders[78];
    bool sorted=true;
    enum { SORT, SORT_LEVEL_NONE, SortLevel=SORT_LEVEL_NONE };
    const char *name="V_GDI_MEDTNK.V_GUN1";
    const char *Get_Name(){return name;}
    int Get_Polygon_Count(){return 78;}
    int Get_Vertex_Count(){return 110;}
    int Get_Pass_Count(){return 1;}
    TextureClass *Peek_Texture(int i,int,int){return ctx.Peek_Texture(ids[i]);}
    ShaderClass Get_Shader(int i,int){return {shaders[i]};}
    void Set_Texture(int i,TextureClass *t,int,int){ids[i]=int(t-ctx.textures);}
    void Set_Shader(int i,ShaderClass s,int){shaders[i]=s.bits;}
    void Set_Flag(int,bool b){sorted=b;}
    void load(){
""" + fix + r"""
    }
};
int main(){
    for(int n=0;n<7;++n){
        Mesh m;
        for(int i=0;i<78;++i){
            m.ids[i]=i<16?0:i<72?2:1;
            m.shaders[i]=i>=16;
        }
        if(n==1)m.ids[77]=0;
        if(n==2)m.shaders[77]=0;
        if(n==3)m.name="V_GDI_MEDTNK.V_GUN0";
        if(n==4)m.ctx.textures[2].name="custom.tga";
        if(n==5)m.AlternateMatDesc=&m;
        if(n==6)m.ids[0]=2;
        Mesh before=m;
        m.load();
        assert(m.sorted==(n!=0));
        for(int i=0;i<78;++i){
            assert(m.ids[i]==(n?before.ids[i]:0));
            assert(m.shaders[i]==(n?before.shaders[i]:0));
        }
    }
}
"""
            path = root / 'gun.cpp'
            path.write_text(program)
            subprocess.run(['g++', '-std=c++17', '-Wall', '-Werror', str(path),
                            '-o', str(root / 'gun')], check=True)
            subprocess.run([str(root / 'gun')], check=True)
