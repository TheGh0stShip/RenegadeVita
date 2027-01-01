"""Exercise the Vita NIC adapter against an offline NetCtl fixture."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class VitaLanAddress(unittest.TestCase):
    def test_current_interface(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            header = root / 'psp2/net/netctl.h'
            header.parent.mkdir(parents=True)
            (root / 'psp2/sysmodule.h').write_text('''
enum { SCE_SYSMODULE_NET = 1 };
int sceSysmoduleIsLoaded(int);
''')
            header.write_text('''
union SceNetCtlInfo { char ip_address[16]; };
enum { SCE_NETCTL_INFO_GET_IP_ADDRESS = 15 };
int sceNetCtlInetGetInfo(int, SceNetCtlInfo *);
''')
            source = r'''
#include <cassert>
#include <cstring>
#include <initializer_list>
#include "renegade_vita_lan_address.h"
static const char *value;
static int init_result, module_result, attempts, checks, queries;
extern "C" int _vita_net_init() { ++attempts; return init_result; }
int sceSysmoduleIsLoaded(int id) {
    assert(id == SCE_SYSMODULE_NET && attempts > checks);
    ++checks;
    return module_result;
}
int sceNetCtlInetGetInfo(int code, SceNetCtlInfo *info) {
    assert(!init_result && !module_result && checks > queries);
    ++queries;
    assert(code==SCE_NETCTL_INFO_GET_IP_ADDRESS);
    if (!value) return -1;
    memset(info->ip_address, 0x7f, sizeof(info->ip_address));
    const size_t size=strlen(value);
    memcpy(info->ip_address, value, size < sizeof(info->ip_address) ? size+1 : sizeof(info->ip_address));
    return 0;
}
int main() {
    unsigned long out[2]={11,22};
    for (int result : {-1, 12}) {
        init_result=result;
        assert(!Renegade_Vita_LAN_Address(out,1) && !checks && !queries);
    }
    init_result=0;
    module_result=-1;
    assert(!Renegade_Vita_LAN_Address(out,1) && checks==1 && !queries && out[0]==11);
    module_result=0;
    assert(!Renegade_Vita_LAN_Address(out,1));
    assert(queries==1 && out[0]==11);
    for(auto bad : {"", "0.0.0.0", "127.0.0.1", "224.0.0.1", "255.255.255.255",
                    "malformed", "0123456789abcdef"}) {
        value=bad;
        assert(!Renegade_Vita_LAN_Address(out,2) && out[0]==11);
    }
    for(auto good : {"10.1.2.3","192.168.2.9","172.16.5.5","169.254.9.8","192.168.123.234"}) {
        value=good;
        assert(!Renegade_Vita_LAN_Address(nullptr,1));
        assert(!Renegade_Vita_LAN_Address(out,0));
        assert(Renegade_Vita_LAN_Address(out,2)==1);
        assert(out[0]==inet_addr(good) && out[1]==22);
    }
}
'''
            exe = root / 'lan'
            subprocess.run(['g++', '-std=c++17', '-fsanitize=address,undefined',
                            '-I', root, '-iquote', ROOT/'port/compatibility/include',
                            '-x', 'c++', '-', '-o', exe], input=source, text=True, check=True)
            subprocess.run([exe], check=True)

    def test_console_suggestions_fit_both_lan_fields(self):
        source = r"""
#include "renegade_vita_player_name.h"
#include <cassert>
#include <cstring>
#include <set>
#include <string>
using namespace RenegadeVitaPlayerName;
int main() {
    static_assert(Max == 9);
    char text[Max+1];
    std::set<std::string> names;
    for (unsigned i = 1; i < 255; ++i) {
        Suggest(text, "SameName On Both", false, 0xc0a8ff00U + i);
        assert(strlen(text)==9 && !strncmp(text, "SameNa-", 7));
        assert(names.insert(text).second);
        char tv[Max+1];
        Suggest(tv, "SameName On Both", true, 0xc0a8ff00U + i);
        assert(!strcmp(text,tv));
    }
    Suggest(text, nullptr, false, 0);
    assert(!strncmp(text, "Vita-", 5));
    Suggest(text, " !%\n\t", true, 0xffffffffU);
    assert(!strncmp(text, "PSTV-", 5));
    Suggest(text, "J. d\xc3\xb6" "e42", false, 1);
    assert(!strncmp(text, "Jde42-", 6));
    const char full[16] = {' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ','R'};
    Suggest(text, full, false, 1);
    assert(strlen(text) == 4 && !strncmp(text,"R-",2));
}
"""
        with tempfile.TemporaryDirectory() as temp:
            exe = Path(temp) / 'names'
            subprocess.run(['g++', '-std=c++17', '-fsanitize=address,undefined',
                            '-iquote', ROOT/'port/platform', '-x', 'c++', '-', '-o', exe],
                           input=source, text=True, check=True)
            subprocess.run([exe], check=True)

    def test_pre_world_join_and_cancellation(self):
        # Compile the production functions with a controllable clock and a
        # receive callback that can retire the current WWNet connection.
        runtime = (ROOT/'port/platform/vita/a31_vita_runtime.cpp').read_text()
        boundary = (ROOT/'port/platform/a31_client_connect_boundary.cpp').read_text()
        menu = runtime[runtime.index('void Service_LAN_Menu('):]
        service = boundary[boundary.index('void A31ClientConnect::Service_Menu()'):]
        loop = runtime[runtime.index('while (!direct_failed &&'):]
        self.assertLess(loop.index('Service_LAN_Menu(lan_connect_started);'),
                        loop.index('DialogMgrClass::On_Frame_Update();'))
        source = r'''
#include <cassert>
#include <cstddef>
#include <cstdint>
static uint64_t now = 100;
static bool lan, server, g_client_quit;
static int sends, flushes, deletes, cleanups, notices;
uint64_t sceKernelGetProcessTimeWide() { return now; }
struct GameInitMgrClass { static bool Is_LAN_Initialized() { return lan; } };
struct A31ClientConnect { static void Service_Menu(); };
struct cConnection {
    bool destroy = false, accepted = false;
    void (*callback)() = nullptr;
    bool Is_Destroy() { return destroy; }
    bool Have_Id() { return accepted; }
    void Service_Read() { if (callback) callback(); }
    void Service_Send(bool force) { assert(force && !destroy); ++sends; }
};
struct cNetwork {
    static inline cConnection *PClientConnection;
    static bool I_Am_Only_Client() { return PClientConnection && !server; }
    static void Cleanup_Client() {
        assert(PClientConnection); ++cleanups;
        delete PClientConnection; PClientConnection = nullptr;
    }
};
struct NetworkObjectMgrClass { static void Delete_Pending() { ++deletes; } };
struct { void Flush(bool force) { assert(force); ++flushes; } } PacketManager;
enum { IDD_MULTIPLAY_CONNECTING=160, IDCANCEL=2, IDS_MP_UNABLE_CONNECT_TO_SERVER };
const wchar_t *TRANSLATE(int) { return L"failed"; }
struct DlgMsgBox { static void DoDialog(const wchar_t*,const wchar_t*) { ++notices; } };
struct DialogBaseClass {
    bool open = false;
    void On_Command(int id,int,int param) { assert(id==IDCANCEL && param==1); open=false; }
} dialog;
struct DialogMgrClass {
    static DialogBaseClass *Find_Dialog(int id) {
        assert(id==IDD_MULTIPLAY_CONNECTING); return dialog.open ? &dialog : nullptr;
    }
};
''' + service[:service.index('\n}') + 2] + '\n' + menu[:menu.index('\n}') + 2] + r'''
int main() {
    uint64_t start = 0;
    auto &peer = cNetwork::PClientConnection;
    Service_LAN_Menu(start);
    assert(!start);
    peer = new cConnection;
    Service_LAN_Menu(start); // Direct IP is serviced separately.
    lan = server = true;
    Service_LAN_Menu(start); // A local server owns its own network update.
    assert(!start && !sends);
    server = false;
    dialog.open = true;
    Service_LAN_Menu(start);
    assert(start == 100 && sends == 1 && flushes == 1 && deletes == 1 && !cleanups);
    peer->callback = [] { cNetwork::Cleanup_Client(); };
    Service_LAN_Menu(start);
    assert(!start && sends == 1 && !notices && cleanups == 1);
    peer = new cConnection;
    peer->callback = [] { cNetwork::PClientConnection->destroy = true; dialog.open = false; };
    Service_LAN_Menu(start);
    assert(!start && sends == 1 && !notices && cleanups == 2); // refusal already shown
    peer = new cConnection;
    dialog.open = true;
    Service_LAN_Menu(start);
    now += 29999999;
    Service_LAN_Menu(start);
    assert(peer && dialog.open && !notices);
    ++now;
    Service_LAN_Menu(start);
    assert(!peer && !start && !dialog.open && notices == 1 && cleanups == 3);
    peer = new cConnection;
    dialog.open = true;
    peer->callback = [] { g_client_quit = true; };
    Service_LAN_Menu(start);
    assert(!peer && !g_client_quit && !dialog.open && notices == 2 && cleanups == 4);
}
'''
        with tempfile.TemporaryDirectory() as temp:
            exe = Path(temp) / 'join'
            subprocess.run(['g++', '-std=c++17', '-fsanitize=address,undefined',
                            '-x', 'c++', '-', '-o', exe], input=source, text=True, check=True)
            subprocess.run([exe], check=True)

    def test_original_lan_mode_lifetime(self):
        runtime = (ROOT/'port/platform/vita/a31_vita_runtime.cpp').read_text()
        returning = runtime.split('} else if (start_at_lan_menu) {', 1)[1].split(
            '} else if (start_at_main_menu) {', 1)[0]
        self.assertLess(returning.index('cNetwork::Onetime_Init();'),
                        returning.index('GameInitMgrClass::Initialize_LAN();'))
        self.assertLess(returning.index('GameInitMgrClass::Initialize_LAN();'),
                        returning.index('RenegadeDialogMgrClass::LOC_LAN_MAIN'))
        self.assertIn('frontend_lan_mode.Think();', runtime)
        teardown = runtime.split('if (session_initialized && !original_end_game_consumed)', 1)[1]
        remove = teardown.index('GameModeManager::Remove(&frontend_lan_mode);')
        self.assertLess(teardown.index('GameInitMgrClass::Shutdown();'), remove)
        self.assertLess(remove, teardown.index('cNetwork::Onetime_Shutdown();'))
        self.assertIn('GameInitMgrClass::Is_LAN_Initialized()', teardown[:remove])
