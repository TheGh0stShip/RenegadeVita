"""Exercise the real menu selection, mesh queue and descending WW3D flush."""
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def fixture(staged):
    def source(name):
        return (ROOT / 'staging' / name).read_text(encoding='latin1')

    menu = source('commando/dlgmainmenu.cpp')
    mesh = source('ww3d2/mesh.cpp')
    ww3d = source('ww3d2/ww3d.cpp')
    setup = menu[menu.index('\n', menu.index('Create_Render_Obj ("IF_RENLOGO")')):
                 menu.index('TitleTransModel\t= WW3DAssetManager')]
    queue = mesh[mesh.index('unsigned int sort_level = (unsigned int)Model->Get_Sort_Level();'):]
    queue = queue[:queue.index('} else {')]
    flush = ww3d[ww3d.index('void WW3D::Add_To_Static_Sort_List('):
                 ww3d.index('void WW3D::Enable_Sorting(')]
    return r"""
#include <cassert>
#include <cstring>
#include <deque>
#include <string>
#define RENEGADE_VITA_PORT 1
#define A4_MAINMENU_TRACE(...) ((void)0)
#define WWASSERT assert
enum { SORT_LEVEL_NONE=0, MAX_SORT_LEVEL=32 };
std::string order;
struct RenderInfoClass { int Camera, light_environment; };
struct RenderObjClass {
    int level, refs=1;
    char id;
    RenderObjClass(int l,char c): level(l),id(c) {}
    int Get_Sort_Level() { return level; }
    void Set_Sort_Level(int l) { level=l; }
    void Release_Ref() { assert(--refs>=1); }
    void Render(RenderInfoClass &rinfo);
    void Set_Lighting_Environment(int) {}
    RenderObjClass *Get_Sub_Object_By_Name(const char *name) {
        if(id!='L' || std::strcmp(name,"IF_RENLOGO.PLANE05")) return nullptr;
        ++refs; return this;
    }
};
struct List {
    std::deque<RenderObjClass*> items;
    void Add_Tail(RenderObjClass *obj,bool) { ++obj->refs; items.push_back(obj); }
    RenderObjClass *Remove_Head() {
        if(items.empty()) return nullptr;
        auto p=items.front(); items.pop_front(); return p;
    }
} CurrentStaticSortLists[MAX_SORT_LEVEL+1];
struct Renderer { void Set_Camera(int*) {} void Flush() {} } TheDX8MeshRenderer;
bool AreStaticSortListsEnabled=true;
const unsigned MaxStaticSortLevel=MAX_SORT_LEVEL, MinStaticSortLevel=1;
struct WW3D {
    static bool Are_Static_Sort_Lists_Enabled() { return AreStaticSortListsEnabled; }
    static void Add_To_Static_Sort_List(RenderObjClass*,unsigned);
    static void Render_And_Clear_Static_Sort_Lists(RenderInfoClass&);
};
void RenderObjClass::Render(RenderInfoClass &rinfo) {
    auto Model=this;
""" + queue + r"""
    } else order+=id;
}
""" + flush + r"""
void setup(RenderObjClass *LogoModel) {
""" + (setup if staged else '') + r"""
}
int main() {
    // Retail W3D sort levels. The background replaces previous color.
    RenderObjClass logo(0,'L'), back(5,'B'), circle(4,'C'), scan(3,'S');
    RenderInfoClass info{};
    setup(nullptr);
    setup(&circle);
    setup(&logo);
    setup(&logo);
    for (int frame=0;frame<3;frame++) {
        order.clear();
        for(auto obj : {&logo,&scan,&back,&circle}) obj->Render(info);
        WW3D::Render_And_Clear_Static_Sort_Lists(info);
        assert(AreStaticSortListsEnabled && logo.refs==1 && circle.refs==1);
        assert(order==""" + ('"BCSL"' if staged else '"LBCS"') + r""");
    }
    logo.level=2;
    setup(&logo);
    assert(logo.level==2 && logo.refs==1);
}
"""


class LogoOrderTests(unittest.TestCase):
    def test_retail_backdrop_and_logo(self):
        for staged in (False, True):
            with self.subTest(staged=staged), tempfile.TemporaryDirectory() as temp:
                exe = Path(temp) / 'queue'
                subprocess.run(['g++', '-std=c++17', '-O1', '-fsanitize=address,undefined',
                                '-fno-sanitize-recover=all', '-x', 'c++', '-', '-o', exe],
                               input=fixture(staged), text=True, check=True)
                subprocess.run([exe], check=True, timeout=10)


if __name__ == '__main__':
    unittest.main()
