"""Offline probes of the Practice HUD, sight predicate and W3D Hub provider."""
from pathlib import Path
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

    def test_directory(self):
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
            "-idirafter", sdk / "arm-vita-eabi/include", "-l:libjsoncpp.so.26", "-l:libcurl.so.4", "-pthread")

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
