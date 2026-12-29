"""Exercise the original menu, page and sound methods on quit and resume."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools.original_owner_source_replay import replay_to_patch

ROOT = Path(__file__).resolve().parents[1]


def method(text, signature):
    start = text.index(signature)
    return text[start:text.index('\n}', start) + 2]


def fixture(directory):
    for component, name in [('commando', 'gamemenu.cpp'), ('wwaudio', 'WWAudio.h')]:
        target = ('commando-beta-gamemenu-preferences.patch' if component == 'commando'
                  else 'wwaudio-eva-quit.patch')
        replay_to_patch(directory, component, (name,), target)
        if (directory / name).read_bytes() != (ROOT / 'staging' / component / name).read_bytes():
            raise AssertionError(name + ' differs from canonical staging')
    header = (directory / 'WWAudio.h').read_text(encoding='latin1')
    start = header.index('void Finish_Menu_Sound_Page')
    finish = header[start:header.index('\n\t}', start) + 3]
    audio = (ROOT / 'staging/wwaudio/WWAudio.cpp').read_text(encoding='latin1')
    sound = (ROOT / 'staging/wwaudio/AudibleSound.cpp').read_text(encoding='latin1')
    menu = (directory / 'gamemenu.cpp').read_text(encoding='latin1')
    return '\n'.join([
        MODEL.replace('/* FINISH */', finish),
        *(method(sound, 'bool\nAudibleSoundClass::' + name + ' (')
          for name in ('Pause', 'Resume', 'Stop')),
        *(method(audio, 'void\nWWAudioClass::' + name)
          for name in ('Set_Active_Sound_Page (', 'Push_Active_Sound_Page (',
                       'Pop_Active_Sound_Page (', 'Flush_Playlist (SOUND_PAGE',
                       'Free_Completed_Sounds (', 'Reprioritize_Playlist (')),
        method(audio, 'bool\nWWAudioClass::Remove_From_Playlist ('),
        'void ' + method(menu, 'MenuGameModeClass2::Deactivate ('),
        CASES,
    ])


MODEL = r"""
#include <cassert>
#include <cstdint>
#include <vector>
#define WWMEMLOG(x)
#define WWASSERT assert
#define REF_PTR_RELEASE(p) do { assert((p)->refs == 1); --(p)->refs; (p)=nullptr; } while(0)
#define TIMEGETTIME() 2300
#define INFINITE_LOOPS -1
#define RENEGADE_VITA_PORT 1
struct MMSLockClass {};
struct A4FrontendTrace {
    bool menu_loop_active=true, pause_loop_active=true, terminal_dialog_active=false;
    bool reload_requested=false, replay_requested=false, exit_requested=true;
    int exit_code=0;
} trace;
bool A4_Frontend_Exit_Requested(){ return trace.exit_requested; }
A4FrontendTrace A4_Frontend_Get_Trace(){ return trace; }
bool IS_SOLOPLAY, IS_MISSION;
struct GameModeClass {
    bool suspended=true, inactive=false;
    bool Is_Suspended(){ return suspended; }
    void Deactivate(){ inactive=true; }
} combat;
struct GameModeManager {
    static GameModeClass *Find(const char *){ return present ? &combat : nullptr; }
    static inline bool present=true;
};
struct MenuGameModeClass2 : GameModeClass { void Deactivate(); };
struct DialogMgrClass { static void Flush_Dialogs(); };
template<class T> struct List : std::vector<T> {
    int Count() const { return int(this->size()); }
    void Add(T x){ this->push_back(x); }
    void Delete(int i){ this->erase(this->begin()+i); }
    void Reset_Active(){ this->clear(); }
    void Delete_All(){ this->clear(); }
};
struct Handle {
    int starts=0, stops=0;
    void Start_Sample(){ ++starts; }
    void Stop_Sample(){ ++stops; }
};
struct Logical { bool Is_Single_Shot(){return true;} void Remove_From_Scene(){} };
struct AudibleSoundClass {
    enum State { STATE_PLAYING, STATE_PAUSED, STATE_STOPPED };
    State m_State=STATE_PLAYING;
    int m_CurrentPosition=0,m_Timestamp=100,m_VirtualChannel=0,refs=1;
    int allocations=0,seeks=0,ends=0,removals=0,loops=1;
    Logical *m_LogicalSound=nullptr;
    Handle handle, *m_SoundHandle=&handle;
    bool Pause(); bool Resume(); bool Stop(bool remove=true);
    void Allocate_Miles_Handle(){ ++allocations; m_SoundHandle=&handle; }
    void Free_Miles_Handle(){ m_SoundHandle=nullptr; }
    void Seek(int pos){ assert(pos==2200); ++seeks; }
    State Get_State(){ return m_State; }
    int Get_Loop_Count(){return loops;}
    void Remove_From_Scene(){ ++removals; }
    Handle *Get_Miles_Handle(){ return m_SoundHandle; }
    bool Is_Sound_Culled(){ return false; }
    float Get_Priority(){ return 1.0f; }
};
using uint32=uint32_t;
using LPFNEOSCALLBACK=void (*)(AudibleSoundClass *,uint32);
struct Callbacks {
    int Count(){ return 1; }
    LPFNEOSCALLBACK Get_Callback(int, uint32 *){
        return [](AudibleSoundClass *s,uint32){ ++s->ends; };
    }
};
struct WWAudioClass {
    enum SOUND_PAGE { PAGE_PRIMARY, PAGE_SECONDARY, PAGE_COUNT };
    SOUND_PAGE m_CurrPage=PAGE_PRIMARY;
    List<SOUND_PAGE> m_PageStack;
    List<AudibleSoundClass *> m_Playlist[PAGE_COUNT],m_CompletedSounds;
    Callbacks m_EOSCallbackList;
    static inline WWAudioClass *instance;
    static WWAudioClass *Get_Instance(){return instance;}
    bool Remove_From_Playlist(AudibleSoundClass *);
    void Release_Virtual_Channel(AudibleSoundClass *,int){}
    void Reprioritize_Playlist();
    void Set_Active_Sound_Page(SOUND_PAGE);
    void Push_Active_Sound_Page(SOUND_PAGE);
    void Pop_Active_Sound_Page();
    void Flush_Playlist(SOUND_PAGE);
    void Free_Completed_Sounds();
    /* FINISH */
};
static int closed;
void DialogMgrClass::Flush_Dialogs(){
    ++closed;
    if (auto *a=WWAudioClass::instance) {
        assert(a->m_CurrPage==a->PAGE_PRIMARY);
        assert(a->m_Playlist[a->PAGE_SECONDARY].empty());
    }
}
"""

CASES = r"""
int main(){
    for (int mode=0;mode<14;++mode) {
        WWAudioClass a;
        WWAudioClass::instance=&a;
        MenuGameModeClass2 menu;
        AudibleSoundClass game[14],click;
        game[0].loops=INFINITE_LOOPS;
        for(auto &s:game) a.m_Playlist[a.PAGE_PRIMARY].Add(&s);
        a.Set_Active_Sound_Page(a.PAGE_SECONDARY);
        for(auto &s:game) assert(s.m_State==s.STATE_PAUSED && !s.m_SoundHandle);
        a.m_Playlist[a.PAGE_SECONDARY].Add(&click);
        trace={}; combat={}; GameModeManager::present=IS_SOLOPLAY=IS_MISSION=true;
        switch(mode){
            case 1: trace.exit_requested=false; break;
            case 2: trace.reload_requested=true; break;
            case 3: trace.replay_requested=true; break;
            case 4: trace.terminal_dialog_active=true; break;
            case 5: trace.pause_loop_active=false; break;
            case 6: trace.menu_loop_active=false; break;
            case 7: trace.exit_code=1; break;
            case 8: IS_SOLOPLAY=false; break;
            case 9: IS_MISSION=false; break;
            case 10: combat.suspended=false; break;
            case 11: GameModeManager::present=false; break;
            case 12: a.Set_Active_Sound_Page(a.PAGE_PRIMARY); break;
            case 13: trace.exit_requested=false; trace.reload_requested=true; break;
        }
        menu.Deactivate();
        assert(closed==mode+1 && menu.inactive);
        assert(click.refs==0 && click.ends==1 && click.removals==1);
        assert(a.m_Playlist[a.PAGE_PRIMARY].Count()==14);
        a.Push_Active_Sound_Page(a.PAGE_PRIMARY);
        for (auto &s:game){
            const bool quit=(mode==0 && !RENEGADE_VITA_M00_DEMO);
            assert(s.m_State==(quit ? s.STATE_PAUSED : s.STATE_PLAYING));
            assert(s.handle.starts==int(!quit) && s.seeks==int(!quit));
            assert(s.allocations==int(!quit) && s.refs==1 && s.ends==0);
        }
        assert(game[0].Stop());
        a.Flush_Playlist(a.PAGE_PRIMARY);
        a.Pop_Active_Sound_Page();
        for(auto &s:game){
            assert(s.refs==0 && s.m_State==s.STATE_STOPPED && !s.m_SoundHandle);
            assert(s.ends==int(s.loops!=INFINITE_LOOPS));
        }
        assert(a.m_CompletedSounds.empty() && a.m_PageStack.empty());
    }
    WWAudioClass::instance=nullptr;
    MenuGameModeClass2 menu; menu.Deactivate();
    assert(menu.inactive && closed==15);
}
"""


class EvaAudioHandoff(unittest.TestCase):
    def test_quit_keeps_paused_voices_until_original_release(self):
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            source = fixture(directory)
            for demo in (0, 1):
                with self.subTest(demo=demo):
                    subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-fno-omit-frame-pointer',
                                    '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                                    '-no-pie', '-DRENEGADE_A4_ORIGINAL_FRONTEND=1',
                                    f'-DRENEGADE_VITA_M00_DEMO={demo}', '-x', 'c++', '-',
                                    '-o', 'test'], input=source, text=True, check=True, cwd=directory)
                    subprocess.run(['./test'], check=True, cwd=directory, timeout=15)
