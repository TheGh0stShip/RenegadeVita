"""Execute the actual application handoff loop with bounded session doubles."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class DemoMenuReturnTests(unittest.TestCase):
    def test_completed_session_returns_but_failure_does_not(self):
        source = (ROOT / "port/platform/vita/a30_main.cpp").read_text()
        loop = source.split("\tA31VitaInteractiveResult interactive = {};", 1)[1]
        loop = "A31VitaInteractiveResult interactive = {};" + loop.split("\tif (runtime_ok) {", 1)[0]
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        popup = runtime.index('A30_Vita_Log("A4 death: original popup closed without active Combat')
        deferred = runtime[runtime.index("if (!GameInitMgrClass::Has_Pending_Game_Exit()", popup):
                           runtime.index('A30_Vita_Log("A4 death: deferred original exit', popup)]
        restart = runtime.index("++result.world_generations_started;")
        rebound = runtime[restart:runtime.index("const RenegadeVitaRenderer::Statistics", restart)]
        rebound = rebound[:rebound.rindex("{")]
        program = r'''
#include "a31_vita_runtime.h"
#include <cassert>
#include <cstdarg>
#include <cstddef>
#include <cstring>
#include <limits>
int mode, calls;
bool early = false, saved = false, restarted = false, pause_logged = false;
int fault = 0;
bool pending_exit = false, pending_restart = false;
struct GameInitMgrClass {
    static bool Has_Pending_Game_Exit() { return pending_exit; }
    static void Set_Needs_Game_Exit(bool value) { pending_exit = value; }
};
struct cGod { static bool Has_Pending_Restart() { return pending_restart; } };
void leave_popup(A31VitaInteractiveResult &result, bool mission) {
    (void)result;
    (void)mission;
    #define IS_MISSION mission
    DEFERRED
    #undef IS_MISSION
}
void replace_world(A31VitaInteractiveResult &result, bool world_first_render_pending,
                   bool campaign_restart = true) {
    (void)world_first_render_pending;
    REBOUND
}
struct WWAudioClass {
    static WWAudioClass *Get_Instance() {
        static WWAudioClass live_audio;
        return fault == 18 ? &live_audio : nullptr;
    }
};
void A30_Vita_Log(const char *message, ...) {
    if (strstr(message, "runtime teardown complete result=%s") && early && calls == 1) {
        va_list values;
        va_start(values, message);
        const char *status = va_arg(values, const char *);
        assert(strcmp(status, "PASS") != 0);
        pause_logged = strcmp(status, "PAUSE_BEFORE_RENDER") == 0;
        va_end(values);
    }
}
A31VitaInteractiveResult A31_Vita_Run_Interactive_Runtime(
    int, bool menu, bool lan_menu, const char *reload, const char *campaign_source,
    const uint8_t *campaign_state, uint32_t campaign_state_size, int replay_difficulty,
    const char *frontend_source, bool frontend_skirmish) {
    assert(frontend_source == nullptr);
    assert(!frontend_skirmish);
    assert(calls < 3);
    assert(menu == (calls > 0));
    assert(!lan_menu);
    assert(campaign_source == nullptr);
    assert(campaign_state == nullptr);
    assert(campaign_state_size == 0);
    assert(replay_difficulty == -1);
    if (calls == 0) assert(reload == nullptr);
    else if (early ? saved : (mode == 3 || mode == 4)) assert(reload && strcmp(reload, "save/manual.sav") == 0);
    else assert(reload == nullptr);
    A31VitaInteractiveResult r = {};
    if (calls++ == 0) {
        r.attempted = r.initialized = r.transport_established = r.level_loaded = true;
        r.player_created = r.player_registered = r.commando_created = true;
        r.first_frame_completed = r.first_frame_geometry = r.clean_exit_requested = true;
        r.mission_completion_observed = r.mission_succeeded = true;
        r.return_to_menu_requested = true;
        r.world_generations_started = r.world_generations_bound = r.world_generations_rendered = 1U;
        if (mode == 5) {
            // Death/failed mission uses the deferred GameInitMgr path, not EVA's exit flag.
            r.mission_succeeded = r.first_frame_completed = r.first_frame_geometry = false;
            r.world_generations_rendered = 0;
            r.pause_observed = r.start_exit_requested = r.teardown_completed = true;
            pending_exit = true;
            pending_restart = false;
            leave_popup(r, true);
            return r;
        }
        if (mode == 6 || mode == 7) {
            // Two invisible campaign worlds followed by an ordinary displayed one.
            r.first_frame_completed = r.first_frame_geometry = false;
            r.world_generations_rendered = 0;
            r.teardown_completed = r.pause_observed = true;
            pending_exit = false;
            pending_restart = true;
            leave_popup(r, true);
            assert(!r.campaign_menu_exit && !pending_exit);
            replace_world(r, false);
            replace_world(r, true);
            if (mode == 6) {
                r.world_generations_rendered = r.frames = 1;
                r.first_frame_geometry = r.first_frame_completed = true;
            } else {
                r.mission_succeeded = false;
                r.start_exit_requested = true;
                pending_restart = false;
                leave_popup(r, true);
                assert(pending_exit);
            }
            return r;
        }
        if (early) {
            r.mission_completion_observed = r.mission_succeeded = false;
            r.campaign_menu_exit = r.pause_observed = r.start_exit_requested = true;
            r.first_frame_completed = r.first_frame_geometry = restarted;
            r.frames = restarted ? 72U : 0U;
            r.world_generations_started = r.world_generations_bound = restarted ? 2U : 1U;
            r.world_generations_rendered = restarted ? 1U : 0U;
            r.return_to_menu_requested = !saved;
            if (saved) strcpy(r.reload_source, "save/manual.sav");
            r.teardown_completed = true;
            switch (fault) {
            case 1: r.campaign_menu_exit = false; break;
            case 2: r.pause_observed = false; break;
            case 3: r.start_exit_requested = false; break;
            case 4: r.teardown_completed = false; break;
            case 5: r.render_error = true; break;
            case 6: r.clean_exit_requested = false; break;
            case 7: r.player_registered = false; break;
            case 8: --r.world_generations_bound; break;
            case 9: ++r.world_generations_started; ++r.world_generations_bound; break;
            case 10: r.first_frame_geometry = !restarted; break;
            case 11: r.level_load_failure = 1; break;
            case 12: r.campaign_handoff_failure = A31_CAMPAIGN_HANDOFF_SOURCE_REJECTED; break;
            case 13: r.return_to_menu_requested = saved; break;
            case 14: r.return_to_lan_menu_requested = true; break;
            case 15: r.frames = restarted ? 0U : 1U; break;
            case 16: r.first_frame_completed = !restarted; break;
            case 17: r.campaign_handoff_completed = true; break;
            case 19: r.campaign_restarts_before_render = r.world_generations_started; break;
            case 20: r.campaign_restarts_before_render = UINT32_MAX; break;
            }
            return r;
        }
        r.teardown_completed = mode != 1;
        r.render_error = mode == 2;
        if (mode >= 3) {
            r.mission_completion_observed = r.mission_succeeded = false;
            r.return_to_menu_requested = false;
            strcpy(r.reload_source, "save/manual.sav");
            r.teardown_completed = mode != 4;
        }
    } else {
        r.frontend_exit_requested = r.clean_exit_requested = r.teardown_completed = true;
    }
    return r;
}
bool run() {
    int screen_result = 0;
    LOOP
    return runtime_ok;
}
int main() {
    mode = 0; calls = 0; assert(run() && calls == 2);
    mode = 1; calls = 0; assert(!run() && calls == 1);
    mode = 2; calls = 0; assert(!run() && calls == 1);
    mode = 3; calls = 0; assert(run() && calls == 2);
    mode = 4; calls = 0; assert(!run() && calls == 1);
    mode = 5; calls = 0; assert(run() && calls == 2);
    mode = 6; calls = 0; assert(run() && calls == 2);
    mode = 7; calls = 0; assert(run() && calls == 2);
    A31VitaInteractiveResult nonmission = {};
    leave_popup(nonmission, false);
    assert(!nonmission.campaign_menu_exit);
    mode = 0;
    early = true;
    for (int i = 0; i != 4; ++i) {
        saved = (i & 1) != 0;
        restarted = (i & 2) != 0;
        // Fault 18 keeps the audio singleton alive after teardown.
        for (fault = 0; fault <= 20; ++fault) {
            calls = 0;
            pause_logged = false;
            const bool ok = run();
            assert(pause_logged == (fault == 0));
            assert(ok == (fault == 0));
            assert(calls == (fault ? 1 : 2));
        }
    }
}
'''.replace("LOOP", loop).replace("DEFERRED", deferred).replace("REBOUND", rebound)
        with tempfile.TemporaryDirectory(prefix="demo-menu-return-") as folder:
            cpp, exe = Path(folder) / "test.cpp", Path(folder) / "test"
            cpp.write_text(program)
            result = subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                                     "-I", str(ROOT / "port/platform/vita"),
                                     "-I", str(ROOT / "port/platform"), str(cpp), "-o", str(exe)],
                                    text=True, capture_output=True)
            self.assertEqual(result.returncode, 0, result.stderr)
            subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    unittest.main()
