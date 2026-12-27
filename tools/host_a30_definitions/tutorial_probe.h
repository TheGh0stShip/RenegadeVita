// The tutorial's loading screen on the real level: the plan names what exists,
// what its scripts hand out later loads nothing more, and the hidden tour
// changes no object of the game.
#pragma once
#include "vita/a35_tutorial_prewarm_plan.h"
#include "a35_hidden_tour.h"
#include "ccamera.h"
#include "objlibrary.h"
#include "pscene.h"
#include "scripts.h"
#include "weaponbag.h"
#include <cstdint>
#include <set>

struct TutorialProbe {
	unsigned step = 0;
	std::vector<std::string> roots;
	int current = 0;

	static bool Load(const char *name)
	{
		auto *object = WW3DAssetManager::Get_Instance()->Create_Render_Obj(name);
		if (!object) return false;
		object->Release_Ref();
		return true;
	}

	// The same loads as Warm_Tutorial_First_Use_Resources, without its limits.
	static bool Prepare(bool load)
	{
		TutorialPrewarmPlan plan = {};
		Build_Tutorial_Prewarm_Plan(plan);
		unsigned missing = unsigned(plan.unresolved.size()), models = 0, animations = 0, misses = 0;
		for (const char *name : plan.unresolved) printf("a31.tutorial_plan root=%s found=0\n", name);
		for (const auto &entry : plan.sounds) {
			auto *definition = DefinitionMgrClass::Find_Definition(entry.first, false);
			std::string file;
			bool positional = false, there = false;
			if (A35LevelSoundPlan::Resolve(definition, file, positional)) {
				FileClass *wave = _TheFileFactory->Get_File(file.c_str());
				there = wave && wave->Is_Available();
				if (wave) _TheFileFactory->Return_File(wave);
			}
			printf("a31.tutorial_plan sound=%s file=%s found=%d\n",
				definition ? definition->Get_Name() : "?", file.c_str(), int(there));
		}
		if (load) {
			for (const auto &weapon : plan.weapons) if (weapon.first_person &&
				!Prepare_First_Person_Weapon(weapon.definition->FirstPersonModel.Peek_Buffer(), models, animations, misses, Load)) {
				printf("a31.tutorial_plan view=%s found=0\n", weapon.definition->FirstPersonModel.Peek_Buffer());
				++missing;
			}
			for (const auto *names : { &plan.weapon_models, &plan.preset_models }) for (const auto &name : *names)
				if (!Load(name.c_str())) { printf("a31.tutorial_plan model=%s found=0\n", name.c_str()); ++missing; }
			for (int id : plan.explosions) Load_Explosion(DefinitionMgrClass::Find_Definition(id, false), 0);
			unsigned icons = 0;
			icons = For_Each_Hud_Picture([](const char *name) {
				auto *texture = WW3DAssetManager::Get_Instance()->Get_Texture(name, TextureClass::MIP_LEVELS_1);
				texture->Init();
				texture->Release_Ref();
			});
			printf("a31.tutorial_plan icons=%u\n", icons);
		}
		printf("a31.tutorial_plan loaded=%d roots=%u weapons=%zu weapon_models=%zu preset_models=%zu explosions=%zu sounds=%zu view_animations=%u missing=%u\n",
			int(load), plan.roots, plan.weapons.size(), plan.weapon_models.size(), plan.preset_models.size(),
			plan.explosions.size(), plan.sounds.size(), animations, missing);
		return !missing;
	}

	// Every choice of an explosion: its model, as Prepare_Explosion_Choice does.
	static void Load_Explosion(DefinitionClass *definition, unsigned depth)
	{
		if (!definition || depth >= 4U) return;
		if (definition->Get_Class_ID() == CLASSID_TWIDDLERS) {
			auto *choices = static_cast<TwiddlerClass *>(definition);
			for (int i = 0; i < choices->Get_Referenced_Definition_Count(); ++i)
				Load_Explosion(DefinitionMgrClass::Find_Definition(choices->Get_Referenced_Definition_ID(i), false), depth + 1U);
		} else if (definition->Get_Class_ID() == CLASSID_DEF_EXPLOSION) {
			auto *model = DefinitionMgrClass::Find_Definition(static_cast<ExplosionDefinitionClass *>(definition)->PhysDefID, false);
			if (!model || SuperClassID_From_ClassID(model->Get_Class_ID()) != CLASSID_PHYSICS) return;
			StringClass name(true);
			Get_Render_Obj_Name_From_Filename(name, static_cast<PhysDefClass *>(model)->Get_Model_Name().Peek_Buffer());
			if (!name.Is_Empty()) Load(name);
		}
	}

	static uint64_t Digest()
	{
		uint64_t hash = 1469598103934665603ULL;
		const auto add = [&hash](const void *data, size_t size) {
			for (size_t i = 0; i < size; ++i) hash = (hash ^ static_cast<const unsigned char *>(data)[i]) * 1099511628211ULL;
		};
		for (auto *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
			const int id = node->Data()->Get_ID();
			add(&id, sizeof(id));
			auto *object = node->Data()->As_PhysicalGameObj();
			if (!object) continue;
			const Matrix3D &place = object->Get_Transform();
			add(&place, sizeof(place));
			const float health = object->Get_Defense_Object()->Get_Health();
			add(&health, sizeof(health));
		}
		const Matrix3D &view = CombatManager::Get_Camera()->Get_Transform();
		add(&view, sizeof(view));
		return hash;
	}

	static unsigned Textures()
	{
		unsigned ready = 0;
		HashTemplateIterator<StringClass, TextureClass *> it(WW3DAssetManager::Get_Instance()->Texture_Hash());
		for (it.First(); !it.Is_Done(); it.Next()) ready += it.Peek_Value() && it.Peek_Value()->Is_Initialized();
		return ready;
	}

	// Static models on screen since the last call.
	static void Clear_Seen()
	{
		RefPhysListIterator it = CombatManager::Get_Scene()->Get_Static_Object_Iterator();
		for (it.First(); !it.Is_Done(); it.Next()) it.Peek_Obj()->Set_Last_Visible_Frame(~0U);
	}
	static unsigned New_Models(std::set<const void *> &seen)
	{
		const size_t before = seen.size();
		RefPhysListIterator it = CombatManager::Get_Scene()->Get_Static_Object_Iterator();
		for (it.First(); !it.Is_Done(); it.Next())
			if (it.Peek_Obj()->Get_Last_Visible_Frame() != ~0U) seen.insert(it.Peek_Obj());
		return unsigned(seen.size() - before);
	}

	static bool Tour()
	{
		const uint64_t before = Digest();
		std::set<const void *> seen;
		const auto draw = [&seen](const char *name) {
			const unsigned textures = Textures();
			Clear_Seen();
			const A31InteractiveRenderTrace trace = A31_Interactive_Run_Render_Frame(false);
			const unsigned models = New_Models(seen);
			printf("a31.tutorial_tour place=%s meshes=%llu triangles=%llu new_models=%u new_textures=%u\n", name,
				(unsigned long long)trace.mesh_submissions, (unsigned long long)trace.triangle_submissions,
				models, Textures() - textures);
			return trace.post_render_completed;
		};
		bool drawn = draw("before");
		unsigned stops = 0;
		{
			A35HiddenTour tour(*CombatManager::Get_Camera());
			stops = tour.Run(draw);
			drawn = tour.Show_Start(CombatManager::Get_The_Star()->Get_Transform(), draw) && drawn;
		}
		// Leaving early puts the camera back as well.
		{
			A35HiddenTour tour(*CombatManager::Get_Camera());
			tour.Run([](const char *) { return false; });
		}
		const bool unchanged = Digest() == before;
		// What turning around at each place would add.
		if (getenv("A31_HOST_TUTORIAL_TURNS")) {
			CCameraClass &camera = *CombatManager::Get_Camera();
			const Matrix3D home = camera.Get_Transform();
			for (const auto &place : RenegadeVitaTutorialBench::kViewpoints) for (int turn = 1; turn < 4; ++turn) {
				const float x = place.target[0] - place.position[0], y = place.target[1] - place.position[1];
				const float c = turn == 2 ? -1.0f : 0.0f, s = turn == 1 ? 1.0f : turn == 3 ? -1.0f : 0.0f;
				Matrix3D view(1);
				view.Look_At(Vector3(place.position[0], place.position[1], place.position[2]),
					Vector3(place.position[0] + c * x - s * y, place.position[1] + s * x + c * y, place.target[2]), 0.0f);
				camera.Set_Transform(view);
				draw(place.name);
			}
			camera.Set_Transform(home);
		}
		unsigned models = 0;
		RefPhysListIterator it = CombatManager::Get_Scene()->Get_Static_Object_Iterator();
		for (it.First(); !it.Is_Done(); it.Next()) models += it.Peek_Obj()->Peek_Model() != nullptr;
		printf("a31.tutorial_tour stops=%u drawn=%d unchanged=%d seen=%zu of %u static models\n",
			stops, int(drawn), int(unchanged), seen.size(), models);
		return drawn && stops == A35HiddenTour::Stops && unchanged;
	}

	// The first use of everything the scripts bring in, 48 frames each: a
	// power-up is granted, drawn and fired; a soldier or vehicle appears, is
	// seen and is killed.
	unsigned Frames() const { return 60U + 48U * unsigned(sizeof(kTutorialPrewarmPlayerPresets) / sizeof(char *) +
		sizeof(kTutorialPrewarmWorldPresets) / sizeof(char *)) + 60U; }
	void Step(unsigned frame)
	{
		if (frame < 60U) return;
		const unsigned power_ups = sizeof(kTutorialPrewarmPlayerPresets) / sizeof(char *);
		const unsigned presets = power_ups + sizeof(kTutorialPrewarmWorldPresets) / sizeof(char *);
		const unsigned index = (frame - 60U) / 48U, phase = (frame - 60U) % 48U;
		SoldierGameObj *star = CombatManager::Get_The_Star();
		if (!star || index >= presets) return;
		const char *name = index < power_ups ? kTutorialPrewarmPlayerPresets[index] : kTutorialPrewarmWorldPresets[index - power_ups];
		if (phase == 0U) {
			Matrix3D place = star->Get_Transform();
			place.Translate(Vector3(12.0f, 0.0f, 1.0f));
			PhysicalGameObj *object = ObjectLibraryManager::Create_Object(name);
			printf("a31.tutorial_use preset=%s created=%d\n", name, int(object != nullptr));
			current = 0;
			if (!object) return;
			if (PowerUpGameObj *power_up = object->As_PowerUpGameObj()) {
				const int weapon = power_up->Get_Definition().Get_Grant_Weapon_ID();
				power_up->Set_Transform(place);
				power_up->Grant(star);
				if (weapon) star->Get_Weapon_Bag()->Select_Weapon_ID(weapon);
			} else {
				object->Set_Transform(place);
				object->Start_Observers();
				current = object->Get_ID();
			}
		}
		if (index < power_ups) star->Set_Boolean_Control(ControlClass::BOOLEAN_WEAPON_FIRE_PRIMARY, phase >= 30U && phase < 40U);
		if (phase == 30U && current) {
			PhysicalGameObj *object = GameObjManager::Find_PhysicalGameObj(current);
			SmartGameObj *smart = object ? object->As_SmartGameObj() : nullptr;
			if (smart) smart->Apply_Damage_Extended(OffenseObjectClass(50000.0f), 1.0f, Vector3(1.0f, 0.0f, 0.0f));
		}
	}
};
