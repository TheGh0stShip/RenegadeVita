// Exercise the production diagnostic with instrumented texture and model accessors.
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>

static int lookups, names, messages, mesh_messages;
static bool g_logged_first_mesh, g_logged_first_skin;
static char line[512];
struct TextureClass {
    const char *name;
    const TextureClass &Get_Texture_Name() const { ++names; return *this; }
    const char *Peek_Buffer() const { return name; }
};
struct Mesh {
    const char *name;
    const char *Get_Name() const { return name; }
    int *Get_UV_Array(int, int) const { return nullptr; }
    int *Get_DCG_Array(int) const { return nullptr; }
};
static bool Is_Loading_Screen_Diagnostic_Name(const char *s) {
    return std::strcmp(s, "loading") == 0;
}
static void Vita_Append_A22_Runtime_Breadcrumb(const char *tag, const char *format, ...) {
    if (std::strcmp(tag, "mesh-submit") == 0) { ++mesh_messages; return; }
    assert(std::strcmp(tag, "skin-submit") == 0);
    ++messages;
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
}
static void draw(bool is_skin, Mesh mesh, TextureClass *texture) {
    const auto texture_for = [texture](int triangle, int pass, int stage) {
        assert(!triangle && !pass && !stage);
        ++lookups;
        return texture;
    };
    const Mesh *model = &mesh;
    const int vertex_count = 10, triangle_count = 8, draw_pass_count = 1;
#include "skin_record.inc"
}
int main() {
    TextureClass normal{"diffuse"}, loading{"loading"};
    draw(false, {"static"}, &normal);
    assert(mesh_messages == 1 && !messages && !lookups);
    g_logged_first_mesh = true;
    draw(true, {"loading"}, &normal);
    assert(!lookups && !messages && !g_logged_first_skin);
    draw(true, {"actor"}, &loading);
    assert(lookups == 1 && !messages && !g_logged_first_skin);
    draw(true, {"actor"}, &normal);
    assert(g_logged_first_skin && messages == 1 && std::strstr(line, "texture=diffuse"));
    for (int i = 0; i < 4096; ++i) draw(i % 2, {"again"}, &normal);
    assert(lookups == 2 && names == 2 && messages == 1 && mesh_messages == 1);
    g_logged_first_skin = false;
    draw(true, {"no_texture"}, nullptr);
    assert(lookups == 3 && names == 2 && messages == 2 && std::strstr(line, "texture=none"));
}
