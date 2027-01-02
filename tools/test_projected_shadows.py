"""Projected shadows: same decisions as the original, without the work for
shadows that are never cast, and options that reach the scene."""
from pathlib import Path
import os
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / 'staging'
UPSTREAM = Path(os.environ.get('RENEGADE_UPSTREAM_CODE', ROOT / 'upstream/CnC_Renegade/Code'))

WORLD = r'''
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#define RENEGADE_VITA_PORT 1
#define SINGLE_SHADOW_CODE 1
#define WWASSERT assert
struct Vector3 {
    float X, Y, Z;
    Vector3(float x = 0, float y = 0, float z = 0) : X(x), Y(y), Z(z) {}
    float Length2() const { return X * X + Y * Y + Z * Z; }
    float Length() const { return sqrtf(Length2()); }
    void Scale(const Vector3 &s) { X *= s.X; Y *= s.Y; Z *= s.Z; }
    Vector3 operator-(const Vector3 &o) const { return Vector3(X - o.X, Y - o.Y, Z - o.Z); }
};
struct AABoxClass { Vector3 Center, Extent; };
struct Matrix3D {
    Vector3 at;
    static void Transform_Vector(const Matrix3D &t, const Vector3 &v, Vector3 *out) {
        *out = Vector3(t.at.X + v.X, t.at.Y + v.Y, t.at.Z + v.Z);
    }
};
// Reading the box of a model also plays the sounds of its pose.
static int exact_boxes, sound_poses;
struct RenderObjClass {
    enum { CLASSID_MESH, CLASSID_HLOD };
    int id = CLASSID_HLOD;
    int Class_ID() const { return id; }
    AABoxClass box; bool hidden = false;
    RenderObjClass *container = nullptr;
    RenderObjClass *Get_Container() const { return container; }
    bool hiddenByTeam = false;
    bool Is_Hidden() const { return hidden; }
    bool Is_Team_Hidden() const { return hiddenByTeam; }
    void Get_Obj_Space_Bounding_Box(AABoxClass &b) { ++exact_boxes; sound_poses += id == CLASSID_HLOD; b = box; }
};
struct HLodClass : RenderObjClass { void Play_Bounding_Box_Sounds() { ++sound_poses; } };
struct PhysClass {
    RenderObjClass *model = nullptr; AABoxClass blob, cull; Matrix3D transform;
    bool generation = true, suppressed = false, sun = true, forced = false;
    RenderObjClass *Peek_Model() { return model; }
    const AABoxClass &Get_Cull_Box() const { return cull; }
    void Get_Shadow_Blob_Box(AABoxClass *b) { *b = blob; }
    const Matrix3D &Get_Transform() const { return transform; }
    bool Is_Force_Projection_Shadow_Enabled() const { return forced; }
    bool Is_Shadow_Generation_Enabled() const { return generation; }
    bool Do_Any_Effects_Suppress_Shadows() const { return suppressed; }
    bool Is_In_The_Sun() const { return sun; }
};
struct TextureClass { void Release_Ref() {} };
struct PhysResourceMgrClass { static TextureClass *Get_Shadow_Blob_Texture() { static TextureClass t; return &t; } };
struct LightClass { void Release_Ref() {} };
struct DynTexProjectClass {
    bool dirty = false, blob = false; float intensity = 1; AABoxClass box;
    void Release_Ref() { delete this; }
    void Enable_Perspective(bool) {}
    template <class T> void Set_Light_Source_ID(T) {}
    void Set_Light_Vector(const Vector3 &) {}
    void Update_Projection(const AABoxClass &b, const Matrix3D &, float, float) { box = b; }
    void Set_Intensity(float i) { intensity = i; }
    bool Is_Intensity_Zero() const { return intensity == 0; }
    void Set_Texture(TextureClass *) { blob = true; }
    void Set_Texture_Dirty(bool d) { dirty = d; }
};
struct PhysicsSceneClass {
    enum ShadowEnum { SHADOW_MODE_NONE, SHADOW_MODE_BLOBS, SHADOW_MODE_BLOBS_PLUS, SHADOW_MODE_HARDWARE };
    ShadowEnum mode = SHADOW_MODE_NONE; Vector3 camera; int removed = 0;
    static PhysicsSceneClass *Get_Instance() { static PhysicsSceneClass s; return &s; }
    ShadowEnum Get_Shadow_Mode() const { return mode; }
    void Get_Shadow_Attenuation(float *n, float *f) const { *n = 20; *f = 30; }
    Vector3 Get_Last_Camera_Position() const { return camera; }
    void Get_Sun_Light_Vector(Vector3 *v) const { *v = Vector3(0, 0, -1); }
    LightClass *Get_Sun_Light() const { static LightClass l; return &l; }
    float Get_Shadow_Normal_Intensity() const { return .5f; }
    bool Contains(DynTexProjectClass *p) const { return p != nullptr; }
    void Remove_Dynamic_Texture_Projector(DynTexProjectClass *) { ++removed; }
};
'''

OWNER = r'''
struct %(name)s {
    PhysClass &Parent; DynTexProjectClass *Shadow = nullptr;
    float ShadowNearZ = -1, ShadowFarZ = -1; bool ForceUseBlobBox = false;
    Vector3 BlobBoxProjectionScale{1, 1, 1};
    explicit %(name)s(PhysClass &p) : Parent(p) {}
    ~%(name)s() { delete Shadow; }
    void Allocate_Shadow() { if (!Shadow) Shadow = new DynTexProjectClass; }
    void Release_Shadow() {
        if (Shadow) { PhysicsSceneClass::Get_Instance()->Remove_Dynamic_Texture_Projector(Shadow); delete Shadow; Shadow = nullptr; }
    }
    void Update_Shadow();
};
%(body)s
'''

MAIN = r'''
static float Any(float low, float high) { return low + (high - low) * float(rand()) / float(RAND_MAX); }
int main() {
    PhysicsSceneClass &scene = *PhysicsSceneClass::Get_Instance();
    int cast = 0, box_calls[4] = {}, original_calls[4] = {}, differ = 0, silent = 0, unread = 0;
    for (int round = 0; round < 40000; ++round) {
        HLodClass model, outer; PhysClass object; object.model = &model;
        // Reading the box of a carried model also updates what carries it.
        if (round %% 8 == 0) model.container = &outer;
        Current current(object); Original original(object);
        // Several steps on one object: a shadow that exists has to go as well.
        for (int step = 0; step < 4; ++step) {
            const int mode = rand() %% 4;
            scene.mode = PhysicsSceneClass::ShadowEnum(mode);
            const float distance = rand() %% 3 ? Any(30, 48) : Any(0, 200);
            const float angle = Any(0, 6.28f);
            object.transform.at = Vector3(distance * cosf(angle), distance * sinf(angle), Any(-3, 3));
            const float size = rand() %% 20 ? Any(.3f, 6) : 0.05f;
            // the exact box lies anywhere inside the cull box
            object.cull.Extent = Vector3(size * 2, size * 2, size * 2);
            object.cull.Center = object.transform.at;
            model.box.Extent = Vector3(size, size, size);
            model.box.Center = Vector3(Any(-size, size), Any(-size, size), Any(-size, size));
            object.blob = model.box;
            model.hidden = rand() %% 8 == 0;
            model.id = rand() %% 8 ? RenderObjClass::CLASSID_HLOD : RenderObjClass::CLASSID_MESH;
            object.generation = rand() %% 8 != 0;
            object.suppressed = rand() %% 8 == 0;
            object.sun = rand() %% 4 != 0;
            object.forced = rand() %% 4 == 0;
            current.ForceUseBlobBox = original.ForceUseBlobBox = rand() %% 4 == 0;
            // The legacy renderer sees the combined policy. The current
            // renderer must consider both flags without overwriting either.
            model.hiddenByTeam = (round + step) %% 7 == 0;
            const bool hidden = model.hidden;
            model.hidden |= model.hiddenByTeam;
            exact_boxes = sound_poses = 0; original.Update_Shadow();
            model.hidden = hidden;
            const int sounds = sound_poses, boxes = exact_boxes;
            exact_boxes = sound_poses = 0; current.Update_Shadow();
            if (model.hidden != hidden || model.hiddenByTeam != ((round + step) %% 7 == 0)) ++differ;
            silent += sounds != sound_poses;
            if (model.container) unread += boxes != exact_boxes;
            else { original_calls[mode] += boxes; box_calls[mode] += exact_boxes; }
            const DynTexProjectClass *a = current.Shadow, *b = original.Shadow;
            if (!a != !b || (a && (a->dirty != b->dirty || a->blob != b->blob ||
                a->intensity != b->intensity || a->box.Extent.X != b->box.Extent.X ||
                a->box.Center.X != b->box.Center.X))) ++differ;
            cast += a != nullptr;
        }
        // No model any more: the shadow goes.
        object.model = nullptr;
        current.Update_Shadow();
        if (current.Shadow) ++differ;
    }
    printf("cast=%%d differ=%%d silent=%%d unread=%%d exact", cast, differ, silent, unread);
    for (int m = 0; m < 4; ++m) printf(" %%d/%%d", box_calls[m], original_calls[m]);
    printf("\n");
}
'''


def update_shadow(path, name):
    text = path.read_text(encoding='latin1').replace('\r', '')
    start = text.index('void DynamicShadowManagerClass::Update_Shadow(void)')
    body = text[start:text.index('\nvoid DynamicShadowManagerClass::Allocate_Shadow', start)]
    body = body.replace('DynamicShadowManagerClass::', name + '::')
    body = re.sub(r'#pragma message.*', '', body)
    return body.replace('Set_Light_Source_ID((uint32)sun)', 'Set_Light_Source_ID(uintptr_t(sun))')


class ProjectedShadowTests(unittest.TestCase):
    def test_same_shadows_as_the_original_without_unused_boxes(self):
        current = STAGE / 'wwphys/dynamicshadowmanager.cpp'
        original = UPSTREAM / 'wwphys/dynamicshadowmanager.cpp'
        if not original.is_file():
            self.skipTest('original source not present')
        source = WORLD
        for name, path in (('Current', current), ('Original', original)):
            source += OWNER % {'name': name, 'body': update_shadow(path, name)}
        source += MAIN.replace('%%', '%')
        with tempfile.TemporaryDirectory(prefix='projected-shadows-') as folder:
            main = Path(folder) / 'main.cpp'
            main.write_text(source)
            subprocess.run(['g++', '-std=c++17', '-w', '-fsanitize=address,undefined', '-fno-sanitize-recover',
                            str(main), '-o', str(main.with_suffix(''))], check=True)
            out = subprocess.run([str(main.with_suffix(''))], check=True, capture_output=True, text=True).stdout
        numbers = dict(part.split('=') for part in out.split(' exact')[0].split())
        self.assertGreater(int(numbers['cast']), 1000, out)
        self.assertEqual(numbers['differ'], '0', out)
        self.assertEqual(numbers['silent'], '0', out)
        self.assertEqual(numbers['unread'], '0', out)
        used = [tuple(map(int, pair.split('/'))) for pair in out.split(' exact')[1].split()]
        # Blob modes only ask for the exact box where the original forces a
        # rendered shadow; without shadows nobody asks.
        self.assertEqual(used[0][0], 0, out)
        self.assertGreater(used[0][1], 0, out)
        self.assertLess(used[3][0], used[3][1] * 0.7, out)

    def test_rendered_shadows_ask_for_memory_before_their_textures_exist(self):
        text = (ROOT / 'port/platform/a31_gameplay_boundary.cpp').read_text()
        start = text.index('\nvoid A31_Interactive_Prepare_Shadows(')
        body = text[start:text.index('\n}', start)]
        # Setting the mode makes the textures; scenery is made without asking.
        order = [body.index(part) for part in ('memory_is_short()', 'No_Rendered_Shadows() = refused',
                 'Apply_Shadows(*scene)', 'Generate_Static_Shadow_Projectors()')]
        self.assertEqual(order, sorted(order))
        self.assertEqual(body.count('memory_is_short()'), 1)
        self.assertEqual(body.count('Apply_Shadows('), 1)

    def test_the_shadow_slider_keeps_the_textures_of_the_level(self):
        text = (STAGE / 'commando/dlgconfigperformancetab.cpp').read_text(encoding='latin1').replace('\r', '')
        call = '\t\t\tWW3D::_Invalidate_Textures();\n#endif\n\t\t\tCOMBAT_SCENE->Set_Shadow_Mode'
        self.assertEqual(text.count(call), 1)
        before = text[:text.index(call)]
        self.assertTrue(before[before.rindex('#if'):].startswith('#if !defined(RENEGADE_VITA_FRONTEND_SINGLEPLAYER)\n'))
        self.assertEqual(text.count('_Invalidate_Textures()'), 1)

    def test_one_object_is_drawn_through_its_own_camera(self):
        text = (STAGE / 'ww3d2/ww3d.cpp').read_text(encoding='latin1').replace('\r', '')
        end = text.index('obj.Render(rinfo);')
        body = text[text.rindex('WWPROFILE', 0, end):end]
        self.assertIn('rinfo.Camera.Apply();', body)


if __name__ == '__main__':
    unittest.main()
