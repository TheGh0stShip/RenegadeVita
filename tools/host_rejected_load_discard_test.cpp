// Host fault-injection test for OBJECTIVE_STATE_LIFECYCLE F4.
//
// Drives the real staged SaveLoadSystemClass::Load, PointerRemapClass,
// ChunkSave/ChunkLoad and ReferencerClass (GameObjReference) code: save a
// linked referencer, load it into fresh objects, force the load to be
// rejected after the pointer remap, then destroy the partial state in both
// orders. A forked negative control rebuilds the pre-fix state (remapped
// target, never linked) and must crash, proving the hazard is real.
#include "always.h"
#include "chunkio.h"
#include "ramfile.h"
#include "saveload.h"
#include "saveloadsubsystem.h"
#include "scriptablegameobj.h"
#include "reflist.h"
#include "refcount.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <sys/wait.h>
#include <unistd.h>

namespace {

enum { TEST_SUBSYSTEM_CHUNK = 0x46344634, TEST_TARGET_CHUNK = 1, TEST_REF_CHUNK = 2 };

class ProbeReferencer : public ReferencerClass {
public:
	const void *Raw_Target() const { return ReferenceTarget; }
	const void *Raw_Next() const { return TargetReferencerListNext; }
	void Force_Unlinked_Target(ScriptableGameObj *target)
	{
		ReferenceTarget = target;  // pre-fix state: remapped but never linked
		TargetReferencerListNext = NULL;
	}
};

bool g_force_reject = false;
bool g_same_number = false;	// a second object under the number of the first
ScriptableGameObj *g_loaded_twin = NULL;
ScriptableGameObj *g_save_target = NULL;
ProbeReferencer *g_save_ref = NULL;
ScriptableGameObj *g_loaded_target = NULL;
ProbeReferencer *g_loaded_ref = NULL;
ProbeReferencer *g_anchor = NULL;

class ProbeSubSystem : public SaveLoadSubSystemClass {
public:
	uint32 Chunk_ID() const override { return TEST_SUBSYSTEM_CHUNK; }
	const char *Name() const override { return "F4ProbeSubSystem"; }
	bool Save(ChunkSaveClass &csave) override
	{
		csave.Begin_Chunk(TEST_TARGET_CHUNK);
		bool ok = g_save_target->ReferenceableClass<ScriptableGameObj>::Save(csave);
		csave.End_Chunk();
		if (g_same_number) {
			csave.Begin_Chunk(TEST_TARGET_CHUNK);
			ok = g_save_target->ReferenceableClass<ScriptableGameObj>::Save(csave) && ok;
			csave.End_Chunk();
		}
		csave.Begin_Chunk(TEST_REF_CHUNK);
		ok = g_save_ref->Save(csave) && ok;
		csave.End_Chunk();
		return ok;
	}
	bool Load(ChunkLoadClass &cload) override
	{
		bool ok = true;
		while (cload.Open_Chunk()) {
			if (cload.Cur_Chunk_ID() == TEST_TARGET_CHUNK && g_loaded_target != NULL) {
				g_loaded_twin = new ScriptableGameObj();
				ok = g_loaded_twin->ReferenceableClass<ScriptableGameObj>::Load(cload) && ok;
			} else if (cload.Cur_Chunk_ID() == TEST_TARGET_CHUNK) {
				g_loaded_target = new ScriptableGameObj();
				ok = g_loaded_target->ReferenceableClass<ScriptableGameObj>::Load(cload) && ok;
				// An already-linked referencer so the target list is non-empty.
				g_anchor = new ProbeReferencer();
				g_anchor->Set_Ptr(g_loaded_target);
			} else if (cload.Cur_Chunk_ID() == TEST_REF_CHUNK) {
				g_loaded_ref = new ProbeReferencer();
				ok = g_loaded_ref->Load(cload) && ok;
			}
			cload.Close_Chunk();
		}
		// Fault injection: reject after every pointer request was made, so the
		// remap still runs and only post-load linking is discarded.
		return ok && !g_force_reject;
	}
};

ProbeSubSystem g_subsystem;
int g_failures = 0;

#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); ++g_failures; } } while (0)

class SelectionSubSystem : public SaveLoadSubSystemClass {
public:
	SelectionSubSystem(uint32 id, bool required) : id_(id), required_(required) {}
	uint32 Chunk_ID() const override { return id_; }
	bool Required_For_Player_Save() const override { return required_; }
	bool Save(ChunkSaveClass &) override { std::abort(); }
	bool Load(ChunkLoadClass &) override { std::abort(); }
	const char *Name() const override { return "selection"; }
private:
	uint32 id_;
	bool required_;
};

void Check_Selection()
{
	SelectionSubSystem first(0x12301, true), second(0x12302, true), optional(0x12303, false);
	const auto check = [](std::initializer_list<uint32> ids, uint32 empty = 0) {
		unsigned char bytes[512] = {};
		RAMFileClass file(bytes, sizeof(bytes));
		file.Open(FileClass::WRITE);
		ChunkSaveClass save(&file);
		CHECK(save.Begin_Chunk(1));
		for (uint32 id : ids) {
			CHECK(save.Begin_Chunk(id));
			if (empty != id && empty != 0xffffffffU) CHECK(save.Write(&id, sizeof(id)) == sizeof(id));
			CHECK(save.End_Chunk());
		}
		CHECK(save.End_Chunk());
		file.Close();
		file.Open(FileClass::READ);
		ChunkLoadClass load(&file);
		CHECK(load.Open_Chunk());
		const bool ok = SaveLoadSystemClass::Check_Player_Save_Subsystems(load);
		CHECK(load.Close_Chunk());
		file.Close();
		return ok;
	};
	CHECK(check({0x12301, 0x12302}));
	CHECK(check({0x12301, 0x12302}, 0x12302));
	CHECK(!check({0x12301, 0x12302}, 0xffffffffU));
	CHECK(check({0x12302, 0x12303, 0x12303, 0x77777, 0x12301}));
	CHECK(!check({0x12301}));
	CHECK(!check({0x12302}));
	CHECK(!check({0x12301, 0x12302, 0x12301}));
	CHECK(!check({}));
	CHECK(check({0x12301, 0x12302}));
}

bool Round_Trip(bool reject, bool player_save = true)
{
	g_loaded_target = NULL;
	g_save_target = new ScriptableGameObj();
	g_save_ref = new ProbeReferencer();
	g_save_ref->Set_Ptr(g_save_target);

	static unsigned char buffer[4096];
	std::memset(buffer, 0, sizeof(buffer));
	RAMFileClass ram(buffer, sizeof(buffer));
	ram.Open(FileClass::WRITE);
	{
		ChunkSaveClass csave(&ram);
		CHECK(SaveLoadSystemClass::Save(csave, g_subsystem));
	}
	ram.Close();

	delete g_save_ref;      // unlink from the original target
	delete g_save_target;   // original target gone, like a level unload
	g_save_ref = NULL;
	g_save_target = NULL;

	g_force_reject = reject;
	ram.Open(FileClass::READ);
	bool ok;
	{
		ChunkLoadClass cload(&ram);
		// Player-save (strict) mode: retail level data is advisory by design.
		ok = SaveLoadSystemClass::Load(cload, true, player_save);
	}
	ram.Close();
	return ok;
}

// What a pointer of a save leads to: number 4 is registered with 'kind'.
bool Leads_To(uint32 kind, uintptr_t number, bool needed, bool player_save, bool loaded = true)
{
	static int object, twin;
	void *pointer = reinterpret_cast<void *>(number);
	PointerRemapClass remap;
	remap.Register_Pointer(reinterpret_cast<void *>(uintptr_t(9)), &twin, 7U);
	remap.Register_Pointer(reinterpret_cast<void *>(uintptr_t(4)), &object, 0U);	// its first part
	remap.Register_Pointer(reinterpret_cast<void *>(uintptr_t(4)), &object, kind);
	remap.Request_Pointer_Remap(&pointer);
	remap.Expect_Pointer(&pointer, [](uint32 found) { return found == 7U; }, needed);
	const bool ok = remap.Process(loaded, player_save);
	// A refused save connects nothing, and none leads to another class.
	CHECK(pointer == (ok && number == 4U && (kind == 7U || !player_save) ? &object : NULL));
	return ok;
}

// A save that is in order can hold the address of an object that was gone, where
// an object of another class stood by then. Only that pointer becomes NULL.
void Check_Stale_Pointer(uint32 needed_kind)
{
	struct Counted : public RefCountClass { void Delete_This() override {} };
	// Never destroyed: the pointers of the first round still count on them.
	static Counted &right = *new Counted, &newer = *new Counted, &body = *new Counted;
	const auto number = [](uintptr_t value) { return reinterpret_cast<RefCountClass *>(value); };
	RefCountClass *good = number(4), *stale = number(5), *needed = number(6);
	const int right_refs = right.Num_Refs(), newer_refs = newer.Num_Refs();
	PointerRemapClass remap;
	remap.Register_Pointer(number(4), static_cast<RefCountClass *>(&right), 7U);
	remap.Register_Pointer(number(5), static_cast<RefCountClass *>(&newer), 8U);
	remap.Register_Pointer(number(6), static_cast<RefCountClass *>(&body), needed_kind);
	for (RefCountClass **pointer : {&needed, &stale, &good}) {
		remap.Request_Ref_Counted_Pointer_Remap(pointer);
		remap.Expect_Pointer(reinterpret_cast<void **>(pointer), [](uint32 found) { return found == 7U; }, pointer == &needed);
	}
	const bool loaded = remap.Process(true, true);
	CHECK(loaded == (needed_kind == 7U));
	CHECK(stale == NULL && newer.Num_Refs() == newer_refs);
	CHECK(good == (loaded ? &right : NULL) && needed == (loaded ? &body : NULL));
	CHECK(right.Num_Refs() == right_refs + (loaded ? 1 : 0));
}

// A weapon gets its owner back in either order of the steps after loading.
void Check_Replaced_Target()
{
	ScriptableGameObj *wrong = new ScriptableGameObj(), *right = new ScriptableGameObj();
	ProbeReferencer missing, linked, waiting;
	linked.Set_Ptr(wrong);
	waiting.Force_Unlinked_Target(wrong);
	SaveLoadSystemClass::Register_Post_Load_Callback(&waiting);
	for (ProbeReferencer *each : {&missing, &linked, &waiting}) each->Replace_Loaded_Ptr(right);
	CHECK(SaveLoadSystemClass::Post_Load_Processing(NULL));
	for (ProbeReferencer *each : {&missing, &linked, &waiting}) CHECK(each->Get_Ptr() == right);
	delete wrong;
	for (ProbeReferencer *each : {&missing, &linked, &waiting}) CHECK(each->Get_Ptr() == right);
	delete right;
	for (ProbeReferencer *each : {&missing, &linked, &waiting}) CHECK(each->Get_Ptr() == NULL);
}

void Expect_Crash_Without_Fix()
{
	std::fflush(stdout);
	pid_t child = fork();
	if (child == 0) {
		ScriptableGameObj *target = new ScriptableGameObj();
		ProbeReferencer *anchor = new ProbeReferencer();
		anchor->Set_Ptr(target);
		ProbeReferencer *unlinked = new ProbeReferencer();
		unlinked->Force_Unlinked_Target(target);
		delete unlinked;  // pre-fix: walks target's list past its end
		std::printf("negative control survived\n");
		_exit(0);
	}
	int status = 0;
	waitpid(child, &status, 0);
	const bool crashed = WIFSIGNALED(status) || (WIFEXITED(status) && WEXITSTATUS(status) != 0);
	CHECK(crashed);
	if (crashed) std::printf("negative control: unlinked referencer destruction crashed as expected\n");
}

}  // namespace

int main()
{
	Check_Selection();
	// g_subsystem registered itself in the SaveLoadSubSystemClass constructor.
	// 1. Accepted load: post-load relinks, target destruction clears the ref.
	CHECK(Round_Trip(false));
	CHECK(g_loaded_ref != NULL && g_loaded_ref->Get_Ptr() == g_loaded_target);
	delete g_loaded_target;
	CHECK(g_loaded_ref->Get_Ptr() == NULL);
	CHECK(g_anchor->Get_Ptr() == NULL);
	delete g_loaded_ref;
	delete g_anchor;

	// 2. Rejected load, target destroyed first (use-after-free order pre-fix).
	CHECK(!Round_Trip(true));
	CHECK(g_loaded_ref->Raw_Target() == NULL && g_loaded_ref->Raw_Next() == NULL);
	CHECK(!g_loaded_ref->Is_Post_Load_Registered());
	delete g_loaded_target;
	delete g_loaded_ref;
	delete g_anchor;

	// 3. Rejected load, referencer destroyed while its target is alive
	//    (NULL list walk pre-fix); the anchor link must stay intact.
	CHECK(!Round_Trip(true));
	CHECK(g_loaded_ref->Get_Ptr() == NULL);
	delete g_loaded_ref;
	CHECK(g_anchor->Get_Ptr() == g_loaded_target);
	delete g_loaded_target;
	CHECK(g_anchor->Get_Ptr() == NULL);
	delete g_anchor;

	// 4. A later accepted load is unaffected by the earlier discard.
	CHECK(Round_Trip(false));
	CHECK(g_loaded_ref->Get_Ptr() == g_loaded_target);
	delete g_loaded_ref;
	delete g_anchor;
	delete g_loaded_target;

	// 5. Two objects under one number: a save is refused, for the level data
	//    of the original it is no reason.
	g_same_number = true;
	for (int player_save = 0; player_save < 2; player_save++) {
		CHECK(Round_Trip(false, player_save != 0) == (player_save == 0));
		delete g_loaded_ref;
		delete g_anchor;
		delete g_loaded_target;
		delete g_loaded_twin;
	}

	// 6. A pointer of a save leads to its class or nowhere, and a needed one has to
	//    lead there; only level data is taken as it is.
	CHECK(Leads_To(7U, 4U, true, true));
	CHECK(!Leads_To(8U, 4U, true, true));
	CHECK(Leads_To(8U, 4U, false, true));
	CHECK(!Leads_To(7U, 5U, true, true));
	CHECK(Leads_To(7U, 5U, false, true));
	CHECK(Leads_To(8U, 4U, true, false));
	CHECK(!Leads_To(7U, 4U, true, true, false));
	Check_Stale_Pointer(7U);
	Check_Stale_Pointer(8U);
	Check_Replaced_Target();

	Expect_Crash_Without_Fix();

	if (g_failures != 0) {
		std::printf("FAILED %d checks\n", g_failures);
		return 1;
	}
	std::printf("PASS rejected_load_discard accepted=3 rejected=3 negative_control=crash\n");
	return 0;
}
