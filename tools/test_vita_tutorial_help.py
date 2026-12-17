from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class TutorialHelpTests(unittest.TestCase):
    def test_platform_hints_and_translation_fallback(self):
        program = r'''
#include "renegade_vita_tutorial_help.h"
#include <cassert>
#include <cstring>
int main() {
    const int weapons[] = {8275, 8276, 8380, 8382, 8383, 8384};
    for (int id : weapons) {
        const char *text = Renegade_Vita_Tutorial_Help(id, 0);
        assert(text && std::strstr(text, "D-pad Left/Right"));
        assert(!Renegade_Vita_Tutorial_Help(id, 1));
    }
    assert(std::strstr(Renegade_Vita_Tutorial_Help(8372, 0), "Circle"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(8374, 0), "Cross"));
    // M01 and the tutorial have distinct IDs for the same English prompt.
    for (int id : {8271, 8373}) {
        const char *text = Renegade_Vita_Tutorial_Help(id, 0);
        assert(text && std::strcmp(text, "Press Triangle to use ladders.") == 0);
        assert(!Renegade_Vita_Tutorial_Help(id, 1));
    }
    for (int id : {8375, 8287, 8290})
        assert(std::strstr(Renegade_Vita_Tutorial_Help(id, 0), "Triangle"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(8272, 0), "Start: EVA"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(MX0_HELPTEXT_01, 0), "right stick"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(MX0_HELPTEXT_02, 0), "left stick"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(MX0_HELPTEXT_03, 0), "Start"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(MX0_HELPTEXT_04, 0), "R to fire"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_M01DSGN_DSGN0516I1DSGN_TXT, 0), "Objectives"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_M01DSGN_DSGN0517I1DSGN_TXT, 0), "Map"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_M01DSGN_DSGN0520I1DSGN_TXT, 0), "D-pad Left/Right"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_M01DSGN_DSGN0521I1DSGN_TXT, 0), "Press L"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_M01DSGN_DSGN0522I1DSGN_TXT, 0), "D-pad Up/Down"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_M01DSGN_DSGN0523I1DSGN_TXT, 0), "Press R"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_M01DSGN_DSGN0524I1DSGN_TXT, 0), "Press L"));
    for (int id : {8576, 8577, 8578, 8579, 8273, 8274, 8277, 8279, 8280, 8281, 8282})
        assert(!Renegade_Vita_Tutorial_Help(id, 1));
    const char *ladder = Renegade_Vita_Tutorial_Help(IDS_MTUDSGN_DSGN0049I1GCLS_TXT, 0);
    assert(ladder && std::strstr(ladder, "climb a ladder") && std::strstr(ladder, "Triangle"));
    assert(!std::strstr(ladder, "keyboard") && !std::strstr(ladder, "Action key"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_MTUDSGN_DSGN0050I1GCLS_TXT, 0), "left stick"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_MTUDSGN_DSGN0060I1GCLS_TXT, 0), "Start"));
    assert(!Renegade_Vita_Tutorial_Help(IDS_MTUDSGN_DSGN0049I1GCLS_TXT, 1));
    for (int id : {4375, 4379, 5631, 7618, 8286, 8387, 8566, 8567, 9797}) {
        const char *hint = Renegade_Vita_Tutorial_Help(id, 0);
        assert(hint && std::strstr(hint, "Triangle"));
        assert(!Renegade_Vita_Tutorial_Help(id, 1));
    }
    assert(std::strstr(Renegade_Vita_Tutorial_Help(8285, 0), "Select + Square"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(9792, 0), "RIGHT STICK"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(9794, 0), "LEFT STICK"));
    assert(std::strstr(Renegade_Vita_Tutorial_Help(IDS_MTUDSGN_DSGN0011I1GCLS_TXT, 0), "PSTV R3"));
    for (int id : {0, -1, 8376, 8381, 999999})
        assert(!Renegade_Vita_Tutorial_Help(id, 0));
}
'''
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "test.cpp"
            exe = Path(folder) / "test"
            source.write_text(program)
            built = subprocess.run(["g++", "-std=c++11", "-include", "initializer_list",
                "-I", str(ROOT / "port/platform"), "-I", str(ROOT / "staging/combat"),
                str(source), "-o", str(exe)], capture_output=True, text=True)
            self.assertEqual(built.returncode, 0, built.stderr)
            subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    unittest.main()
