// Compile the actual GL replay against stateful array and matrix stand-ins.
// Validate every submitted draw against the batch, including rebinding a
// different buffer with the same vertex offsets and material.
#include "ww3d_vita_opaque_sort.h"
#include <cassert>
#include <cstdio>
#include <cstdint>
using namespace RenegadeVitaRenderer;
using GLvoid = void;
using GLsizei = int;
enum { GL_TEXTURE0, GL_TEXTURE1, GL_FLOAT, GL_UNSIGNED_BYTE, GL_TEXTURE_COORD_ARRAY,
       GL_TRIANGLES, GL_UNSIGNED_SHORT, GL_MODELVIEW };
struct MeshMatDescClass { enum { MAX_TEX_STAGES = 2 }; };
struct TextureClass {} textures[3];
struct VertexMaterialClass {} materials[2];
struct ShaderClass { explicit ShaderClass(unsigned bits) : bits(bits) {} unsigned bits; };
static unsigned client, server, mode, buffer, bound[4], toggles, draws, changes;
static uintptr_t pointers[4];
static bool array[2], identity[2], valid[2], open;
static const StaticMeshBatch *expected;

static void glClientActiveTexture(unsigned i) { assert(i < 2); client = i; }
static void glActiveTexture(unsigned i) { server = i; }
static void glMatrixMode(unsigned m) { mode = m; }
static void glEnableClientState(int) { array[client] = true; ++toggles; }
static void glDisableClientState(int) { array[client] = false; ++toggles; }
static void bind(unsigned i, unsigned stride, const void *pointer) {
    assert(stride == 32);
    pointers[i] = reinterpret_cast<uintptr_t>(pointer);
    bound[i] = buffer;
}
static void glVertexPointer(int n, int type, unsigned stride, const void *p) {
    assert(n == 3 && type == GL_FLOAT);
    bind(0, stride, p);
}
static void glColorPointer(int n, int type, unsigned stride, const void *p) {
    assert(n == 4 && type == GL_UNSIGNED_BYTE);
    bind(1, stride, p);
}
static void glTexCoordPointer(int n, int type, unsigned stride, const void *p) {
    assert(n == 2 && type == GL_FLOAT);
    bind(2 + client, stride, p);
}
static void Begin_Batch_Texture_State(bool base) {
    assert(!open && base == bool(expected->texture0));
    open = true;
    ++changes;
}
static void Apply_Original_Shader_State(const ShaderClass &s) { assert(open && s.bits == expected->shader_bits); }
static void Apply_Platform_Texture_Stage(TextureClass &t, unsigned i) {
    assert(open && &t == (i ? expected->texture1 : expected->texture0));
}
static void Bind_Texture(unsigned i, bool) { assert(!i && !expected->texture0); }
static void Disable_Texture_Stage(unsigned i) { assert(i == 1 && !expected->detail_stage); }
static void Apply_Original_Texture_Coordinate_State(VertexMaterialClass *m) {
    assert(open && m == expected->material);
    server = 1;
    mode = 100;
    for (int i=0; i<2; ++i) {
        identity[i] = (expected->shader_bits & (1 << i)) != 0;
        valid[i] = true;
    }
}
static void Shadow_Load_Texture_Identity(unsigned i) {
    if (!identity[i]) { server=i; mode=100; identity[i]=true; }
}
static void RenegadeVita_Invalidate_DX8_Texture_Stage_Transform(unsigned i) { valid[i]=false; }
static void Apply_Original_Texture_Stage_State(const ShaderClass &, bool base, bool detail) {
    assert(open && !server && mode == GL_MODELVIEW);
    assert(bool(expected->texture0) == base && expected->detail_stage == detail);
}
static void End_Batch_Texture_State() { assert(open); open=false; }
static void glDrawElements(int kind, int count, int type, const void *offset) {
    assert(!open && !client && !server && mode == GL_MODELVIEW);
    assert(identity[0] && identity[1] && !valid[0] && !valid[1]);
    assert(array[0] == bool(expected->texture0) && array[1] == expected->detail_stage);
    assert(kind == GL_TRIANGLES && count == int(expected->index_count) && type == GL_UNSIGNED_SHORT);
    assert(reinterpret_cast<uintptr_t>(offset) == 2 * expected->first_index);
    const unsigned offsets[] = {0,12,16,24};
    for (unsigned i=0; i<4; ++i) {
        assert(bound[i] == buffer && pointers[i] == 32 * expected->window_base + offsets[i]);
    }
    ++draws;
}
#include "batch.inc"

int main() {
    unsigned state_count = 0;
    StaticMeshBatch batches[256] = {};
    for (unsigned start=0; start<32; ++start) {
        client = start & 1;
        array[0] = start & 2;
        array[1] = start & 4;
        uint32_t window = UINT32_MAX;
        const StaticMeshBatch *previous = nullptr;
        for (unsigned i=0; i<256; ++i) {
            if (i % 3 == 0) { ++buffer; window = UINT32_MAX; }
            auto &b = batches[i];
            unsigned key = (i/2 + start) % 23;
            b.texture0 = key%4 ? &textures[key%3] : nullptr;
            b.detail_stage = key & 2;
            b.texture1 = b.detail_stage ? &textures[1] : nullptr;
            b.material = &materials[key%2];
            b.shader_bits = key%4;
            b.window_base = ((i/5)%3)*65536;
            b.first_index = 6*i;
            b.index_count = 3 + (i%5)*3;
            expected = &b;
            if (!previous || previous->texture0 != b.texture0 || previous->texture1 != b.texture1 ||
                previous->material != b.material || previous->shader_bits != b.shader_bits ||
                previous->detail_stage != b.detail_stage) ++state_count;
            Replay_Static_Mesh_Batch(b, previous, window);
            assert(previous == &b && changes == state_count);
        }
    }
    assert(draws == 8192 && toggles < draws);
    printf("draws=%u changes=%u toggles=%u old=%u\n", draws, changes, toggles, 2*draws);
}
