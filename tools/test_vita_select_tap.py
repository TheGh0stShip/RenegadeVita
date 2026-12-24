"""Production Select gesture: original objective action vs modifiers/focus loss."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class SelectTapTests(unittest.TestCase):
    def test_startup_photo_timer_and_required_files(self):
        source = r'''
        #include "vita_startup_report.h"
        #include <cassert>
        #include <cstring>
        using namespace VitaStartup;
        int main() {
            static_assert(ReadyMs == 15000 && FailureMs == 90000);
            DisplayTimer t{};
            assert(!t.Done(0, ReadyMs, true, true, true));
            assert(!t.Done(3, ReadyMs, false, false, false));
            assert(!t.Done(10, ReadyMs, true, true, true) && !t.paused);
            assert(!t.Done(20, ReadyMs, true, false, false));
            assert(!t.Done(30, ReadyMs, true, false, true) && t.paused);
            assert(!t.Done(300000, ReadyMs, true, false, false));
            assert(t.Done(300001, ReadyMs, true, true, false));
            t = {};
            assert(!t.Done(FailureMs - 1, FailureMs, false, false, false));
            assert(t.Done(FailureMs, FailureMs, false, false, false));
            assert(t.Done(ReadyMs, ReadyMs, true, false, false));
            for (unsigned bits = 0; bits < 128; ++bits) {
                Report r{};
                unsigned index = 0;
                Inspect(r, [&](const char *path) {
                    unsigned i = index++;
                    bool present = i <= Database && (bits & (1u << i));
                    return Entry{path, present ? 0 : -1, 0,
                                 present && i >= Always, present && i < Always};
                });
                if (!(bits & 32)) r.directory_failure = "user/save";
                assert(index == Count);
                assert((r.Failure(bits & 64 ? 0 : -1) == nullptr) == (bits == 127));
                if (bits == 127) {
                    assert(strstr(r.paths[Always2].path, "/Data/Always2.dat"));
                    r.paths[Always2].regular = false;
                    assert(!strcmp(r.Failure(0), "mission-file"));
                    r.paths[Nested].directory = true;
                    assert(!strcmp(r.Failure(0), "nested-data"));
                }
            }
        }
        '''
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp) / "startup"
            subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                            "-I", str(ROOT / "port/platform/vita"), "-x", "c++", "-",
                            "-o", str(binary)], input=source, text=True, check=True)
            subprocess.run([binary], check=True)

    def test_tap_chords_and_focus_release(self):
        source = r'''
        #include "renegade_vita_input_contract.h"
        #include "renegade_vita_button_state_contract.h"
        #include <assert.h>
        #include <initializer_list>
        using namespace RenegadeVitaInput;
        int main() {
            constexpr unsigned select=1, left=2, right=4, square=8, circle=16, start=32;
            SelectChord chord;
            auto sample=[&](unsigned raw,bool gameplay=true,unsigned triggers=6) {
                return chord.Filter(raw,select,triggers,gameplay);
            };
            for(unsigned key : {square, circle}) {
                assert(sample(select|key,true,0)==(select|key));
                chord.Consume(select|key);
                assert(sample(select|key,true,0)==(select|key));
                assert(sample(key|start,true,0)==start);
                assert(sample(select|key,true,0)==select);
                assert(sample(0)==0);
                assert(sample(key)==key);
            }
            // Changing radio page consumes the old command, retaining modifiers.
            assert(sample(select|left|right|square)==(select|left|right|square));
            chord.Consume(select|left|right|square);
            assert(sample(select|right|square)==(select|right));
            assert(sample(select|square|circle)==(select|circle));
            chord.Consume(select|circle);
            assert(sample(select|circle,false)==0);
            assert(sample(0)==0);
            assert(sample(select|right|circle)==(select|right|circle));
            chord.Consume(select|right|circle);
            assert(sample(right|circle|start)==start);
            assert(sample(right)==0);
            assert(sample(0)==0);
            assert(sample(right)==right);
            chord.Consume(right);
            chord.Flush();
            assert(sample(select|right)==select);
            assert(sample(0)==0);
            SelectTap tap;
            assert(!tap.Sample(false,false,true,true,0));
            for(unsigned duration : {499999U,500000U,2500000U}) {
                const unsigned start=0xffff0000U;
                assert(!tap.Sample(true,false,true,true,start));
                assert(!tap.Sample(true,false,true,true,start+duration));
                assert(!tap.Chat_Released());
                assert(tap.Sample(false,false,true,true,start+duration)==(duration<500000U));
                assert(tap.Chat_Released()==(duration>=500000U));
                assert(!tap.Sample(false,false,true,true,start+duration+1));
                assert(!tap.Chat_Released());
            }
            assert(!tap.Sample(true,false,true,true,42));
            assert(!tap.Sample(true,true,true,true,600000));
            assert(!tap.Sample(false,false,true,true,700000) && !tap.Chat_Released());
            assert(!tap.Sample(true,false,true,true,42));
            assert(!tap.Sample(true,false,false,true,600000));
            assert(!tap.Sample(false,false,true,true,700000) && !tap.Chat_Released());
            assert(!tap.Sample(true,false,true,false,42));
            assert(tap.Sample(false,false,true,false,700000) && !tap.Chat_Released());
            tap.Reset();
            // Holding Select across initialization must never emit an action.
            assert(!tap.Sample(true,false,true));
            assert(!tap.Sample(false,false,true));
            // One original hit on release, no repeats while held or neutral.
            for(int i=0;i<100;++i) assert(!tap.Sample(true,false,true));
            assert(tap.Sample(false,false,true));
            assert(!tap.Sample(false,false,true));
            // Select+Square, either press order and either release order.
            for(int order=0;order<4;++order) {
                assert(!tap.Sample(true,order&1,true));
                assert(!tap.Sample(true,true,true));
                assert(!tap.Sample(order&2,!(order&2),true));
                assert(!tap.Sample(false,false,true));
            }
            // A modifier first appearing on the release sample consumes it.
            assert(!tap.Sample(true,false,true));
            assert(!tap.Sample(false,true,true));
            // Menu/IME/diagnostic mode must not carry a tap into gameplay.
            assert(!tap.Sample(true,false,true));
            assert(!tap.Sample(true,false,false));
            assert(!tap.Sample(true,false,true));
            assert(!tap.Sample(false,false,true));
            assert(!tap.Sample(true,false,true));
            tap.Reset();
            assert(!tap.Sample(false,false,true));
            assert(!tap.Sample(true,false,true));
            assert(tap.Sample(false,false,true));
            // Actual logical key conversion: hit, then release, never stuck.
            uint8_t state=Advance_Button_State(0,true);
            assert((state & BUTTON_HIT)!=0);
            state=Advance_Button_State(state,false);
            assert((state & BUTTON_HELD)==0 && (state & BUTTON_RELEASED)!=0);
        }
        '''
        with tempfile.TemporaryDirectory(prefix='vita-select-') as d:
            cpp = Path(d)/'select.cpp'; binary=Path(d)/'select'
            cpp.write_text(source)
            subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror',
                '-fsanitize=address,undefined','-fno-omit-frame-pointer','-no-pie',
                '-I',str(ROOT/'port/platform'),str(cpp),'-o',str(binary)], check=True)
            subprocess.run([str(binary)],check=True)


if __name__ == '__main__':
    unittest.main()
