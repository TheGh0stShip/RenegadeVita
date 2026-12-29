#!/usr/bin/env python3
"""Focused ownership contract for the direct-M00 completion transition."""

from pathlib import Path
import subprocess
import tempfile
import textwrap
import unittest


ROOT = Path(__file__).resolve().parents[1]


class MissionCompletionContractTests(unittest.TestCase):
    def test_load_selection_requires_a_live_focused_row(self) -> None:
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        start = runtime.index("struct LoadMenuTrace {")
        trace = runtime[start:runtime.index("\n};", start) + 3]
        files = (ROOT / "port/filesystem/renegade_find_files.cpp").read_text()
        start = files.index("int Renegade_Manual_Save_Slot_Number(")
        parser = files[start:files.index("\n}", start) + 2].replace(
            "bool include_companions)", "bool include_companions = false)")
        for pause in ("true", "false"):
            self.assertIn(f"load_trace.Sample({pause});", runtime)
        harness = textwrap.dedent(r"""
            #include <cassert>
            #include <climits>
            #include <cstdio>
            #include <cstring>
            #include <strings.h>
            enum { IDD_MENU_LOAD_SP_GAME=145, IDC_LOAD_GAME_LIST_CTRL=11035 };
            struct StringClass {
                const char *s;
                const char *Peek_Buffer() const {return s;}
                int Get_Length() const {return strlen(s);}
            } file{"savegame02.sav"};
            void *Renegade_Ui_Pointer_From_Token(int id) {return id == 1 ? &file : nullptr;}
            struct ListCtrlClass {
                int rows=2, row=0, columns=3, token=1;
                int Get_Entry_Count() {return rows;}
                int Get_Curr_Sel() {return row;}
                int Get_Column_Count() {return columns;}
                int Get_Entry_Data(int i, int col) {
                    assert(i >= 0 && i < rows && i == row && col == 2 && col < columns);
                    return token;
                }
            } list;
            struct DialogControlClass {
                bool enabled=true, visible=true;
                ListCtrlClass *As_ListCtrlClass() {return &list;}
                bool Is_Enabled() {return enabled;}
                bool Is_Visible() {return visible;}
            } control, stale;
            struct DialogBaseClass {
                int id=145;
                int Get_Dlg_ID() {return id;}
                DialogControlClass *Get_Dlg_Item(int item) {
                    assert(id == 145 && item == 11035);
                    return &control;
                }
            } menu;
            struct DialogMgrClass {
                inline static DialogBaseClass *active;
                inline static DialogControlClass *focus;
                inline static DialogControlClass *capture;
                static DialogBaseClass *Get_Active_Dialog() {return active;}
                static DialogControlClass *Get_Focus() {return focus;}
                static DialogControlClass *Get_Capture() {return capture;}
            };
            int writes;
            char line[180];
            template<class... Args> void A30_Vita_Log(const char *fmt, Args... args) {
                ++writes;
                snprintf(line, sizeof(line), fmt, args...);
                assert(!strstr(line, ".sav"));
            }
        """) + parser + "\n" + trace + textwrap.dedent(r"""
            int main() {
                LoadMenuTrace t;
                auto sample = [&] {t.Sample(true);};
                sample(); assert(!writes);
                DialogMgrClass::active = &menu;
                DialogMgrClass::focus = &stale;
                sample(); assert(strstr(line, "ready=0 rows=2 row=0 slot=2"));
                DialogMgrClass::focus = &control;
                sample(); sample(); assert(writes == 2 && strstr(line, "ready=1"));
                list.row=1; file.s="SAVEGAME03.SAV"; sample();
                assert(writes == 3 && strstr(line, "pause=1 active=1 ready=1 rows=2 row=1 slot=3"));
                DialogMgrClass::capture = &stale; sample();
                assert(writes == 4 && strstr(line, "ready=0 rows=2 row=1 slot=3"));
                DialogMgrClass::capture = nullptr; sample();
                assert(writes == 5 && strstr(line, "ready=1 rows=2 row=1 slot=3"));
                file.s="private.sav"; sample(); assert(strstr(line, "slot=0"));
                file.s=""; sample(); assert(strstr(line, "ready=0"));
                file.s="savegame02.sav"; sample(); assert(strstr(line, "ready=1"));
                control.visible=false; sample(); assert(strstr(line, "ready=0"));
                control.visible=true; sample(); control.enabled=false; sample();
                assert(strstr(line, "ready=0"));
                control.enabled=true; sample(); list.token=0; sample();
                assert(strstr(line, "ready=0") && strstr(line, "slot=0"));
                list.token=1; list.columns=2; sample(); assert(strstr(line, "ready=0"));
                list.columns=3; list.rows=1; sample(); assert(strstr(line, "ready=0"));
                list.row=-1; sample(); assert(strstr(line, "ready=0"));
                menu.id=196; sample(); assert(strstr(line, "active=0 ready=0"));
                menu.id=145; list.row=0; t.Sample(false);
                assert(strstr(line, "pause=0 active=1 ready=1"));
                for (int i=0; i<64; ++i) {control.enabled=!control.enabled; sample();}
                assert(writes == 32 && strstr(line, "active=0 ready=0") && strstr(line, "capped=1"));
            }
        """)
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp) / "load_trace"
            subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                            "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie",
                            "-x", "c++", "-", "-o", str(binary)], input=harness, text=True,
                           check=True, timeout=30)
            subprocess.run([str(binary)], check=True, timeout=5)

    def test_terminal_focus_is_local_ready_and_bounded(self) -> None:
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        start = runtime.index("struct TerminalMenuTrace {")
        trace = runtime[start:runtime.index("\n};", start) + 3]
        self.assertIn("if (death_dialog) terminal_trace.Sample();", runtime)
        harness = textwrap.dedent(r"""
            #include <cassert>
            #include <cstddef>
            enum { IDD_DEATH_OPTIONS = 196, IDD_FAILED_OPTIONS = 197, IDD_MENU_LOAD_SP_GAME = 145 };
            struct DialogControlClass {
                int id; bool visible, enabled;
                int Get_ID() { return id; }
                bool Is_Visible() { return visible; }
                bool Is_Enabled() { return enabled; }
            };
            struct DialogBaseClass {
                int id; DialogControlClass *item;
                int Get_Dlg_ID() { return id; }
                DialogControlClass *Get_Dlg_Item(int key) {
                    return item && item->id == key ? item : nullptr;
                }
            };
            namespace DialogMgrClass {
                DialogBaseClass *active;
                DialogControlClass *focus;
                DialogBaseClass *Get_Active_Dialog() { return active; }
                DialogControlClass *Get_Focus() { return focus; }
            }
            int dialog, focused, ready, writes;
            void A30_Vita_Log(const char *, int d, int f, int r) {
                dialog = d; focused = f; ready = r; ++writes;
            }
        """) + trace + textwrap.dedent(r"""
            int main() {
                TerminalMenuTrace t;
                DialogControlClass button{1226, true, true}, stale = button;
                DialogBaseClass popup{197, &button};
                t.Sample();
                DialogMgrClass::active = &popup;
                DialogMgrClass::focus = &stale;
                t.Sample();
                assert(writes == 1 && dialog == 197 && !ready && focused == -1);
                DialogMgrClass::focus = &button;
                t.Sample(); t.Sample();
                assert(writes == 2 && ready && focused == 1226);
                button.enabled = false;
                t.Sample();
                assert(writes == 3 && !ready);
                button.enabled = true; button.visible = false;
                t.Sample(); assert(!ready);
                popup.id = 145;
                button.visible = true;
                t.Sample(); assert(ready && dialog == 145);
                popup.id = 128;
                t.Sample(); assert(dialog == 145);
                popup.id = 196;
                t.Sample(); assert(dialog == 196);
                for (int i = 0; i < 100; ++i) { button.id++; t.Sample(); }
                assert(writes == 16);
            }
        """)
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp) / "terminal"
            subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-x", "c++",
                            "-", "-o", str(binary)], input=harness, text=True, check=True, timeout=30)
            subprocess.run([str(binary)], check=True, timeout=5)

    def test_early_death_notice_is_once_per_world_and_does_not_end_play(self) -> None:
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        start = runtime.index("void Observe_Campaign_Player_Death(")
        observer = runtime[start:runtime.index("\n}", start) + 2]
        # Compile the actual Vita observer with an instrumented player and writer.
        harness = textwrap.dedent(r"""
            #include <cassert>
            #include <cstdint>
            #include <cstdio>
            #include <string>
            struct SoldierGameObj {
                int state;
                bool Is_Dead() const { return state == 1; }
                bool Is_Destroyed() const { return state == 2; }
                int Get_ID() const { return 17; }
            };
            static SoldierGameObj *star;
            namespace CombatManager { SoldierGameObj *Get_The_Star() { return star; } }
            static unsigned syncs;
            static std::string output;
            static uint64_t sceKernelGetProcessTimeWide() { return 5000000001ULL; }
            static void A30_Vita_Log(const char *fmt, unsigned f, int id, int d, int gone,
                                     unsigned long long t) {
                char line[160];
                std::snprintf(line, sizeof(line), fmt, f, id, d, gone, t);
                output += line;
            }
            static bool Renegade_Runtime_Log_Request_Sync() {
                assert(!output.empty());
                ++syncs;
                return false; // writer unavailable: no synchronous fallback
            }
        """) + observer + textwrap.dedent(r"""
            int main() {
                bool reported = false;
                SoldierGameObj player = {0};
                Observe_Campaign_Player_Death(reported, 0);
                star = &player;
                Observe_Campaign_Player_Death(reported, 1);
                assert(!reported && !syncs && output.empty());
                player.state = 1;
                Observe_Campaign_Player_Death(reported, 2);
                assert(reported && syncs == 1 && player.state == 1);
                assert(output == "A4 player death: v=1 frame=2 player=17 death=1 destroyed=0 t_us=5000000001\n");
                player.state = 2;
                Observe_Campaign_Player_Death(reported, 3);
                assert(syncs == 1);
                reported = false;
                output.clear();
                Observe_Campaign_Player_Death(reported, 4);
                assert(reported && syncs == 2 && player.state == 2);
                assert(output == "A4 player death: v=1 frame=4 player=17 death=0 destroyed=1 t_us=5000000001\n");
            }
        """)
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "observer"
            subprocess.run(["g++", "-std=c++11", "-Wall", "-Wextra", "-Werror", "-x", "c++",
                            "-", "-o", str(out)], input=harness, text=True, check=True)
            subprocess.run([str(out)], check=True)

        restart = runtime.index("result.star_killed_observed = false;")
        self.assertIn("player_death_reported = false;", runtime[restart:restart + 250])
        loop = runtime[runtime.index("A31_Interactive_Run_Simulation_Frame();", restart):]
        sample = loop.index("A31_Interactive_Get_Mission_Completion_State();")
        end = loop.index("const bool first_star_death", sample)
        gate = loop[sample:end]
        for token in ("!multiplayer_client", "IS_MISSION", "!was_suspended",
                      "combat_mode->Is_Active()", "!mission_state.star_killed_observed",
                      "!mission_state.completion_observed", "DialogMgrClass::Get_Dialog_Count() == 0",
                      "Observe_Campaign_Player_Death(player_death_reported, result.frames)"):
            self.assertIn(token, gate)
        self.assertIn("A4 death: original popup active dialogs=%d id=%d", loop)
        self.assertIn("popup ? popup->Get_Dlg_ID() : -1", loop)

    def test_dependency_free_latch_preserves_first_terminal_result(self) -> None:
        source = textwrap.dedent(
            r"""
            #include <cassert>
            #include "port/platform/a31_mission_completion_latch.h"

            int main() {
                A31MissionCompletionLatch latch;
                A31MissionCompletionState state = latch.State();
                assert(!state.completion_observed);
                assert(!state.mission_succeeded);
                assert(!state.star_killed_observed);

                assert(latch.Mission_Complete(true));
                assert(!latch.Mission_Complete(false));
                assert(!latch.Mission_Complete(true));
                state = latch.State();
                assert(state.completion_observed);
                assert(state.mission_succeeded);
                assert(!state.star_killed_observed);

                latch.Reset();
                assert(latch.Mission_Complete(false));
                assert(!latch.Mission_Complete(true));
                assert(!latch.Mission_Complete(false));
                latch.Star_Killed();
                state = latch.State();
                assert(state.completion_observed);
                assert(!state.mission_succeeded);
                assert(state.star_killed_observed);
                return 0;
            }
            """
        )
        with tempfile.TemporaryDirectory(prefix="renegade-mission-latch-") as tmp:
            test_cpp = Path(tmp) / "mission_latch_test.cpp"
            executable = Path(tmp) / "mission_latch_test"
            test_cpp.write_text(source, encoding="utf-8")
            subprocess.run(
                [
                    "g++",
                    "-std=c++11",
                    "-Wall",
                    "-Wextra",
                    "-Werror",
                    "-I",
                    str(ROOT),
                    str(test_cpp),
                    "-o",
                    str(executable),
                ],
                check=True,
            )
            subprocess.run([str(executable)], check=True)

    def test_late_failure_cannot_open_a_popup_after_victory(self) -> None:
        boundary = (ROOT / "port/platform/a31_gameplay_boundary.cpp").read_text()
        start = boundary.index("class A31VitaCombatMiscHandler final")
        handler = boundary[start:boundary.index("\n};", start) + 3]
        source = r"""
            #include <cassert>
            #include "port/platform/a31_mission_completion_latch.h"
            #define __vita__ 1
            #define RENEGADE_A4_ORIGINAL_FRONTEND 1
            #define RENEGADE_VITA_M00_DEMO 0
            bool IS_MISSION = false;
            A31MissionCompletionLatch g_mission_completion_latch;
            struct CombatMiscHandlerClass {};
            struct RenegadeScopedPopupLayout {};
            int failed = 0;
            namespace cGod {
                void Mission_Failed() { ++failed; }
                void Star_Killed() {}
            }
        """ + handler + r"""
            int main() {
                A31VitaCombatMiscHandler h;
                h.Mission_Complete(false);
                assert(!g_mission_completion_latch.State().completion_observed);
                IS_MISSION = true;
                h.Mission_Complete(true);
                h.Mission_Complete(false);
                assert(!failed && g_mission_completion_latch.State().mission_succeeded);
                g_mission_completion_latch.Reset();
                h.Mission_Complete(false);
                h.Mission_Complete(false);
                h.Mission_Complete(true);
                assert(failed == 1 && !g_mission_completion_latch.State().mission_succeeded);
                g_mission_completion_latch.Reset();
                h.Mission_Complete(false);
                assert(failed == 2);
            }
        """
        with tempfile.TemporaryDirectory(prefix="renegade-mission-popup-") as tmp:
            exe = Path(tmp) / "popup"
            subprocess.run(["c++", "-std=c++11", "-I", str(ROOT), "-x", "c++", "-", "-o", exe],
                           check=True, input=source, text=True)
            subprocess.run([exe], check=True)

    def test_vita_adapter_uses_original_combat_misc_handler_seam(self) -> None:
        boundary = (ROOT / "port/platform/a31_gameplay_boundary.cpp").read_text(
            encoding="utf-8"
        )
        self.assertIn(
            "class A31VitaCombatMiscHandler final : public CombatMiscHandlerClass",
            boundary,
        )
        self.assertIn(
            "CombatManager::Set_Combat_Misc_Handler(&g_vita_combat_misc_handler)",
            boundary,
        )
        self.assertIn("CombatManager::Set_Combat_Misc_Handler(NULL)", boundary)
        self.assertNotIn("CombatManager::Mission_Complete(", boundary)
        self.assertNotIn("Commands->Mission_Complete", boundary)
        self.assertNotIn("PendingCampaignContinue", boundary)
        self.assertRegex(boundary, r"if \(!success\) \{\s*RenegadeScopedPopupLayout popup_layout;\s*cGod::Mission_Failed\(\);")
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        for source in (boundary, runtime):
            for callback in ("Star_Killed", "Mission_Failed"):
                self.assertRegex(source, rf"RenegadeScopedPopupLayout popup_layout;\s*cGod::{callback}\(\);")

    def test_runtime_observes_callback_after_original_simulation(self) -> None:
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text(
            encoding="utf-8"
        )
        simulation = runtime.index("A31_Interactive_Run_Simulation_Frame();")
        observation = runtime.index(
            "A31_Interactive_Get_Mission_Completion_State();", simulation
        )
        self.assertGreater(observation, simulation)
        self.assertIn(
            "original Combat event observed success=%d frame=%u", runtime
        )
        self.assertIn(
            "result.mission_completion_observed && result.mission_succeeded",
            runtime,
        )
        diagnostic_guard = (
            "#if !RENEGADE_VITA_M00_DEMO && "
            "RENEGADE_VITA_DEVELOPMENT_CHECKPOINT\n"
        )
        diagnostic_call = runtime.index("CombatManager::Mission_Complete(true);", simulation)
        diagnostic_start = runtime.rindex(diagnostic_guard, simulation, diagnostic_call)
        diagnostic_end = runtime.index("#endif", diagnostic_start) + len("#endif")
        diagnostic_only = runtime[diagnostic_start:diagnostic_end]
        self.assertIn("CombatManager::Mission_Complete(true);", diagnostic_only)
        normal_runtime = runtime[:diagnostic_start] + runtime[diagnostic_end:]
        self.assertNotIn("CombatManager::Mission_Complete(", normal_runtime)
        self.assertNotIn("Commands->Mission_Complete", runtime)
        self.assertIn("!result.mission_completion_observed", runtime)
        self.assertIn(
            "(result.mission_completion_observed && !result.mission_succeeded)",
            runtime,
        )
        self.assertIn("bool restart_source_is_save = false;", runtime)
        self.assertIn("&restart_source_is_save", runtime)
        self.assertIn("!restart_source_is_save", runtime)

    def test_reload_preserves_native_completion_observer_through_level_start(self) -> None:
        combat_mode = (ROOT / "staging/commando/combatgmode.cpp").read_text(
            encoding="utf-8"
        )
        self.assertIn('#include "a31_interactive_runtime_policy.h"', combat_mode)
        pre_load = combat_mode.index("CombatManager::Pre_Load_Level")
        restart_observer = combat_mode.index(
            "A31_Interactive_Restart_Mission_Completion_Observation()", pre_load
        )
        threaded_load = combat_mode.index("Load_Level_Threaded", restart_observer)
        self.assertLess(pre_load, restart_observer)
        self.assertLess(restart_observer, threaded_load)
        guarded_block = combat_mode[restart_observer:threaded_load]
        self.assertIn(
            "CombatManager::Set_Combat_Misc_Handler( &GameMiscHandler )",
            guarded_block,
        )

    def test_process_success_requires_orderly_original_runtime_exit(self) -> None:
        main = (ROOT / "port/platform/vita/a30_main.cpp").read_text(
            encoding="utf-8"
        )
        self.assertIn("const bool gameplay_ok = interactive.attempted", main)
        self.assertIn("runtime_ok = gameplay_ok || (interactive.frontend_exit_requested", main)
        self.assertIn("interactive.clean_exit_requested", main)
        self.assertIn("interactive.teardown_completed", main)
        self.assertIn("const int exit_code = runtime_ok ? 0 : 1", main)

    def test_progress_flight_recorder_is_read_only_and_control_gated(self) -> None:
        boundary = (ROOT / "port/platform/a31_gameplay_boundary.cpp").read_text(
            encoding="utf-8"
        )
        progress = boundary.split(
            "A31MissionProgressState A31_Interactive_Get_Mission_Progress_State()",
            1,
        )[1].split("void A31_Interactive_Run_Simulation_Frame()", 1)[0]
        self.assertIn("ObjectiveManager::Get_Objective_Count()", progress)
        self.assertIn("ObjectiveManager::Get_Objective(index)", progress)
        self.assertIn("star->Is_Control_Enabled()", progress)
        self.assertIn("ConversationMgrClass::Get_Active_Conversation_Count()", progress)
        for mutation in (
            "Set_Objective_Status",
            "Add_Objective",
            "->Control_Enable(",
            "Start_Conversation",
            "Mission_Complete",
        ):
            self.assertNotIn(mutation, progress)

        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text(
            encoding="utf-8"
        )
        self.assertIn(
            "original player control available for route activation", runtime
        )
        control_gate = runtime.split(
            "if (!tutorial_control_ready_observed", 1
        )[1].split("}", 1)[0]
        self.assertIn("mission_progress.player_control_enabled", control_gate)
        self.assertNotIn("mission_progress.objective_status[0] == 0", control_gate)


if __name__ == "__main__":
    unittest.main()
