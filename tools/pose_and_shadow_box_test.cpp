// Runs the staged pose, bounding box and shadow code over a random sequence and
// prints everything a player could notice. The Python side builds it with and
// without the shortcuts and compares the output.
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <random>
#include <vector>
#include "always.h"
#include "matrix3d.h"
#include "aabox.h"
#include "vector3.h"

#undef WWASSERT
#define WWASSERT(condition)
#undef WWMEMLOG
#define WWMEMLOG(category)

unsigned poses = 0;

struct HAnimClass {
	int id; bool sounds;
	bool Has_Embedded_Sounds() const { return sounds; }
	void Add_Ref() {} void Release_Ref() {}
};

struct HAnimComboClass {
	struct Entry { HAnimClass *motion; float frame, prev; };
	std::vector<Entry> list;
	int Get_Num_Anims() { return (int)list.size(); }
	HAnimClass *Peek_Motion(int i) { return list[i].motion; }
	float Get_Frame(int i) { return list[i].frame; }
	float Get_Prev_Frame(int i) { return list[i].prev; }
	void Set_Prev_Frame(int i, float f) { list[i].prev = f; }
};

// The original rule: a sound plays when the animation passes its frame.
struct AnimatedSoundMgrClass {
	static float Trigger_Sound(HAnimClass *anim, float old_frame, float new_frame, const Matrix3D &tm) {
		float result = old_frame;
		for (int frame = 2; frame < 60; frame += 5) {
			if (old_frame < frame && new_frame >= frame && new_frame - old_frame < 3.0f) {
				printf("sound %d %d at %a %a %a\n", anim->id, frame, tm[0][3], tm[1][3], tm[2][3]);
				result = frame;
			}
		}
		return result;
	}
};

struct HTreeClass {
	enum { COUNT = 4 };
	Matrix3D pivot[COUNT], control[COUNT];
	bool captured[COUNT];
	float height;
	HTreeClass() : height(1.0f) { for (int i = 0; i < COUNT; ++i) { pivot[i].Make_Identity(); control[i].Make_Identity(); captured[i] = false; } }
	int Num_Pivots() const { return COUNT; }
	const Matrix3D &Get_Transform(int i) const { return pivot[i]; }
	void Capture_Bone(int i) { captured[i] = true; }
	void Release_Bone(int i) { captured[i] = false; }
	void Control_Bone(int i, const Matrix3D &tm, bool) { control[i] = tm; }
	void Set(int i, const Matrix3D &root, float value, Matrix3D *out) const {
		Matrix3D local(1);
		local.Rotate_Z(value * 0.05f + i);
		local.Set_Translation(Vector3(value * 0.01f, 0.2f * i, height * i));
		if (captured[i]) { Matrix3D sum; Matrix3D::Multiply(local, control[i], &sum); local = sum; }
		Matrix3D::Multiply(root, local, out);
	}
	void Pose(const Matrix3D &root, float value) { ++poses; for (int i = 0; i < COUNT; ++i) Set(i, root, value, &pivot[i]); }
	void Base_Update(const Matrix3D &root) { Pose(root, 0.0f); }
	void Anim_Update(const Matrix3D &root, HAnimClass *m, float f) { Pose(root, m->id * 7 + f); }
	void Blend_Update(const Matrix3D &root, HAnimClass *a, float f, HAnimClass *b, float g, float p) {
		Pose(root, (a->id * 7 + f) * (1.0f - p) + (b->id * 7 + g) * p);
	}
	void Combo_Update(const Matrix3D &root, HAnimComboClass *c) {
		float sum = 0.0f;
		for (auto &e : c->list) sum += e.motion->id * 7 + e.frame;
		Pose(root, sum / c->list.size());
	}
};

struct RenderObjClass {
	enum { CLASSID_OBBOX = 1, CLASSID_HLOD = 2 };
	RenderObjClass *container = nullptr;
	Matrix3D Transform = Matrix3D(1);
	bool dirty = false;
	mutable bool hidden = false;
	virtual ~RenderObjClass() {}
	virtual int Class_ID() const { return CLASSID_OBBOX; }
	virtual void Update_Sub_Object_Transforms() {}
	virtual void Set_Transform(const Matrix3D &m) { Transform = m; }
	virtual void Set_Position(const Vector3 &v) { Transform.Set_Translation(v); }
	virtual void Get_Obj_Space_Bounding_Box(AABoxClass &box) const { box.Center.Set(0,0,0); box.Extent.Set(1,1,1); }
	bool Are_Sub_Object_Transforms_Dirty() { return dirty; }
	void Set_Sub_Object_Transforms_Dirty(bool on) { dirty = on; }
	void Validate_Transform() const { if (container && container->dirty) container->Update_Sub_Object_Transforms(); }
	const Matrix3D &Get_Transform() const { Validate_Transform(); return Transform; }
	RenderObjClass *Get_Container() const { return container; }
	bool Is_Hidden() const { return hidden; }
	// The legacy shadow comparison runs with no team-specific visibility override.
	bool Is_Team_Hidden() const { return false; }
};
typedef RenderObjClass CompositeRenderObjClass;

struct OBBoxRenderObjClass : RenderObjClass {
	const Vector3 center = Vector3(0.0f, 0.0f, 0.9f), extent = Vector3(0.4f, 0.4f, 0.9f);
	const Vector3 &Get_Local_Center() const { return center; }
	const Vector3 &Get_Local_Extent() const { return extent; }
};

struct Animatable3DObjClass : CompositeRenderObjClass {
	enum { NONE = 0, BASE_POSE, SINGLE_ANIM, DOUBLE_ANIM, MULTIPLE_ANIM, ANIM_MODE_MANUAL = 0 };
	mutable bool IsTreeValid = false;
	bool PoseOutdated = false;
	HTreeClass *HTree = new HTreeClass;
	int CurMotionMode = BASE_POSE;
	struct { HAnimClass *Motion; float Frame, PrevFrame; int AnimMode, LastSyncTime; } ModeAnim = {};
	struct { HAnimClass *Motion0, *Motion1; float Frame0, Frame1, PrevFrame0, PrevFrame1, Percentage; } ModeInterp = {};
	struct { HAnimComboClass *AnimCombo; } ModeCombo = {};
	bool Is_Hierarchy_Valid() const { return IsTreeValid; }
	void Set_Hierarchy_Valid(bool on) const { IsTreeValid = on; }
	void Single_Anim_Progress() {}
	void Release() {}
	void Base_Update(const Matrix3D &r) { HTree->Base_Update(r); Set_Hierarchy_Valid(true); }
	void Anim_Update(const Matrix3D &r, HAnimClass *m, float f) { HTree->Anim_Update(r, m, f); Set_Hierarchy_Valid(true); }
	void Blend_Update(const Matrix3D &r, HAnimClass *a, float f, HAnimClass *b, float g, float p) { HTree->Blend_Update(r, a, f, b, g, p); Set_Hierarchy_Valid(true); }
	void Combo_Update(const Matrix3D &r, HAnimComboClass *c) { HTree->Combo_Update(r, c); Set_Hierarchy_Valid(true); }
	float Compute_Current_Frame() const { return ModeAnim.Frame; }
	bool Simple_Evaluate_Bone(int bone, float frame, Matrix3D *tm) const {
		HTree->Set(bone, Get_Transform(), CurMotionMode == SINGLE_ANIM ? ModeAnim.Motion->id * 7 + frame : 0.0f, tm);
		return true;
	}
	void Set_Animation() { CurMotionMode = BASE_POSE; Set_Hierarchy_Valid(false); }
	void Set_Animation(HAnimClass *m, float f) {
		CurMotionMode = SINGLE_ANIM; ModeAnim.Motion = m; ModeAnim.PrevFrame = ModeAnim.Frame; ModeAnim.Frame = f; Set_Hierarchy_Valid(false);
	}
	void Set_Animation(HAnimClass *motion0, float frame0, HAnimClass *motion1, float frame1, float percentage);
	void Set_Animation(HAnimComboClass *anim_combo);
	void Set_Transform(const Matrix3D &m) override;
	void Set_Position(const Vector3 &v) override;
	const Matrix3D &Get_Bone_Transform(int boneindex);
	void Capture_Bone(int boneindex);
	void Release_Bone(int boneindex);
	void Control_Bone(int bindex, const Matrix3D &objtm, bool world_space_translation = false);
	void Set_HTree(HTreeClass *new_htree);
	bool Simple_Evaluate_Bone(int boneindex, Matrix3D *tm) const;
	void Update_Sub_Object_Transforms() override;
	void Validate_Pose();
	bool Has_Blended_Animation_Sounds() const;
};

struct HLodClass : Animatable3DObjClass {
	struct ModelNodeClass { RenderObjClass *Model; int BoneIndex; };
	struct ModelArrayClass { ModelNodeClass node[1]; int Count() const { return 1; } ModelNodeClass &operator[](int i) { return node[i]; } };
	mutable ModelArrayClass Lod[1];
	int LodCount = 1, BoundingBoxIndex = 0;
	HLodClass() { Lod[0].node[0] = {new OBBoxRenderObjClass, 2}; }
	int Class_ID() const override { return CLASSID_HLOD; }
	void Get_Obj_Space_Bounding_Box(AABoxClass &box) const override;
	void Play_Bounding_Box_Sounds();
	void Update_Sub_Object_Transforms() override {
		Animatable3DObjClass::Update_Sub_Object_Transforms();
		Lod[0].node[0].Model->Transform = HTree->Get_Transform(2);
		Set_Sub_Object_Transforms_Dirty(false);
	}
	void Set_Transform(const Matrix3D &m) override { Animatable3DObjClass::Set_Transform(m); Set_Sub_Object_Transforms_Dirty(true); }
	void Set_Position(const Vector3 &v) override { Animatable3DObjClass::Set_Position(v); Set_Sub_Object_Transforms_Dirty(true); }
	template<class... T> void Animate(T... v) { Set_Animation(v...); Set_Sub_Object_Transforms_Dirty(true); }
	void Render() { if (!Is_Hierarchy_Valid() || Are_Sub_Object_Transforms_Dirty()) Update_Sub_Object_Transforms(); }
};

struct ProjectorClass { void Release_Ref() {} } projector;

struct PhysicsSceneClass {
	enum ShadowEnum { SHADOW_MODE_NONE, SHADOW_MODE_BLOBS, SHADOW_MODE_BLOBS_PLUS, SHADOW_MODE_HARDWARE };
	ShadowEnum mode = SHADOW_MODE_NONE;
	Vector3 camera = Vector3(0, 0, 0);
	static PhysicsSceneClass *Get_Instance() { static PhysicsSceneClass scene; return &scene; }
	ShadowEnum Get_Shadow_Mode() { return mode; }
	void Get_Shadow_Attenuation(float *a, float *b) { *a = 20.0f; *b = 40.0f; }
	const Vector3 &Get_Last_Camera_Position() { return camera; }
	void Remove_Dynamic_Texture_Projector(ProjectorClass *) { printf("shadow removed\n"); }
	bool Contains(ProjectorClass *) { return true; }
};

struct PhysClass {
	HLodClass *model;
	bool suppressed = false, casts = true, star = false;
	RenderObjClass *Peek_Model() { return model; }
	const Matrix3D &Get_Transform() { static const Matrix3D identity(1); return model ? model->Get_Transform() : identity; }
	bool Do_Any_Effects_Suppress_Shadows() { return suppressed; }
	bool Is_Shadow_Generation_Enabled() { return casts; }
	bool Is_Force_Projection_Shadow_Enabled() { return star; }
	const AABoxClass &Get_Cull_Box() {   // encloses every pose
		static AABoxClass box;
		box.Center = Get_Transform().Get_Translation();
		box.Extent.Set(8, 8, 8);
		return box;
	}
	void Get_Shadow_Blob_Box(AABoxClass *box) { box->Center.Set(0, 0, 0.9f); box->Extent.Set(0.5f, 0.5f, 0.9f); }
};

struct DynamicShadowManagerClass {
	PhysClass &Parent;
	ProjectorClass *Shadow = nullptr;
	bool ForceUseBlobBox = false;
	Vector3 BlobBoxProjectionScale = Vector3(1, 1, 1);
	DynamicShadowManagerClass(PhysClass &p) : Parent(p) {}
	void Update_Shadow();
	void Release_Shadow() {
		if (Shadow) PhysicsSceneClass::Get_Instance()->Remove_Dynamic_Texture_Projector(Shadow);
		Shadow = nullptr;
	}
};

#include "staged.inc"

int main()
{
	std::mt19937 random(20240417);
	auto roll = [&](int n) { return (int)(random() % n); };
	auto real = [&](float n) { return (random() % 4096) * n / 4096.0f; };
	HAnimClass motions[6];
	for (int i = 0; i < 6; ++i) motions[i] = {i + 1, i % 3 == 0};
	struct Soldier { HLodClass model; PhysClass phys; DynamicShadowManagerClass shadow{phys}; HAnimComboClass combo; float frame = 0; int style = 0, a = 0, b = 1; };
	std::vector<Soldier *> men;
	for (int i = 0; i < 8; ++i) { men.push_back(new Soldier); men[i]->phys.model = &men[i]->model; men[i]->shadow.ForceUseBlobBox = i == 7; }
	// One of them stands on something that moves it when its transform is asked for.
	struct Carrier : RenderObjClass {
		RenderObjClass *load; Matrix3D next = Matrix3D(1);
		void Update_Sub_Object_Transforms() override { dirty = false; load->Set_Transform(next); }
	} carrier;
	carrier.load = &men[5]->model;
	men[5]->model.container = &carrier;
	PhysicsSceneClass &scene = *PhysicsSceneClass::Get_Instance();
	for (int step = 0; step < 8000; ++step) {
		if (step % 1000 == 0) scene.mode = PhysicsSceneClass::ShadowEnum(step / 1000 % 4);
		for (unsigned n = 0; n < men.size(); ++n) {
			Soldier &man = *men[n];
			printf("%d %u\n", step, n);
			if (!roll(40)) man.style = roll(4), man.a = roll(6), man.b = roll(6);
			if (!roll(60)) man.model.hidden = !man.model.hidden;
			if (!roll(60)) man.phys.casts = !man.phys.casts;
			if (!roll(60)) man.phys.suppressed = !man.phys.suppressed;
			if (!roll(60)) man.phys.star = !man.phys.star;
			if (!roll(200)) man.phys.model = man.phys.model ? nullptr : &man.model;
			if (!roll(80)) { HTreeClass tall; tall.height = 1.0f + real(1.0f); man.model.Set_HTree(&tall); }
			const bool awake = roll(4) != 0;
			if (awake) {
				man.frame += real(2.0f);
				if (man.frame > 60.0f) man.frame = 0.0f;
				if (man.style == 0) man.model.Animate();
				if (man.style == 1) man.model.Animate(&motions[man.a], man.frame);
				if (man.style == 2) man.model.Animate(&motions[man.a], man.frame, &motions[man.b], man.frame * 0.5f, real(1.0f));
				if (man.style == 3) {
					std::vector<HAnimComboClass::Entry> old = man.combo.list;
					man.combo.list.clear();
					for (int i = 0; i < 3; ++i) man.combo.list.push_back({&motions[(man.a + i) % 6], man.frame + i, old.size() == 3 ? old[i].frame : 0.0f});
					man.model.Animate(&man.combo);
				}
			}
			if (roll(2)) { Matrix3D tm(1); tm.Rotate_Z(real(6.0f)); tm.Set_Translation(Vector3(real(80.0f), real(80.0f), 0)); man.model.Set_Transform(tm); }
			if (n == 5 && !roll(4)) { carrier.next.Set_Translation(Vector3(real(80.0f), real(80.0f), 0)); carrier.dirty = true; }
			if (!roll(5)) man.model.Set_Position(Vector3(real(80.0f), 0, 0));
			if (!roll(5)) { Matrix3D tm(1); tm.Rotate_X(real(1.0f)); if (roll(2)) { man.model.Capture_Bone(2); if (roll(3)) man.model.Control_Bone(2, tm); } else man.model.Release_Bone(2); }
			for (int query = roll(3); query > 0; --query) {
				AABoxClass box; man.model.Get_Obj_Space_Bounding_Box(box);
				printf("box %a %a %a %a %a %a\n", box.Center.X, box.Center.Y, box.Center.Z, box.Extent.X, box.Extent.Y, box.Extent.Z);
			}
			if (man.phys.model || scene.mode == PhysicsSceneClass::SHADOW_MODE_BLOBS) man.shadow.Update_Shadow();
			printf("shadow %d\n", man.shadow.Shadow != nullptr);
			if (roll(2)) man.model.Render();
			if (!roll(3)) { const Matrix3D &tm = man.model.Get_Bone_Transform(2 + roll(2)); printf("bone %a %a %a %a\n", tm[0][0], tm[0][3], tm[1][3], tm[2][3]); }
		}
	}
	fprintf(stderr, "%u\n", poses);
	return 0;
}
