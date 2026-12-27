// The definitions by name: the same one as a walk through the sorted array, and
// no walk. Built with stricmp counted.
#include "definitionmgr.h"
#include "definition.h"
#include "definitionclassids.h"
#include "saveload.h"
#include "twiddler.h"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

static unsigned compared = 0;
int Counted_Compare(const char *a, const char *b) { ++compared; return strcasecmp(a, b); }

// Nothing is loaded here, and nothing is chosen at random.
DefinitionClass *TwiddlerClass::Twiddle(void) const { return nullptr; }
void SaveLoadSystemClass::Report_Load_Failure(void) {}
void SaveLoadSystemClass::Register_Pointer(void *, void *, uint32) {}
void SaveLoadSystemClass::Register_Sub_System(SaveLoadSubSystemClass *) {}
void SaveLoadSystemClass::Unregister_Sub_System(SaveLoadSubSystemClass *) {}
bool SaveLoadSystemClass::Has_Reported_Load_Failure(void) { return false; }
void SaveLoadSystemClass::Retain_Rejected_Object_Until_Next_Load(PersistClass *) {}
PersistFactoryClass *SaveLoadSystemClass::Find_Persist_Factory(uint32) { return nullptr; }

struct TestDefinition : DefinitionClass {
	uint32 class_id;
	TestDefinition(uint32 id, uint32 of_class, const std::string &name) : class_id(of_class)
	{
		Set_ID(id);
		Set_Name(name.c_str());
	}
	uint32 Get_Class_ID(void) const override { return class_id; }
	PersistClass *Create(void) const override { return nullptr; }
	const PersistFactoryClass &Get_Factory(void) const override { std::abort(); }
};

static std::vector<TestDefinition *> sorted; // by ID, as in the manager
// What was found for a name answers later questions first, now as before.
static std::map<std::string, std::vector<TestDefinition *>> known;

static bool Of_Class(const TestDefinition *definition, uint32 wanted)
{
	return definition->class_id == wanted || SuperClassID_From_ClassID(definition->class_id) == wanted;
}

static void Same_As_Before(const std::vector<std::string> &names)
{
	static const uint32 classes[] = { CLASSID_GAME_OBJECTS, CLASSID_GAME_OBJECTS + 1, CLASSID_GAME_OBJECTS + 2,
		CLASSID_SOUND, CLASSID_SOUND + 1 };
	for (size_t i = 0; i < names.size(); ++i) {
		const std::string &name = names[i];
		DefinitionClass *expected = nullptr;
		for (TestDefinition *definition : sorted) {
			if (strcasecmp(definition->Get_Name(), name.c_str()) == 0) { expected = definition; break; }
		}
		CHECK(DefinitionMgrClass::Find_Named_Definition(name.c_str(), false) == expected);
		const uint32 wanted = classes[i % 5U];
		std::string lower(name);
		for (char &c : lower) c = char(tolower(c));
		std::vector<TestDefinition *> &found = known[lower];
		expected = nullptr;
		for (TestDefinition *definition : found) {
			if (Of_Class(definition, wanted)) { expected = definition; break; }
		}
		for (size_t at = 0; !expected && at < sorted.size(); ++at) {
			if (!Of_Class(sorted[at], wanted) || strcasecmp(sorted[at]->Get_Name(), name.c_str()) != 0) continue;
			expected = sorted[at];
			found.push_back(sorted[at]);
		}
		for (int again = 0; again < 2; ++again)
			CHECK(DefinitionMgrClass::Find_Typed_Definition(name.c_str(), wanted, false) == expected);
	}
}

int main()
{
	static const char *const kinds[] = { "Nod_Minigunner_", "NOD_minigunner_", "Weapon_", "Sound_Weapon_", "GDI_" };
	unsigned seed = 3;
	const auto next = [&seed](unsigned below) { seed = seed * 1103515245U + 12345U; return (seed >> 16) % below; };
	const auto name = [&] { const char *const kind = kinds[next(5U)]; return kind + std::to_string(next(900U)); };
	for (uint32 id = 1; id <= 4000U; ++id) {
		const uint32 of_class = next(2U) ? CLASSID_GAME_OBJECTS + next(3U) : CLASSID_SOUND + next(3U);
		sorted.push_back(new TestDefinition(id * 3U, of_class, name()));
	}
	for (int i = 3999; i >= 0; --i) DefinitionMgrClass::Register_Definition(sorted[i]);

	std::vector<std::string> wanted;
	for (int i = 0; i < 3000; ++i) wanted.push_back(name() + (next(20U) ? "" : "_missing"));
	Same_As_Before(wanted);
	CHECK(compared < 4U * 3U * 3000U);

	// A definition added or taken away counts at once.
	TestDefinition *const early = new TestDefinition(1U, CLASSID_SOUND, "Only_Here");
	CHECK(DefinitionMgrClass::Find_Named_Definition("only_here", false) == nullptr);
	DefinitionMgrClass::Register_Definition(early);
	CHECK(DefinitionMgrClass::Find_Named_Definition("only_here", false) == early);
	CHECK(DefinitionMgrClass::Find_Typed_Definition("ONLY_HERE", CLASSID_SOUND, false) == early);
	for (int i = 0; i < 400; ++i) {
		const size_t at = next(unsigned(sorted.size()));
		DefinitionMgrClass::Unregister_Definition(sorted[at]);
		sorted.erase(sorted.begin() + long(at));
	}
	sorted.insert(sorted.begin(), early);
	for (int i = 0; i < 1000; ++i) wanted.push_back("GDI_" + std::to_string(900 + i));
	for (int i = 0; i < 300; ++i) {
		TestDefinition *const added = new TestDefinition(20000U + uint32(i), CLASSID_GAME_OBJECTS,
			"gdi_" + std::to_string(900U + next(900U)));
		DefinitionMgrClass::Register_Definition(added);
		sorted.push_back(added);
	}
	Same_As_Before(wanted);
	std::printf("definition names PASS comparisons=%u\n", compared);
	std::fflush(stdout);
	std::_Exit(0);
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
