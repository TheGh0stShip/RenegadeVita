"""Offline probes of the Practice HUD, sight predicate and W3D Hub provider."""
from pathlib import Path
from ctypes.util import find_library
import os
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PORT = ROOT / "port/platform"
COMPAT = ROOT / "port/compatibility/include"


class PracticeDirectory(unittest.TestCase):
    def run_cpp(self, code, *opts):
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "probe.cpp"
            source.write_text(code)
            binary = source.with_suffix("")
            subprocess.run(["g++", "-std=c++17", "-fsanitize=address,undefined",
                            "-I", PORT, source, *opts, "-o", binary], check=True)
            subprocess.run([binary], cwd=tmp, check=True)

    def test_obelisk_power_notifications(self):
        source = (ROOT / "staging/scripts/Toolkit.cpp").read_text(encoding="latin1")
        classes = []
        for name in ("M00_Obelisk_Weapon_CNC", "M00_Obelisk_Weapon"):
            start = source.index("DECLARE_SCRIPT (" + name + ",")
            classes.append(source[start:source.index("\n};", start) + 3])
        self.run_cpp(r'''
#include <cassert>
#include <cmath>
#define DECLARE_SCRIPT(name, args) struct name
#define REGISTER_VARIABLES() void save()
#define SAVE_VARIABLE(field, id)
#define SCRIPT_PLAYERTYPE_NOD 0
struct Vector3 { float X, Y, Z; };
struct GameObject { int id; Vector3 pos; } gun{1,{}}, enemy{2,{40,0,0}}, other{3,{50,0,0}};
struct ActionParamsStruct {
    GameObject *target;
    void Set_Basic(void*, int, int) {}
    void Set_Attack(GameObject *o, float, float, bool) { target = o; }
};
struct Probe {
    int sounds = 0, attacks = 0, resets = 0;
    float charge = 0;
    GameObject *Find_Object(int id) { return id==2 ? &enemy : id==3 ? &other : nullptr; }
    int Get_ID(GameObject *o) { return o->id; }
    Vector3 Get_Position(GameObject *o) { return o->pos; }
    float Get_Distance(Vector3 a, Vector3 b) { return std::abs(a.X-b.X); }
    GameObject *Create_Object(const char*,Vector3) { return nullptr; }
    void Create_Sound(const char*,Vector3,GameObject*) { ++sounds; }
    void Start_Timer(GameObject*,void*,float t,int id) {
        if (id==1) charge=t;
        else { assert(id==2 && t==2.0f); ++resets; }
    }
    void Action_Attack(GameObject*, ActionParamsStruct p) {
        if (p.target != &gun) { assert(p.target == &enemy); ++attacks; }
    }
    void Action_Reset(GameObject*,float) {}
    void Enable_Enemy_Seen(GameObject*,bool) {}
    void Enable_Hibernation(GameObject*,bool) {}
    void Innate_Enable(GameObject*) {}
    void Set_Player_Type(GameObject*,int) {}
    void Set_Is_Rendered(GameObject*,bool) {}
    void Set_Animation_Frame(GameObject*,const char*,int) {}
    void Send_Custom_Event(GameObject*,GameObject*,int,int) {}
} probe, *Commands = &probe;
''' + "\n".join(classes) + r'''
template<class Script> void test(float charge) {
    probe = {};
    Script s;
    s.Created(&gun);
    auto event = [&](int type,int value){ s.Custom(&gun,type,value,&gun); };
    event(2,2);
    for(int i=0;i<7;++i) { event(1,1); event(2,3); }
    assert(probe.sounds==1 && probe.charge==charge);
    s.Timer_Expired(&gun,1);
    assert(probe.attacks==1 && probe.resets==1);
    event(1,1); event(2,3);
    assert(probe.sounds==1);
    s.Timer_Expired(&gun,2);
    event(2,2); event(1,0); event(1,1); event(2,3);
    s.Timer_Expired(&gun,1);
    assert(probe.attacks==1 && probe.sounds==2);
    event(2,2);
    enemy.pos.X=200;
    s.Timer_Expired(&gun,1);
    enemy.pos.X=40;
    event(2,2);
    assert(probe.sounds==4 && probe.attacks==1);
}
int main() { test<M00_Obelisk_Weapon_CNC>(2.0f); test<M00_Obelisk_Weapon>(2.5f); }
''')

    def test_practice_playlist(self):
        source = (ROOT / "staging/commando/gamemenu.cpp").read_text(encoding="latin1")
        def guard(owner):
            start = source.index("GameModeClass *combat =", source.index(owner))
            return source[start:source.index("{", start)] + " return true; return false;"
        self.run_cpp(r'''
#include <cassert>
#include <cstddef>
bool IS_SKIRMISH, IS_SOLOPLAY, active, playing;
struct GameModeClass { bool Is_Active() { return active; } } combat_mode;
struct GameModeManager { static GameModeClass *Find(const char*) { return &combat_mode; } };
struct GameInitMgrClass { static bool Is_Game_In_Progress() { return playing; } };
struct WWAudioClass { static void *Get_Instance() { return &combat_mode; } };
bool start_menu_music() {
''' + guard("MenuGameModeClass2::Think (void)") + r'''
}
bool switch_page() {
''' + guard("MenuGameModeClass2::Activate (void)") + r'''
}
int main() {
    playing = IS_SKIRMISH = IS_SOLOPLAY = active = true;
    assert(!switch_page() && !start_menu_music());
    active = false;
    assert(switch_page() && start_menu_music());
    IS_SKIRMISH = false;
    assert(switch_page() && start_menu_music());
    active = true; IS_SOLOPLAY = false;
    assert(!switch_page() && !start_menu_music());
}
''')

    def test_directory(self):
        jsoncpp = find_library("jsoncpp")
        self.assertIsNotNone(jsoncpp, "Install the host JsonCpp library")
        provider = (PORT / "renegade_network_provider.cpp").read_text()
        start = provider.index("bool Parse_Direct_IP(")
        end = provider.index("} // namespace RenegadeNetworkProvider", start)
        sdk = Path(os.environ.get("VITASDK", Path.home() / ".local/vitasdk"))
        self.run_cpp(r'''
#include <arpa/inet.h>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include "renegade_network_provider.h"
#include "renegade_w3d_directory.h"
namespace RenegadeNetworkProvider {
''' + provider[start:end] + r'''
}
using namespace RenegadeNetworkProvider;
int main() {
    Directory out{};
    const char sample[] = R"([
      {"game":"ren","address":"192.0.2.20","port":5001,
       "status":{"name":"Test","map":"City","remaining":"00:01:22"}},
      {"game":"ren","address":"192.0.2.20","port":5001},
      {"game":"ren","address":"192.0.2.21","port":5001},
      {"game":"ren","address":"10.0.0.1","port":5001},
      {"game":"apb","address":"192.0.2.22","port":5001},
      {"game":"ren","address":"192.0.2.23:1","port":5001},
      {"game":"ren","address":"192.0.2.24","port":65536},null])";
    assert(Parse_Directory(sample,sizeof(sample)-1,out) && out.count==2);
    assert(!strcmp(out.rows[0].map,"City") && !strcmp(out.rows[0].remaining,"00:01:22"));
    assert(!strcmp(out.rows[1].name,"192.0.2.21:5001"));
    Endpoint e; bool tt=false;
    assert(Parse_Client_Request(out.rows[0].address,4848,e,tt) && tt && e.PortNumber==5001);
    assert(!Parse_Directory(sample, sizeof(sample)-2,out) && !out.count);
    assert(!Parse_Directory(sample, 131073,out));
    assert(!Parse_Directory("[[[[[[[[[[[[[",13,out));
    assert(Parse_Directory("[]",2,out) && !out.count);
    Refresh_Directory();
    assert(Read_Directory(out)==DirectoryState::MissingCA);
}
''', PORT / "renegade_w3d_directory.cpp", "-I", ROOT / "build/host-deps/usr/include/x86_64-linux-gnu",
            "-idirafter", sdk / "arm-vita-eabi/include", "-l:" + jsoncpp, "-l:libcurl.so.4", "-pthread")

    def test_sight(self):
        self.run_cpp(r'''
#include <cassert>
struct SmartGameObj {
    bool human=false, enemy=true, soldier=true, cloaked=true;
    bool As_SoldierGameObj(){return soldier;}
    SmartGameObj *As_SmartGameObj(){return this;}
    bool Is_Human_Controlled(){return human;}
    bool Is_Stealthed(){return cloaked;}
    bool Is_Enemy(SmartGameObj *){return enemy;}
};
using PhysicalGameObj=SmartGameObj;
#include "renegade_practice_sight.h"
GameTypeEnum cGameType::GameType=GAMETYPE_SKIRMISH;
int main(){
    SmartGameObj bot, target;
    assert(Practice_Target_Cloaked(&bot,&target));
    for(bool *v:{&target.cloaked,&target.soldier,&bot.soldier,&bot.enemy,&bot.human}){
        *v=!*v; assert(!Practice_Target_Cloaked(&bot,&target)); *v=!*v;
    }
    cGameType::Set_Game_Type(GAMETYPE_MISSION);
    assert(!Practice_Target_Cloaked(&bot,&target));
    cGameType::Set_Game_Type(GAMETYPE_MULTIPLAY);
    assert(!Practice_Target_Cloaked(&bot,&target));
}
''', "-include", "initializer_list", "-iquote", COMPAT, "-iquote", ROOT / "staging/combat")

    def test_menu_and_weapon_motion(self):
        runtime = (PORT / "vita/a31_vita_runtime.cpp").read_text()
        combat = ROOT / "staging/combat"
        view = (combat / "weaponview.cpp").read_text()
        route = runtime[runtime.index("const bool multiplayer_menu ="):runtime.index("A31VitaScopedFrontendRenderResolution frontend_render_resolution;", runtime.index("const bool multiplayer_menu ="))]
        self.assertIn("if (reference_menu) {\n\t\tRenegadeDialogMgrClass::Goto_Location(RenegadeDialogMgrClass::LOC_CNC_REFERENCE)", runtime)
        self.assertIn("if (!death_dialog && !multiplayer_menu) combat_mode->Suspend();", runtime)
        lookup = next(line for line in view.splitlines() if 'anim.Format( "%s.%s"' in line)
        self.run_cpp(r'''
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "gametype.h"
GameTypeEnum cGameType::GameType = GAMETYPE_NONE;
struct Name { const char *s; const char *Peek_Buffer() const {return s;} };
struct Animation {
    char text[64]{};
    void Format(const char *fmt, const char *tree, const char *clip) {
        snprintf(text,sizeof(text),fmt,tree,clip);
    }
};
int main() {
    for (auto type : {GAMETYPE_MISSION,GAMETYPE_SKIRMISH,GAMETYPE_MULTIPLAY}) {
        cGameType::Set_Game_Type(type);
        for (bool death_dialog : {false,true}) {
''' + route + r'''
            assert(reference_menu == (!death_dialog && type!=GAMETYPE_MISSION));
            assert(multiplayer_menu == (!death_dialog && type==GAMETYPE_MULTIPLAY));
        }
    }
    for (auto s : {"F_CA_IDLE","F_CA_WALK","F_CA_RUN"}) {
        Name name{s}; Animation anim;
''' + lookup + r'''
        char expected[64]; snprintf(expected,sizeof(expected),"%s.%s",s,s);
        assert(!strcmp(anim.text,expected));
    }
}
''', "-iquote", combat)

    def test_time(self):
        compat = (COMPAT / "win32_compat.h").read_text()
        game = (ROOT / "staging/commando/gamedata.cpp").read_text()
        formatter = compat[compat.index("static inline bool rv_utf16_format_append_char"):compat.index("#ifndef _wcsicmp", compat.index("static inline int rv_utf16_vsnprintf"))]
        lines = game[game.index('time_string.Format(L"%02d:%02d:%02d"'):].split(";", 2)
        change = (ROOT / "staging/commando/changeteamevent.cpp").read_text()
        announcement = next(line for line in change.splitlines() if "IDS_MP_CHANGED_TEAMS" in line)
        self.run_cpp(r'''
#include <bits/stdc++.h>
using WCHAR=wchar_t;
''' + formatter + r'''
struct Text {
    WCHAR buf[96]{};
    operator const WCHAR *() const {return buf;}
    void Format(const WCHAR *fmt, ...) {
        va_list ap; va_start(ap,fmt);
        rv_utf16_vsnprintf(buf,96,fmt,ap);
        va_end(ap);
    }
};
#define TRANSLATION(id) L"Time remaining"
#define TRANSLATE(id) L"changed teams"
struct Player {
    Text name{L"Test Player"};
    const Text &Get_Name() const { return name; }
};
int main(){
    Text text, time_string;
    int hours=1, mins=2, seconds=3;
''' + lines[0] + ";" + lines[1] + r''';
    assert(!memcmp(text.buf,L"Time remaining: 01:02:03",sizeof(L"Time remaining: 01:02:03")));
    Player player; Player *p_player=&player;
''' + announcement + r'''
    assert(!memcmp(text.buf,L"Test Player changed teams",sizeof(L"Test Player changed teams")));
}
''', "-fshort-wchar")
