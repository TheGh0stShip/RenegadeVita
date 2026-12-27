"""Run the production Direct IP popup against a local WWUI control recorder."""
from pathlib import Path
import subprocess
import tempfile
import unittest

from tools import generate_wwui_dialog_templates as templates

ROOT = Path(__file__).resolve().parents[1]
PORT = ROOT / "port/platform"
RC = ROOT / "upstream/CnC_Renegade/Code/Commando"


class DirectIPPopupTests(unittest.TestCase):
    def test_address_commit_focus_and_submit(self):
        ids = templates.macros((RC / "resource.h", RC / "dialogresource.h"))
        provider = (PORT / "renegade_network_provider.cpp").read_text()
        begin = provider.index("bool Parse_Direct_IP(")
        parser = provider[begin:provider.index("} // namespace RenegadeNetworkProvider", begin)]
        popup = (PORT / "vita/renegade_vita_direct_ip_dialog.cpp").read_text()
        code = r"""
#include <arpa/inet.h>
#include <cassert>
#include <cstring>
#include <cstdlib>
#include <string>
#include "renegade_network_provider.h"
#include "renegade_tt_progress.h"
#include "renegade_vita_network_text.h"
#include "vita/renegade_vita_direct_ip_dialog.h"
using WCHAR = wchar_t;
using DWORD = unsigned;
namespace RenegadeNetworkProvider {
""" + parser + "}\n"
        for key in ("IDOK", "IDCANCEL", "IDD_MP_CHANGE_LAN_NICKNAME",
                    "IDC_NICKNAME_EDIT", "IDC_MP_NICKNAME_STATIC", "IDC_STATIC"):
            code += f"constexpr int {key} = {ids[key] & 0xffff};\n"
        code += r"""
struct DialogControlClass {
    static inline DialogControlClass *focus;
    void Set_Focus() {focus = this;}
};
struct EditCtrlClass : DialogControlClass {
    std::wstring text;
    void Set_Text_Limit(int n) {assert(n >= 26);}
    void Set_Text(const WCHAR *s) {text=s;}
    const WCHAR *Get_Text() {return text.c_str();}
};
struct PopupDialogClass {
    DialogControlClass ok;
    EditCtrlClass edit;
    std::wstring hint, label;
    bool enabled=true;
    PopupDialogClass(int id) {assert(id==IDD_MP_CHANGE_LAN_NICKNAME);}
    virtual ~PopupDialogClass() = default;
    virtual void On_Init_Dialog() {}
    virtual void On_Command(int,int,DWORD) {}
    virtual void On_EditCtrl_Change(EditCtrlClass*,int) {}
    virtual void On_EditCtrl_Enter_Pressed(EditCtrlClass*,int) {}
    void Set_Title(const WCHAR*) {}
    void Set_Dlg_Item_Text(int id,const WCHAR *s) {
        if(id==IDC_STATIC) hint=s;
        else {assert(id==IDC_MP_NICKNAME_STATIC);label=s;}
    }
    const WCHAR *Get_Dlg_Item_Text(int id) {assert(id==IDC_NICKNAME_EDIT);return edit.Get_Text();}
    DialogControlClass *Get_Dlg_Item(int id) {
        if(id==IDOK) return &ok;
        assert(id==IDC_NICKNAME_EDIT);return &edit;
    }
    bool Is_Dlg_Item_Enabled(int id) {assert(id==IDOK);return enabled;}
    void Enable_Dlg_Item(int id,bool state) {if(id==IDOK) enabled=state;}
    void End_Dialog() {}
};
std::string request;
bool A4_Frontend_Latch_Direct_IP(const char *s) {request=s;return true;}
bool available=true;
int access(const char *path, int) {
    assert(!strcmp(path,"ux0:data/renegade/user/config/tt-identity-v1.txt"));
    return available ? 0 : -1;
}
#define R_OK 4
#define __vita__ 1
""" + popup[popup.index("namespace {"):popup.index("bool RenegadeVitaDirectIPDialog::DoDialog")]
        code += r"""
int main() {
    {
        available=false;
        DirectIPPopup missing(L"tt://192.0.2.1:5001");
        missing.On_Init_Dialog();
        assert(!missing.enabled && missing.hint.find(L"tt-identity")!=std::wstring::npos);
        missing.On_Command(IDOK,0,0);
        assert(request.empty());
        missing.edit.Set_Text(L"192.0.2.1");
        missing.On_EditCtrl_Change(&missing.edit,IDC_NICKNAME_EDIT);
        assert(missing.enabled);
        available=true;
    }
    {
        DirectIPPopup browser(L"tt://192.0.2.1:5001");
        browser.On_Init_Dialog();
        assert(browser.enabled && browser.ok.focus==&browser.ok && request.empty());
        browser.On_Command(IDOK,0,0);
        assert(request=="tt://192.0.2.1:5001");
        RenegadeTTProgress ui;
        auto p=RenegadeTTFS::Progress{nullptr,nullptr,RenegadeTTProgress::Observe,&ui}.With_Pump(nullptr,nullptr);
        p.Report(RenegadeTTFS::Activity::Package,2,6);
        p.Report(RenegadeTTFS::Activity::Download,1,4);
        wchar_t status[64];
        ui.Text(status);
        browser.Progress(ui.Title(),status);
        assert(browser.edit.text==L"Package 2/6  File 25%" && !browser.enabled);
        assert(browser.hint==L"Circle to cancel");
        assert(ui.Poll_Due(0xfffffff0) && ui.Draw_Due(0xfffffff0));
        assert(!ui.Poll_Due(10) && !ui.Draw_Due(10));
        assert(ui.Poll_Due(20000) && ui.Draw_Due(250000));
        assert(ui.Continue(true) && ui.Continue(false) && !ui.Continue(true) && !ui.Continue(false));
        DirectIPPopup automatic(L"",true);
        automatic.On_Init_Dialog();
        automatic.Progress(ui.Title(),status);
        assert(!automatic.enabled && automatic.edit.text==browser.edit.text);
    }
    for (auto input : {L"127.0.0.1", L"  tt://127.0.0.1:5001  "}) {
        request.clear();
        DirectIPPopup dlg;
        dlg.On_Init_Dialog();
        assert(!dlg.enabled && dlg.label==L"Server IP" && dlg.hint.find(L"tt://")!=std::wstring::npos);
        for (auto bad : {L"", L"nickname", L"127.0.0.1:0", L"tt://127.0.0.1:65536"}) {
            dlg.edit.Set_Text(bad);
            dlg.On_EditCtrl_Change(&dlg.edit,IDC_NICKNAME_EDIT);
            assert(!dlg.enabled && dlg.edit.focus==&dlg.edit);
        }
        dlg.edit.Set_Text(input);
        dlg.On_EditCtrl_Change(&dlg.edit,IDC_NICKNAME_EDIT);
        assert(dlg.enabled && dlg.ok.focus==&dlg.ok && request.empty());
        dlg.On_Command(IDOK,0,0);
        assert(!dlg.enabled && dlg.Is_Waiting());
        assert(request==(input[0]==L' ' ? "tt://127.0.0.1:5001" : "127.0.0.1"));
    }
}
"""
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "popup.cpp"
            source.write_text(code)
            binary = source.with_suffix("")
            subprocess.run(["g++", "-std=c++17", "-fsanitize=address,undefined",
                            "-I", PORT, "-I", ROOT / "port/filesystem", source, "-o", binary], check=True)
            subprocess.run([binary], check=True)
