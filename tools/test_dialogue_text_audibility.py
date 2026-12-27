"""Run the original Say_Dynamic_Dialogue against audible and inaudible speakers.

The engine writes a spoken line in the message window only when the sound it
just placed at the speaker is not culled, that is, when the listener is inside
the drop-off radius. Lines without a speaker, or without a sound, are shown.
"""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.original_owner_source_replay import ROOT, replay_to_patch
from tools.renegade_patch_inventory import load_inventory


def last_owner_patch():
    last = None
    for entry in load_inventory(ROOT)['patches']:
        if entry['stage_directory'] == 'combat' and \
                b'\n--- a/soldier.cpp' in b'\n' + (ROOT / entry['path']).read_bytes():
            last = Path(entry['path']).name
    return last


FIXTURE = r"""
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>
using std::max;
typedef wchar_t WCHAR;
#define RENEGADE_VITA_PORT 1
#define REF_PTR_RELEASE(x) { if (x) (x)->Release_Ref(); (x) = NULL; }
struct Vector3 { Vector3(float, float, float) {} };
struct Matrix3D {};
static bool in_range, sound_loads;
static int live_sounds, played, added;
struct AudibleSoundClass {
    int refs = 1; bool culled = true;
    AudibleSoundClass() { ++live_sounds; }
    ~AudibleSoundClass() { --live_sounds; }
    float Get_Duration() { return 7000.0F; }
    void Add_Ref() { ++refs; }
    void Release_Ref() { if (!--refs) delete this; }
    void Set_Transform(const Matrix3D &) {}
    void Add_To_Scene() { ++added; culled = !in_range; }
    bool Is_Sound_Culled() const { return culled; }
    void Play() { ++played; }
    void Stop() {}
    void Remove_From_Scene() {}
};
struct WWAudioClass {
    static WWAudioClass *Get_Instance() { static WWAudioClass audio; return &audio; }
    AudibleSoundClass *Create_Sound(int id) {
        assert(id > 0);
        return sound_loads ? new AudibleSoundClass : NULL;
    }
};
struct TDBObjClass {
    const WCHAR *text; int sound;
    const WCHAR *Get_String() { return text; }
    const char *Get_English_String() { return ""; }
    unsigned Get_Sound_ID() { return sound; }
    const char *Get_Animation_Name() { return ""; }
};
static TDBObjClass line;
static unsigned language;
struct TranslateDBClass {
    enum { LANGID_ENGLISH = 0 };
    static TDBObjClass *Find_Object(int id) { return id ? &line : NULL; }
    static unsigned Get_Current_Language() { return language; }
};
struct WideStringClass : std::wstring {
    void Convert_From(const char *text) { assign(text, text + strlen(text)); }
    operator const WCHAR *() const { return c_str(); }
};
static bool pstv;
bool Renegade_Vita_Is_PSTV() { return pstv; }
struct SoldierGameObj;
struct MessageWindow {
    std::vector<std::wstring> lines; float duration = 0;
    void Add_Message(const WCHAR *s, const Vector3 &, SoldierGameObj *, float d) {
        lines.push_back(s); duration = d;
    }
};
static MessageWindow window;
struct CombatManager { static MessageWindow *Get_Message_Window() { return &window; } };
struct HAnimClass {};
struct HTreeClass { const char *Get_Name() const { return ""; } };
struct StringClass : std::string {
    using std::string::operator=;
    operator const char *() const { return c_str(); }
};
struct RenderObjClass {
    enum { ANIM_MODE_ONCE };
    const HTreeClass *Get_HTree() { return NULL; }
    void Set_Animation(HAnimClass *, int, int) {}
};
struct WW3DAssetManager {
    static WW3DAssetManager *Get_Instance() { return NULL; }
    HAnimClass *Get_HAnim(const char *) { return NULL; }
};
struct SpeechAnimClass : HAnimClass { bool Generate_Animation(const char *, float) { return false; } };
struct SoldierGameObj {
    AudibleSoundClass *CurrentSpeech = NULL;
    RenderObjClass *HeadModel = NULL;
    SpeechAnimClass *SpeechAnim = NULL;
    float GenerateIdleFacialAnimTimer = 0;
    int Get_ID() const { return 1; }
    Matrix3D Get_Transform() { return Matrix3D(); }
    void Stop_Current_Speech() { REF_PTR_RELEASE(CurrentSpeech); }
    static float Say_Dynamic_Dialogue(int, SoldierGameObj * = NULL, AudibleSoundClass ** = NULL);
};
"""

CHECK = r"""
static size_t shown(const WCHAR *text, int sound, bool loads, bool audible, SoldierGameObj *speaker, int id = 5) {
    line = {text, sound};
    sound_loads = loads; in_range = audible;
    window.lines.clear();
    const float seconds = SoldierGameObj::Say_Dynamic_Dialogue(id, speaker);
    // The conversation is timed by the line whether or not it is heard.
    assert(seconds == (sound && loads ? 7.0F : 2.0F));
    return window.lines.size();
}
int main() {
    SoldierGameObj speaker;
    assert(shown(L"near", 10, true, true, &speaker) == 1);
    assert(window.lines[0] == L"near" && window.duration == 7.0F);
    assert(shown(L"far", 10, true, false, &speaker) == 0);   // out of earshot
    assert(added == 2 && speaker.CurrentSpeech);             // it still plays in the scene
    assert(shown(L"radio", 10, true, false, NULL) == 1 && played == 1);
    assert(shown(L"no sound", 0, true, false, &speaker) == 1);
    assert(shown(L"not loaded", 10, false, false, &speaker) == 1 && !speaker.CurrentSpeech);
    assert(shown(L"//comment", 10, true, true, &speaker) == 0);
    assert(shown(L"", 10, true, true, &speaker) == 0);
    // A lesson that retail only speaks gets its text, also at the usual
    // distance only, and a line that names a PC control names the pad.
    const int spoken = IDS_MTUDSGN_DSGN0001I1GCLS_TXT, jump = IDS_MTUDSGN_DSGN0046I1GCLS_TXT;
    assert(!Renegade_Vita_Tutorial_Help(spoken, 0, false));
    assert(shown(L"//Follow me\n", 10, true, true, &speaker, spoken) == 1 && window.lines[0] == L"Follow me.");
    assert(shown(L"//Follow me", 10, true, false, &speaker, spoken) == 0);
    assert(shown(L"//Press the jump key", 10, true, true, &speaker, jump) == 1 && window.lines[0] == L"Press Cross to jump.");
    const int fire = IDS_MTUDSGN_DSGN0165I1GSRS_TXT;
    assert(shown(L"//Press fire", 10, true, true, &speaker, fire) == 1 && window.lines[0] == L"Aim at a target and press R to fire.");
    pstv = true;
    assert(shown(L"//Press fire", 10, true, true, &speaker, fire) == 1 && window.lines[0] == L"Aim at a target and press R1 to fire.");
    // Another language has no such texts: retail decides.
    language = 1;
    assert(shown(L"//Folgen Sie mir", 10, true, true, &speaker, spoken) == 0);
    assert(shown(L"//Springen", 10, true, true, &speaker, jump) == 0);
    speaker.Stop_Current_Speech();
    assert(live_sounds == 0);
}
"""


class DialogueTextAudibilityTest(unittest.TestCase):
    def test_line_is_written_only_when_the_speaker_can_be_heard(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            replay_to_patch(root, 'combat', ('soldier.cpp',), last_owner_patch())
            source = (root / 'soldier.cpp').read_text(encoding='latin1')
            start = source.index('float SoldierGameObj::Say_Dynamic_Dialogue')
            body = source[start:source.index('\n}', start) + 2]
            cpp = root / 'dialogue.cpp'
            cpp.write_text(FIXTURE + '#include "renegade_vita_tutorial_help.h"\n' + body + CHECK)
            subprocess.run(['g++', '-std=c++17', '-fsanitize=address,undefined',
                            '-I', str(ROOT / 'port/platform'), '-I', str(ROOT / 'staging/combat'),
                            '-fno-sanitize-recover=all', str(cpp), '-o', str(root / 'dialogue')],
                           check=True)
            subprocess.run([str(root / 'dialogue')], check=True, timeout=20)


if __name__ == '__main__':
    unittest.main()
