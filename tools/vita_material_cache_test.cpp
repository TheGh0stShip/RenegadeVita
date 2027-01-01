// Execute production lighting and cache code with observable engine inputs.
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <new>
#include <vector>
#include <chrono>
#include <algorithm>
#include <cstdlib>
#include <cstring>
bool fail_scratch_allocation = false;
void *operator new[](std::size_t bytes, const std::nothrow_t &) noexcept {
    if (fail_scratch_allocation) return nullptr;
    try { return ::operator new[](bytes); } catch (...) { return nullptr; }
}
struct Vector3 {
    float X, Y, Z;
    Vector3(float x=0, float y=0, float z=0): X(x), Y(y), Z(z) {}
    float Length2() const { return X*X + Y*Y + Z*Z; }
    void Normalize() { float r=1.0f/std::sqrt(Length2()); X*=r; Y*=r; Z*=r; }
    static float Dot_Product(Vector3 a, Vector3 b) { return a.X*b.X+a.Y*b.Y+a.Z*b.Z; }
    Vector3 operator+(Vector3 b) const { return {X+b.X,Y+b.Y,Z+b.Z}; }
    Vector3 operator-() const { return {-X,-Y,-Z}; }
    Vector3 operator-(Vector3 b) const { return {X-b.X,Y-b.Y,Z-b.Z}; }
    friend Vector3 operator*(float a,Vector3 b) { return {a*b.X,a*b.Y,a*b.Z}; }
    Vector3 &operator+=(Vector3 b) { *this=*this+b; return *this; }
};
struct Matrix3D {
    float m[9] = {0,-2,0, 1,0,0, 0,0,0.5f};
    Vector3 translation;
    static void Transform_Vector(const Matrix3D &a, Vector3 v, Vector3 *o) {
        Rotate_Vector(a,v,o);
        *o += a.translation;
    }
    const float *operator[](int row) const { return m + row*3; }
    static void Rotate_Vector(const Matrix3D &a, Vector3 v, Vector3 *o) {
        *o={a.m[0]*v.X+a.m[1]*v.Y+a.m[2]*v.Z,
            a.m[3]*v.X+a.m[4]*v.Y+a.m[5]*v.Z,
            a.m[6]*v.X+a.m[7]*v.Y+a.m[8]*v.Z};
    }
};
struct VertexMaterialClass {
    enum ColorSourceType { MATERIAL, COLOR1, COLOR2 };
    Vector3 diffuse{0.3f,0.7f,1.1f}, ambient{0.2f,0.1f,0.8f}, emissive{-0.1f,0.2f,0};
    float alpha=0.7f; bool lighting=true;
    ColorSourceType ds=MATERIAL, as=COLOR1, es=COLOR2;
    void Get_Diffuse(Vector3 *v) const { *v=diffuse; }
    void Get_Ambient(Vector3 *v) const { *v=ambient; }
    void Get_Emissive(Vector3 *v) const { *v=emissive; }
    float Get_Opacity() const { return alpha; }
    bool Get_Lighting() const { return lighting; }
    ColorSourceType Get_Diffuse_Color_Source() const { return ds; }
    ColorSourceType Get_Ambient_Color_Source() const { return as; }
    ColorSourceType Get_Emissive_Color_Source() const { return es; }
};
struct LightEnvironmentClass {
    int count=4;
    Vector3 directions[5]={{1,2,3},{0,0,0},{-2,4,-1},{2,-3,7},{1,1,1}};
    int Get_Light_Count() const { return count; }
    Vector3 Get_Light_Direction(int i) const { return directions[i]; }
    Vector3 Get_Light_Diffuse(int i) const { return {0.2f*i,0.8f,0.1f}; }
    Vector3 Get_Equivalent_Ambient() const { return {0.3f,0.4f,0.5f}; }
};
struct RenderInfoClass { const LightEnvironmentClass *light_environment; };
struct {
    uint64_t material_light_normalizations=0, material_color_cache_fallback_passes=0;
    uint64_t material_color_cache_bytes=0, material_color_evaluations=0, material_color_cache_hits=0;
} g_statistics;
unsigned g_render_work_cache_mode=2, g_dx8_ambient_color=0xff102030;
// Capture the actual (s,t,q) values from each production texture stage.
#include "ww3d_vita_texture_transform.h"
using RenegadeVitaRenderer::Build_DX8_Texture_Source;
using DWORD=uint32_t;
using GLenum=unsigned;
enum { D3DTTFF_DISABLE=0, D3DTTFF_COUNT1=1, D3DTTFF_COUNT2=2,
       D3DTTFF_COUNT3=3, D3DTTFF_COUNT4=4, D3DTTFF_PROJECTED=256,
       D3DTSS_TCI_PASSTHRU=0, D3DTSS_TCI_CAMERASPACENORMAL=0x10000,
       D3DTSS_TCI_CAMERASPACEPOSITION=0x20000, D3DTSS_TCI_CAMERASPACEREFLECTIONVECTOR=0x30000 };
struct D3DMATRIX { float m[4][4]; };
struct OriginalTextureCoordinateState { DWORD texcoord_index,texture_transform_flags; D3DMATRIX texture_transform; };
struct Vector2 { float X,Y; };
static Vector3 emitted[2];
static bool g_logged_first_generated_texture_coordinate=true;
static bool g_logged_first_passthrough_texture_v_preserved=true;
bool Has_Loadscreen_Texture_Prefix(const char*) { return false; }
void Vita_Append_A22_Runtime_Breadcrumb(const char*,const char*,...) {}
void glMultiTexCoord2f(unsigned unit,float s,float t) { emitted[unit]={s,t,1}; }
void vglRenegadeTexCoord3f(unsigned unit,float s,float t,float q) { emitted[unit]={s,t,q}; }
static unsigned world_normal_calls;
#include "material-production.inc"
void equal(Vector3 a, Vector3 b) { assert(std::memcmp(&a, &b, sizeof(a)) == 0); }
// Exercise both production paths. A mapped array write must not mutate GL
// attributes, and the two stored floats must match the immediate submission.
static void Compare_Mapped(const Matrix3D &world, const Matrix3D &view,
    const Vector3 &point, const Vector3 &normal, const Vector2 &uv,
    CameraNormalTransforms &array_transforms, CameraNormalTransforms &reference_transforms)
{
    for (DWORD mode : {D3DTSS_TCI_PASSTHRU, D3DTSS_TCI_CAMERASPACENORMAL,
                       D3DTSS_TCI_CAMERASPACEREFLECTIONVECTOR}) {
        OriginalTextureCoordinateState state = {};
        state.texcoord_index = mode | 1U;
        state.texture_transform_flags = D3DTTFF_COUNT2;
        // Distinguish UV extension (u,v,1,0) from (x,y,z,1).
        const float rows[4][2] = {{0.25f,-0.5f},{0.625f,0.25f},{-1.5f,0.125f},{0.5f,0.375f}};
        for (unsigned i=0;i<4;++i)
            for (unsigned j=0;j<2;++j) state.texture_transform.m[i][j]=rows[i][j];
        const Vector2 *input = mode == D3DTSS_TCI_PASSTHRU ? &uv : nullptr;
        const Vector3 *n = input ? nullptr : &normal;
        float output[4] = {-10.f, 0.f, 0.f, -20.f};
        const Vector3 before = emitted[1];
        Write_Mapped_Array_UV(state,input,&point,n,0,world,view,array_transforms,output+1);
        equal(before,emitted[1]);
        assert(output[0]==-10.f && output[3]==-20.f);
        assert(Emit_Original_Texture_Coordinate(1,1,state,input,&point,n,
            0,world,view,nullptr,reference_transforms));
        equal({output[1],output[2],1.f},emitted[1]);
    }
}
void equal(const MaterialVertexColor &a, const MaterialVertexColor &b) {
    equal(a.final_color,b.final_color); assert(a.alpha==b.alpha);
    assert(a.lighting==b.lighting && a.light_count==b.light_count);
}
int main() {
    {
        VertexMaterialClass mat;
        Matrix3D world;
        Vector3 normal(1,1,1);
        LightEnvironmentClass env;
        env.count = 0;
        RenderInfoClass info{&env};
        equal(Evaluate_Original_Material_Vertex_Color(&mat,nullptr,nullptr,0,
                &normal,world,info,nullptr),
              Evaluate_Original_Material_Vertex_Color(&mat,nullptr,nullptr,0,
                nullptr,world,info,nullptr));
        assert(world_normal_calls == 0);
        env.count = 1;
        Evaluate_Original_Material_Vertex_Color(&mat,nullptr,nullptr,0,
                &normal,world,info,nullptr);
        assert(world_normal_calls == 1);
    }
    for (unsigned i = 0; i < 256; ++i) {
        const unsigned pixel = (i << 24) | ((255U-i) << 16) |
                               (((i+71U)&255U) << 8) | (i^0x5aU);
        const Vector3 rgb = Decode_DX8_ARGB_Color(pixel);
        const float decoded[] = {rgb.X, rgb.Y, rgb.Z, Decode_DX8_ARGB_Alpha(pixel)};
        const float expected[] = {(255U-i)/255.0f, ((i+71U)&255U)/255.0f,
                                  (i^0x5aU)/255.0f, i/255.0f};
        assert(std::memcmp(decoded, expected, sizeof(expected)) == 0);
    }
    // A normal must remain perpendicular to transformed surface tangents.
    // Rotation plus nonuniform scale requires inverse transpose, not rotation.
    Matrix3D normal_world;
    const Vector3 normal_result = Compute_World_Space_Normal(normal_world, {1,1,1});
    const float normal_length = std::sqrt(0.25f + 1.0f + 4.0f);
    assert(std::fabs(normal_result.X + 0.5f/normal_length) < 0.00001f);
    assert(std::fabs(normal_result.Y - 1.0f/normal_length) < 0.00001f);
    assert(std::fabs(normal_result.Z - 2.0f/normal_length) < 0.00001f);
    unsigned normal_cases = 0;
    for (unsigned i=0; i<1000; ++i) {
        Matrix3D world_case, view_case;
        // Nonuniform scale, shear, reflection, rotation and independent view.
        const float sx = (i%2 ? -1.0f : 1.0f)*(0.25f + (i%17)*0.1f);
        const float sy = 0.5f + (i%13)*0.15f, sz=0.75f + (i%7)*0.2f;
        const float data[9] = {0,-sy,0.3f, sx,0,0.1f, 0,0,sz};
        std::copy(data, data+9, world_case.m);
        const float view_data[9] = {1,0,0, 0,0,-1, 0,1,0};
        std::copy(view_data, view_data+9, view_case.m);
        Vector3 tangent; Matrix3D::Rotate_Vector(world_case, {1,-1,0}, &tangent);
        Vector3 transformed = Compute_World_Space_Normal(world_case, {1,1,1});
        assert(std::fabs(Vector3::Dot_Product(tangent, transformed)) < 0.00001f);
        float world_row[16] = {}, view_row[16] = {};
        for (unsigned row=0; row<3; ++row) for (unsigned col=0; col<3; ++col) {
            world_row[col*4+row]=world_case.m[row*3+col];
            view_row[col*4+row]=view_case.m[row*3+col];
        }
        world_row[15]=view_row[15]=1;
        // Translation must not affect normals.
        world_row[12]=1000; view_row[13]=-900;
        const float input[3] = {1,1,1};
        // Frozen dev237 arithmetic oracle; no prepared helper dependency.
        const float *m = data;
        const float cofactor[9] = {
            m[4]*m[8]-m[5]*m[7], m[5]*m[6]-m[3]*m[8], m[3]*m[7]-m[4]*m[6],
            m[2]*m[7]-m[1]*m[8], m[0]*m[8]-m[2]*m[6], m[1]*m[6]-m[0]*m[7],
            m[1]*m[5]-m[2]*m[4], m[2]*m[3]-m[0]*m[5], m[0]*m[4]-m[1]*m[3]};
        const float determinant=m[0]*cofactor[0]+m[1]*cofactor[1]+m[2]*cofactor[2];
        float reference_components[3], prepared_components[3];
        for (unsigned row=0; row<3; ++row)
            reference_components[row]=(cofactor[row*3]*input[0]+cofactor[row*3+1]*input[1]+cofactor[row*3+2]*input[2])/determinant;
        RenegadeVitaRenderer::PreparedNormalTransform prepared;
        prepared.Prepare(data);
        assert(prepared.Apply(input,prepared_components));
        assert(std::memcmp(reference_components,prepared_components,sizeof(prepared_components))==0);
        LightEnvironmentClass case_lights;
        RenderInfoClass case_info{&case_lights};
        VertexMaterialClass case_material;
        MaterialLightDirections prepared_lights;
        Prepare_Material_Light_Directions(case_info,prepared_lights,&world_case);
        const Vector3 case_normal(1,1,1);
        equal(Evaluate_Original_Material_Vertex_Color(&case_material,nullptr,nullptr,0,
            &case_normal,world_case,case_info,nullptr),
            Evaluate_Original_Material_Vertex_Color(&case_material,nullptr,nullptr,0,
            &case_normal,world_case,case_info,&prepared_lights));
        CameraNormalTransforms transforms;
        assert(!transforms.ready);
        Vector3 direct = Compute_Camera_Space_Normal(world_case, view_case, {1,1,1}, transforms);
        assert(transforms.ready);
        // The separate indexed path still prepares both matrices at every
        // vertex. Compare normals and reflection vectors bit for bit.
        world_case.translation.X=world_row[12];
        view_case.translation.Y=view_row[13];
        OriginalTextureCoordinateState base={}, detail={};
        base.texcoord_index=D3DTSS_TCI_CAMERASPACENORMAL;
        base.texture_transform_flags=D3DTTFF_COUNT2;
        base.texture_transform.m[0][0]=base.texture_transform.m[1][1]=0.5f;
        detail.texcoord_index=D3DTSS_TCI_CAMERASPACEREFLECTIONVECTOR;
        detail.texture_transform_flags=D3DTTFF_COUNT3|D3DTTFF_PROJECTED;
        detail.texture_transform.m[1][0]=-0.25f;
        detail.texture_transform.m[0][1]=0.25f;
        detail.texture_transform.m[2][2]=1.0f;
        CameraNormalTransforms stages, array_transforms;
        assert(!Emit_Original_Texture_Coordinate(0,0,base,nullptr,nullptr,nullptr,
            0,world_case,view_case,nullptr,stages) && !stages.ready);
        assert(!Emit_Original_Texture_Coordinate(1,1,detail,nullptr,nullptr,nullptr,
            0,world_case,view_case,nullptr,stages) && !stages.ready);
        for (unsigned j=0;j<257;++j) {
            const float n[3]={float(j%17)-8.0f,float(j%23)-11.0f,float(j%7)-3.0f};
            const float p[3]={float(j)*0.25f,0.0f,-float(j)};
            Vector3 normal(n[0],n[1],n[2]), point(p[0],p[1],p[2]);
            const Vector3 expected=Compute_Indexed_Camera_Space_Normal(world_row,view_row,n);
            const Vector3 reflection=Compute_Indexed_Camera_Space_Reflection(world_row,view_row,p,n);
            equal(expected,Compute_Camera_Space_Normal(world_case,view_case,normal,transforms));
            equal(reflection,Compute_Camera_Space_Reflection(world_case,view_case,point,normal,transforms));
            assert(Emit_Original_Texture_Coordinate(0,0,base,nullptr,&point,&normal,
                0,world_case,view_case,nullptr,stages) && stages.ready);
            assert(Emit_Original_Texture_Coordinate(1,1,detail,nullptr,&point,&normal,
                0,world_case,view_case,nullptr,stages));
            equal(emitted[0],{expected.X*0.5f+0.0f,expected.Y*0.5f+0.0f,1.0f});
            equal(emitted[1],{reflection.Y*-0.25f+0.0f,reflection.X*0.25f+0.0f,reflection.Z+0.0f});
            Compare_Mapped(world_case, view_case, point, normal, {n[0]*0.5f,n[1]*-1.25f},
                           array_transforms, stages);
        }
        Vector3 indexed = Compute_Indexed_Camera_Space_Normal(world_row, view_row, input);
        assert(std::fabs(direct.X-indexed.X) < 0.00001f);
        assert(std::fabs(direct.Y-indexed.Y) < 0.00001f);
        assert(std::fabs(direct.Z-indexed.Z) < 0.00001f);
        Vector3 camera_tangent; Matrix3D::Rotate_Vector(view_case, tangent, &camera_tangent);
        assert(std::fabs(Vector3::Dot_Product(camera_tangent, direct)) < 0.00001f);
        ++normal_cases;
    }
    Matrix3D singular;
    std::fill(singular.m, singular.m+9, 0.0f);
    CameraNormalTransforms singular_array, singular_reference;
    Compare_Mapped(singular, normal_world, {0,0,0}, {0,0,0}, {-0.f, 7.f},
                   singular_array, singular_reference);
    const Vector3 fallback = Compute_World_Space_Normal(singular, {1,1,1});
    assert(fallback.X==0 && fallback.Y==0 && fallback.Z==1);
    for (bool invalid_world : {true,false}) {
        Matrix3D regular;
        CameraNormalTransforms transforms;
        for (unsigned i=0; i<3; ++i)
            equal(Vector3(0,0,1), Compute_Camera_Space_Normal(
                invalid_world ? singular : regular, invalid_world ? regular : singular,
                {float(i),1,2}, transforms));
    }
    for (float bad : {NAN, INFINITY, 1.0e30f}) {
        Matrix3D unit;
        const float identity[9]={1,0,0,0,1,0,0,0,1};
        std::copy(identity,identity+9,unit.m);
        CameraNormalTransforms transforms;
        Vector3 result=Compute_Camera_Space_Normal(unit,unit,{bad,1,0},transforms);
        assert(result.X==0 && result.Y==0 && result.Z==1);
    }
    assert(Clamp01(NAN)==0 && Clamp01(-INFINITY)==0 && Clamp01(INFINITY)==1);
    RenegadeVitaRenderer::PreparedNormalTransform singular_prepared;
    singular_prepared.Prepare(singular.m);
    const float singular_input[3]={1,1,1};
    float untouched[3]={7,8,9};
    assert(!singular_prepared.Apply(singular_input,untouched));
    assert(untouched[0]==7 && untouched[1]==8 && untouched[2]==9);
    printf("normal transform perpendicularity/parity PASS cases=%u singular=1\n", normal_cases);
    fail_scratch_allocation=true;
    assert(!Begin_Material_Color_Pass(17));
    assert(g_material_color_scratch==nullptr && g_material_color_capacity==0);
    fail_scratch_allocation=false;
    constexpr unsigned count=16385;
    std::vector<unsigned> c1(count), c2(count);
    std::vector<Vector3> normals(count);
    for (unsigned i=0;i<count;++i) {
        c1[i]=i*3779; c2[i]=~c1[i]; normals[i]={float(i%7)-3,float(i%11)-5,float(i%13)-6};
    }
    Matrix3D world; LightEnvironmentClass lights; RenderInfoClass info{&lights};
    VertexMaterialClass materials[2]; materials[1].alpha=0.25f;
    // The material of a projector pass: black, lit for its emissive value.
    materials[1].diffuse=Vector3(0,0,0);
    uint64_t comparisons=0;
    // Generation one must not match a prior lifetime at the same address.
    VertexMaterialClass constant;
    constant.lighting = false;
    constant.as = constant.es = VertexMaterialClass::MATERIAL;
    const auto constant_color = [&]() {
        MaterialLightDirections directions;
        Prepare_Material_Light_Directions(info, directions, &world);
        return Evaluate_Material_Vertex_Color(true, &constant, nullptr, nullptr, 0,
            normals.data(), world, info, directions);
    };
    g_material_color_generation = 1;
    assert(constant_color().alpha == 0.7f);
    constant.alpha = 0.125f;
    g_material_color_generation = UINT32_MAX;
    assert(Begin_Material_Color_Pass(17));
    assert(g_material_color_generation == 1);
    assert(constant_color().alpha == constant.alpha);
    for (int pass=0;pass<192;++pass) {
        world.m[0]=static_cast<float>(pass%7)*0.13f;
        lights.count=pass%6; info.light_environment=pass%7 ? &lights : nullptr;
        materials[0].lighting=pass%2;
        materials[0].ds=static_cast<VertexMaterialClass::ColorSourceType>(pass%3);
        materials[0].as=static_cast<VertexMaterialClass::ColorSourceType>((pass/3)%3);
        materials[0].es=static_cast<VertexMaterialClass::ColorSourceType>((pass/9)%3);
        const unsigned *a=pass%4 ? c1.data() : nullptr, *b=pass%5 ? c2.data() : nullptr;
        const Vector3 *n=pass%8 ? normals.data() : nullptr;
        const unsigned vertices=pass%2 ? count : 17;
        if (pass==100) g_material_color_generation=UINT32_MAX;
        assert(Begin_Material_Color_Pass(vertices));
        MaterialLightDirections directions; Prepare_Material_Light_Directions(info,directions,&world);
        for (unsigned j=0;j<500;++j) {
            unsigned i=(j%2 ? j*8192U : j)%vertices;
            VertexMaterialClass *m=j%11 ? &materials[j%2] : nullptr;
            auto reference=Evaluate_Original_Material_Vertex_Color(m,a,b,i,n,world,info,nullptr);
            const auto &slot = g_material_color_scratch[i & 8191U];
            unsigned char before[sizeof slot];
            std::memcpy(before, &slot, sizeof slot);
            equal(reference,Evaluate_Material_Vertex_Color(true,m,a,b,i,n,world,info,directions,false,true));
            assert(std::memcmp(before, &slot, sizeof slot) == 0);
            equal(reference,Evaluate_Material_Vertex_Color(true,m,a,b,i,n,world,info,directions));
            equal(reference,Evaluate_Material_Vertex_Color(true,m,a,b,i,n,world,info,directions));
            auto submitted=Evaluate_Material_Vertex_Color(true,m,a,b,i,n,world,info,directions,true);
            equal(submitted.final_color,Vector3(1,1,1));
            assert(submitted.alpha==reference.alpha);
            // A passthrough draw must not poison the full-color cache.
            equal(reference,Evaluate_Material_Vertex_Color(true,m,a,b,i,n,world,info,directions));
            comparisons+=2;
        }
    }
    assert(!Begin_Material_Color_Pass(0));
    uint64_t alpha_comparisons=0;
    for (unsigned alpha=0;alpha<256;++alpha) {
        c1[0]=(alpha<<24)|0x00ABCDEFU;
        c2[0]=((255-alpha)<<24)|0x00123456U;
        for (int source=0;source<3;++source) for (unsigned mask=0;mask<4;++mask) {
            materials[0].ds=static_cast<VertexMaterialClass::ColorSourceType>(source);
            for (float opacity : {-0.25f,0.0f,0.3f,1.0f,1.25f}) {
                materials[0].alpha=opacity;
                const unsigned *a=mask&1 ? c1.data() : nullptr;
                const unsigned *b=mask&2 ? c2.data() : nullptr;
                auto reference=Evaluate_Original_Material_Vertex_Color(&materials[0],a,b,0,
                    normals.data(),world,info,nullptr);
                assert(Evaluate_Original_Diffuse_Alpha(&materials[0],a,b,0)==reference.alpha);
                ++alpha_comparisons;
            }
        }
    }
    g_render_work_cache_mode=0; assert(!Begin_Material_Color_Pass(count));
    MaterialLightDirections disabled_directions;
    equal(Evaluate_Original_Material_Vertex_Color(&materials[0],c1.data(),c2.data(),0,
        normals.data(),world,info,nullptr), Evaluate_Material_Vertex_Color(false,
        &materials[0],c1.data(),c2.data(),0,normals.data(),world,info,disabled_directions,true));
    // Fixed CPU fixture: repeated indexed corners, same inputs in both modes.
    lights.count=4; info.light_environment=&lights; materials[0].lighting=true;
    volatile float sink=0;
    // Isolate normal preparation: same production evaluator and normalized
    // lights in both runs; vertex-color reuse is not involved.
    for (bool prepared : {false,true}) {
        std::vector<double> timings;
        for (int trial=0;trial<40;++trial) {
            auto start=std::chrono::steady_clock::now();
            MaterialLightDirections directions;
            Prepare_Material_Light_Directions(info,directions,prepared ? &world : nullptr);
            for (unsigned j=0;j<65536;++j) {
                auto v=Evaluate_Original_Material_Vertex_Color(&materials[0],c1.data(),c2.data(),
                    j%4096,normals.data(),world,info,&directions);
                sink+=v.final_color.X;
            }
            timings.push_back(std::chrono::duration<double,std::micro>(
                std::chrono::steady_clock::now()-start).count());
        }
        std::sort(timings.begin(),timings.end());
        std::printf("HOST normal preparation=%d median/p95/p99/worst_us=%.1f/%.1f/%.1f/%.1f\n",
            prepared,timings[20],timings[37],timings[39],timings[39]);
    }
    for (unsigned mode : {0U,2U}) {
        g_render_work_cache_mode=mode; std::vector<double> timings;
        auto before=g_statistics;
        for (int trial=0;trial<40;++trial) {
            auto start=std::chrono::steady_clock::now();
            bool cached=Begin_Material_Color_Pass(4096);
            MaterialLightDirections directions;
            if (cached) Prepare_Material_Light_Directions(info,directions,&world);
            for (unsigned j=0;j<65536;++j) {
                auto v=Evaluate_Material_Vertex_Color(cached,&materials[0],c1.data(),c2.data(),
                    j%4096,normals.data(),world,info,directions);
                sink+=v.final_color.X;
            }
            timings.push_back(std::chrono::duration<double,std::micro>(
                std::chrono::steady_clock::now()-start).count());
        }
        std::sort(timings.begin(),timings.end());
        std::printf("host fixture mode=%u median/p95/p99/worst_us=%.1f/%.1f/%.1f/%.1f evaluations=%llu normalizations=%llu scratch=%llu\n",
            mode,timings[20],timings[37],timings[39],timings[39],
            (unsigned long long)(g_statistics.material_color_evaluations-before.material_color_evaluations),
            (unsigned long long)(g_statistics.material_light_normalizations-before.material_light_normalizations),
            (unsigned long long)g_statistics.material_color_cache_bytes);
    }
    // Fixed submitted-skin fixture: same 4096 vertices/material/light inputs,
    // indexed unique vertices plus the inherited final attribute. Both modes
    // submit white RGB and the original diffuse alpha. No GPU/FPS inference.
    g_render_work_cache_mode=2;
    materials[0].alpha=0.7f;
    for (bool bypass : {false,true}) {
        std::vector<double> timings;
        auto before=g_statistics;
        auto skips_before=g_material_skin_rgb_skips;
        for (int trial=0;trial<80;++trial) {
            auto start=std::chrono::steady_clock::now();
            bool cached=Begin_Material_Color_Pass(4096);
            MaterialLightDirections directions; Prepare_Material_Light_Directions(info,directions,&world);
            for (unsigned j=0;j<4097;++j) {
                auto v=Evaluate_Material_Vertex_Color(cached,&materials[0],c1.data(),c2.data(),
                    j%4096,normals.data(),world,info,directions,bypass);
                sink+=Clamp01(v.alpha);
            }
            timings.push_back(std::chrono::duration<double,std::micro>(
                std::chrono::steady_clock::now()-start).count());
        }
        std::sort(timings.begin(),timings.end());
        std::printf("host submitted-skin bypass=%d median/p95/p99/worst_us=%.1f/%.1f/%.1f/%.1f evaluations=%llu rgb_skips=%llu scratch=%llu\n",
            bypass,timings[40],timings[75],timings[79],timings[79],
            (unsigned long long)(g_statistics.material_color_evaluations-before.material_color_evaluations),
            (unsigned long long)(g_material_skin_rgb_skips-skips_before),
            (unsigned long long)g_statistics.material_color_cache_bytes);
    }
    std::printf("submitted-skin alpha equivalence PASS comparisons=%llu\n",(unsigned long long)alpha_comparisons);
    delete[] g_material_color_scratch;
    std::printf("material equivalence PASS comparisons=%llu sink=%.1f\n",(unsigned long long)comparisons,sink);
}
