"""The console's own list of late loads: table, file, recorder and its callers."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "port/platform/vita/a31_vita_runtime.cpp"

STUBS = {
    "assetmgr.h": """#pragma once
#include <set>
#include <string>
struct FileClass;
struct WW3DAssetManager {
	static WW3DAssetManager *&Slot() { static WW3DAssetManager *p = nullptr; return p; }
	static WW3DAssetManager *Get_Instance() { return Slot(); }
	std::set<std::string> archive;
	unsigned reads = 0;
	WW3DAssetManager() { Slot() = this; }
	virtual ~WW3DAssetManager() { Slot() = nullptr; }
	virtual bool Load_3D_Assets(const char *name) { ++reads; return archive.count(name) != 0; }
	virtual bool Load_3D_Assets(FileClass &) { return false; }
	virtual void Free_Assets() {}
};
""",
    "wwfile.h": "#pragma once\nstruct FileClass { bool there = true; bool Is_Available() { return there; } };\n",
    "ffactory.h": "#pragma once\n",
}

MAIN = r"""
#include "a35_first_use_recorder.h"
#include <cassert>
#include <fstream>
#include <sstream>
#include <thread>

static A35FirstUseList list, copy;

static bool Read(A35FirstUseList &into, const std::string &text, const char *mission)
{
	std::string bytes = text;
	std::FILE *file = fmemopen(&bytes[0], bytes.size(), "rb");
	const bool ok = into.Read(file, mission);
	std::fclose(file);
	return ok;
}

static void Table()
{
	assert(list.Add('m', "f_cm_c4-r.w3d", 500));
	assert(!list.Add('m', "F_CM_C4-R.W3D", 900) && list.Count() == 1 && list.Microseconds(0) == 900);
	assert(!list.Add('m', "f_cm_c4-r.w3d", 1) && list.Microseconds(0) == 900);
	assert(list.Add('s', "bang two.wav", 0));
	assert(list.Add('m', "late.w3d", 7000));
	assert(list.Add('m', "same.w3d", 900));
	for (const char *bad : {"", ".w3d", "a.dds", "../a.w3d", "a/b.w3d", "a\\b.w3d", "c:a.w3d", "a\n.w3d", "a%.w3", "a.wav"})
		assert(!list.Add('m', bad, 1));
	assert(!list.Add('s', "a.w3d", 1) && !list.Add('x', "a.w3d", 1) && !list.Add('m', nullptr, 1));
	assert(!list.Add('m', (std::string(60, 'a') + ".w3d").c_str(), 1) && list.Count() == 4 && list.Omitted() == 0);
	static uint16_t order[A35FirstUseList::Capacity];
	assert(list.Order('m', order) == 3 && order[0] == 2 && order[1] == 0 && order[2] == 3);

	const std::string text = list.Write("M13.mix");
	assert(text == "RVFIRST1 M13.mix\nm 900 f_cm_c4-r.w3d\ns 0 bang two.wav\nm 7000 late.w3d\nm 900 same.w3d\nEND 4\n");
	assert(Read(copy, text, "m13.mix") && copy.Write("M13.mix") == text);
	// Every shortened file, another mission and additions at the end.
	for (size_t n = 1; n < text.size(); ++n) assert(!Read(copy, text.substr(0, n), "M13.mix") && copy.Count() == 0);
	assert(!Read(copy, text, "M01.mix"));
	assert(!Read(copy, text.substr(0, text.size() - 2) + "3\n", "M13.mix") && copy.Count() == 0);
	assert(!Read(copy, text + "m 1 more.w3d\n", "M13.mix"));
	for (const char *bad : {"m 1 ../a.w3d", "m -1 a.w3d", "m 99999999999 a.w3d", "m 1", "q 1 a.w3d", "m 1 a.w3d\nm 2 A.w3d"})
		assert(!Read(copy, std::string("RVFIRST1 M13.mix\n") + bad + "\nEND 1\n", "M13.mix") && copy.Count() == 0);

	list.Remove(1);
	assert(list.Count() == 3 && !strcmp(list.Name(1), "late.w3d"));
	list.Clear();
	char name[64];
	unsigned added = 0;
	for (unsigned i = 0; i < 5000; ++i) {
		std::snprintf(name, sizeof(name), "h_a_%u.w3d", i);
		added += list.Add('m', name, i);
	}
	assert(added == A35FirstUseList::Capacity && list.Count() == added && list.Omitted() == 5000 - added);
	assert(Read(copy, list.Write("M01.mix"), "M01.mix") && copy.Count() == added);
	list.Clear();
	for (unsigned i = 0; i < 2000; ++i) {
		std::snprintf(name, sizeof(name), "%055u.w3d", i);
		list.Add('m', name, i);
	}
	assert(list.Omitted() != 0 && list.Count() * 60 <= A35FirstUseList::TextBytes);
	assert(Read(copy, list.Write("M01.mix"), "M01.mix") && copy.Count() == list.Count());
}

static std::string Text(const std::string &path)
{
	std::ifstream in(path);
	std::stringstream all;
	all << in.rdbuf();
	return all.str();
}

int main(int, char **argv)
{
	Table();
	const std::string folder = std::string(argv[1]) + "/cache", path = folder + "/M13.first-use";
	A35FirstUseRecorder &recorder = A35FirstUseRecorder::Get();
	{
		A35RecordingAssetManager session;
		session.archive = {"a.w3d"};
		static_cast<WW3DAssetManager &>(session).Load_3D_Assets("a.w3d");
	}
	A35RecordingAssetManager assets;
	WW3DAssetManager &game = assets;
	const auto always = [] { return true; };
	assets.archive = {"screen.w3d", "a.w3d", "b.w3d", "c.w3d", "f_gm.w3d"};
	FileClass there, absent;
	absent.there = false;

	// What an earlier session had loaded went with its asset manager.
	assert(!recorder.Begin("M13.mix", folder.c_str()));
	std::ofstream(path) << "RVFIRST1 M13.mix\nm 5 a.w3d\nEND 1\n";
	assert(recorder.Begin("M13.mix", folder.c_str()));
	assert(recorder.Prepare_Models(always).loaded == 1);
	game.Free_Assets();
	std::remove(path.c_str());

	// First game: nothing known, the loading screen's own loads are not noted.
	assert(!recorder.Begin("M13.mix", folder.c_str()));
	game.Load_3D_Assets("screen.w3d");
	recorder.Sound_File("menu.wav", &there);
	assert(recorder.Prepare_Models(always).named == 0 && recorder.Save() == 0 && Text(path).empty());
	recorder.Playing(true);
	game.Load_3D_Assets("a.w3d");
	game.Load_3D_Assets("none.w3d");
	game.Load_3D_Assets("..\\b.w3d");
	recorder.Sound_File("bang.wav", &there);
	recorder.Sound_File("absent.wav", &absent);
	recorder.Sound_File("music.mp3", &there);
	recorder.Sound_File("null.wav", nullptr);
	std::thread([&] { recorder.Sound_File("other_thread.wav", &there); }).join();
	recorder.Playing(false);
	game.Load_3D_Assets("c.w3d");
	assert(recorder.Noted() == 2 && Text(path).empty());
	assert(recorder.Save() == 2 && recorder.Save() == 0);
	assert(Text(path + ".new").empty());

	// Next game: the listed model is read before play, a vanished one leaves.
	game.Free_Assets();
	std::ofstream(path) << "RVFIRST1 M13.mix\nm 5 a.w3d\nm 9 gone.w3d\ns 0 bang.wav\nm 7 screen.w3d\nEND 4\n";
	assert(recorder.Begin("M13.mix", folder.c_str()) && recorder.List().Count() == 4);
	game.Load_3D_Assets("screen.w3d");
	const unsigned reads = assets.reads;
	unsigned asked = 0;
	A35FirstUseRecorder::Prepared result = recorder.Prepare_Models([&] { return ++asked < 2; });
	assert(result.named == 3 && result.missing == 1 && result.present == 1 && result.loaded == 0 && result.stopped);
	assert(recorder.List().Count() == 3);
	result = recorder.Prepare_Models(always);
	assert(result.named == 2 && result.loaded == 1 && result.present == 1 && result.missing == 0 && !result.stopped);
	assert(assets.reads == reads + 2 && recorder.Prepare_Models(always).present == 2);
	std::string sounds;
	recorder.For_Each_Sound([&](const char *name) { sounds += name; });
	assert(sounds == "bang.wav");
	recorder.Playing(true);
	recorder.Sound_File("bang.wav", &there);
	assert(recorder.Noted() == 0 && recorder.Unsaved() && recorder.Save() == 3 && !recorder.Unsaved());
	assert(Text(path).find("gone") == std::string::npos && recorder.Save() == 0);

	// Test help: weapons in hand are left out from then on.
	recorder.Playing(true);
	recorder.Weapons_Handed_Out();
	game.Load_3D_Assets("f_gm.w3d");
	game.Load_3D_Assets("c.w3d");
	assert(recorder.Noted() == 1 && recorder.Save() == 4);
	assert(Text(path).find("c.w3d") != std::string::npos && Text(path).find("f_gm") == std::string::npos);

	// A card that takes no file: the list stays unsaved and the old file whole.
	const std::string kept = Text(path);
	assert(mkdir((path + ".new").c_str(), 0777) == 0);
	recorder.Playing(true);
	recorder.Sound_File("late.wav", &there);
	assert(recorder.Save() == 0 && recorder.Unsaved() && Text(path) == kept);
	(void)rmdir((path + ".new").c_str()); // the failed save may have removed it
	assert(recorder.Save() == 5 && !recorder.Unsaved());

	// No folder, no recorder. A damaged file is replaced by the next one.
	assert(!recorder.Begin("C&C_Field.mix", nullptr));
	recorder.Playing(true);
	game.Load_3D_Assets("b.w3d");
	assert(recorder.Noted() == 0 && recorder.Save() == 0);
	std::ofstream(path) << "RVFIRST1 M13.mix\nm 5 a.w3d\n";
	assert(!recorder.Begin("M13.mix", folder.c_str()) && recorder.List().Count() == 0);
	recorder.Playing(true);
	recorder.Sound_File("new.wav", &there);
	assert(recorder.Save() == 1 && Text(path) == "RVFIRST1 M13.mix\ns 0 new.wav\nEND 1\n");
	return 0;
}
"""


class FirstUseListTests(unittest.TestCase):
    def test_table_file_and_recorder(self):
        with tempfile.TemporaryDirectory() as folder:
            for name, text in STUBS.items():
                (Path(folder) / name).write_text(text)
            source = Path(folder) / "test.cpp"
            source.write_text(MAIN)
            subprocess.run(["g++", "-std=c++17", "-g", "-UNDEBUG", "-fsanitize=address,undefined", "-Wall",
                            "-Wextra", "-Werror", "-pthread", "-I" + folder, "-I" + str(ROOT / "port/platform"),
                            "-I" + str(ROOT / "port/filesystem"), str(source), "-o", folder + "/test"], check=True)
            subprocess.run([folder + "/test", folder], check=True)

    def test_nothing_is_written_while_a_frame_runs(self):
        text = RUNTIME.read_text(encoding="latin1")
        loop = text[text.index("\t\t\twhile (true) {\n\t\t\t\tA35FirstUseRecorder::Get().Playing(false);"):]
        begin = loop.index("A35FirstUseRecorder::Get().Playing(!combat_mode->Is_Suspended());")
        self.assertLess(loop.index("const uint64_t frame_begin ="), begin)
        self.assertLess(begin, loop.index("A31_Interactive_Run_Simulation_Frame();"))
        self.assertEqual(text.count("Get().Playing("), 2)
        # Pause, death, resume, the end of the mission, a restart and the way out.
        reasons = re.findall(r"Save_Noted_First_Use\(([^)]*)\);", text)
        self.assertEqual(sorted(reasons), ['"level_end"', '"mission_won"', '"pause"', '"restart"', '"resume"',
                                           'death_dialog ? "death" : "pause"'])
        # Both transitions reset the in-memory FPS window before the cache write.
        # Keep the write inside its transition guard, independent of indentation.
        for guard, reason in (("!was_suspended && is_suspended", "pause"),
                              ("Consume_Power_Resume(result.frames)", "resume")):
            with self.subTest(reason=reason):
                block = loop.split("if (" + guard + ") {", 1)[1].split("}", 1)[0]
                self.assertEqual([line.strip() for line in block.splitlines() if line.strip()][:2], [
                    "if (fps) fps->counter = RenegadeGameplayFPS::Counter();",
                    'Save_Noted_First_Use("' + reason + '");',
                ])
        self.assertLess(text.index('Save_Noted_First_Use("level_end");'), text.index("CombatManager::Unload_Level();"))

    def test_noted_sounds_come_first(self):
        plan = (ROOT / "port/platform/a35_level_sound_plan.h").read_text()
        # What surely sounds in the first frame, then what earlier games asked for.
        self.assertIn("enum Group : unsigned char { Start, Noted, Scripts,", plan)
        collect = plan[plan.index("void Collect("):]
        collect = collect[:collect.index("\n\t}\n")]
        # The retail test in test_audio_sound_ends exercises this order in the
        # engine. Check that all input sources are present before promotion.
        self.assertTrue(collect.index("Add_Presets(files, \"surfaceeffects.ini\", false, Surfaces);")
                        < collect.index("Add_File(A35PlannedSound{ noted[i], false, Noted });")
                        < collect.index("if (sound.group == Start) continue;") < collect.index("sound.group = Noted;")
                        < collect.index("std::stable_sort("))
        text = RUNTIME.read_text(encoding="latin1")
        clear = text.index('\t\tsounds->foresight.Clear();\n\t\tLog_Stuck_Sound_Reader(sounds->foresight, "level_start");\n\t}\n\tRenegade_Sound_Arrivals_Set_Mode(RENEGADE_SOUNDS_LOADING);\n'
                           '\tIndex_Sounds((std::string("Data\\\\") + archive).c_str());\n\tconst RenegadeResolvedPath first_use')
        self.assertLess(clear, text.index("sounds->foresight.plan.Add_Noted(name);"))
        self.assertLess(text.index("A35FirstUseRecorder::Get().Begin(archive,"), text.index("sounds->foresight.plan.Add_Noted(name);"))

    def test_the_loading_screen_reads_and_prepares_it(self):
        text = RUNTIME.read_text(encoding="latin1")
        body = text[text.index("void Prepare_Original_Level_Loading_Resources(A31VitaLoadingPresenter &presenter,\n"):]
        read = body.index("A35FirstUseRecorder::Get().Begin(archive,")
        self.assertIn('Renegade_Resolve_Path(kVitaRoots, "user/cache", RENEGADE_PATH_WRITE)', body)
        self.assertIn("(campaign || tutorial_mode != 0U) && first_use.success ? first_use.physical : NULL", body)
        shipped = body.index("Warm_Recorded_First_Use(presenter, label, archive);")
        noted = body.index("Warm_Noted_First_Use(presenter, label);")
        self.assertTrue(read < shipped < noted < body.index("Warm_Original_Campaign_Referenced_Textures(presenter, label);"))
        warm = text[text.index("static void Warm_Noted_First_Use("):]
        warm = warm[:warm.index("\n}\n")]
        self.assertIn("< 1500000ULL && !Level_Preload_Memory_Floor_Reached()", warm)
        self.assertIn("asset_manager = new A35RecordingAssetManager;", text)
        self.assertEqual(text.count("new WW3DAssetManager"), 0)
        factory = text[text.index("class A31AudioFileFactoryClass final"):]
        factory = factory[:factory.index("\n};\n")]
        self.assertLess(factory.index("foresight.ahead.Get("), factory.index("Sound_File(stripped.Peek_Buffer(), file)"))


if __name__ == "__main__":
    unittest.main()
