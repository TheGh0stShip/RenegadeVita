"""Exercise the staged hierarchy on a synthetic, fully initialized three-bone tree."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
FILES = ROOT / "staging/ww3d2"
PROGRAM = r'''
#include "htree.h"
#include "hanim.h"
#include <cstdio>
#include <cstring>
int evaluated = 0;
#define CHECK(x) do {if (!(x)) {fprintf(stderr,"%d: %s\n",__LINE__,#x);return 1;}} while(0)
struct Motion : HAnimClass {
    HTreeClass *owner = nullptr;
    const char *Get_Name() const override {return "test";}
    const char *Get_HName() const override {return "test";}
    int Get_Num_Frames() override {return 2;}
    float Get_Frame_Rate() override {return 1;}
    float Get_Total_Time() override {return 2;}
    void Get_Translation(Vector3 &v,int i,float) const override {
        if (owner && i==1) owner->Update_Bounds_Pose();
        v.Set(1,2,3);
    }
    void Get_Orientation(Quaternion &q,int,float) const override {q=Quaternion(0,0,0,1);}
    void Get_Transform(Matrix3D &m,int,float) const override {m.Make_Identity();}
    bool Get_Visibility(int,float) override {return false;}
    int Get_Num_Pivots() const override {return 3;}
    bool Is_Node_Motion_Present(int) override {return true;}
};
int main() {
    HTreeClass h;
    memset(h.Name,0,sizeof(h.Name));
    h.NumPivots=3;
    auto *p=h.Pivot=new PivotClass[3];
    for (int i=0;i<3;i++) {
        p[i].Index=i;
        memset(p[i].Name,0,sizeof(p[i].Name));
        if (i) {p[i].Parent=&p[i-1]; p[i].BaseTransform.Set_X_Translation(1.f);}
    }
    Matrix3D root(1), control(1);
    auto x=[&] {h.Update_Bounds_Pose(); return h.Get_Transform(2).Get_X_Translation();};
    CHECK(!p[0].BoundsPoseValid && x()==2 && p[0].BoundsPoseValid && x()==2);
    CHECK(evaluated==1);
    root.Set_X_Translation(10);
    h.Base_Update(root);
    CHECK(!p[0].BoundsPoseValid && h.Get_Transform(2).Get_X_Translation()==12 && x()==2);
    root.Make_Identity();
    h.Base_Update(root);
    CHECK(!p[0].BoundsPoseValid && x()==2);
    h.Scale(2); CHECK(x()==4);
    h.Capture_Bone(1); control.Set_X_Translation(5); h.Control_Bone(1,control,true);
    CHECK(x()==9 && x()==9);
    control.Set_X_Translation(7); h.Control_Bone(1,control,false);
    CHECK(x()==11);
    h.Release_Bone(1); CHECK(x()==4);
    h.Capture_Bone(1); CHECK(x()==11);
    h.Release_Bone(1); CHECK(x()==4);
    HTreeClass clone(h); CHECK(!clone.Pivot[0].BoundsPoseValid);
    clone.Scale(2);
    const HTreeClass *sources[]={&h,&clone}; float weights[]={.5f,.5f};
    auto *m=HTreeClass::Create_Morphed(2,weights,sources);
    m->Update_Bounds_Pose(); CHECK(m->Get_Transform(2).Get_X_Translation()==6); delete m;
    m=HTreeClass::Create_Interpolated(&h,&clone,&h,&clone,.5f,.5f);
    m->Update_Bounds_Pose(); CHECK(m->Get_Transform(2).Get_X_Translation()==6); delete m;
    m=HTreeClass::Create_Interpolated(&h,&clone,&clone,.5f,.5f);
    m->Update_Bounds_Pose(); CHECK(m->Get_Transform(2).Get_X_Translation()==6); delete m;
    Motion motion;
    HAnimComboClass combo(1);
    combo.Set_Motion(0,&motion); combo.Set_Frame(0,0); combo.Set_Weight(0,1);
    for(int i=0;i<2;i++) {
        motion.owner=i ? &h : nullptr;
        h.Anim_Update(root,&motion,0);
        CHECK(!p[0].BoundsPoseValid && !h.Get_Visibility(1) && x()==4 && h.Get_Visibility(1));
        h.Blend_Update(root,&motion,0,&motion,0,.5f);
        CHECK(!p[0].BoundsPoseValid && !h.Get_Visibility(1) && x()==4 && h.Get_Visibility(1));
        h.Combo_Update(root,&combo);
        CHECK(!p[0].BoundsPoseValid && !h.Get_Visibility(1) && x()==4 && h.Get_Visibility(1));
    }
    root.Set_X_Translation(5);
    h.Combo_Update(root,nullptr);
    CHECK(!p[0].BoundsPoseValid && h.Get_Transform(2).Get_X_Translation()==9 && x()==4);
    p[1].Parent=p+2; p[2].Parent=p; h.Scale(2);
    CHECK(x()==4 && !p[0].BoundsPoseValid);
    x(); CHECK(p[1].Transform.Get_X_Translation()==8);
    h.Init_Default();
    CHECK(!h.Pivot[0].BoundsPoseValid);
}
'''

class HTreeTests(unittest.TestCase):
    def test_pose_validity(self):
        with tempfile.TemporaryDirectory(prefix="htree-") as directory:
            d = Path(directory)
            for name in ("htree.cpp", "htree.h", "pivot.cpp", "pivot.h"):
                text = (FILES / name).read_text(encoding="latin-1")
                if name == "htree.h":
                    text = text.replace("friend class MeshClass;", "friend class MeshClass; friend int main();")
                if name == "htree.cpp":
                    start = text.index("{", text.index("static void Update_Base_Pivots("))+1
                    text = text[:start]+"\n    extern int evaluated; ++evaluated;"+text[start:]
                (d / name).write_text(text, encoding="latin-1")
            hlod = (FILES / "hlod.cpp").read_text(encoding="latin-1")
            self.assertEqual(hlod.count("HTree->Update_Bounds_Pose();"), 1)
            self.assertIn("HTree->Base_Update(Get_Transform());", hlod)
            (d / "test.cpp").write_text(PROGRAM)
            cmd = ["g++", "-std=gnu++17", "-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                   "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections", "-fno-strict-aliasing",
                   "-D_UNIX=1", "-DRENEGADE_HOST_ABI_TEST=1", "-DRENEGADE_VITA_PORT=1", "-DNDEBUG=1", "-w",
                   "-include", str(ROOT / "port/compatibility/include/msvc_compat.h"),"-I", str(d)]
            for sub in ("port/platform", "port/compatibility/include", "staging/ww3d2", "staging/wwmath",
                        "staging/wwlib", "staging/wwsaveload", "upstream/CnC_Renegade/Code/wwdebug"):
                cmd.extend(["-I", str(ROOT / sub)])
            maths = [str(ROOT / "staging/wwmath" / name) for name in ("matrix3d.cpp", "quat.cpp", "wwmath.cpp")]
            subprocess.run(cmd + ["test.cpp", "pivot.cpp", "htree.cpp", str(ROOT / "staging/ww3d2/hanim.cpp"), *maths, "-o", "test"], cwd=d, check=True)
            subprocess.run([str(d / "test")], cwd=d, check=True)


if __name__ == "__main__":
    unittest.main()
