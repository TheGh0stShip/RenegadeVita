#include "mesh_draw_probe.h"

#include "assetmgr.h"
#include "camera.h"
#include "combat.h"
#include "d3d8.h"
#include "lightenvironment.h"
#include "mesh.h"
#include "meshmdl.h"
#include "pathfind.h"
#include "pathfindsector.h"
#include "phys.h"
#include "pscene.h"
#include "rinfo.h"
#include "scene.h"
#include "shader.h"
#include "texture.h"
#include "ww3d.h"
#include "ww3d_vita_renderer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

using RenegadeVitaRenderer::HostMeshSubmission;

namespace {

class ProbeMesh : public MeshClass
{
public:
	// A square of half width size, two triangles, facing +X.
	ProbeMesh(const char *name, const Vector3 &position, float size, const ShaderClass &shader)
	{
		Model = NEW_REF(QuadModel, ());
		static_cast<QuadModel *>(Model)->Build(size);
		Model->Set_Name(name);
		Model->Set_Single_Shader(shader);
		// MeshModelClass::read_shader_ids applies this rule while loading.
		Model->Set_Flag(MeshGeometryClass::SORT,
			shader.Get_Dst_Blend_Func() != ShaderClass::DSTBLEND_ZERO &&
			shader.Get_Alpha_Test() == ShaderClass::ALPHATEST_DISABLE);
		Set_Transform(Matrix3D(position));
	}

private:
	class QuadModel : public MeshModelClass
	{
	public:
		void Build(float size)
		{
			Reset(2, 4, 1);
			Vector3 *vertices = Get_Vertex_Array();
			vertices[0].Set(0.0f, -size, -size);
			vertices[1].Set(0.0f, size, -size);
			vertices[2].Set(0.0f, size, size);
			vertices[3].Set(0.0f, -size, size);
			TriIndex *polygons = get_polys();
			polygons[0] = TriIndex(0, 1, 2);
			polygons[1] = TriIndex(0, 2, 3);
			Compute_Bounds(NULL);
		}
	};
};

struct Seen {
	MeshClass *mesh;
	Matrix3D world;
	LightEnvironmentClass *lights;
};
std::vector<Seen> seen;

void Observe(const HostMeshSubmission &submission)
{
	if (submission.material_pass != NULL) return;
	seen.push_back({ submission.mesh, *submission.world_transform,
		submission.render_info->light_environment });
}

bool Near(const Vector3 &a, const Vector3 &b)
{
	return (a - b).Length() < 1.0e-4f;
}

// Looks along +Y with the authored squares turned edge-on.
CameraClass *New_Camera(const Vector3 &position, const Vector3 &target)
{
	CameraClass *camera = NEW_REF(CameraClass, ());
	camera->Set_Clip_Planes(0.5f, 500.0f);
	Matrix3D transform(true);
	transform.Look_At(position, target, 0.0f);
	camera->Set_Transform(transform);
	return camera;
}

bool Draw(SceneClass &scene, CameraClass &camera)
{
	seen.clear();
	RenegadeVitaRenderer::Set_Host_Mesh_Submission_Observer(Observe);
	const bool drawn = WW3D::Begin_Render(true, true, Vector3(0, 0, 0)) == WW3D_ERROR_OK &&
		WW3D::Render(&scene, &camera) == WW3D_ERROR_OK && WW3D::End_Render(false) == WW3D_ERROR_OK;
	RenegadeVitaRenderer::Set_Host_Mesh_Submission_Observer(NULL);
	return drawn;
}

// Two panes were added before the wall that stands behind both of them.
bool Check_Order()
{
	SimpleSceneClass *scene = NEW_REF(SimpleSceneClass, ());
	CameraClass *camera = New_Camera(Vector3(0, 0, 0), Vector3(0, 10, 0));
	MeshClass *near_pane = NEW_REF(ProbeMesh, ("NEAR", Vector3(0, 5, 0), 1, ShaderClass::_PresetAlphaShader));
	MeshClass *far_pane = NEW_REF(ProbeMesh, ("FAR", Vector3(0, 9, 0), 1, ShaderClass::_PresetAdditiveShader));
	MeshClass *wall = NEW_REF(ProbeMesh, ("WALL", Vector3(0, 20, 0), 1, ShaderClass::_PresetOpaqueShader));
	MeshClass *twin = NEW_REF(ProbeMesh, ("TWIN", Vector3(0, 5, 0), 1, ShaderClass::_PresetAlphaShader));
	for (MeshClass *mesh : { near_pane, far_pane, wall, twin }) scene->Add_Render_Object(mesh);
	bool passed = true;
	for (int frame = 0; frame < 2 && passed; ++frame) {
		passed = Draw(*scene, *camera) && seen.size() == 4U;
		// The scene hands objects over in its own order; only equal depths keep it.
		if (passed) passed = seen[0].mesh == wall && seen[1].mesh == far_pane &&
			(seen[2].mesh == near_pane || seen[2].mesh == twin) && seen[2].mesh != seen[3].mesh;
	}
	for (const Seen &entry : seen) std::printf("mesh_draw.order %s\n", entry.mesh->Get_Name());
	scene->Remove_All_Render_Objects();
	for (MeshClass *mesh : { near_pane, far_pane, wall, twin }) {
		passed = passed && mesh->Num_Refs() == 1;
		mesh->Release_Ref();
	}
	camera->Release_Ref();
	scene->Release_Ref();
	return passed;
}

bool Check_Facing()
{
	bool passed = true;
	const Vector3 position(3, 12, 1);
	for (int step = 0; step < 24 && passed; ++step) {
		const float angle = static_cast<float>(step) * WWMATH_PI / 12.0f;
		const Vector3 eye = position + Vector3(9 * cosf(angle), 9 * sinf(angle), step % 5 - 2.0f);
		// Aim beside the mesh so the two modes need different rotations.
		CameraClass *camera = New_Camera(eye, position + Vector3(0, 0, 2));
		SimpleSceneClass *scene = NEW_REF(SimpleSceneClass, ());
		MeshClass *plain = NEW_REF(ProbeMesh, ("PLAIN", position, 1, ShaderClass::_PresetOpaqueShader));
		MeshClass *aligned = NEW_REF(ProbeMesh, ("ALIGNED", position, 1, ShaderClass::_PresetAdditiveShader));
		MeshClass *oriented = NEW_REF(ProbeMesh, ("ORIENTED", position, 1, ShaderClass::_PresetOpaqueShader));
		aligned->Peek_Model()->Set_Flag(MeshGeometryClass::ALIGNED, true);
		oriented->Peek_Model()->Set_Flag(MeshGeometryClass::ORIENTED, true);
		for (MeshClass *mesh : { plain, aligned, oriented }) {
			mesh->Set_Transform(mesh->Get_Transform()); // rebuild the facing bounds
			scene->Add_Render_Object(mesh);
		}
		passed = Draw(*scene, *camera) && seen.size() == 3U;
		Vector3 view, toward = eye - position;
		camera->Get_Transform().Get_Z_Vector(&view);
		toward.Normalize();
		for (const Seen &entry : seen) {
			const Vector3 expected = entry.mesh == plain ? Vector3(1, 0, 0) :
				entry.mesh == aligned ? view : toward;
			passed = passed && Near(entry.world.Get_X_Vector(), expected) &&
				Near(entry.world.Get_Translation(), position);
			if (!passed) std::printf("mesh_draw.facing step=%d %s x=%g,%g,%g expected=%g,%g,%g\n",
				step, entry.mesh->Get_Name(), entry.world.Get_X_Vector().X,
				entry.world.Get_X_Vector().Y, entry.world.Get_X_Vector().Z,
				expected.X, expected.Y, expected.Z);
			if (!passed) break;
		}
		scene->Remove_All_Render_Objects();
		for (MeshClass *mesh : { plain, aligned, oriented }) mesh->Release_Ref();
		scene->Release_Ref();
		camera->Release_Ref();
	}
	return passed;
}

// PhysicsSceneClass clears the context's lights after each object. A mesh that
// waits in a static sort list or for sorting still needs its own.
bool Check_Static_Lights()
{
	CameraClass *camera = New_Camera(Vector3(0, 0, 0), Vector3(0, 10, 0));
	MeshClass *listed = NEW_REF(ProbeMesh, ("LISTED", Vector3(0, 9, 0), 1, ShaderClass::_PresetOpaqueShader));
	MeshClass *sorted = NEW_REF(ProbeMesh, ("SORTED", Vector3(0, 5, 0), 1, ShaderClass::_PresetAlphaShader));
	listed->Set_Sort_Level(3);
	LightEnvironmentClass lights[2];
	for (LightEnvironmentClass &light : lights) light.Reset(Vector3(0, 0, 0), Vector3(1, 0, 0));
	RenderInfoClass info(*camera);
	const bool lists_enabled = WW3D::Are_Static_Sort_Lists_Enabled();
	WW3D::Enable_Static_Sort_Lists(true);
	seen.clear();
	RenegadeVitaRenderer::Set_Host_Mesh_Submission_Observer(Observe);
	bool passed = WW3D::Begin_Render(true, true, Vector3(0, 0, 0)) == WW3D_ERROR_OK;
	info.light_environment = &lights[0];
	listed->Render(info);
	info.light_environment = &lights[1];
	sorted->Render(info);
	info.light_environment = NULL;
	WW3D::Flush(info);
	passed = WW3D::End_Render(false) == WW3D_ERROR_OK && passed;
	WW3D::Enable_Static_Sort_Lists(lists_enabled);
	RenegadeVitaRenderer::Set_Host_Mesh_Submission_Observer(NULL);
	passed = passed && seen.size() == 2U && seen[0].mesh == listed && seen[1].mesh == sorted &&
		seen[0].lights == &lights[0] && seen[1].lights == &lights[1] &&
		info.light_environment == NULL;
	for (const Seen &entry : seen) std::printf("mesh_draw.lights %s kept=%d\n",
		entry.mesh->Get_Name(), entry.lights == &lights[entry.mesh == sorted]);
	listed->Release_Ref();
	sorted->Release_Ref();
	camera->Release_Ref();
	return passed;
}

/* ---- Campaign draw order ------------------------------------------------ */

struct Triangle {
	Vector3 view[3];
	unsigned mesh;   // index into names
	float depth;     // mean view Z, the original sorting key
	bool solid;      // replaces what is behind it
	bool writes;     // depth write
	bool sorted;     // SORT mesh
	int level;       // static sort level, 0 for none
	bool one_sided;
};
std::vector<Triangle> triangles;
std::vector<std::string> names;
std::map<const MeshClass *, unsigned> name_index;

// What the views cost to submit: a run is a stretch of one pass that keeps its
// textures, shader and material, the unit the console draws.
struct Load { unsigned long long meshes, passes, runs, triangles, unseen; } load;
std::set<const MeshModelClass *> blank;

// The lowest and highest alpha in a texture, read from the picture that the
// console's loader would hand to the graphics chip.
struct AlphaRange { int lowest = 255, highest = 255; };
std::map<const TextureClass *, AlphaRange> alpha_ranges;

const AlphaRange &Alpha_Of(TextureClass *texture)
{
	const auto known = alpha_ranges.find(texture);
	if (known != alpha_ranges.end()) return known->second;
	AlphaRange &range = alpha_ranges[texture];
	texture->Init();
	IDirect3DTexture8 *const native = texture->Peek_DX8_Texture();
	IDirect3DSurface8 *surface = NULL;
	if (native == NULL || native->GetSurfaceLevel(0U, &surface) != D3D_OK || surface == NULL) return range;
	D3DSURFACE_DESC description = {};
	D3DLOCKED_RECT locked = {};
	surface->GetDesc(&description);
	// Compressed textures count as opaque: no DXT1 light map has a clear texel.
	const unsigned bytes = description.Format == D3DFMT_A8R8G8B8 ? 4U : description.Format == D3DFMT_A1R5G5B5 ? 2U : 0U;
	if (bytes != 0U && surface->LockRect(&locked, NULL, D3DLOCK_READONLY) == D3D_OK) {
		range = { 255, 0 };
		for (unsigned y = 0U; y < description.Height; ++y) for (unsigned x = 0U; x < description.Width; ++x) {
			const int top = static_cast<const unsigned char *>(locked.pBits)[y * locked.Pitch + (x + 1U) * bytes - 1U];
			const int alpha = bytes == 4U ? top : (top & 0x80) != 0 ? 255 : 0;
			range.lowest = std::min(range.lowest, alpha);
			range.highest = std::max(range.highest, alpha);
		}
		surface->UnlockRect();
	}
	surface->Release();
	return range;
}

// A face that shows only where its alpha is above zero.
bool Needs_Alpha(const ShaderClass &shader)
{
	return shader.Get_Texturing() == ShaderClass::TEXTURING_ENABLE &&
		(shader.Get_Src_Blend_Func() == ShaderClass::SRCBLEND_SRC_ALPHA ||
		shader.Get_Alpha_Test() == ShaderClass::ALPHATEST_ENABLE);
}

// Its textures leave it no alpha anywhere: drawn, but never seen.
bool Never_Seen(MeshModelClass &model, int face, int pass, const ShaderClass &shader)
{
	if (!Needs_Alpha(shader)) return false;
	TextureClass *const first = model.Peek_Texture(face, pass, 0);
	TextureClass *const second = shader.Uses_Post_Detail_Texture() ? model.Peek_Texture(face, pass, 1) : NULL;
	switch (second != NULL ? shader.Get_Post_Detail_Alpha_Func() : ShaderClass::DETAILALPHA_DISABLE) {
	case ShaderClass::DETAILALPHA_DETAIL: return Alpha_Of(second).highest == 0;
	case ShaderClass::DETAILALPHA_INVSCALE: return false;
	case ShaderClass::DETAILALPHA_SCALE: if (Alpha_Of(second).highest == 0) return true; // fall through
	default: return first != NULL && Alpha_Of(first).highest == 0;
	}
}

void Count_Load(MeshModelClass &model)
{
	const TriIndex *polygons = model.Get_Polygon_Array();
	++load.meshes;
	for (int pass = 0; pass < model.Get_Pass_Count(); ++pass) {
		++load.passes;
		load.triangles += model.Get_Polygon_Count();
		const void *last[3] = {};
		unsigned bits = 0U;
		for (int face = 0; face < model.Get_Polygon_Count(); ++face) {
			const ShaderClass shader = model.Get_Shader(face, pass);
			if (Never_Seen(model, face, pass, shader)) ++load.unseen;
			const void *const state[3] = { model.Peek_Texture(face, pass, 0),
				shader.Uses_Post_Detail_Texture() ? model.Peek_Texture(face, pass, 1) : NULL,
				model.Peek_Material(polygons[face][0], pass) };
			if (face != 0 && bits == shader.Get_Bits() && std::equal(state, state + 3, last)) continue;
			++load.runs;
			// No model of the game has a shader that never draws.
			if (shader.Get_Depth_Compare() == ShaderClass::PASS_NEVER && blank.insert(&model).second)
				std::printf("draw_order.blank mesh=%s pass=%d of %d face=%d bits=%08X prelit=%X\n", model.Get_Name(),
					pass, model.Get_Pass_Count(), face, shader.Get_Bits(), model.Get_Flag(MeshGeometryClass::PRELIT_MASK));
			bits = shader.Get_Bits();
			std::copy(state, state + 3, last);
		}
	}
}

void Capture(const HostMeshSubmission &submission)
{
	if (submission.material_pass != NULL) return;
	MeshModelClass *model = submission.mesh->Peek_Model();
	Count_Load(*model);
	const auto found = name_index.find(submission.mesh);
	const unsigned mesh = found != name_index.end() ? found->second : names.size();
	if (found == name_index.end()) {
		name_index[submission.mesh] = mesh;
		names.push_back(submission.mesh->Get_Name());
	}
	CameraClass &camera = submission.render_info->Camera;
	for (int i = 0; i < submission.face_count; ++i) {
		const int face = submission.faces != NULL ? static_cast<int>(submission.faces[i]) : i;
		const ShaderClass shader = model->Get_Shader(face, 0);
		if (shader.Get_Color_Mask() == ShaderClass::COLOR_WRITE_DISABLE) continue;
		Triangle triangle;
		for (int corner = 0; corner < 3; ++corner) {
			Vector3 world;
			Matrix3D::Transform_Vector(*submission.world_transform,
				submission.vertices[submission.triangles[face][corner]], &world);
			camera.Transform_To_View_Space(triangle.view[corner], world);
		}
		triangle.mesh = mesh;
		triangle.depth = (triangle.view[0].Z + triangle.view[1].Z + triangle.view[2].Z) / 3.0f;
		// Alpha-tested faces count as solid: coverage only, no texture is read.
		triangle.solid = shader.Get_Dst_Blend_Func() == ShaderClass::DSTBLEND_ZERO;
		triangle.writes = shader.Get_Depth_Mask() == ShaderClass::DEPTH_WRITE_ENABLE;
		triangle.sorted = model->Get_Flag(MeshGeometryClass::SORT) && model->Get_Sort_Level() == SORT_LEVEL_NONE;
		triangle.level = model->Get_Sort_Level();
		triangle.one_sided = shader.Get_Cull_Mode() == ShaderClass::CULL_MODE_ENABLE;
		triangles.push_back(triangle);
	}
}

const int WIDTH = 160, HEIGHT = 90;
struct Pixel {
	float depth;
	std::vector<unsigned> layers; // triangles whose colour is still present
};

void Rasterize(const std::vector<unsigned> &order, float tan_x, float tan_y, std::vector<Pixel> &image)
{
	image.assign(WIDTH * HEIGHT, Pixel{ 1.0e9f, {} });
	for (const unsigned index : order) {
		const Triangle &t = triangles[index];
		const Vector3 normal = Vector3::Cross_Product(t.view[1] - t.view[0], t.view[2] - t.view[0]);
		const float plane = Vector3::Dot_Product(normal, t.view[0]);
		if (plane == 0.0f || (t.one_sided && plane > 0.0f)) continue;
		// Conservative screen bounds; anything crossing the near plane covers all.
		float x0 = -1, x1 = 1, y0 = -1, y1 = 1;
		if (t.view[0].Z < -0.1f && t.view[1].Z < -0.1f && t.view[2].Z < -0.1f) {
			x0 = y0 = 1.0e9f; x1 = y1 = -1.0e9f;
			for (const Vector3 &v : t.view) {
				const float x = v.X / (-v.Z * tan_x), y = v.Y / (-v.Z * tan_y);
				x0 = std::min(x0, x); x1 = std::max(x1, x);
				y0 = std::min(y0, y); y1 = std::max(y1, y);
			}
		}
		const int px0 = std::max(0, static_cast<int>((std::max(x0, -1.0f) + 1) * WIDTH / 2) - 1);
		const int px1 = std::min(WIDTH - 1, static_cast<int>((std::min(x1, 1.0f) + 1) * WIDTH / 2) + 1);
		const int py0 = std::max(0, static_cast<int>((std::max(y0, -1.0f) + 1) * HEIGHT / 2) - 1);
		const int py1 = std::min(HEIGHT - 1, static_cast<int>((std::min(y1, 1.0f) + 1) * HEIGHT / 2) + 1);
		for (int py = py0; py <= py1; ++py) for (int px = px0; px <= px1; ++px) {
			const Vector3 ray(((px + 0.5f) * 2 / WIDTH - 1) * tan_x, ((py + 0.5f) * 2 / HEIGHT - 1) * tan_y, -1.0f);
			const float facing = Vector3::Dot_Product(normal, ray);
			if (facing == 0.0f) continue;
			const float distance = plane / facing;
			if (distance < 0.1f) continue;
			const Vector3 hit = ray * distance;
			bool inside = true;
			for (int edge = 0; edge < 3 && inside; ++edge) {
				const Vector3 &a = t.view[edge], &b = t.view[(edge + 1) % 3];
				inside = Vector3::Dot_Product(Vector3::Cross_Product(b - a, hit - a), normal) >= 0.0f;
			}
			Pixel &pixel = image[py * WIDTH + px];
			// Allow for coplanar panels computed from different triangles.
			if (!inside || distance > pixel.depth * 1.0001f) continue;
			if (t.writes) pixel.depth = distance;
			if (t.solid) pixel.layers.clear();
			pixel.layers.push_back(index);
		}
	}
}

} // namespace

bool Check_Mesh_Draw_Contract(const char *name)
{
	const bool passed = !strcmp(name, "order") ? Check_Order() :
		!strcmp(name, "facing") ? Check_Facing() :
		!strcmp(name, "static-lights") && Check_Static_Lights();
	std::printf("mesh_draw.%s passed=%d\n", name, passed ? 1 : 0);
	return passed;
}

namespace {

struct View { Vector3 eye, look; };

void Find_Meshes(RenderObjClass *object, const char *name, std::vector<Vector3> &centers)
{
	if (object == NULL) return;
	if (object->Class_ID() == RenderObjClass::CLASSID_MESH && strstr(object->Get_Name(), name) != NULL)
		centers.push_back(object->Get_Bounding_Sphere().Center);
	for (int i = 0; i < object->Get_Num_Sub_Objects(); ++i) {
		RenderObjClass *child = object->Get_Sub_Object(i);
		Find_Meshes(child, name, centers);
		if (child != NULL) child->Release_Ref();
	}
}

void Find_Meshes(RefPhysListIterator it, const char *name, std::vector<Vector3> &centers)
{
	for (it.First(); !it.Is_Done(); it.Next()) Find_Meshes(it.Peek_Obj()->Peek_Model(), name, centers);
}

// Looks at each placed mesh of that name from the closest path sectors.
std::vector<View> Views_Of(const char *name, DynamicVectorClass<PathfindSectorClass *> &sectors, unsigned count)
{
	PhysicsSceneClass *scene = PhysicsSceneClass::Get_Instance();
	std::vector<Vector3> centers;
	Find_Meshes(scene->Get_Static_Object_Iterator(), name, centers);
	Find_Meshes(scene->Get_Static_Anim_Object_Iterator(), name, centers);
	Find_Meshes(scene->Get_Dynamic_Object_Iterator(), name, centers);
	std::vector<View> result;
	for (const Vector3 &center : centers) {
		std::vector<std::pair<float, View>> near;
		for (int i = 0; i < sectors.Count(); ++i) {
			const AABoxClass &box = sectors[i]->Get_Bounding_Box();
			const Vector3 eye(box.Center.X, box.Center.Y, box.Center.Z - box.Extent.Z + 1.7f);
			near.push_back({ (eye - center).Length(), { eye, center } });
		}
		std::stable_sort(near.begin(), near.end(), [](const std::pair<float, View> &a,
			const std::pair<float, View> &b) { return a.first < b.first; });
		// Skip the ones the mesh would surround.
		size_t first = 0;
		while (first < near.size() && near[first].first < 2.0f) ++first;
		for (size_t i = first; i < near.size() && i < first + count; ++i) result.push_back(near[i].second);
	}
	return result;
}

} // namespace

void Report_Campaign_Draw_Order(const char *map, unsigned views, const char *target)
{
	if (const char *comma = target != NULL ? strchr(target, ',') : NULL) {
		Report_Campaign_Draw_Order(map, views, std::string(target, comma - target).c_str());
		return Report_Campaign_Draw_Order(map, views, comma + 1);
	}
	DynamicVectorClass<PathfindSectorClass *> sectors;
	PathfindClass::Get_Instance()->Get_Sector_List(sectors);
	PhysicsSceneClass *scene = PhysicsSceneClass::Get_Instance();
	if (sectors.Count() == 0 || views == 0U || scene == NULL) return;
	struct Loss { unsigned pixels, views, worst; Vector3 position; float yaw; };
	std::map<std::string, Loss> losses;
	unsigned long long total = 0, lost = 0;
	unsigned rendered = 0, affected = 0;
	std::vector<View> list;
	if (target != NULL) list = Views_Of(target, sectors, views);
	alpha_ranges.clear();
	unsigned long long target_expected = 0, target_drawn = 0;
	unsigned target_visible = 0, target_cut = 0;
	load = Load();
	const unsigned count = target != NULL ? list.size() : std::min<unsigned>(views, sectors.Count());
	for (unsigned sample = 0; sample < count; ++sample) {
		const AABoxClass &box = sectors[static_cast<int>(
			static_cast<unsigned long long>(sample) * sectors.Count() / count)]->Get_Bounding_Box();
		// Eye height above the sector floor, turning by an irrational step.
		const Vector3 eye = target != NULL ? list[sample].eye :
			Vector3(box.Center.X, box.Center.Y, box.Center.Z - box.Extent.Z + 1.7f);
		const float yaw = target != NULL ?
			atan2f(list[sample].look.Y - eye.Y, list[sample].look.X - eye.X) :
			fmodf(sample * 2.399963f, 2.0f * WWMATH_PI);
		CameraClass *camera = New_Camera(eye, target != NULL ? list[sample].look :
			eye + Vector3(cosf(yaw), sinf(yaw), -0.1f));
		camera->Set_Clip_Planes(0.2f, 300.0f);
		camera->Set_View_Plane(DEG_TO_RADF(70.0f), DEG_TO_RADF(43.0f));
		triangles.clear(); names.clear(); name_index.clear();
		scene->Pre_Render_Processing(*camera);
		RenegadeVitaRenderer::Set_Host_Mesh_Submission_Observer(Capture);
		if (WW3D::Begin_Render(true, true, Vector3(0, 0, 0)) == WW3D_ERROR_OK) {
			WW3D::Render(scene, camera);
			WW3D::End_Render(false);
		}
		RenegadeVitaRenderer::Set_Host_Mesh_Submission_Observer(NULL);
		scene->Post_Render_Processing();
		camera->Release_Ref();
		std::vector<unsigned> submitted(triangles.size());
		for (unsigned i = 0; i < submitted.size(); ++i) submitted[i] = i;
		std::vector<unsigned> original = submitted;
		std::stable_sort(original.begin(), original.end(), [](unsigned a, unsigned b) {
			const Triangle &x = triangles[a], &y = triangles[b];
			// Everything else, the sort lists from the highest level down,
			// then the sorted triangles from far to near.
			const int rank_x = x.sorted ? 1000 : x.level ? 100 - x.level : 0;
			const int rank_y = y.sorted ? 1000 : y.level ? 100 - y.level : 0;
			if (rank_x != rank_y) return rank_x < rank_y;
			return x.sorted && x.depth < y.depth;
		});
		const float tan_x = tanf(DEG_TO_RADF(35.0f)), tan_y = tanf(DEG_TO_RADF(21.5f));
		static std::vector<Pixel> actual, expected;
		Rasterize(submitted, tan_x, tan_y, actual);
		Rasterize(original, tan_x, tan_y, expected);
		std::map<unsigned, unsigned> view_loss;
		unsigned view_expected = 0, view_drawn = 0;
		for (unsigned p = 0; p < actual.size(); ++p) for (const unsigned layer : expected[p].layers) {
			if (!triangles[layer].sorted && triangles[layer].level == 0) continue;
			++total;
			const std::vector<unsigned> &kept = actual[p].layers;
			const bool drawn = std::find(kept.begin(), kept.end(), layer) != kept.end();
			if (target != NULL && names[triangles[layer].mesh].find(target) != std::string::npos) {
				++view_expected;
				if (drawn) ++view_drawn;
			}
			if (drawn) continue;
			++lost;
			++view_loss[triangles[layer].mesh];
		}
		++rendered;
		target_expected += view_expected;
		target_drawn += view_drawn;
		if (view_expected != 0U) ++target_visible;
		if (view_drawn < view_expected) ++target_cut;
		if (!view_loss.empty()) ++affected;
		for (const auto &entry : view_loss) {
			Loss &loss = losses[names[entry.first]];
			loss.pixels += entry.second;
			++loss.views;
			if (entry.second > loss.worst) {
				loss.worst = entry.second;
				loss.position = eye;
				loss.yaw = yaw;
			}
		}
	}
	for (const auto &entry : losses) std::printf(
		"draw_order.lost map=%s mesh=%s views=%u pixels=%u worst=%u of %d eye=%.1f,%.1f,%.1f yaw=%.2f\n",
		map, entry.first.c_str(), entry.second.views, entry.second.pixels, entry.second.worst,
		WIDTH * HEIGHT, entry.second.position.X, entry.second.position.Y,
		entry.second.position.Z, entry.second.yaw);
	if (target != NULL) std::printf(
		"draw_order.target map=%s mesh=%s views=%u visible=%u incomplete=%u expected=%llu drawn=%llu\n",
		map, target, rendered, target_visible, target_cut, target_expected, target_drawn);
	if (rendered != 0U) std::printf(
		"draw_order.load map=%s light_maps=%d views=%u meshes=%.1f passes=%.1f runs=%.1f triangles=%.0f unseen=%.1f (means per view)\n",
		map, static_cast<int>(WW3D::Get_Prelit_Mode()), rendered, 1.0 * load.meshes / rendered,
		1.0 * load.passes / rendered, 1.0 * load.runs / rendered, 1.0 * load.triangles / rendered,
		1.0 * load.unseen / rendered);
	std::printf("draw_order.summary map=%s sectors=%d views=%u lists=%d affected=%u sorted_pixels=%llu lost=%llu\n",
		map, sectors.Count(), rendered,
		WW3D::Are_Static_Sort_Lists_Enabled() ? 1 : 0, affected, total, lost);
	std::fflush(stdout);
}

void Report_Light_Map_Alpha(const char *map)
{
	struct Seen { unsigned faces = 0U, unseen = 0U, thinned = 0U; bool whole = true; };
	std::map<std::string, Seen> models;
	std::vector<std::string> names;
	RenderObjIterator *item = WW3DAssetManager::Get_Instance()->Create_Render_Obj_Iterator();
	for (item->First(); !item->Is_Done(); item->Next())
		if (item->Current_Item_Class_ID() == RenderObjClass::CLASSID_MESH) names.push_back(item->Current_Item_Name());
	WW3DAssetManager::Get_Instance()->Release_Render_Obj_Iterator(item);
	alpha_ranges.clear();
	unsigned light_mapped = 0U;
	for (const std::string &name : names) {
		RenderObjClass *object = WW3DAssetManager::Get_Instance()->Create_Render_Obj(name.c_str());
		if (object == NULL) continue;
		MeshModelClass *model = object->Class_ID() == RenderObjClass::CLASSID_MESH ?
			static_cast<MeshClass *>(object)->Peek_Model() : NULL;
		if (model != NULL && model->Get_Flag(MeshGeometryClass::PRELIT_MASK) == MeshGeometryClass::PRELIT_LIGHTMAP_MULTI_TEXTURE) {
			++light_mapped;
			Seen seen;
			for (int pass = 0; pass < model->Get_Pass_Count(); ++pass) for (int face = 0; face < model->Get_Polygon_Count(); ++face) {
				const ShaderClass shader = model->Get_Shader(face, pass);
				const bool unseen = Never_Seen(*model, face, pass, shader);
				if (!unseen) seen.whole = false;
				if (!Needs_Alpha(shader)) continue;
				++seen.faces;
				if (unseen) ++seen.unseen;
				// A light map holds light: it must leave the surface's alpha as it is.
				TextureClass *const light = model->Peek_Texture(face, pass, 0);
				if (light != NULL && shader.Uses_Post_Detail_Texture() && Alpha_Of(light).lowest < 255) ++seen.thinned;
			}
			if (seen.faces != 0U) models[name] = seen;
		}
		object->Release_Ref();
	}
	unsigned faces = 0U, unseen = 0U, thinned = 0U, gone = 0U, cut = 0U;
	for (const auto &entry : models) {
		const Seen &seen = entry.second;
		faces += seen.faces; unseen += seen.unseen; thinned += seen.thinned;
		if (seen.unseen == 0U) continue;
		++(seen.whole ? gone : cut);
		std::printf("light_map_alpha.unseen map=%s mesh=%s faces=%u of %u whole=%d\n", map, entry.first.c_str(),
			seen.unseen, seen.faces, seen.whole ? 1 : 0);
	}
	std::printf("light_map_alpha.summary map=%s light_maps=%d models=%u with_alpha=%u faces=%u unseen=%u thinned=%u models_gone=%u models_without_a_layer=%u\n",
		map, static_cast<int>(WW3D::Get_Prelit_Mode()), light_mapped, static_cast<unsigned>(models.size()),
		faces, unseen, thinned, gone, cut);
	std::fflush(stdout);
}
