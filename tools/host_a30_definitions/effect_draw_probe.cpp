#include "mesh_draw_probe.h"

#include "assetmgr.h"
#include "assets.h"
#include "camera.h"
#include "castres.h"
#include "ccamera.h"
#include "combat.h"
#include "combatchunkid.h"
#include "definitionmgr.h"
#include "explosion.h"
#include "ini.h"
#include "lineseg.h"
#include "pathfind.h"
#include "pathfindsector.h"
#include "physcoltest.h"
#include "pscene.h"
#include "staticphys.h"
#include "surfaceeffects.h"
#include "timeddecophys.h"
#include "weaponmanager.h"
#include "wwstring.h"
#include "w3d_file.h"
#include "ww3d.h"
#include "ww3d_vita_renderer.h"
#include "matrix4.h"
#include "mesh.h"
#include "rinfo.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>

namespace {

std::set<std::string> drawn; // what is submitted within reach of the target
Vector3 target;              // in view space
float reach;
bool meshes = true;
unsigned triangles, visible;

void Observe_Indexed(const RenegadeVitaRenderer::IndexedTriangleSubmission &submission)
{
	// DX8Wrapper keeps the transposed matrices.
	const Matrix4 world = reinterpret_cast<const Matrix4 *>(submission.world_transform)->Transpose();
	const Matrix4 view = reinterpret_cast<const Matrix4 *>(submission.view_transform)->Transpose();
	unsigned near = 0;
	bool lit = false;
	for (unsigned i = 0; i < submission.triangle_count * 3U; i += 3U) {
		const unsigned vertex = submission.base_vertex_index +
			submission.index_data[submission.first_index + i];
		const float *p = reinterpret_cast<const float *>(
			submission.vertex_data + vertex * submission.vertex_stride);
		const Vector4 point = view * (world * Vector3(p[0], p[1], p[2]));
		if ((Vector3(point.X, point.Y, point.Z) - target).Length() > reach) continue;
		++near;
		float rgba[4] = {};
		lit = lit || !RenegadeVitaRenderer::Evaluate_Indexed_Primary_Color(submission, vertex, rgba) ||
			rgba[0] + rgba[1] + rgba[2] > 0.01f;
	}
	if (near == 0U) return;
	triangles += near;
	if (lit) visible += near;
	drawn.insert(submission.texture_names[0] != NULL ? submission.texture_names[0] : "(untextured)");
}

void Observe_Mesh(const RenegadeVitaRenderer::HostMeshSubmission &submission)
{
	if (!meshes) return;
	Vector3 center;
	submission.render_info->Camera.Transform_To_View_Space(center,
		submission.mesh->Get_Bounding_Sphere().Center);
	if ((center - target).Length() > reach) return;
	triangles += submission.face_count;
	visible += submission.face_count;
	drawn.insert(std::string("mesh:") + submission.mesh->Get_Name());
}

void Frame(CameraClass &camera, bool observe)
{
	PhysicsSceneClass *scene = PhysicsSceneClass::Get_Instance();
	static int frame = 1 << 20;
	WW3D::Sync(WW3D::Get_Sync_Time() + 33U);
	scene->Update(0.033f, ++frame);
	scene->Pre_Render_Processing(camera);
	if (observe) {
		RenegadeVitaRenderer::Set_Host_Indexed_Submission_Observer(Observe_Indexed);
		RenegadeVitaRenderer::Set_Host_Mesh_Submission_Observer(Observe_Mesh);
	}
	if (WW3D::Begin_Render(true, true, Vector3(0, 0, 0)) == WW3D_ERROR_OK) {
		WW3D::Render(scene, &camera);
		WW3D::End_Render(false);
	}
	RenegadeVitaRenderer::Set_Host_Indexed_Submission_Observer(NULL);
	RenegadeVitaRenderer::Set_Host_Mesh_Submission_Observer(NULL);
	scene->Post_Render_Processing();
}

void Print(const char *kind, const char *name, const std::set<std::string> &before)
{
	std::string list;
	for (const std::string &entry : drawn) {
		if (before.count(entry) == 0U) list += (list.empty() ? "" : "|") + entry;
	}
	std::printf("effect.%s name=%s triangles=%u visible=%u drawn=%s\n", kind, name,
		triangles, visible, list.empty() ? "none" : list.c_str());
}

} // namespace

void Report_Campaign_Effects(const char *map)
{
	PhysicsSceneClass *scene = PhysicsSceneClass::Get_Instance();
	DynamicVectorClass<PathfindSectorClass *> sectors;
	PathfindClass::Get_Instance()->Get_Sector_List(sectors);
	CameraClass &camera = *COMBAT_CAMERA;
	int static_budget, dynamic_budget;
	scene->Get_Polygon_Budgets(&static_budget, &dynamic_budget);
	if (const char *budget = getenv("A31_HOST_EFFECT_BUDGET")) scene->Set_Polygon_Budgets(atoi(budget), atoi(budget));
	std::printf("effect.budget engine=%d,%d\n", static_budget, dynamic_budget);
	// A piece of ground with open air above it.
	Vector3 ground, normal;
	StaticPhysClass *floor = NULL;
	for (int i = 0; i < sectors.Count() && floor == NULL; ++i) {
		const Vector3 center = sectors[i]->Get_Bounding_Box().Center;
		CastResultStruct up, down;
		PhysRayCollisionTestClass sky(LineSegClass(center + Vector3(0, 0, 1),
			center + Vector3(0, 0, 60)), &up, BULLET_COLLISION_GROUP);
		PhysRayCollisionTestClass test(LineSegClass(center + Vector3(0, 0, 4),
			center - Vector3(0, 0, 10)), &down, BULLET_COLLISION_GROUP);
		test.CheckDynamicObjs = false;
		scene->Cast_Ray(sky);
		scene->Cast_Ray(test);
		if (up.Fraction < 1.0f || down.StartBad || down.Fraction >= 1.0f || down.Normal.Z < 0.98f ||
			test.CollidedPhysObj == NULL) continue;
		floor = test.CollidedPhysObj->As_StaticPhysClass();
		ground = center + Vector3(0, 0, 4 - 14.0f * down.Fraction);
		normal = down.Normal;
	}
	if (floor == NULL) {
		std::printf("effect.summary map=%s ground=0\n", map);
		return;
	}
	Matrix3D view(true);
	view.Look_At(ground + Vector3(5, 0, 4), ground, 0.0f);
	camera.Set_Transform(view);
	camera.Transform_To_View_Space(target, ground);
	Matrix3D surface(true);
	surface.Look_At(ground, ground - normal, 0.4f);
	for (int i = 0; i < 30; ++i) Frame(camera, false);
	INIClass *ini = Get_INI("surfaceeffects.ini");
	std::set<std::string> missing;
	for (int type = 0; type < SURFACE_TYPE_MAX; ++type) {
		for (int hitter = 0; hitter < SurfaceEffectsManager::NUM_HITTER_TYPES; ++hitter) {
			StringClass section, entry;
			section.Format("%s_%s", SURFACE_TYPE_STRINGS[type], SurfaceEffectsManager::Hitter_Type_Name(hitter));
			std::string authored;
			for (const char *kind : { "Emitter", "Decal" }) for (int i = 0; ; ++i) {
				StringClass value;
				entry.Format("%s%d", kind, i);
				if (ini != NULL) ini->Get_String(value, section, entry);
				if (value.Is_Empty()) break;
				authored += std::string(authored.empty() ? "" : "|") + value.Peek_Buffer();
				if (*kind != 'E') continue;
				RenderObjClass *made = WW3DAssetManager::Get_Instance()->Create_Render_Obj(value);
				if (made == NULL) missing.insert(value.Peek_Buffer());
				else made->Release_Ref();
			}
			if (authored.empty()) continue;
			reach = 4.0f;
			unsigned idle = 0U, most = 0U, shown = 0U;
			// Growing and randomly chosen emitters get a longer second look.
			for (const int frames : { 8, 30 }) {
				if (most > idle) break;
				triangles = visible = 0U;
				for (int i = 0; i < frames; ++i) Frame(camera, true);
				idle = triangles;
				for (int attempt = 0; attempt < 3; ++attempt) {
					triangles = visible = 0U;
					SurfaceEffectsManager::Apply_Effect(type, hitter, surface, floor, NULL, true);
					for (int i = 0; i < frames; ++i) Frame(camera, true);
					most = std::max(most, triangles);
					shown = std::max(shown, visible);
				}
			}
			std::printf("effect.surface name=%s idle=%u drawn=%u lit=%u authored=%s\n",
				section.Peek_Buffer(), idle, most, shown, authored.c_str());
			// Let short emitters finish, so the next baseline is clean.
			for (int i = 0; i < 12; ++i) Frame(camera, false);
		}
	}
	for (const std::string &name : missing) std::printf("effect.missing emitter=%s\n", name.c_str());
	if (ini != NULL) Release_INI(ini);
	// Explosions go off in open air.
	const Vector3 air = ground + Vector3(0, 0, 40);
	view.Look_At(air + Vector3(12, 0, 3), air, 0.0f);
	camera.Set_Transform(view);
	camera.Transform_To_View_Space(target, air);
	reach = 14.0f;
	for (DefinitionClass *definition = DefinitionMgrClass::Get_First(CLASSID_DEF_EXPLOSION);
		definition != NULL; definition = DefinitionMgrClass::Get_Next(definition, CLASSID_DEF_EXPLOSION)) {
		for (int i = 0; i < 60; ++i) Frame(camera, false);
		drawn.clear();
		Frame(camera, true);
		const std::set<std::string> before = drawn;
		drawn.clear();
		triangles = visible = 0U;
		ExplosionManager::Create_Explosion_At(definition->Get_ID(), air, NULL);
		for (int i = 0; i < 40; ++i) Frame(camera, true);
		Print("explosion", definition->Get_Name(), before);
		if (triangles == 0U) {
			const ExplosionDefinitionClass *silent = static_cast<ExplosionDefinitionClass *>(definition);
			PhysDefClass *phys = static_cast<PhysDefClass *>(DefinitionMgrClass::Find_Definition(silent->PhysDefID));
			// Folders of the definition database have no model of their own.
			if (phys == NULL) continue;
			std::string users;
			for (DefinitionClass *ammo = DefinitionMgrClass::Get_First(CLASSID_DEF_AMMO); ammo != NULL;
				ammo = DefinitionMgrClass::Get_Next(ammo, CLASSID_DEF_AMMO)) {
				if (static_cast<AmmoDefinitionClass *>(ammo)->ExplosionDefID == int(definition->Get_ID()))
					users += std::string(users.empty() ? "" : "|") + ammo->Get_Name();
			}
			std::printf("effect.nothing explosion=%s model=%s seconds=%.2f animated=%d ammo=%s\n", definition->Get_Name(),
				phys->Get_Model_Name().Peek_Buffer(), static_cast<TimedDecorationPhysDefClass *>(phys)->Get_Lifetime(),
				silent->AnimatedExplosion, users.empty() ? "none" : users.c_str());
		}
	}
	// Standing emitters of the map, seen from walkable positions.
	unsigned total = 0U, worst = 0U, views = 0U;
	reach = 1.0e6f;
	for (int i = 0; i < sectors.Count(); i += std::max(1, sectors.Count() / 150)) {
		const AABoxClass &box = sectors[i]->Get_Bounding_Box();
		const Vector3 eye(box.Center.X, box.Center.Y, box.Center.Z - box.Extent.Z + 1.7f);
		const float yaw = fmodf(views * 2.399963f, 2.0f * WWMATH_PI);
		view.Look_At(eye, eye + Vector3(cosf(yaw), sinf(yaw), -0.1f), 0.0f);
		camera.Set_Transform(view);
		for (int settle = 0; settle < 12; ++settle) Frame(camera, false);
		triangles = 0U;
		meshes = false;
		Frame(camera, true);
		meshes = true;
		total += triangles;
		worst = std::max(worst, triangles);
		++views;
	}
	std::printf("effect.scene map=%s views=%u triangles=%u worst=%u\n", map, views, total, worst);
	std::printf("effect.summary map=%s ground=1 position=%.1f,%.1f,%.1f\n", map, ground.X, ground.Y, ground.Z);
	std::fflush(stdout);
}
