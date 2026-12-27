"""Neighbouring projector passes on scenery share one draw with the same
corners, colors and coordinates that each pass had on its own. So do the parts
of an object in its shadow texture, and passes of one texture are neighbours."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RENDERER = ROOT / 'port/renderer/vita/ww3d_vita_renderer.cpp'

STUBS = r'''
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
typedef uint32_t uint32; typedef unsigned long DWORD;
enum { D3DTSS_TCI_CAMERASPACEPOSITION = 0x20000, D3DTTFF_COUNT2 = 2 };
struct Vector3 { float X, Y, Z; Vector3(float x = 0, float y = 0, float z = 0) : X(x), Y(y), Z(z) {} };
struct Vector4 { float v[4]; float &operator[](int i) { return v[i]; } const float &operator[](int i) const { return v[i]; } };
struct Matrix3D {
	Vector4 row[3];
	explicit Matrix3D(bool = true) { memset(row, 0, sizeof(row)); row[0][0] = row[1][1] = row[2][2] = 1; }
	Vector4 &operator[](int i) { return row[i]; } const Vector4 &operator[](int i) const { return row[i]; }
	bool operator==(const Matrix3D &o) const { return memcmp(row, o.row, sizeof(row)) == 0; }
	static void Multiply(const Matrix3D &a, const Matrix3D &b, Matrix3D *out) {
		for (int i = 0; i < 3; ++i) for (int k = 0; k < 4; ++k)
			(*out)[i][k] = a[i][0] * b[0][k] + a[i][1] * b[1][k] + a[i][2] * b[2][k] + (k == 3 ? a[i][3] : 0);
	}
};
struct Matrix4 { Vector4 row[4]; Matrix4() { memset(row, 0, sizeof(row)); } explicit Matrix4(const Matrix3D &m) : Matrix4() { for (int i = 0; i < 3; ++i) row[i] = m[i]; row[3][3] = 1; }
	Matrix4 Transpose() const { return *this; } const Vector4 &operator[](int i) const { return row[i]; } };
struct TriIndex { uint16_t i[3]; int operator[](int k) const { return i[k]; } };
struct D3DMATRIX { float m[4][4]; };
struct OriginalTextureCoordinateState { DWORD texcoord_index, texture_transform_flags; D3DMATRIX texture_transform; };
static DWORD Texture_Coordinate_Mode(const OriginalTextureCoordinateState &s) { return s.texcoord_index & 0xffff0000U; }
struct TextureClass { int refs = 1; void Add_Ref() { ++refs; } void Release_Ref() { --refs; } };
#define REF_PTR_RELEASE(x) do { if (x) (x)->Release_Ref(); (x) = NULL; } while (0)
#define REF_PTR_SET(d, s) do { if (s) (s)->Add_Ref(); if (d) (d)->Release_Ref(); (d) = (s); } while (0)
struct MeshMatDescClass { enum { MAX_TEX_STAGES = 2 }; };
struct ShaderClass {
	enum { TEXTURING_DISABLE, TEXTURING_ENABLE }; unsigned bits = 0; int texturing = 1; bool detail = true;
	enum { PASS_LEQUAL, PASS_ALWAYS }; enum { DEPTH_WRITE_DISABLE, DEPTH_WRITE_ENABLE }; enum { ALPHATEST_DISABLE, ALPHATEST_ENABLE };
	enum SrcBlendFuncType { SRCBLEND_ZERO, SRCBLEND_ONE }; enum DstBlendFuncType { DSTBLEND_ZERO, DSTBLEND_ONE, DSTBLEND_SRC_COLOR };
	int depth = PASS_ALWAYS, mask = DEPTH_WRITE_DISABLE, test = ALPHATEST_DISABLE; SrcBlendFuncType src = SRCBLEND_ONE; DstBlendFuncType dst = DSTBLEND_ZERO;
	int Get_Depth_Compare() const { return depth; } int Get_Depth_Mask() const { return mask; } int Get_Alpha_Test() const { return test; }
	SrcBlendFuncType Get_Src_Blend_Func() const { return src; } DstBlendFuncType Get_Dst_Blend_Func() const { return dst; }
	unsigned Get_Bits() const { return bits; } int Get_Texturing() const { return texturing; } bool Uses_Post_Detail_Texture() const { return detail; }
};
struct VertexMaterialClass {
	enum ColorSourceType { MATERIAL, COLOR1, COLOR2 };
	OriginalTextureCoordinateState stage[2]; Vector3 emissive; bool lighting = true; float diffuse = 0; ColorSourceType source = MATERIAL;
	bool Get_Lighting() const { return lighting; }
	ColorSourceType Get_Diffuse_Color_Source() const { return source; }
	ColorSourceType Get_Ambient_Color_Source() const { return MATERIAL; }
	ColorSourceType Get_Emissive_Color_Source() const { return MATERIAL; }
};
struct CameraClass { Matrix3D view; const Matrix3D &Get_View_Matrix() const { return view; } void Get_D3D_Projection_Matrix(Matrix4 *) const {} };
struct RenderInfoClass { const CameraClass &Camera; };
struct MaterialPassClass {
	ShaderClass shader; TextureClass *texture[2]; VertexMaterialClass *material;
	TextureClass *Peek_Texture(int i) const { return texture[i]; } VertexMaterialClass *Peek_Material() const { return material; }
	ShaderClass Peek_Shader() const { return shader; }
};
struct PreparedMaterialColor { Vector3 diffuse, base; float alpha; };
static void Prepare_Material_Color(VertexMaterialClass *m, const unsigned *, const unsigned *, const Vector3 *, const RenderInfoClass &, PreparedMaterialColor &p) {
	p.diffuse = Vector3(m->diffuse, m->diffuse, m->diffuse); p.base = m->emissive; p.alpha = 1;
}
struct IndexedTransformMatrices { float modelview[16], projection[16]; };
static bool Build_Indexed_Transform_Matrices(const float *world, const float *view, const float *, IndexedTransformMatrices &m) {
	const Matrix4 identity{Matrix3D(true)}; assert(memcmp(world, &identity, 64) == 0); memcpy(m.modelview, view, 64); return true;
}
static float Clamp01(float v) { return v >= 0 ? (v > 1 ? 1 : v) : 0; }
struct { unsigned state_changes; } g_statistics;
struct { unsigned joined_passes, joined_draws, outline_meshes, outline_draws; } g_renegade_vita_shadow_statistics;
static bool g_vertex_array_enabled = true; static uint32_t g_active_render_target_width = 0;
#define RENEGADE_FRAME_PROFILE(x)
static VertexMaterialClass *g_coordinates; // whose texture coordinate state is set
static void Apply_Original_Texture_Coordinate_State(VertexMaterialClass *m) { g_coordinates = m; }
static void Capture_Original_Texture_Coordinate_State(unsigned s, OriginalTextureCoordinateState *out) { assert(g_coordinates); *out = g_coordinates->stage[s]; }
static const TextureClass *g_bound[2]; static unsigned g_shader; static bool g_loaded; static float g_view[16];
static void Shadow_Load_Transforms(const float *, const float *view) { g_loaded = true; memcpy(g_view, view, 64); }
static void Release_Submission_Transforms() { g_loaded = false; }
static void Apply_Original_Shader_State(const ShaderClass &s) { g_shader = s.bits; }
static void Apply_Platform_Texture_Stage(TextureClass &t, unsigned s) { assert(t.refs > 0); g_bound[s] = &t; }
static bool g_textured;
static void Apply_Original_Texture_Stage_State(const ShaderClass &, bool a, bool b) { assert(a == b); g_textured = a; }
static void Disable_Texture_Stage(unsigned s) { g_bound[s] = NULL; }
static void Bind_Texture(unsigned s, bool on) { assert(!on); g_bound[s] = NULL; }
struct VertexArrayStreams { const float *positions, *colors, *uv0, *uv1; const uint16_t *indices; uint32_t index_count, vertices, last; };
struct Corner { float position[3], color[4], uv[4]; const void *texture[2]; unsigned shader; };
static std::vector<Corner> g_drawn; static unsigned g_draws;
static void Draw_Vertex_Arrays(const VertexArrayStreams &s, bool a, bool b, const char *, bool skin) {
	assert(a == b && a == g_textured && !skin && g_loaded && g_coordinates == NULL); ++g_draws;
	assert(a ? s.last == s.vertices - 1 : s.last == s.indices[s.index_count - 1] && !s.uv0 && !s.uv1 && !g_bound[0] && !g_bound[1]);
	for (uint32_t i = 0; i < s.index_count; ++i) {
		const unsigned v = s.indices[i]; assert(v < s.vertices); Corner c; memset(&c, 0, sizeof(c)); // padding too
		memcpy(c.position, s.positions + v * 3, 12); memcpy(c.color, s.colors + v * 4, 16);
		if (a) { memcpy(c.uv, s.uv0 + v * 2, 8); memcpy(c.uv + 2, s.uv1 + v * 2, 8); } else memset(c.uv, 0, 16);
		c.texture[0] = g_bound[0]; c.texture[1] = g_bound[1]; c.shader = g_shader; g_drawn.push_back(c);
	}
}
#include "projected-production.inc"
static float R(float a, float b) { return a + (b - a) * float(rand()) / float(RAND_MAX); }
'''

HARNESS = STUBS + r'''
int main() {
	CameraClass camera, other; for (int i = 0; i < 3; ++i) for (int k = 0; k < 4; ++k) camera.view[i][k] = R(-2, 2);
	RenderInfoClass info = { camera }, elsewhere = { other };
	TextureClass blob, gradient, tree; unsigned joined = 0, separate = 0;
	for (int round = 0; round < 400; ++round) {
		g_drawn.clear(); g_draws = 0; std::vector<Corner> expected; unsigned key_changes = 0; const TextureClass *last = NULL; unsigned last_shader = ~0U;
		bool overflow = false; unsigned held = 0;
		g_projected_run.camera = &camera;
		std::vector<VertexMaterialClass *> materials;
		for (int p = 0, n = 1 + rand() % 12; p < n; ++p) {
			VertexMaterialClass *m = new VertexMaterialClass; materials.push_back(m);
			for (auto &s : m->stage) { s.texcoord_index = D3DTSS_TCI_CAMERASPACEPOSITION; s.texture_transform_flags = D3DTTFF_COUNT2; for (auto &r : s.texture_transform.m) for (float &x : r) x = R(-1, 1); }
			m->emissive = Vector3(R(0, 1.2f), R(0, 1), R(0, 1));
			MaterialPassClass pass; pass.material = m; pass.texture[0] = rand() % 12 ? &blob : &tree; pass.texture[1] = &gradient; pass.shader.bits = rand() % 12 ? 1 : 2;
			std::vector<Vector3> positions(3 + rand() % 40); for (Vector3 &v : positions) v = Vector3(R(-50, 50), R(-50, 50), R(-5, 5));
			std::vector<TriIndex> triangles(1 + rand() % 80); for (TriIndex &t : triangles) for (uint16_t &i : t.i) i = uint16_t(rand() % int(positions.size()));
			if (rand() % 10 == 0) triangles[0].i[1] = 60000; // damaged: skipped as before
			std::vector<uint32> faces; for (size_t i = 0; i < triangles.size(); ++i) if (rand() % 3) faces.push_back(uint32(i));
			if (faces.empty()) faces.push_back(0);
			Matrix3D world; const int odd = rand() % 30; const RenderInfoClass *view = &info;
			if (odd == 0) world[0][3] = 1; else if (odd == 1) m->diffuse = .5f; else if (odd == 2) m->source = VertexMaterialClass::COLOR1;
			else if (odd == 3) m->stage[1].texture_transform_flags = 3; else if (odd == 4) view = &elsewhere; else if (odd == 5) pass.shader.detail = false;
			const uint32_t before = g_projected_run.vertices; const size_t drawn = g_drawn.size();
			const bool taken = Collect_Projected_Pass(pass, *view, world, positions.data(), int(positions.size()), triangles.data(), faces.data(), int(faces.size()));
			assert(g_coordinates == NULL && taken == (odd > 5));
			if (!taken) { assert(before == g_projected_run.vertices && drawn == g_drawn.size()); ++separate; Draw_Projected_Run(); last = NULL; held = 0; continue; }
			++joined;
			if (held + faces.size() * 3 > ProjectedRun::MAX_VERTICES) overflow = true, last = NULL;
			if (last != pass.texture[0] || last_shader != pass.shader.bits) { ++key_changes; held = 0; } last = pass.texture[0]; last_shader = pass.shader.bits;
			held = g_projected_run.vertices;
			// What one pass on its own computes for each corner.
			float rows[2][2][4]; for (int s = 0; s < 2; ++s) Prepare_Position_Coordinates(m->stage[s], world, camera.view, rows[s]);
			for (uint32 f : faces) { const TriIndex &t = triangles[f]; if (t[0] >= int(positions.size()) || t[1] >= int(positions.size()) || t[2] >= int(positions.size())) continue;
				for (int k = 0; k < 3; ++k) { const Vector3 &v = positions[t[k]]; Corner c; memset(&c, 0, sizeof(c)); memcpy(c.position, &v, 12);
					c.color[0] = Clamp01(m->emissive.X); c.color[1] = Clamp01(m->emissive.Y); c.color[2] = Clamp01(m->emissive.Z); c.color[3] = 1;
					for (int s = 0; s < 2; ++s) for (int o = 0; o < 2; ++o) c.uv[s * 2 + o] = Position_Coordinate(rows[s][o], v);
					c.texture[0] = pass.texture[0]; c.texture[1] = pass.texture[1]; c.shader = pass.shader.bits; expected.push_back(c); } }
		}
		Draw_Projected_Run(); g_projected_run.camera = NULL;
		assert(g_drawn.size() == expected.size());
		for (size_t i = 0; i < expected.size(); ++i) assert(memcmp(&g_drawn[i], &expected[i], sizeof(Corner)) == 0);
		assert(g_draws <= key_changes); (void)overflow;
		assert(blob.refs == 1 && gradient.refs == 1 && tree.refs == 1);
		for (VertexMaterialClass *m : materials) delete m;
	}
	assert(joined > 1000 && separate > 300 && g_renegade_vita_shadow_statistics.joined_passes == joined);
	assert(g_renegade_vita_shadow_statistics.joined_draws * 3 < joined * 2);
	std::printf("projected pass joining PASS passes=%u draws=%u separate=%u\n", joined, g_renegade_vita_shadow_statistics.joined_draws, separate);
}
'''

OUTLINES = STUBS + r'''
int main() {
	CameraClass camera, other; for (int i = 0; i < 3; ++i) for (int k = 0; k < 4; ++k) camera.view[i][k] = R(-2, 2);
	RenderInfoClass info = { camera }, elsewhere = { other };
	TextureClass texture; unsigned outlines = 0, parts = 0, separate = 0, large = 0, long_lists = 0;
	for (int round = 0; round < 300; ++round) {
		g_drawn.clear(); g_draws = 0; std::vector<Corner> expected; unsigned vertices = 0, indices = 0, draws = 0;
		g_projected_run.camera = &camera; g_active_render_target_width = round % 50 ? 128 : 0;
		VertexMaterialClass black; black.emissive = round % 7 ? Vector3() : Vector3(.25f, .5f, 2);
		for (int p = 0, n = 1 + rand() % 14; p < n; ++p) {
			MaterialPassClass pass; pass.material = &black; pass.texture[0] = pass.texture[1] = NULL; pass.shader.bits = 7; pass.shader.texturing = 0; pass.shader.detail = false;
			const bool dense = round % 10 == 3; // few corners, very many triangles: the list of indices fills first
			const int size = !dense && rand() % 40 == 0 ? 1400 + rand() % 200 : 3 + rand() % (dense ? 60 : 200);
			std::vector<Vector3> positions(size); for (Vector3 &v : positions) v = Vector3(R(-5, 5), R(-5, 5), R(-2, 2));
			std::vector<TriIndex> triangles(rand() % 300 == 0 ? 4097 : dense ? 1000 + rand() % 2000 : 1 + rand() % 400); for (TriIndex &t : triangles) for (uint16_t &i : t.i) i = uint16_t(rand() % size);
			if (rand() % 20 == 0) triangles[rand() % triangles.size()].i[rand() % 3] = 60000; // damaged: skipped as before
			if (rand() % 100 == 0) for (TriIndex &t : triangles) t.i[2] = 60000;
			Matrix3D world; if (rand() % 4) for (int i = 0; i < 3; ++i) for (int k = 0; k < 4; ++k) world[i][k] = k == 3 ? R(-500, 500) : R(-1, 1);
			VertexMaterialClass lit = black; const RenderInfoClass *view = &info; const int odd = rand() % 60;
			switch (odd) {
			case 0: pass.texture[0] = &texture; break; case 1: pass.texture[1] = &texture; break; case 2: pass.shader.texturing = 1; break;
			case 3: pass.shader.depth = ShaderClass::PASS_LEQUAL; break; case 4: pass.shader.mask = ShaderClass::DEPTH_WRITE_ENABLE; break;
			case 5: pass.shader.src = ShaderClass::SRCBLEND_ZERO; break; case 6: pass.shader.dst = ShaderClass::DSTBLEND_ONE; break;
			case 7: pass.shader.test = ShaderClass::ALPHATEST_ENABLE; break; case 8: view = &elsewhere; break; case 9: lit.diffuse = .5f; pass.material = &lit; break;
			case 10: lit.source = VertexMaterialClass::COLOR1; pass.material = &lit; break; case 11: pass.material = NULL; break; }
			const bool fits = size <= ProjectedRun::MAX_VERTICES && triangles.size() * 3 <= size_t(ProjectedRun::MAX_OUTLINE_CORNERS);
			const uint32_t before = g_projected_run.vertices; const size_t drawn = g_drawn.size();
			const bool taken = Collect_Outline_Pass(pass, *view, world, positions.data(), size, triangles.data(), int(triangles.size()));
			assert(g_coordinates == NULL && taken == (odd > 11 && fits && g_active_render_target_width != 0));
			if (!taken) { assert(before == g_projected_run.vertices && drawn == g_drawn.size()); ++separate; Draw_Projected_Run(); vertices = indices = 0; continue; }
			unsigned shown = 0; for (const TriIndex &t : triangles) shown += t[0] < size && t[1] < size && t[2] < size ? 3 : 0;
			if (vertices == 0 || vertices + size > ProjectedRun::MAX_VERTICES || indices + triangles.size() * 3 > size_t(ProjectedRun::MAX_OUTLINE_CORNERS)) { large += vertices != 0; long_lists += vertices != 0 && vertices + size <= ProjectedRun::MAX_VERTICES; vertices = indices = 0; draws += shown != 0; }
			if (shown == 0) continue;
			++parts; vertices += size; indices += shown;
			for (const TriIndex &t : triangles) if (t[0] < size && t[1] < size && t[2] < size) for (int k = 0; k < 3; ++k) {
				// The corner in the world, in higher precision; the view is checked below.
				const Vector3 &v = positions[t[k]]; Corner e = {}; e.shader = 7;
				for (int i = 0; i < 3; ++i) e.position[i] = float(double(world[i][0]) * v.X + double(world[i][1]) * v.Y + double(world[i][2]) * v.Z + world[i][3]);
				e.color[0] = Clamp01(black.emissive.X); e.color[1] = Clamp01(black.emissive.Y); e.color[2] = Clamp01(black.emissive.Z); e.color[3] = 1; expected.push_back(e); }
		}
		Draw_Projected_Run(); g_projected_run.camera = NULL;
		assert(g_drawn.size() == expected.size() && g_draws == draws); outlines += g_draws;
		const Matrix4 view(camera.view); assert(g_draws == 0 || memcmp(g_view, &view, 64) == 0);
		for (size_t i = 0; i < expected.size(); ++i) {
			for (int k = 0; k < 3; ++k) assert(fabsf(g_drawn[i].position[k] - expected[i].position[k]) < 1e-4f);
			assert(memcmp(g_drawn[i].color, expected[i].color, 16) == 0 && g_drawn[i].shader == 7 && !g_drawn[i].texture[0] && !g_drawn[i].texture[1]);
		}
		assert(texture.refs == 1 && g_projected_run.vertices == 0 && g_projected_run.outline_corners == 0);
	}
	assert(parts > 1000 && separate > 200 && large > 20 && long_lists > 20 && outlines * 2 < parts);
	assert(g_renegade_vita_shadow_statistics.outline_meshes == parts && g_renegade_vita_shadow_statistics.outline_draws == outlines);
	// An outline and projector passes never share a draw.
	g_active_render_target_width = 128; g_projected_run.camera = &camera; g_draws = 0; g_drawn.clear();
	VertexMaterialClass m; m.emissive = Vector3(); for (auto &t : m.stage) { memset(&t, 0, sizeof(t)); t.texcoord_index = D3DTSS_TCI_CAMERASPACEPOSITION; t.texture_transform_flags = D3DTTFF_COUNT2; }
	MaterialPassClass outline, projector; outline.material = projector.material = &m; outline.texture[0] = outline.texture[1] = NULL; projector.texture[0] = projector.texture[1] = &texture; outline.shader.texturing = 0;
	const Vector3 corner[3]; const TriIndex triangle = { { 0, 1, 2 } }; const uint32 face = 0; const Matrix3D world;
	assert(Collect_Outline_Pass(outline, info, world, corner, 3, &triangle, 1) && Collect_Projected_Pass(projector, info, world, corner, 3, &triangle, &face, 1));
	assert(g_draws == 1 && Collect_Outline_Pass(outline, info, world, corner, 3, &triangle, 1) && g_draws == 2);
	Draw_Projected_Run(); assert(g_draws == 3 && g_drawn.size() == 9 && texture.refs == 1);
	std::printf("shadow outline joining PASS parts=%u draws=%u separate=%u\n", parts, outlines, separate);
}
'''

GROUPS = STUBS.split('struct PreparedMaterialColor')[0] + r'''
struct OBBoxClass {};
struct Pass : MaterialPassClass { OBBoxClass *volume; OBBoxClass *Get_Cull_Volume() const { return volume; } };
struct MeshClass { Matrix3D transform; const Matrix3D &Get_Transform() const { return transform; } };
struct NativeMaterialPassTask { Pass *Pass_; MeshClass *Mesh; NativeMaterialPassTask *Next; int number; };
struct NativeMaterialPassQueue { NativeMaterialPassTask *Head, *Tail; };
#define Pass Pass_
#include "grouping-production.inc"
#undef Pass
int main() {
	TextureClass texture[4]; OBBoxClass box; unsigned before = 0, after = 0, stretches = 0;
	for (int round = 0; round < 4000; ++round) {
		std::vector<struct Pass> passes(rand() % 24); std::vector<MeshClass> meshes(passes.size()); std::vector<NativeMaterialPassTask> tasks(passes.size());
		NativeMaterialPassQueue queue = { NULL, NULL }; NativeMaterialPassTask **tail = &queue.Head;
		static const int rates[] = { 6, 24, 100, 1000 }; const int rate = rates[rand() % 4]; // how often something else is between
		for (size_t i = 0; i < passes.size(); ++i) {
			struct Pass &pass = passes[i]; pass.texture[0] = &texture[rand() % 4]; pass.texture[1] = NULL; pass.material = NULL; pass.volume = &box;
			pass.shader.src = ShaderClass::SRCBLEND_ZERO; pass.shader.dst = ShaderClass::DSTBLEND_SRC_COLOR; pass.shader.bits = 1;
			switch (rand() % rate) {
			case 0: pass.volume = NULL; break; case 1: pass.shader.mask = ShaderClass::DEPTH_WRITE_ENABLE; pass.shader.bits = 2; break;
			case 2: pass.shader.src = ShaderClass::SRCBLEND_ONE; pass.shader.dst = ShaderClass::DSTBLEND_ONE; pass.shader.bits = 3; break;
			case 3: pass.shader.dst = ShaderClass::DSTBLEND_ZERO; pass.shader.bits = 4; break; }
			if (rand() % 5 == 0) meshes[i].transform[0][3] = 1;
			tasks[i].Pass_ = &pass; tasks[i].Mesh = &meshes[i]; tasks[i].Next = NULL; tasks[i].number = int(i); *tail = &tasks[i]; tail = &tasks[i].Next;
		}
		Group_Projector_Passes(queue);
		std::vector<int> order; for (NativeMaterialPassTask *t = queue.Head; t; t = t->Next) { order.push_back(t->number); assert(order.size() <= tasks.size()); }
		assert(order.size() == tasks.size());
		const auto projector = [&](int n) { const ShaderClass &s = passes[n].shader; return passes[n].volume && s.mask == 0 && (s.bits == 1 || s.bits == 3); };
		const auto runs = [&](const std::vector<int> &list) { unsigned count = 0; for (size_t i = 0; i < list.size(); ++i) {
			const auto joined = [&](int n) { return projector(n) && meshes[n].transform == Matrix3D(true); };
			count += !(i && joined(list[i]) && joined(list[i - 1]) && passes[list[i]].texture[0] == passes[list[i - 1]].texture[0] && passes[list[i]].shader.bits == passes[list[i - 1]].shader.bits); } return count; };
		std::vector<int> old(tasks.size()); for (size_t i = 0; i < old.size(); ++i) old[i] = int(i);
		before += runs(old); after += runs(order); assert(runs(order) <= runs(old));
		for (size_t first = 0; first < old.size(); ) {
			size_t end = first + 1; while (end < old.size() && projector(int(first)) && projector(int(end)) && passes[end].shader.bits == passes[first].shader.bits) ++end;
			// Nothing leaves its stretch. In it: scenery by texture, each in its old order, then the rest in its old order.
			std::vector<int> want, rest; std::vector<const TextureClass *> done;
			for (size_t i = first; i < end; ++i) if (!(meshes[i].transform == Matrix3D(true))) rest.push_back(int(i));
			for (size_t i = first; i < end; ++i) { const TextureClass *t = passes[i].texture[0]; bool seen = false; for (const TextureClass *d : done) seen |= d == t;
				if (seen || !(meshes[i].transform == Matrix3D(true))) continue;
				done.push_back(t); for (size_t k = i; k < end; ++k) if (passes[k].texture[0] == t && meshes[k].transform == Matrix3D(true)) want.push_back(int(k)); }
			want.insert(want.end(), rest.begin(), rest.end());
			for (size_t i = 0; i < want.size(); ++i) assert(order[first + i] == want[i]);
			stretches += end - first > 1; first = end;
		}
	}
	assert(stretches > 2000 && after * 10 < before * 8);
	std::printf("projector pass grouping PASS runs=%u/%u\n", after, before);
}
'''


def function(source, signature):
    start = source.index(signature)
    return source[start:source.index('\n}\n', start) + 3]


class ProjectedPassJoiningTests(unittest.TestCase):
    def build_and_run(self, change=None, harness=HARNESS):
        source = RENDERER.read_text()
        run = source.index('struct ProjectedRun {')
        text = source[run:source.index('static ProjectedRun g_projected_run;\n', run)] + 'static ProjectedRun g_projected_run;\n'
        text = '\n'.join([function(source, 'static bool Position_Coordinates('),
                          function(source, 'static void Prepare_Position_Coordinates('),
                          function(source, 'static float Position_Coordinate('), text,
                          function(source, 'static void Draw_Projected_Run('),
                          function(source, 'static bool Single_Pass_Color('),
                          function(source, 'static bool Collect_Projected_Pass('),
                          function(source, 'static bool Collect_Outline_Pass(')])
        return self.compile_and_run(harness, 'projected-production.inc', text, change)

    def group(self, change=None):
        boundary = (ROOT / 'port/renderer/vita/ww3d_dx8_boundary.cpp').read_text()
        text = function(boundary, 'bool Is_Projector_Pass(') + function(boundary, 'void Group_Projector_Passes(')
        return self.compile_and_run(GROUPS, 'grouping-production.inc', text, change)

    def compile_and_run(self, harness, include, text, change):
        if change is not None:
            self.assertEqual(text.count(change[0]), 1, change[0])
            text = text.replace(*change)
        with tempfile.TemporaryDirectory(prefix='renegade-projected-joining-') as folder:
            p = Path(folder)
            (p / include).write_text(text)
            (p / 'main.cpp').write_text(harness)
            subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-Wall', '-Wextra', '-Werror', '-Wno-class-memaccess',
                            '-Wno-unused-variable', '-Wno-unused-function', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                            '-I' + folder, str(p / 'main.cpp'), '-o', str(p / 'test')], check=True)
            return subprocess.run([str(p / 'test')], capture_output=True, text=True)

    def test_joined_draws_keep_every_corner(self):
        result = self.build_and_run()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn('projected pass joining PASS', result.stdout)

    def test_wrong_joins_are_noticed(self):
        for change in (('run.textures[0] != texture0 ||', ''),
                       ('run.shader.Get_Bits() != shader.Get_Bits() || ', ''),
                       (' || !(world_transform == Matrix3D(true))', ''),
                       ('Position_Coordinate(rows[1][0], position)', 'Position_Coordinate(rows[0][0], position)')):
            with self.subTest(change=change[0]):
                self.assertNotEqual(self.build_and_run(change).returncode, 0)

    def test_an_outline_is_one_draw_with_every_corner(self):
        result = self.build_and_run(harness=OUTLINES)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn('shadow outline joining PASS', result.stdout)

    def test_wrong_outlines_are_noticed(self):
        for change in (('g_active_render_target_width == 0U ||', ''),
                       ('shader.Get_Depth_Mask() != ShaderClass::DEPTH_WRITE_DISABLE ||', ''),
                       ('static_cast<uint16_t>(run.vertices + triangle[corner])', 'static_cast<uint16_t>(triangle[corner])'),
                       ('if (world_transform == Matrix3D(true)) {', 'if (true) {'),
                       ('m[1][0] * x + m[1][1] * y', 'm[0][1] * x + m[1][1] * y'),
                       ('Matrix4(render_info.Camera.Get_View_Matrix()).Transpose()', 'Matrix4(Matrix3D(true)).Transpose()'),
                       ('run.vertices != 0U && (run.outline_corners == 0U ||', 'run.vertices != 0U && ('),
                       ('run.outline_corners + corners > static_cast<uint32_t>(ProjectedRun::MAX_OUTLINE_CORNERS)', 'false')):
            with self.subTest(change=change[0]):
                self.assertNotEqual(self.build_and_run(change, OUTLINES).returncode, 0)

    def test_projector_passes_are_grouped_by_texture(self):
        result = self.group()
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn('projector pass grouping PASS', result.stdout)
        for change in (('task.Pass->Get_Cull_Volume() != NULL &&', ''),
                       (' &&\n\t\t\t(*end)->Pass->Peek_Shader().Get_Bits() == shader', ''),
                       ('shader.Get_Depth_Mask() == ShaderClass::DEPTH_WRITE_DISABLE &&', ''),
                       ('while (*at != NULL) at = &(*at)->Next;\n\t\t*at = rest;', '*at = rest;')):
            with self.subTest(change=change[0]):
                self.assertNotEqual(self.group(change).returncode, 0)

    def test_passes_are_joined_only_inside_one_flush(self):
        source = RENDERER.read_text()
        submit = source[source.index('static void Submit_Mesh_Internal('):]
        head = submit[:submit.index('Shadow_Load_Transforms(')]
        self.assertIn('if (g_projected_run.camera != NULL) {', head)
        self.assertLess(head.index('Collect_Projected_Pass('), head.index('Draw_Projected_Run();'))
        # Only a whole mesh is an outline; a cut one keeps its list of triangles.
        self.assertRegex(head, r'procedural_pass && active_triangles\.Count\(\) == 0 &&\s+Collect_Outline_Pass\(')
        boundary = (ROOT / 'port/renderer/vita/ww3d_dx8_boundary.cpp').read_text()
        queue = function(boundary, 'void Render_Native_Material_Pass_Queue(')
        self.assertLess(queue.index('Group_Projector_Passes(queue)'), queue.index('while (queue.Head != NULL)'))
        flush = re.sub(r'\s+', ' ', function(boundary, 'void DX8MeshRendererClass::Flush('))
        self.assertIn(
            'RenegadeVitaRenderer::Begin_Material_Pass_Queue(*camera); '
            'Render_Native_Material_Pass_Queue(g_rigid_material_passes, *camera); '
            'Render_Native_Material_Pass_Queue(g_skin_material_passes, *camera); '
            'if (visible_decal_meshes != NULL) RenegadeVitaRenderer::End_Material_Pass_Queue(); '
            'Render_Decal_Meshes(); '
            'RenegadeVitaRenderer::Begin_Material_Pass_Queue(*camera); '
            'Render_Native_Material_Pass_Queue(g_delayed_rigid_material_passes, *camera); '
            'RenegadeVitaRenderer::End_Material_Pass_Queue();', flush)
        self.assertEqual(boundary.count('Render_Native_Material_Pass_Queue(g_'), 3)


if __name__ == '__main__':
    unittest.main()
