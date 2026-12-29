"""Exercise later campaign callbacks and hidden EVA pages from staged sources."""
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "staging/scripts"
LOCAL = ROOT / "retail-pc/Data"


def script(mission, name):
    source = (SCRIPT / f"Mission{mission}.cpp").read_text("latin1")
    block = source.split("DECLARE_SCRIPT(" + name + ",", 1)[1]
    return block[block.index("{"):block.index("\n};") + 3]


def exercise(code):
    with tempfile.TemporaryDirectory(prefix="campaign-presentation-") as folder:
        exe = Path(folder) / "probe"
        subprocess.run(["c++", "-std=c++17", "-O1", "-g", "-fsanitize=address,undefined",
                        "-fno-sanitize-recover=all", "-no-pie", "-x", "c++", "-", "-o", exe],
                       input=code, text=True, check=True)
        subprocess.run([exe], check=True, timeout=10)


class Presentation(unittest.TestCase):
    def test_transport_clip_requires_compatible_tree(self):
        src = (ROOT / "staging/ww3d2/hrawanim.cpp").read_text()
        start = src.index("static HTreeClass *Transport_Clip_Base_Pose(")
        fallback = src[start:src.index("\n}", start) + 2]
        self.assertIn("if (base_pose == NULL) base_pose = Transport_Clip_Base_Pose(aheader);", src)
        exercise(r"""
#include <cassert>
#include <cstring>
#include <strings.h>
#include <initializer_list>
#define stricmp strcasecmp
#define W3D_MAKE_VERSION(a,b) ((a << 16) | b)
struct W3dAnimHeaderStruct {
    unsigned Version = 0x40001;
    const char *Name = "vf_nod_chinook", *HierarchyName = "v_NOD_chinook";
    unsigned NumFrames = 60, FrameRate = 30;
};
struct HTreeClass {
    int count = 17;
    int Num_Pivots() const { return count; }
    const char *names[17] = {nullptr,"V_FUSELAGE",nullptr,nullptr,nullptr,nullptr,
        "WHEELP01","WHEELP03","WHEELP02","ROTOR00","ROTOR01"};
    const char *Get_Bone_Name(int i) const { assert(i >= 0 && i < count); return names[i]; }
} tree;
struct WW3DAssetManager {
    static WW3DAssetManager *Get_Instance() { static WW3DAssetManager a; return &a; }
    HTreeClass *available = &tree;
    HTreeClass *Get_HTree(const char *n) { assert(!strcmp(n,"V_GDI_TRNSPT")); return available; }
};
""" + fallback + r"""
int main() {
    W3dAnimHeaderStruct h;
    assert(Transport_Clip_Base_Pose(h) == &tree);
    for (int i : {1,6,7,8,9,10}) {
        auto original = tree.names[i];
        tree.names[i] = "WRONG";
        assert(!Transport_Clip_Base_Pose(h));
        tree.names[i] = original;
    }
    tree.count = 16;
    assert(!Transport_Clip_Base_Pose(h));
    tree.count = 17;
    h.Name = "OTHER";
    assert(!Transport_Clip_Base_Pose(h));
    h = {}; h.HierarchyName = "OTHER";
    assert(!Transport_Clip_Base_Pose(h));
    h = {}; h.NumFrames = 59;
    assert(!Transport_Clip_Base_Pose(h));
    h = {}; h.Version = 0x20000;
    assert(!Transport_Clip_Base_Pose(h));
    h = {}; h.FrameRate = 24;
    assert(!Transport_Clip_Base_Pose(h));
    h = {}; WW3DAssetManager::Get_Instance()->available = nullptr;
    assert(!Transport_Clip_Base_Pose(h));
}
""")

    @unittest.skipUnless((LOCAL / "always.dat").exists(), "private retail data unavailable")
    def test_transport_animation_channels(self):
        from tools.renegade_cinematic_dependency_scan import MixArchive

        def chunks(data):
            at = 0
            while at < len(data):
                tag, length = struct.unpack_from("<II", data, at)
                end = at + 8 + (length & 0x7fffffff)
                self.assertLessEqual(end, len(data))
                yield tag, data[at + 8:end]
                at = end

        archive = MixArchive(LOCAL / "always.dat")
        def pivots(file):
            tree = dict(chunks(archive.read_binary(file)))[0x100]
            return dict(chunks(tree))[0x102]
        layout = pivots("V_GDI_TRNSPT.w3d")
        self.assertEqual(layout, pivots("V_NOD_TRNSPT.w3d"))
        self.assertEqual(len(layout), 17 * 60)
        raw = dict(chunks(archive.read_binary("vf_nod_chinook.w3d")))[0x200]
        tracks = [struct.unpack_from("<H", b, 8)[0] for t, b in chunks(raw) if t == 0x202]
        self.assertEqual(sorted(tracks), [1, 1, 6, 7, 8, 9, 10])
        self.assertEqual([layout[i*60:i*60+16].split(b"\0")[0] for i in sorted(set(tracks))],
                         [b"V_FUSELAGE", b"WHEELP01", b"WHEELP03", b"WHEELP02", b"ROTOR00", b"ROTOR01"])
        scene = archive.read_binary("X3I_GDI_Drop_PowerUp.txt").lower()
        self.assertIn(b'"v_gdi_trnspt"', scene)
        self.assertIn(b'"v_nod_chinook.vf_nod_chinook"', scene)

    def test_selected_preview_is_ready_before_camera(self):
        source = (ROOT / "staging/commando/dlgevaviewertab.cpp").read_text("latin1")
        init = source[source.index("ListCtrl->Sort (ListSortCallback"):].split("\n}", 1)[0]
        callbacks = source[source.index("void\nEvaViewerTabClass::On_ListCtrl_Sel_Change"):]
        callbacks = callbacks.split("void\nEvaViewerTabClass::View_Entry", 1)[0]
        exercise(r"""
#include <cassert>
#include <vector>
struct ListCtrlClass {
    int selected=-1;
    void Set_Curr_Sel(int i) { selected=i; }
    int Get_Curr_Sel() { return selected; }
    void Sort(int,int) {}
    void Set_Text(const wchar_t*) {}
};
struct ChildDialogClass {
    std::vector<int> events;
    void On_Init_Dialog() {}
    void On_Frame_Update() { events.push_back(10); }
};
struct EvaViewerTabClass : ChildDialogClass {
    bool visible=false, PreviewPending=false;
    ListCtrlClass list, *ListCtrl=&list, *AffiliationCtrl=&list;
    int ListSortCallback=0;
    bool Is_Visible() { return visible; }
    void View_Entry(int i) { events.push_back(i); }
    void On_Frame_Update();
    void On_ListCtrl_Sel_Change(ListCtrlClass*, int, int, int);
    void select(int i) {
        int old=list.selected;
        list.selected=i;
        On_ListCtrl_Sel_Change(&list,0,old,i);
    }
    void init(int total_obj_count) {
""" + init + "\n}\n};\n" + callbacks + r"""
int main() {
    EvaViewerTabClass a, b, c, d, e;
    a.init(4);
    assert(a.list.selected==0 && a.events.empty());
    a.On_Frame_Update();
    a.select(2);
    a.On_Frame_Update();
    a.visible=true;
    a.On_Frame_Update();
    a.On_Frame_Update();
    a.select(1);
    a.visible=false;
    a.On_Frame_Update();
    a.visible=true;
    a.On_Frame_Update();
    assert(a.events==std::vector<int>({10,10,2,10,10,1,10,10}));
    b.init(0);
    b.visible=true;
    b.On_Frame_Update();
    assert(b.events==std::vector<int>({10}));
    c.init(4);
    c.visible=true;
    c.select(3);
    c.On_Frame_Update();
    assert(c.events==std::vector<int>({3,10}));
    d.visible=true;
    d.init(2);
    d.On_Frame_Update();
    assert(d.events==std::vector<int>({0,10}));
    e.init(5);
    e.On_Frame_Update();
    assert(e.events==std::vector<int>({10}));
}
""")

    def test_authored_triggers(self):
        collapse = script("06", "M06_Collapse_Zone")
        pivot = script("11", "M11_Sydney_SandM_Sydney_Bone_JDG")
        actor = script("11", "M11_SimpleSydney_Script_JDG")
        taunt = script("11", "M11_Petrova_Taunt_Controller_JDG")
        exercise(r"""
#include <cassert>
#include <strings.h>
#include <string>
#include <vector>
#define stricmp strcasecmp
#define REGISTER_VARIABLES() void Save()
#define SAVE_VARIABLE(a,b)
enum {
    M01_MODIFY_YOUR_ACTION_JDG=1,M01_MODIFY_YOUR_ACTION_02_JDG,M01_MODIFY_YOUR_ACTION_03_JDG,
    M01_MODIFY_YOUR_ACTION_04_JDG,M06_CHATEAU_COLLAPSE,M01_START_ACTING_JDG,
    M01_IVE_BEEN_KILLED_JDG,M11_MUTANT_PETROVA_JDG
};
struct Vector3 { Vector3(float=0,float=0,float=0) {} };
struct GameObject { std::string model, anim; bool loop=false; };
GameObject objects[40], player, other, machine, petrova;
int used=0, slot=0, preset=0, wav=0, delay=0, scheduled=0, plays=0;
int Get_Int_Parameter(const char*) { return 8; }
int raw(const char *name,GameObject *speaker,const char *bone) {
    assert(speaker==&petrova && std::string(bone)=="ROOTTRANSFORM");
    assert(std::string(name)=="M00GCTK_KIOV0004I1MBPT_SND.wav");
    return ++wav;
}
struct Engine {
    decltype(&raw) Create_3D_WAV_Sound_At_Bone=raw;
    bool Is_A_Star(GameObject *o) { return o==&player; }
    GameObject *Create_Object(const char*,Vector3) { return &objects[used++]; }
    void Set_Model(GameObject *obj,const char *model) { obj->model=model; }
    void Set_Animation(GameObject *obj,const char *anim,bool loop) {
        obj->anim=anim; obj->loop=loop; ++plays;
    }
    void Enable_Hibernation(GameObject*,bool) {}
    void Enable_Cinematic_Freeze(GameObject*,bool) {}
    void Debug_Message(const char*,...) {}
    GameObject *Find_Object(int id) {
        if(id==157366) return &machine;
        return id==M11_MUTANT_PETROVA_JDG ? &petrova : &objects[0];
    }
    Vector3 Get_Position(GameObject*) {return {};}
    float Get_Facing(GameObject*) {return 45;}
    void Set_Facing(GameObject*,float) {}
    void Attach_Script(GameObject*,const char *name,const char*) {
        assert(std::string(name)=="M11_Sydney_SandM_Sydney_Bone_JDG");
    }
    int Get_ID(GameObject*) {return 97;}
    void Attach_To_Object_Bone(GameObject*,GameObject *host,const char *name) {
        assert(host==objects && std::string(name)=="BN_SYDNEY");
    }
    void Send_Custom_Event(GameObject*,GameObject*,int,int param,float seconds) {
        scheduled=param; delay=seconds;
    }
    int Get_Random_Int(int lo,int hi) { assert(lo==0 && hi==9); return slot; }
    float Get_Random(float,float) {return 7;}
    int Create_Sound(const char *name,Vector3,GameObject*) {
        if (slot==6) assert(std::string(name)=="M00GCTK_KIOV0004I1MBPT_SND");
        return preset;
    }
} engine,*Commands=&engine;
""" + "struct Zone " + collapse + "\nstruct Pivot " + pivot + "\nstruct Actor " + actor +
                 "\nstruct Controller " + taunt.replace("char *taunt_sound", "const char *taunt_sound") + r"""
int main() {
    Zone zone;
    zone.Created(&other);
    zone.Entered(&other,&player);
    assert(used==0);
    zone.Custom(&other,M06_CHATEAU_COLLAPSE,1,&other);
    zone.Entered(&other,&other);
    assert(!used);
    zone.Entered(&other,&player);
    int count=used, seen=0;
    for(int i=0;i<used;++i) {
        auto &o=objects[i];
        if(o.model=="L6_floorfire04" || o.model=="L6_floorfire05") {
            assert(o.loop && o.anim==o.model+"."+o.model);
            seen |= o.model.back()=='4'?1:2;
        }
    }
    zone.Entered(&other,&player);
    assert(used==count && seen==3);
    used=plays=0;
    Pivot pivot;
    Actor actor;
    actor.Created(&player);
    assert(used==1 && objects[0].model=="X11C_BN_Sydney" && scheduled==1);
    pivot.Custom(objects,9,1,&player);
    assert(!plays);
    for(int i=1;i<=4;++i) {
        actor.Custom(&player,0,i==4?0:i,&other);
        assert(scheduled==i);
        pivot.Custom(objects,0,scheduled,&player);
        const char letter='A'+i-1;
        assert(objects[0].anim==std::string("X11C_BN_Sydney.X11C_BN_SYD_")+letter);
        assert(player.anim==std::string("S_B_HUMAN.H_B_X11C_SYD_")+letter);
        assert(!objects[0].loop && !player.loop);
        scheduled=0;
        actor.Animation_Complete(&player, player.anim.c_str());
        assert(scheduled==(i==4?0:i%3+1));
    }
    assert(plays==8);
    Controller ctl;
    ctl.Created(&other);
    ctl.Custom(&other,0,M01_START_ACTING_JDG,&other);
    for(preset=0;preset<2;++preset) for(slot=0;slot<9;++slot) {
        delay=wav=0;
        ctl.Custom(&other,0,M01_MODIFY_YOUR_ACTION_JDG,&other);
        assert(wav==(!preset && slot==6) && delay==7);
    }
    preset=wav=delay=0; slot=6;
    ctl.Custom(&other,0,M01_IVE_BEEN_KILLED_JDG,&other);
    ctl.Custom(&other,0,M01_MODIFY_YOUR_ACTION_JDG,&other);
    assert(wav==0 && delay==0);
}
""")

    @unittest.skipUnless((LOCAL / "M06.mix").exists() and (LOCAL / "M11.mix").exists(),
                         "private maps unavailable")
    def test_asset_headers(self):
        from tools.renegade_cinematic_dependency_scan import MixArchive

        def animation(archive, request):
            tree, name = request.lower().split(".")
            data = archive.read_binary(name + ".w3d")
            at = 0
            while at + 8 <= len(data):
                kind, length = struct.unpack_from("<II", data, at)
                end = at + 8 + (length & 0x7fffffff)
                self.assertLessEqual(end, len(data))
                if kind == 0x200:
                    self.assertEqual(struct.unpack_from("<II", data, at + 8), (0x201, 44))
                    a, t, frames, fps = struct.unpack_from("<16s16sII", data, at + 20)
                    self.assertEqual((a.split(b"\0")[0].decode().lower(),
                                      t.split(b"\0")[0].decode().lower()), (name, tree))
                    return frames, fps
                at = end
            self.fail("No animation header in " + name)

        floor = script("06", "M06_Collapse_Zone")
        request = re.search(r'Set_Animation\(l6_floorfire05, "([^"]+)"', floor)[1]
        self.assertEqual(animation(MixArchive(LOCAL / "M06.mix"), request), (61, 30))
        m11 = MixArchive(LOCAL / "M11.mix")
        pivot = script("11", "M11_Sydney_SandM_Sydney_Bone_JDG")
        requests = re.findall(r'Set_Animation \( obj, "([^"]+)"', pivot)
        self.assertEqual(len(requests), 4)
        for letter, frames, request in zip("ABCD", [6, 31, 61, 84], requests):
            self.assertEqual(animation(m11, request), (frames, 30))
            self.assertEqual(animation(m11, "S_B_HUMAN.H_B_X11C_SYD_" + letter), (frames, 30))
