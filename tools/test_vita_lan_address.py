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
            header.write_text('''
union SceNetCtlInfo { char ip_address[16]; };
enum { SCE_NETCTL_INFO_GET_IP_ADDRESS = 14 };
int sceNetCtlInetGetInfo(int, SceNetCtlInfo *);
''')
            source = r'''
#include <cassert>
#include <cstring>
#include <initializer_list>
#include "renegade_vita_lan_address.h"
static const char *value;
int sceNetCtlInetGetInfo(int code, SceNetCtlInfo *info) {
    assert(code==SCE_NETCTL_INFO_GET_IP_ADDRESS);
    if (!value) return -1;
    memcpy(info->ip_address, value, strlen(value));
    return 0;
}
int main() {
    unsigned long out[2]={11,22};
    assert(!Renegade_Vita_LAN_Address(out,1));
    for(auto bad : {"", "0.0.0.0", "127.0.0.1", "224.0.0.1", "255.255.255.255",
                    "malformed", "0123456789abcdef"}) {
        value=bad;
        assert(!Renegade_Vita_LAN_Address(out,2) && out[0]==11);
    }
    for(auto good : {"10.1.2.3","192.168.2.9","172.16.5.5","169.254.9.8"}) {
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
