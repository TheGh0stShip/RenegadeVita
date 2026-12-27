#include "mesh_draw_probe.h"

#include "camera.h"
#include "ccamera.h"
#include "combat.h"
#include "d3d8.h"
#include "dx8wrapper.h"
#include "matpass.h"
#include "mesh.h"
#include "meshmdl.h"
#include "meshgeometry.h"
#include "movephys.h"
#include "physcoltest.h"
#include "phys.h"
#include "pscene.h"
#include "rinfo.h"
#include "staticanimphys.h"
#include "texture.h"
#include "vertmaterial.h"
#include "colmath.h"
#include "ww3d.h"
#include "ww3d_vita_renderer.h"
#include "renegade_vita_options.h"
#include "renegade_vita_shadow_statistics.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

// Projected shadows of a loaded map: who casts one, what receives it, and
// whether the coordinates of the pass put the shadow under its caster. The host
// has no pixels: a rendered silhouette runs up to the GL calls, and the shadows
// of scenery are only counted.

extern bool g_renegade_host_render_targets;

namespace {

struct Passes {
	unsigned passes, triangles, vertices;
	unsigned drawn;        // meshes drawn into a shadow texture
	unsigned draws;        // after joining neighbours that lie in world space
	bool joined;
	bool below;            // a receiving triangle lies under the caster
	float s, t;            // blob coordinates at that point
} seen;
Vector3 caster_at, sun_ray;

// Where the ray from the caster along the sunlight crosses a triangle.
bool Crosses(const Vector3 &a, const Vector3 &b, const Vector3 &c, Vector3 *point)
{
	const Vector3 u = b - a, v = c - a;
	Vector3 p, q;
	Vector3::Cross_Product(sun_ray, v, &p);
	const float determinant = Vector3::Dot_Product(u, p);
	if (WWMath::Fabs(determinant) < 1.0e-6f) return false;
	const Vector3 from = caster_at - a;
	const float x = Vector3::Dot_Product(from, p) / determinant;
	Vector3::Cross_Product(from, u, &q);
	const float y = Vector3::Dot_Product(sun_ray, q) / determinant;
	const float distance = Vector3::Dot_Product(v, q) / determinant;
	if (x < 0.0f || y < 0.0f || x + y > 1.0f || distance < 0.0f || distance > 6.0f) return false;
	*point = caster_at + distance * sun_ray;
	return true;
}

void Observe(const RenegadeVitaRenderer::HostMeshSubmission &submission)
{
	uint32_t width, height;
	if (RenegadeVitaRenderer::Get_Active_Render_Target_Size(&width, &height)) {
		++seen.drawn;
		return;
	}
	if (submission.material_pass == NULL) return;
	++seen.passes;
	const bool world_space = *submission.world_transform == Matrix3D(true);
	seen.draws += !(world_space && seen.joined);
	seen.joined = world_space;
	seen.triangles += submission.face_count;
	std::set<unsigned> used;
	for (int i = 0; i < submission.face_count; ++i) {
		const Vector3i16 &face = submission.triangles[submission.faces != NULL ? submission.faces[i] : i];
		Vector3 corner[3], point;
		for (int k = 0; k < 3; ++k) {
			used.insert(face[k]);
			Matrix3D::Transform_Vector(*submission.world_transform, submission.vertices[face[k]], &corner[k]);
		}
		if (seen.below || !Crosses(corner[0], corner[1], corner[2], &point)) continue;
		VertexMaterialClass *material = submission.material_pass->Peek_Material();
		if (material == NULL || material->Peek_Mapper(0) == NULL) continue;
		material->Peek_Mapper(0)->Apply(0);
		DWORD index = 0U, flags = 0U;
		D3DMATRIX matrix = {};
		if (!RenegadeVita_Get_DX8_Texture_Coordinate_State(0U, &index, &flags, &matrix)) continue;
		Vector3 view;
		submission.render_info->Camera.Transform_To_View_Space(view, point);
		const float s = view.X * matrix.m[0][0] + view.Y * matrix.m[1][0] + view.Z * matrix.m[2][0] + matrix.m[3][0];
		const float t = view.X * matrix.m[0][1] + view.Y * matrix.m[1][1] + view.Z * matrix.m[2][1] + matrix.m[3][1];
		// Several projectors may cross here; the caster's own is centred on it.
		if (s < 0.0f || s > 1.0f || t < 0.0f || t > 1.0f) continue;
		seen.below = true;
		seen.s = s;
		seen.t = t;
	}
	seen.vertices += static_cast<unsigned>(used.size());
}

double Frame(CameraClass &camera, bool observe)
{
	PhysicsSceneClass *scene = PhysicsSceneClass::Get_Instance();
	static int frame = 1 << 21;
	if (observe) {
		seen = Passes();
		RenegadeVitaRenderer::Set_Host_Mesh_Submission_Observer(Observe);
	}
	const auto start = std::chrono::steady_clock::now();
	WW3D::Sync(WW3D::Get_Sync_Time() + 33U);
	scene->Update(0.033f, ++frame);
	scene->Pre_Render_Processing(camera);
	const auto end = std::chrono::steady_clock::now();
	if (WW3D::Begin_Render(true, true, Vector3(0, 0, 0)) == WW3D_ERROR_OK) {
		WW3D::Render(scene, &camera);
		WW3D::End_Render(false);
	}
	RenegadeVitaRenderer::Set_Host_Mesh_Submission_Observer(NULL);
	scene->Post_Render_Processing();
	return std::chrono::duration<double, std::micro>(end - start).count();
}

// Free space under the object: a shadow falls on what is near.
float Clearance(PhysClass *object)
{
	const AABoxClass box = object->Get_Cull_Box();
	CastResultStruct result;
	const LineSegClass ray(box.Center, box.Center - Vector3(0, 0, box.Extent.Z + 100.0f));
	PhysRayCollisionTestClass test(ray, &result, 0, COLLISION_TYPE_PHYSICAL);
	test.CheckDynamicObjs = false;
	PhysicsSceneClass::Get_Instance()->Cast_Ray(test);
	return result.Fraction * (box.Extent.Z + 100.0f) - box.Extent.Z;
}

void Set_Mode(PhysicsSceneClass *scene, int mode)
{
	scene->Set_Shadow_Mode(PhysicsSceneClass::ShadowEnum(mode));
	scene->Enable_Dynamic_Projectors(mode != PhysicsSceneClass::SHADOW_MODE_NONE);
}

// The projectors of scenery as the scene makes them, but without its check of
// the render target: that reads back pixels, and the host has none.
unsigned Make_Scenery_Projectors(PhysicsSceneClass *scene)
{
	Vector3 sun;
	scene->Get_Sun_Light_Vector(&sun);
	const bool before = g_renegade_host_render_targets;
	g_renegade_host_render_targets = true;
	TextureClass *target = DX8Wrapper::Create_Render_Target(256, 256, WW3D_FORMAT_R5G6B5);
	unsigned made = 0U;
	RefPhysListIterator statics = scene->Get_Static_Anim_Object_Iterator();
	for (; target != NULL && !statics.Is_Done(); statics.Next()) {
		StaticAnimPhysClass *object = statics.Peek_Obj()->As_StaticAnimPhysClass();
		StaticAnimPhysDefClass *definition = object != NULL ? object->Get_StaticAnimPhysDef() : NULL;
		if (definition == NULL || !definition->Shadow_Dynamic_Objs()) continue;
		if (!object->Is_Casting_Shadow()) scene->Setup_Static_Directional_Shadow(*object, sun, target);
		++made;
	}
	DX8Wrapper::Set_Render_Target(static_cast<IDirect3DSurface8 *>(NULL));
	REF_PTR_RELEASE(target);
	g_renegade_host_render_targets = before;
	return made;
}

// Everything the projected passes of one frame are drawn from. They multiply, so
// the order among them does not count: each is summed up alone, then added.
struct Digest {
	unsigned passes, moved, skins, triangles;
	unsigned draws; // after joining neighbours, as the console's renderer does
	uint64_t frame, sum;
	const TextureClass *texture;
	unsigned shader;
	bool joined;

	void Next() { frame += sum; sum = 14695981039346656037ULL; }

	void Add(const void *data, size_t size)
	{
		const unsigned char *bytes = static_cast<const unsigned char *>(data);
		for (size_t i = 0; i < size; ++i) sum = (sum ^ bytes[i]) * 1099511628211ULL;
	}
} digest;

// The outlines drawn into shadow textures: how far the picture of an object has
// moved, in texels, since the last outline of the same object.
struct Outlines {
	enum { STEPS = 7 };
	struct Picture { std::vector<const MeshClass *> meshes; std::vector<Vector2> points; };
	std::map<const RenderObjClass *, Picture> last;
	const RenderObjClass *object;
	Picture now;
	bool skin;
	unsigned made, meshes, vertices, triangles, first, steps[2][STEPS]; // vehicles, soldiers
	unsigned draws, moved, apart, base; // as the console's renderer joins the parts: corners it moves, parts left out, parts with their own texture
	unsigned held_vertices, held_corners;

	// What Collect_Outline_Pass asks of a part.
	static bool Joins(const MaterialPassClass *pass, int vertex_count, unsigned corners)
	{
		if (pass == NULL || pass->Peek_Material() == NULL || vertex_count > 1536 || corners > 1536 * 8 ||
			pass->Get_Cull_Volume() != NULL || pass->Peek_Texture(0) != NULL || pass->Peek_Texture(1) != NULL) return false;
		const ShaderClass shader = pass->Peek_Shader();
		VertexMaterialClass &material = *pass->Peek_Material();
		Vector3 light(0.0f, 0.0f, 0.0f);
		material.Get_Diffuse(&light);
		return shader.Get_Texturing() == ShaderClass::TEXTURING_DISABLE &&
			shader.Get_Depth_Compare() == ShaderClass::PASS_ALWAYS && shader.Get_Depth_Mask() == ShaderClass::DEPTH_WRITE_DISABLE &&
			shader.Get_Src_Blend_Func() == ShaderClass::SRCBLEND_ONE && shader.Get_Dst_Blend_Func() == ShaderClass::DSTBLEND_ZERO &&
			shader.Get_Alpha_Test() == ShaderClass::ALPHATEST_DISABLE && material.Get_Lighting() && light.Length2() == 0.0f &&
			material.Get_Diffuse_Color_Source() == VertexMaterialClass::MATERIAL &&
			material.Get_Ambient_Color_Source() == VertexMaterialClass::MATERIAL &&
			material.Get_Emissive_Color_Source() == VertexMaterialClass::MATERIAL;
	}

	static const float *Limits()
	{
		static const float limits[STEPS] = {0.0f, 0.001f, 0.05f, 0.25f, 0.5f, 1.0f, 1.0e30f};
		return limits;
	}

	void Close()
	{
		if (object == NULL) return;
		++made;
		const auto known = last.find(object);
		if (known == last.end() || known->second.meshes != now.meshes || known->second.points.size() != now.points.size()) ++first;
		else {
			float farthest = 0.0f;
			for (size_t i = 0; i < now.points.size(); ++i)
				farthest = std::max(farthest, (now.points[i] - known->second.points[i]).Length());
			int step = 0;
			while (farthest > Limits()[step]) ++step;
			++steps[skin][step];
		}
		last[object] = now;
		now = Picture();
		object = NULL;
		skin = false;
	}

	void Add(const RenegadeVitaRenderer::HostMeshSubmission &submission, unsigned width, unsigned height)
	{
		const RenderObjClass *top = submission.mesh;
		while (top->Get_Container() != NULL) top = top->Get_Container();
		if (top != object) {
			Close();
			held_vertices = held_corners = 0U;
		}
		object = top;
		const unsigned part_vertices = submission.mesh->Peek_Model()->Get_Vertex_Count(), part_corners = submission.face_count * 3U;
		if (submission.material_pass == NULL) {
			++base; // drawn before the passes are collected
		} else if (!Joins(submission.material_pass, part_vertices, part_corners)) {
			++apart;
			held_vertices = held_corners = 0U;
		} else {
			if (held_vertices == 0U || held_vertices + part_vertices > 1536U || held_corners + part_corners > 1536U * 8U) {
				++draws;
				held_vertices = held_corners = 0U;
			}
			held_vertices += part_vertices;
			held_corners += part_corners;
			if (!(*submission.world_transform == Matrix3D(true))) moved += part_vertices;
		}
		now.meshes.push_back(submission.mesh);
		skin |= submission.mesh->Peek_Model()->Get_Flag(MeshGeometryClass::SKIN) != 0;
		const int count = submission.mesh->Peek_Model()->Get_Vertex_Count();
		for (int i = 0; i < count; ++i) {
			Vector3 world, view;
			Matrix3D::Transform_Vector(*submission.world_transform, submission.vertices[i], &world);
			submission.render_info->Camera.Project(view, world);
			now.points.push_back(Vector2(view.X * 0.5f * width, view.Y * 0.5f * height));
		}
		++meshes;
		vertices += count;
		triangles += submission.face_count;
	}

	void Report(unsigned frame)
	{
		Close();
		if (made == 0U) return;
		std::printf("shadow.outlines n=%u made=%u meshes=%u vertices=%u triangles=%u first=%u draws=%u carried=%u apart=%u base=%u", frame, made, meshes, vertices, triangles, first, draws, moved, apart, base);
		for (int kind = 0; kind < 2; ++kind) for (int i = 0; i < STEPS; ++i) std::printf(" %s%d=%u", kind ? "soldier" : "other", i, steps[kind][i]);
		std::printf("\n");
		made = meshes = vertices = triangles = first = draws = moved = apart = base = 0U;
		std::memset(steps, 0, sizeof(steps));
	}
} outlines;

void Add_To_Digest(const RenegadeVitaRenderer::HostMeshSubmission &submission)
{
	MaterialPassClass *pass = submission.material_pass;
	uint32_t width, height;
	if (RenegadeVitaRenderer::Get_Active_Render_Target_Size(&width, &height)) {
		outlines.Add(submission, width, height);
		digest.Next();
		digest.Add(&outlines.now.points.back(), sizeof(Vector2));
		digest.Add(submission.world_transform, sizeof(Matrix3D));
		return;
	}
	if (pass == NULL) return;
	digest.Next();
	++digest.passes;
	const bool joined = *submission.world_transform == Matrix3D(true) &&
		!submission.mesh->Peek_Model()->Get_Flag(MeshGeometryClass::SKIN);
	digest.draws += !(joined && digest.joined && digest.texture == pass->Peek_Texture(0) &&
		digest.shader == pass->Peek_Shader().Get_Bits());
	digest.joined = joined;
	digest.texture = pass->Peek_Texture(0);
	digest.shader = pass->Peek_Shader().Get_Bits();
	digest.moved += !(*submission.world_transform == Matrix3D(true));
	digest.skins += submission.mesh->Peek_Model()->Get_Flag(MeshGeometryClass::SKIN) != 0;
	digest.triangles += submission.face_count;
	digest.Add(submission.mesh->Get_Name(), std::strlen(submission.mesh->Get_Name()));
	digest.Add(submission.world_transform, sizeof(Matrix3D));
	for (int i = 0; i < submission.face_count; ++i) {
		const unsigned face = submission.faces != NULL ? submission.faces[i] : i;
		digest.Add(&face, sizeof(face));
	}
	const unsigned shader = pass->Peek_Shader().Get_Bits();
	digest.Add(&shader, sizeof(shader));
	Vector3 emissive;
	pass->Peek_Material()->Get_Emissive(&emissive);
	digest.Add(&emissive, sizeof(emissive));
	for (int stage = 0; stage < 2; ++stage) {
		TextureClass *texture = pass->Peek_Texture(stage);
		if (texture != NULL) digest.Add(texture->Get_Texture_Name().Peek_Buffer(), texture->Get_Texture_Name().Get_Length());
		TextureMapperClass *mapper = pass->Peek_Material()->Peek_Mapper(stage);
		if (mapper == NULL) continue;
		mapper->Apply(stage);
		DWORD index = 0U, flags = 0U;
		D3DMATRIX matrix = {};
		RenegadeVita_Get_DX8_Texture_Coordinate_State(stage, &index, &flags, &matrix);
		digest.Add(&index, sizeof(index));
		digest.Add(&flags, sizeof(flags));
		// The mapper leaves the columns that are not in use as they were.
		const int columns = std::min<int>(flags & 0xffU, 4);
		for (int row = 0; row < 4; ++row) digest.Add(matrix.m[row], columns * sizeof(float));
	}
}

} // namespace

void Watch_Campaign_Shadows(const char *options, unsigned frame)
{
	int mode = 0, scenery = 0, report = 0;
	if (std::sscanf(options, "%d %d %d", &mode, &scenery, &report) < 2) return;
	PhysicsSceneClass *scene = PhysicsSceneClass::Get_Instance();
	g_renegade_host_render_targets = mode >= PhysicsSceneClass::SHADOW_MODE_BLOBS_PLUS;
	// The game applies its stored options in every frame, so the choice goes in there.
	RenegadeVitaPerformanceDefaults::Performance wanted =
		RenegadeVitaPerformanceDefaults::Effective(RenegadeVitaUserSettings::State().record);
	wanted.shadow_mode = mode;
	wanted.static_projectors = scenery != 0;
	auto &stored = RenegadeVitaUserSettings::State().record.value;
	stored[0] |= RenegadeVitaUserSettings::Performance | RenegadeVitaUserSettings::Shadows;
	stored[9] = wanted.static_budget;
	stored[10] = wanted.dynamic_budget;
	stored[11] = wanted.texture_reduction;
	stored[12] = wanted.surface_effect_mode;
	stored[13] = wanted.shadow_mode;
	stored[14] = wanted.static_projectors;
	RenegadeVitaOptions::Apply_Shadows(*scene);
	if (frame == 0U && scenery != 0) std::printf("shadow.scenery_made=%u\n", Make_Scenery_Projectors(scene));
	if (report == 0) return;
	outlines.Report(frame);
	const RenegadeVitaShadowStatistics &counted = g_renegade_vita_shadow_statistics;
	if (frame != 0U) std::printf("shadow.frame n=%u scenery=%u objects=%u receivers=%u passes=%u moved=%u skins=%u triangles=%u sum=%016llx draws=%u\n",
		frame, counted.scenery, counted.objects, counted.receivers, digest.passes, digest.moved, digest.skins, digest.triangles,
		static_cast<unsigned long long>(digest.frame + digest.sum), digest.draws);
	digest = Digest();
	RenegadeVitaRenderer::Set_Host_Mesh_Submission_Observer(Add_To_Digest);
}

void Report_Campaign_Shadows(const char *map)
{
	PhysicsSceneClass *scene = PhysicsSceneClass::Get_Instance();
	CameraClass &camera = *COMBAT_CAMERA;
	std::printf("shadow.engine map=%s mode=%d static=%d dynamic=%d\n", map, int(scene->Get_Shadow_Mode()),
		int(scene->Are_Static_Projectors_Enabled()), int(scene->Are_Dynamic_Projectors_Enabled()));
	unsigned scenery = 0U;
	std::set<int> kinds;
	RefPhysListIterator statics = scene->Get_Static_Anim_Object_Iterator();
	for (; !statics.Is_Done(); statics.Next()) {
		StaticAnimPhysClass *object = statics.Peek_Obj()->As_StaticAnimPhysClass();
		StaticAnimPhysDefClass *definition = object != NULL ? object->Get_StaticAnimPhysDef() : NULL;
		if (definition == NULL || !definition->Shadow_Dynamic_Objs()) continue;
		++scenery;
		kinds.insert(int(definition->Get_ID()));
	}
	scene->Get_Sun_Light_Vector(&sun_ray);
	std::printf("shadow.scenery map=%s casters=%u kinds=%u sun=%.2f,%.2f,%.2f\n", map, scenery,
		unsigned(kinds.size()), sun_ray.X, sun_ray.Y, sun_ray.Z);
	std::vector<PhysClass *> casters;
	RefPhysListIterator objects = scene->Get_Dynamic_Object_Iterator();
	unsigned shown = 0U, covered = 0U;
	for (; !objects.Is_Done(); objects.Next()) {
		PhysClass *object = objects.Peek_Obj();
		if (object->As_MoveablePhysClass() == NULL || object->Peek_Model() == NULL ||
			object->Peek_Model()->Is_Hidden() || !object->Is_Shadow_Generation_Enabled()) continue;
		object->Add_Ref();
		casters.push_back(object);
	}
	// A caster learns whether it stands in the sun when it is lit for drawing.
	std::vector<PhysClass *> sunny;
	const int old_mode = scene->Get_Shadow_Mode();
	for (PhysClass *object : casters) {
		if (sunny.size() == 24U) break;
		const AABoxClass box = object->Get_Cull_Box();
		Matrix3D view(true);
		view.Look_At(box.Center + Vector3(6, 0, 4), box.Center, 0.0f);
		camera.Set_Transform(view);
		for (int settle = 0; settle < 9; ++settle) Frame(camera, false);
		if (object->Is_In_The_Sun() && object->Peek_Model() != NULL) sunny.push_back(object);
	}
	std::printf("shadow.casters map=%s objects=%u in_sun=%u\n", map, unsigned(casters.size()), unsigned(sunny.size()));
	for (PhysClass *object : sunny) {
		const AABoxClass box = object->Get_Cull_Box();
		const float size = box.Extent.Length();
		Matrix3D view(true);
		view.Look_At(box.Center + Vector3(size + 4.0f, 0.0f, 0.5f * size + 3.0f), box.Center, 0.0f);
		camera.Set_Transform(view);
		for (int mode = 0; mode < 4; ++mode) {
			Set_Mode(scene, mode);
			g_renegade_host_render_targets = mode == PhysicsSceneClass::SHADOW_MODE_HARDWARE;
			for (int settle = 0; settle < 3; ++settle) Frame(camera, false);
			caster_at = object->Get_Cull_Box().Center;
			const unsigned shown_frames = RenegadeVitaRenderer::Get_Statistics().presented_frames;
			Frame(camera, true);
			// Neither this view nor the silhouettes in it reach the display.
			if (RenegadeVitaRenderer::Get_Statistics().presented_frames != shown_frames) std::printf("shadow.frames wrong\n");
			const RenegadeVitaShadowStatistics &counted = g_renegade_vita_shadow_statistics;
			if (mode == PhysicsSceneClass::SHADOW_MODE_BLOBS || (mode == 0 && counted.objects + seen.passes == 0U)) continue;
			std::printf("shadow.caster map=%s model=%s size=%.1f clearance=%.1f sun=%d suppressed=%d mode=%d objects=%u rendered=%u meshes=%u receivers=%u passes=%u draws=%u triangles=%u vertices=%u below=%d at=%.2f,%.2f\n",
				map, object->Peek_Model()->Get_Name(), size, Clearance(object), int(object->Is_In_The_Sun()),
				int(object->Do_Any_Effects_Suppress_Shadows()), mode, counted.objects, counted.rendered, seen.drawn, counted.receivers, seen.passes, seen.draws,
				seen.triangles, seen.vertices, int(seen.below), seen.s, seen.t);
			if (mode == PhysicsSceneClass::SHADOW_MODE_BLOBS_PLUS) {
				shown += seen.passes != 0U;
				covered += seen.below;
			}
		}
	}
	// The same views again, for the time the engine itself takes per mode.
	const struct { int mode; bool scenery; } options[] = { {0, false}, {0, true}, {2, true}, {3, true} };
	std::vector<double> times[4];
	const bool old_scenery = scene->Are_Static_Projectors_Enabled();
	for (unsigned round = 0U; round < 12U && !sunny.empty(); ++round) {
		const AABoxClass box = sunny[round % sunny.size()]->Get_Cull_Box();
		Matrix3D view(true);
		view.Look_At(box.Center + Vector3(12, 0, 6), box.Center, 0.0f);
		camera.Set_Transform(view);
		for (int k = 0; k < 4; ++k) {
			Set_Mode(scene, options[k].mode);
			scene->Enable_Static_Projectors(options[k].scenery);
			for (int settle = 0; settle < 3; ++settle) Frame(camera, false);
			for (int i = 0; i < 10; ++i) times[k].push_back(Frame(camera, false));
		}
	}
	// "3" leaves rendered shadows on, so that the rest of the level and its end
	// run with live shadow textures.
	const bool stay = std::strcmp(std::getenv("A31_HOST_SHADOWS"), "3") == 0;
	Set_Mode(scene, stay ? int(PhysicsSceneClass::SHADOW_MODE_HARDWARE) : old_mode);
	scene->Enable_Static_Projectors(old_scenery);
	g_renegade_host_render_targets = stay;
	for (int k = 0; k < 4 && !times[k].empty(); ++k) {
		std::sort(times[k].begin(), times[k].end());
		std::printf("shadow.time map=%s mode=%d scenery=%d update_and_visibility_us=%.0f\n", map, options[k].mode, int(options[k].scenery),
			times[k][times[k].size() / 2U]);
	}
	for (PhysClass *object : casters) object->Release_Ref();
	std::printf("shadow.summary map=%s shown=%u covered=%u of=%u\n", map, shown, covered,
		unsigned(sunny.size()));
	std::fflush(stdout);
}
