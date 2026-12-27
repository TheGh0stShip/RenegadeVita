from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.request_tutorial_checkpoint import queue_request
from tools.test_win32_time_compat import main as run_win32_time_compat_test


class DevelopmentCheckpointTests(unittest.TestCase):
    def test_win32_filetime_conversion_avoids_vita_rtc_boundary(self):
        self.assertEqual(run_win32_time_compat_test(), 0)

    def test_runtime_reactivates_only_the_unique_saved_player_before_admission(self):
        root = Path(__file__).resolve().parents[1]
        runtime = (root / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        start = runtime.index("// WWSaveLoad restores the player/star links")
        end = runtime.index("result.player_created =", start)
        checkpoint = runtime[start:end]
        activate = checkpoint.index("local_player = cGod::Create_Player")
        for guard in (
            "local_player == NULL && cPlayerManager::Count() == 0",
            "saved_node->Next() == NULL",
            "saved_player == NULL || saved_player->Is_Active()",
            "saved_player->Get_Id() != cNetwork::Get_My_Id()",
            "saved_player->Get_GameObj() != restored_star",
            "restored_star->Get_Player_Data() != saved_player",
            "cPlayerManager::Find_Inactive_Player(saved_player->Get_Name()) != saved_player",
        ):
            self.assertLess(checkpoint.index(guard), activate)
        self.assertIn("saved_player->Get_Name(), -1, 0", checkpoint)
        self.assertGreater(checkpoint.index("local_player != saved_player"), activate)
        self.assertGreater(checkpoint.index("FAIL restored local player/star identity"), activate)
        self.assertNotIn("Set_Is_Active(", checkpoint)
        self.assertNotIn("Create_Commando(", checkpoint)

    def test_native_parser(self):
        root = Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "parser.cpp"
            executable = Path(directory) / "parser"
            source.write_text(r'''
#include "a31_development_checkpoint.h"
#include <assert.h>
int main() {
    char output[96];
    const char *valid[] = {"RVCP1 quicksave.sav\n", "RVCP1 M00-1_OK.SAV\r\n"};
    for (auto value : valid) {
        assert(A31DevelopmentCheckpoint::Parse(value, strlen(value), output, sizeof(output)));
        assert(strncmp(output, "save/", 5) == 0);
    }
    const char *bad[] = {"", "RVCP1 a.sav", "RVCP2 a.sav\n", "RVCP1 ../a.sav\n",
        "RVCP1 /a.sav\n", "RVCP1 a/b.sav\n", "RVCP1 a\\b.sav\n", "RVCP1 a:s.sav\n",
        "RVCP1 .sav\n", "RVCP1 _a.sav\n", "RVCP1 a.sav\nextra", "RVCP1 a.sav \n",
        "RVCP1 a.sav\n\n", "RVCP1 a.sav\r\r\n", "RVCP1 a.txt\n", "RVCP1 a b.sav\n"};
    for (auto value : bad) {
        assert(!A31DevelopmentCheckpoint::Parse(value, strlen(value), output, sizeof(output)));
        assert(output[0] == 0);
    }
    assert(!A31DevelopmentCheckpoint::Parse(valid[0], strlen(valid[0]), output, 5));
    assert(!A31DevelopmentCheckpoint::Parse(NULL, 12, output, sizeof(output)));
    assert(!A31DevelopmentCheckpoint::Parse(valid[0], strlen(valid[0]), NULL, 0));
    // RVTC1 sticky tutorial request: same slot grammar, distinct prefix.
    const char *sticky[] = {"RVTC1 rv_cp_m00-gunner.sav\n", "RVTC1 M00-1_OK.SAV\r\n"};
    for (auto value : sticky) {
        assert(A31DevelopmentCheckpoint::Parse_Tutorial_Sticky(value, strlen(value), output, sizeof(output)));
        assert(strncmp(output, "save/", 5) == 0);
        assert(!A31DevelopmentCheckpoint::Parse(value, strlen(value), output, sizeof(output)));
    }
    for (auto value : valid) {
        assert(!A31DevelopmentCheckpoint::Parse_Tutorial_Sticky(value, strlen(value), output, sizeof(output)));
        assert(output[0] == 0);
    }
    const char *bad_sticky[] = {"RVTC1 ../a.sav\n", "RVTC1 a/b.sav\n", "RVTC1 _a.sav\n",
        "RVTC1 a.sav", "RVTC1 a.txt\n", "RVTC2 a.sav\n", "RVTC1 a.sav\nextra"};
    for (auto value : bad_sticky) {
        assert(!A31DevelopmentCheckpoint::Parse_Tutorial_Sticky(value, strlen(value), output, sizeof(output)));
        assert(output[0] == 0);
    }
    assert(!A31DevelopmentCheckpoint::Parse_Tutorial_Sticky(NULL, 12, output, sizeof(output)));
    const char *missions[] = {"RVMS1 M13.mix\n", "RVMS1 M01.mix\r\n", "RVMS1 M00_Tutorial.mix\n"};
    for (auto value : missions) {
        assert(A31DevelopmentCheckpoint::Parse_Mission(value, strlen(value), output, sizeof(output)));
        assert(strcmp(output + strlen(output) - 4, ".mix") == 0);
    }
    const char *pilot[] = {"RVPL1 M13.mix\n", "RVPL1 M01.mix\r\n",
        "RVPL1 M13.mix unassisted\n", "RVPL1 M11.mix unassisted\r\n"};
    for (int i = 0; i < 4; ++i) {
        bool assisted = i >= 2;
        assert(A31DevelopmentCheckpoint::Parse_Campaign_Pilot(pilot[i], strlen(pilot[i]), output, sizeof(output), assisted));
        assert(strncmp(output, pilot[i] + 6, 7) == 0 && output[7] == 0 && assisted == (i < 2));
        assert(!A31DevelopmentCheckpoint::Parse_Mission(pilot[i], strlen(pilot[i]), output, sizeof(output)));
    }
    const char *tutorial[] = {"RVPL1 M00_Tutorial.mix\n", "RVPL1 M00_Tutorial.mix\r\n",
        "RVPL1 M00_Tutorial.mix unassisted\n", "RVPL1 M00_Tutorial.mix unassisted\r\n"};
    for (int i = 0; i < 4; ++i) {
        bool assisted = i >= 2;
        // The caller reads the file into a buffer of this size.
        assert(strlen(tutorial[i]) < A31DevelopmentCheckpoint::PILOT_REQUEST_CAPACITY);
        assert(A31DevelopmentCheckpoint::Parse_Campaign_Pilot(tutorial[i], strlen(tutorial[i]), output, sizeof(output), assisted));
        assert(strcmp(output, "M00_Tutorial.mix") == 0 && assisted == (i < 2));
        assert(!A31DevelopmentCheckpoint::Parse_Campaign_Pilot(tutorial[i], strlen(tutorial[i]), output, 16, assisted));
    }
    const char *bad_pilot[] = {"RVPL1 M13.mix\r unassisted\n", "RVPL1 M13.mix\r\r\n",
        "RVPL1 M00_Tutorial.mix", "RVPL1 M00_Tutorial\n", "RVPL1 M01_Tutorial.mix\n",
        "RVPL1 M00_Tutorial.mix unassisted unassisted\n", "RVPL1  unassisted\n",
        "RVPL1 M13.mix", "RVPL1 M13.mix \n", "RVPL1 M13.mix assisted\n",
        "RVPL1 M13.mix unassisted", "RVPL1 M13.mix unassisted x\n", "RVPL1 M13.mix\nunassisted\n",
        "RVPL1 M13.mix  unassisted\n", "RVPL1 m13.mix\n", "RVPL1 M13.sav\n", "RVPL1 \n", "RVMS1 M13.mix\n"};
    for (auto value : bad_pilot) {
        bool assisted = false;
        assert(!A31DevelopmentCheckpoint::Parse_Campaign_Pilot(value, strlen(value), output, sizeof(output), assisted));
        assert(output[0] == 0);
    }
    const char *bad_missions[] = {"RVMS1 ../M01.mix\n", "RVMS1 M01.sav\n",
        "RVMS1 M01.mix\nextra", "RVMS1 m01.mix\n", "RVMS1 M0x.mix\n",
        "RVMS1 M01.mix\r\r\n", "RVMS1 M01.mix", "RVMS1 M01.mix \n"};
    for (auto value : bad_missions) {
        assert(!A31DevelopmentCheckpoint::Parse_Mission(value, strlen(value), output, sizeof(output)));
        assert(output[0] == 0);
    }
    assert(!A31DevelopmentCheckpoint::Parse_Mission(missions[0], strlen(missions[0]), output, 7));
    assert(A31DevelopmentCheckpoint::Parse_M13_Completion("RVMC1 M13.mix\n", 14));
    assert(!A31DevelopmentCheckpoint::Parse_M13_Completion("RVMC1 M01.mix\n", 14));
    assert(!A31DevelopmentCheckpoint::Parse_M13_Completion("RVMC1 M13.mix", 13));
    assert(!A31DevelopmentCheckpoint::Parse_M13_Completion(NULL, 14));
    assert(A31DevelopmentCheckpoint::Parse_M13_Death("RVMD1 M13.mix\n", 14));
    assert(!A31DevelopmentCheckpoint::Parse_M13_Death("RVMD1 M01.mix\n", 14));
    assert(!A31DevelopmentCheckpoint::Parse_M13_Death("RVMD1 M13.mix", 13));
}
''')
            subprocess.run(["c++", "-std=c++11", "-Wall", "-Wextra", "-Werror",
                            "-I", str(root / "port/platform"), str(source), "-o", str(executable)],
                           check=True, capture_output=True, text=True)
            subprocess.run([str(executable)], check=True)

    def test_queue_preserves_save_and_existing_request(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "save").mkdir()
            save = root / "save/quicksave.sav"
            save.write_bytes(b"fixture only, not a valid game save")
            original = save.read_bytes()
            record = queue_request(root, save.name, root / "receipt.json")
            self.assertFalse(record["reload_proven"])
            self.assertEqual(record["native_original_save_validation"],
                             "required at consumption")
            self.assertEqual(save.read_bytes(), original)
            request = root / "config/dev-checkpoint-launch-v1.txt"
            self.assertEqual(request.read_bytes(), b"RVCP1 quicksave.sav\n")
            with self.assertRaises(FileExistsError):
                queue_request(root, save.name, root / "another-receipt.json")
            self.assertEqual(request.read_bytes(), b"RVCP1 quicksave.sav\n")

    def test_bad_names_and_missing_save_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for slot in ("../a.sav", "a/b.sav", "_a.sav", "a.sav\n", "a" * 65 + ".sav", "missing.sav"):
                with self.subTest(slot=slot), self.assertRaises(ValueError):
                    queue_request(root, slot, root / "receipt.json")
            self.assertFalse((root / "config").exists())

    def test_symlink_save_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "save").mkdir()
            (root / "outside").write_bytes(b"unchanged")
            (root / "save/a.sav").symlink_to(root / "outside")
            with self.assertRaises(ValueError):
                queue_request(root, "a.sav", root / "receipt.json")


if __name__ == "__main__":
    unittest.main()
