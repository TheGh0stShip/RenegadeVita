"""The shared files of a session: started at the menu, finished on the loading
screen, and their list read before play as the original did."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.test_asset_store import fixture

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "port/platform/vita/a31_vita_runtime.cpp"

STUBS = {
    "assetmgr.h": """#pragma once
#include <string>
#include <vector>
struct FileClass;
struct WW3DAssetManager {
	static WW3DAssetManager *&Slot() { static WW3DAssetManager *p = nullptr; return p; }
	static WW3DAssetManager *Get_Instance() { return Slot(); }
	std::vector<std::string> read;
	WW3DAssetManager() { Slot() = this; }
	virtual ~WW3DAssetManager() { Slot() = nullptr; }
	virtual bool Load_3D_Assets(const char *name) { read.push_back(name); return read.back() != "not_there.w3d"; }
	virtual bool Load_3D_Assets(FileClass &) { return false; }
	virtual void Free_Assets() {}
};
""",
    "wwfile.h": "#pragma once\nstruct FileClass { bool there = true; bool Is_Available() { return there; } };\n",
    "ffactory.h": "#pragma once\n",
    "renegade_file_factory.h": """#pragma once
#include "renegade_paths.h"
class RenegadeAssetStore;
inline const RenegadeAssetStore *served_from = nullptr;
inline void Renegade_File_Factory_Set_Asset_Store(const RenegadeAssetStore *store) { served_from = store; }
""",
}

MAIN = r"""
#include "a35_shared_files.h"
#undef NDEBUG
#include <cassert>

int main(int, char **argv)
{
	const RenegadePathRoots roots = { argv[1], argv[1], argv[1], argv[1] };
	const char *const archives[] = { "Data\\Always2.dat", "Data\\Always.dat" };
	const char *const missing[] = { "Data\\Always2.dat", "Data\\Nowhere.dat" };
	static unsigned char memory[4U * 1024U * 1024U];
	A35RecordingAssetManager assets;
	const auto all = [] { return true; };
	unsigned turns = 0U;
	{
		// No memory or no archive: off for the session, and nothing waits.
		A35SharedFiles none, lost;
		assert(!none.Start(roots, archives, 2U, nullptr, 0U) && none.Tried() && !none.Started());
		assert(!none.Start(roots, archives, 2U, memory, sizeof(memory)));
		assert(!lost.Start(roots, missing, 2U, memory, sizeof(memory)));
		assert(none.Finish(5000U, [&] { ++turns; }) == 0U && turns == 0U && !none.Ready());
		assert(none.Load_Listed(all).named == 0U && served_from == nullptr);
	}
	static A35SharedFiles shared;
	shared.Hold(true);
	assert(shared.Start(roots, archives, 2U, memory, sizeof(memory)) && served_from != nullptr);
	assert(shared.Start(roots, archives, 2U, memory, sizeof(memory)));	// once is enough
	assert(!shared.Ready() && shared.Load_Listed(all).named == 0U);
	// The loading screen ends the pause of a film and keeps drawing.
	const unsigned waited = shared.Finish(20000U, [&] { ++turns; });
	assert(shared.Ready() && turns != 0U && waited < 20000U && shared.Finish(20000U, [&] { ++turns; }) == 0U);

	// What the level has already read is not read again.
	assert(assets.Load_3D_Assets("B_Listed.W3D"));
	A35SharedFiles::Prepared result = shared.Load_Listed(all);
	assert(result.named == 5U && result.present == 1U && result.loaded == 3U && result.failed == 1U && !result.stopped);
	assert(std::string(result.rejected[0]) == "not_there.w3d" && result.rejected[1] == nullptr);
	assert((assets.read == std::vector<std::string>{ "B_Listed.W3D", "h_a_walk.w3d", "not_there.w3d", "w_big.w3d", "p_box.w3d" }));
	result = shared.Load_Listed(all);
	assert(result.present == 4U && result.loaded == 0U);
	// The next level starts afresh, and a stop is obeyed.
	assets.Free_Assets();
	unsigned left = 1U;
	result = shared.Load_Listed([&] { return left-- != 0U; });
	assert(result.stopped && result.loaded == 1U && result.named == 2U);
	assert(result.rejected[0] == nullptr);
	puts("shared files PASS");
	return 0;
}
"""

PARSER = r"""
#include <cassert>
#include <cstring>
#include <string>
#include <strings.h>
"""

PARSER_MAIN = r"""
static std::string Model(const char *line)
{
	std::string name;
	return Parse_Cinematic_Play_Animation_Name(line, name, "Create_Object") ? name : "";
}
int main()
{
	std::string name;
	assert(Model("0\tCreate_Object,\t1, \"X6A_Apache_01\", 0, 0, 0, 0") == "X6A_Apache_01");
	assert(Model("  -10 create_object, 4, XG_IonC_Beam\r") == "XG_IonC_Beam");
	assert(Model("0 Create_Real_Object, 1, \"Nod_Apache\"") == "");
	assert(Model(";0 Create_Object, 1, \"no\"") == "" && Model("0 Create_Object, 1") == "" && Model("") == "");
	assert(Parse_Cinematic_Play_Animation_Name("5 Play_Animation, 1, \"S_A_Human.H_A_X\", 0", name) && name == "S_A_Human.H_A_X");
	assert(!Parse_Cinematic_Play_Animation_Name("0 Create_Object, 1, \"X6A\"", name));
}
"""


class SharedFilesTests(unittest.TestCase):
    def compile_and_run(self, folder, text, *arguments, sources=()):
        source = Path(folder) / "test.cpp"
        source.write_text(text)
        subprocess.run(["g++", "-std=c++17", "-g", "-UNDEBUG", "-fsanitize=address,undefined", "-Wall", "-Wextra",
                        "-Werror", "-pthread", "-I" + str(folder), "-I" + str(ROOT / "port/platform"),
                        "-I" + str(ROOT / "port/filesystem"), str(source), *map(str, sources),
                        "-o", str(Path(folder) / "test")], check=True)
        return subprocess.run([str(Path(folder) / "test"), *arguments], check=True, capture_output=True, text=True)

    def test_session_block_ownership(self):
        renderer = (ROOT / "port/renderer/vita/ww3d_vita_renderer.cpp").read_text()
        runtime = RUNTIME.read_text()

        def method(source, signature):
            first = source.index(signature)
            return source[first:source.index("\n}", first) + 2]

        probe = r"""
#include <cassert>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <pthread.h>
static bool fail_reader;
static int start_reader(pthread_t *thread, const pthread_attr_t *attr,
                        void *(*entry)(void *), void *arg) {
    return fail_reader ? 11 : pthread_create(thread, attr, entry, arg);
}
#define pthread_create start_reader
#include "a35_shared_files.h"
#undef pthread_create
static RenegadePathRoots kVitaRoots;
static const char *kAlwaysArchive = "Data\\Always.dat";
static const char *kAlways2Archive = "Data\\Always2.dat";
static const size_t MiB = 1024U * 1024U;
static size_t available = 72 * MiB;
static bool known = true, reject;
static void *block;
static unsigned allocated, released, logged;
static void A30_Vita_Log(const char *, const char *, unsigned bytes) { logged = bytes; }

namespace RenegadeVitaRenderer {
static bool Known_VitaGL_Pools() { return known; }
enum { VGL_MEM_RAM = 1 };
static size_t vglMemFree(int) { return available; }
static void *vglAlloc(uint32_t size, int pool) {
    assert(pool == VGL_MEM_RAM && size == 32 * MiB && !block);
    if (reject) return nullptr;
    ++allocated;
    return block = malloc(size);
}
static void vglFree(void *memory) {
    assert(memory && block == memory);
    ++released;
    free(memory);
    block = nullptr;
}
#define __vita__ 1
""" + method(renderer, "void *Allocate_Session_Memory(") + "\n" + method(
            renderer, "void Free_Unused_Session_Memory(") + r"""
#undef __vita__
}
""" + method(runtime, "static void Start_Shared_Files()") + r"""
int main(int, char **argv) {
    kVitaRoots = { argv[1], argv[1], argv[1], argv[1] };
    using RenegadeVitaRenderer::Allocate_Session_Memory;
    assert(!Allocate_Session_Memory(SIZE_MAX, 1));
    assert(!Allocate_Session_Memory(1, SIZE_MAX));
    known = false;
    assert(!Allocate_Session_Memory(1, 1));
    known = true;
    fail_reader = !strcmp(argv[2], "thread");
    reject = !strcmp(argv[2], "allocation");
    if (!strcmp(argv[2], "missing")) kAlwaysArchive = "Data\\Gone.dat";
    if (!strcmp(argv[2], "budget")) --available;
    const bool success = !strcmp(argv[2], "success");
    Start_Shared_Files();
    Start_Shared_Files();
    assert(A35SharedFiles::Get().Tried() && A35SharedFiles::Get().Started() == success);
    assert(allocated == (available == 72 * MiB && !reject ? 1u : 0u));
    assert(released == allocated - (success ? 1u : 0u));
    assert((block != nullptr) == success && (served_from != nullptr) == success);
    assert(logged == (success ? 32 * MiB : 0));
    if (success) {
        A35SharedFiles::Get().Finish(5000U, [] {});
        assert(A35SharedFiles::Get().Ready());
    }
}
"""
        with tempfile.TemporaryDirectory(prefix="shared-block-") as folder:
            for name, text in STUBS.items():
                (Path(folder) / name).write_text(text)
            game = Path(folder) / "game"
            fixture(game)
            self.compile_and_run(folder, probe, str(game), "thread",
                                 sources=[ROOT / "port/filesystem/renegade_paths.cpp"])
            for case in ("allocation", "missing", "budget", "success"):
                subprocess.run([str(Path(folder) / "test"), str(game), case], check=True, timeout=10)

    def test_session_and_list(self):
        with tempfile.TemporaryDirectory(prefix="shared-files-") as folder:
            for name, text in STUBS.items():
                (Path(folder) / name).write_text(text)
            fixture(Path(folder) / "game")
            done = self.compile_and_run(folder, MAIN, str(Path(folder) / "game"),
                                        sources=[ROOT / "port/filesystem/renegade_paths.cpp"])
            self.assertIn("PASS", done.stdout)

    def test_models_that_scenes_create(self):
        text = RUNTIME.read_text()
        start = text.index("static bool Parse_Cinematic_Play_Animation_Name(")
        with tempfile.TemporaryDirectory(prefix="shared-files-") as folder:
            self.compile_and_run(folder, PARSER + text[start:text.index("\n}\n", start) + 3] + PARSER_MAIN)

    def test_cinematic_animation_keys(self):
        # Exercise the same collection loop that feeds Get_HAnim, including deduplication.
        text = RUNTIME.read_text()
        parser = text.index("static bool Parse_Cinematic_Play_Animation_Name(")
        start = text.index("if (Parse_Cinematic_Play_Animation_Name(line, animation))", parser)
        stop = text.index('if (Parse_Cinematic_Play_Animation_Name(line, animation, "Create_Object"))', start)
        program = PARSER + text[parser:text.index("\n}\n", parser) + 3] + r"""
#include <vector>
constexpr size_t W3D_NAME_LEN = 16;
struct StringClass {
    std::string value;
    StringClass(int, bool) {}
    const char *Peek_Buffer() const { return value.c_str(); }
};
struct HumanAnimControlClass {
    unsigned calls = 0;
    void Build_Skeleton_Anim_Name(StringClass &key, const char *name) {
        ++calls;
        key.value = std::string("S_A_HUMAN.") + name;
    }
};
int main() {
    std::vector<std::string> animations;
    HumanAnimControlClass human;
    for (const std::string line : {
        "0 Play_Animation, 1, h_a_troopdrop",
        "1 Play_Animation, 1, S_A_Human.H_A_TroopDrop",
        "2 Play_Animation, 1, \"H_A_X5D_ParaT_1\", 0",
        "3 Play_Animation, 1, H_A_X5D_ParaT_2",
        "4 Play_Animation, 1, H_A_X5D_ParaT_3",
        "5 Play_Animation, 1, S_B_HUMAN.H_B_Test",
        "6 Play_Animation, 1, H_A_Camera.Pan",
        "7 Play_Animation, 1, Camera",
        "8 Play_Animation, 1, H_A_bad/path",
        "9 Play_Animation, 1, H_A_123456789012",
        "10 Create_Object, 1, H_A_Prop",
        ";11 Play_Animation, 1, H_A_Ignored"
    }) {
        std::string animation;
""" + text[start:stop] + r"""
    }
    assert((animations == std::vector<std::string>{
        "S_A_HUMAN.h_a_troopdrop", "S_A_HUMAN.H_A_X5D_ParaT_1",
        "S_A_HUMAN.H_A_X5D_ParaT_2", "S_A_HUMAN.H_A_X5D_ParaT_3",
        "S_B_HUMAN.H_B_Test", "H_A_Camera.Pan", "Camera", "H_A_bad/path", "H_A_123456789012"}));
    assert(human.calls == 4);
}
"""
        with tempfile.TemporaryDirectory(prefix="shared-files-") as folder:
            self.compile_and_run(folder, program)

    def test_the_menu_starts_it_and_the_loading_screen_ends_it(self):
        text = RUNTIME.read_text()
        menu = text[text.index("bool Run_Original_Frontend_Intro_And_Menu("):]
        menu = menu[:menu.index("\n}\n")]
        loop = menu.index("while (!direct_failed && !A4_Frontend_Exit_Requested()")
        self.assertLess(menu.index("Start_Shared_Files();"), loop)
        self.assertIn("A35SharedFiles::Get().Hold(!movie_mode.Is_Inactive());", menu[loop:])
        prepare = text[text.index("void Prepare_Original_Level_Loading_Resources(A31VitaLoadingPresenter &presenter,\n"):]
        prepare = prepare[:prepare.index("\n}\n")]
        textures = "Warm_Original_Campaign_Referenced_Textures(presenter, label);"
        self.assertEqual(prepare.count(textures), 2)
        order = [prepare.index("Finish_Shared_Files(presenter);"),
                 prepare.index("Warm_Level_Cinematic_Preset_Models("),
                 prepare.index("Warm_Level_Soldier_Animations("),
                 prepare.index(textures),
                 prepare.index("Warm_Shared_List(presenter, label);"),
                 prepare.index("pools.vram_free >= 32U * 1024U * 1024U"),
                 prepare.rindex(textures),
                 prepare.index("Prebuild_Level_Static_Geometry(presenter, label);")]
        self.assertEqual(order, sorted(order))


if __name__ == "__main__":
    unittest.main()
