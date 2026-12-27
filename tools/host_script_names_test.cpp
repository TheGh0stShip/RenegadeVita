// The scripts by name: the same script as a walk through the original list, and
// no walk. Built with stricmp counted.
#include "always.h"
#include "scriptfactory.h"
#include "scriptregistrar.h"
#include "scripts.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

static unsigned compared = 0;
int Counted_Compare(const char *a, const char *b) { ++compared; return strcasecmp(a, b); }
void DebugPrint(const char *, ...) {}

static ScriptFactory *created = nullptr;
struct Factory : ScriptFactory {
	std::string name;
	explicit Factory(const char *text) : ScriptFactory(text, ""), name(text) {}
	ScriptImpClass *Create() override { created = this; return nullptr; }
};

// What the original did.
static ScriptFactory *Walk(const char *name)
{
	const int count = ScriptRegistrar::Count();
	static std::vector<ScriptFactory *> list;
	if (int(list.size()) != count) list.clear();
	if (list.empty()) for (int i = 0; i < count; ++i) list.push_back(ScriptRegistrar::GetScriptFactory(i));
	for (ScriptFactory *factory : list) if (strcasecmp(factory->GetName(), name) == 0) return factory;
	return nullptr;
}

int main()
{
	static const char *const kinds[] = { "M03_Reinforce_", "m03_REINFORCE_", "M00_Killed_Sound_", "Test_Cinematic", "X" };
	static std::vector<std::string> names;
	unsigned seed = 7;
	// Equal names, and names that differ in their case only, are in the list.
	for (int i = 0; i < 1500; ++i) {
		seed = seed * 1103515245U + 12345U;
		names.push_back(std::string(kinds[(seed >> 16) % 5U]) + std::to_string((seed >> 8) % 700U));
	}
	std::vector<std::unique_ptr<Factory>> factories;
	for (const std::string &name : names) factories.emplace_back(new Factory(name.c_str()));

	const auto same_as_before = [&] {
		for (int i = 0; i < 5 * 720; ++i) {
			const std::string name = std::string(kinds[i % 5]) + std::to_string(i / 5);
			ScriptFactory *const expected = Walk(name.c_str());
			CHECK(ScriptRegistrar::GetScriptFactory(name.c_str()) == expected);
			created = nullptr;
			ScriptRegistrar::CreateScript(name.c_str());
			CHECK(created == expected);
		}
		CHECK(ScriptRegistrar::GetScriptFactory("") == nullptr);
	};
	same_as_before();
	CHECK(compared < 4U * 5U * 720U);

	// Scripts that come and go are seen at once. The original list only gives
	// back its head, the latest script, without harm.
	for (int i = 0; i < 500; ++i) factories.pop_back();
	same_as_before();
	Factory late("m03_reinforce_5");
	CHECK(ScriptRegistrar::GetScriptFactory("M03_Reinforce_5") == &late);
	std::printf("script names PASS comparisons=%u\n", compared);
	std::fflush(stdout);
	std::_Exit(0);
}

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
