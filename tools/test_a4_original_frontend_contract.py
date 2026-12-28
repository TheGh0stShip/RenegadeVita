import pathlib
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[1]


class A4OriginalFrontendContractTests(unittest.TestCase):
    def test_vita_footer_and_port_credit_follow_original_controls(self):
        commando = ROOT / "staging/commando"
        menu = (commando / "dlgmainmenu.cpp").read_text()
        footer = menu.split("MainMenuDialogClass::Update_Version_Number (void)", 1)[1]
        vita = footer.split("#if defined(__vita__)", 1)[1].split("#else", 1)[0]
        self.assertIn("version_string(RENEGADE_BUILD_DISPLAY_LABEL, true)", vita)
        self.assertNotIn("Get_Version_Number", vita)
        self.assertIn("Set_Dlg_Item_Text (IDC_VERSION_STATIC, version_string)", footer)
        credits = (commando / "dlgcredits.cpp").read_text()
        self.assertIn('CREDITS_TXT_FILENAME\t= "credits.txt"', credits)
        self.assertLess(credits.index("PlayStation Vita Port\\nTheGh0stShip"),
                        credits.index("credits += wide_text;"))
        self.assertLess(credits.index("<bold>Graphics\\nvitaGL"),
                        credits.index("<bold>TT Patch\\nTiberian Technologies"))
        self.assertLess(credits.index("<bold>TT Patch\\nTiberian Technologies"),
                        credits.index("credits += wide_text;"))
        self.assertLess(credits.index("credits += wide_text;"),
                        credits.index("Set_Dlg_Item_Text (IDC_CREDITS_EDIT, credits)"))

    def test_campaign_first_ignores_only_empty_native_menu_session(self):
        patch = (ROOT / "port/patches/commando-a4-gameinitmgr-frontend-start-latch.patch").read_text()
        staged = (ROOT / "staging/commando/gameinitmgr.cpp").read_text()
        guard = "A4_Frontend_Is_Menu_Loop_Active() && !Is_Game_In_Progress()"
        self.assertIn("!RENEGADE_VITA_M00_DEMO", patch)
        self.assertIn(guard, patch)
        self.assertIn(guard, staged)
        self.assertIn("if ( !IS_MISSION && (!Is_Game_In_Progress()))", staged)
        self.assertLess(staged.index(guard), staged.index("// Do nothing if the game is not in progress."))

    def test_practice_and_multiplayer_use_original_loading_backdrops(self):
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        selector = runtime[runtime.index("bool Initialize(const char *mission_archive,"):
                           runtime.index("Screen = Commando_Create_Original_Loading_Screen();")]
        self.assertIn("kSkirmishPracticeLoadBackdropNumber = 96", runtime)
        self.assertIn("kCncMultiplayerLoadBackdropNumber = 94", runtime)
        self.assertIn("if (skirmish_practice)", selector)
        self.assertIn("if (multiplayer_client)", selector)
        self.assertIn("CampaignManager::Select_Backdrop_Number_By_MP_Type(", selector)
        self.assertIn("cGameData::Get_Mission_Number_From_Map_Name(mission_archive)", selector)
        self.assertIn("selected_archive, selected_source.skirmish_selected,", runtime)

    def test_display_owners_share_the_native_console_layout(self):
        # A quoted consolemode.h beside these sources finds the Win32 class.
        commando = ROOT / "staging/commando"
        native = ROOT / "port/compatibility/include"
        self.assertIn('#include "a31_console_stub.h"', (native / "consolemode.h").read_text())
        self.assertFalse((commando / "a31_console_stub.h").exists())
        for owner in ("textdisplay.cpp", "multihud.cpp"):
            source = (commando / owner).read_text("latin1")
            self.assertIn('#include "a31_console_stub.h"', source)
            self.assertNotIn('#include "consolemode.h"', source)
            self.assertIn("if (!ConsoleBox.Is_Exclusive())", source)
        display = (commando / "textdisplay.cpp").read_text("latin1")
        init = display.split("TextDisplayGameModeClass::Init()", 1)[1].split(
            "TextDisplayGameModeClass::Shutdown()", 1)[0]
        self.assertIn("VerticalScroll = 0.0f;", init)

    def test_full_port_links_original_multiplayer_hud(self):
        cmake = (ROOT / "CMakeLists.txt").read_text()
        wrapper = (ROOT / "port/compatibility/include/a31_multihud_stub.h").read_text()
        stage = (ROOT / "tools/stage_sources.sh").read_text()
        self.assertIn("${RENEGADE_STAGE}/commando/multihud.cpp", cmake)
        self.assertIn('#include "multihud.h"', wrapper)
        self.assertIn("commando-a35-multihud-static-owner.patch", stage)

    def test_remote_player_wait_uses_original_loading_timeout_window(self):
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        complete = runtime.index("if (!remote_join.Complete_World_Load")
        start = runtime.rindex("if (direct_client) {", 0, complete)
        block = runtime[start:runtime.index("local_player = cNetwork::Get_My_Player_Object();", complete)]
        self.assertIn("A31ClientConnect::Service_Loading(", runtime[start:complete])
        self.assertIn('Render_Original_Progress("remote_player_replication", false)', block)
        self.assertIn("cNetUtil::SERVER_CONNECTION_LOSS_TIMEOUT", block)
        self.assertIn("cNetUtil::SERVER_CONNECTION_LOSS_TIMEOUT_LOADING_ALLOWANCE", block)
        self.assertIn("remote_join.Poll() == A31ClientConnect::WaitingPlayer", block)
        self.assertIn("!Is_Start_Pressed()", block)
        self.assertNotIn("30000000ULL", block)

    def test_remote_purchase_diagnostic_uses_original_terminal_only_after_player_ready(self):
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        ready = runtime.index('"interactive_session_ready"')
        diagnostic = runtime.index('"ux0:data/renegade/user/config/dev-tt-purchase-menu-once.flag"')
        frame_loop = runtime.index("while (true) {", diagnostic)
        block = runtime[ready:frame_loop]
        self.assertLess(ready, diagnostic)
        self.assertIn("if (direct_client) {", block)
        self.assertIn("star->Get_Player_Data() != local_player", block)
        self.assertIn("terminal == NULL || remove(terminal_request) != 0", block)
        self.assertIn("terminal->Display_Default_Terminal_For_Player(star);", block)
        self.assertNotIn("VendorClass::Purchase_Item", block)

    def test_full_port_updates_and_renders_original_gameplay_dialogs(self):
        gameplay = (ROOT / "port/platform/a31_gameplay_boundary.cpp").read_text()
        mainloop = (ROOT / "staging/commando/mainloop.cpp").read_text()
        gamemode = (ROOT / "staging/commando/gamemode.cpp").read_text()
        self.assertIn("DialogMgrClass::On_Frame_Update ();", mainloop)
        self.assertIn("DialogMgrClass::Render();", gamemode)
        guard = "#if defined(__vita__) && defined(RENEGADE_A4_ORIGINAL_FRONTEND) && !RENEGADE_VITA_M00_DEMO"
        think = gameplay[gameplay.index("void A31_Interactive_Run_Simulation_Frame()"):
                         gameplay.index("A31_Interactive_Apply_Render_Capabilities();")]
        render = gameplay[gameplay.index("A31InteractiveRenderTrace A31_Interactive_Run_Render_Frame"):
                          gameplay.index("trace.text_display_available =")]
        self.assertIn("Input::Update();\n" + guard + "\n\t\tA4_Frontend_Pump_WWUI_Key_Transitions();", think)
        self.assertIn(guard + "\n\tDialogMgrClass::On_Frame_Update();", think)
        self.assertIn(guard + "\n\t\tDialogMgrClass::Render();", render)
        self.assertLess(think.index("Input::Update();"),
                        think.index("A4_Frontend_Pump_WWUI_Key_Transitions();"))
        self.assertLess(think.index("CombatManager::Think();"),
                        think.index("DialogMgrClass::On_Frame_Update();"))
        self.assertLess(render.index("ObjectiveManager::Render_Viewer();"),
                        render.index("DialogMgrClass::Render();"))

    def test_eva_exit_returns_to_frontend_after_clean_session_teardown(self):
        runtime = (ROOT / "port" / "platform" / "vita" / "a31_vita_runtime.cpp").read_text()
        pause_result = runtime[runtime.index("if (!Run_Original_Gameplay_Pause_Menu(frontend_menu_mode"):
                               runtime.index("if (Is_Start_Pressed())")]
        self.assertIn("if (request.reload_requested)", pause_result)
        self.assertIn("else if (request.exit_requested &&", pause_result)
        self.assertIn("!Renegade_Vita_Input_Route_Replay_Exit_Requested()", pause_result)
        self.assertIn("result.return_to_menu_requested = true;", pause_result)
        self.assertIn("result.start_exit_requested = true;", pause_result)

    def test_campaign_reload_accepts_only_valid_original_single_player_saves(self):
        runtime = (ROOT / "port" / "platform" / "vita" / "a31_vita_runtime.cpp").read_text()
        handoff = runtime[runtime.index("bool Run_Original_Frontend_Intro_And_Menu("):]
        handoff = handoff[:handoff.index("unsigned frontend_frame = 0U;")]

        self.assertIn("#if RENEGADE_VITA_M00_DEMO", handoff)
        self.assertIn("reload_valid = A4_Frontend_Is_Tutorial_Source(reload_source);", handoff)
        self.assertIn("A4_Frontend_Resolve_Single_Player_Archive(reload_source,", handoff)
        self.assertIn("? !reload_is_save && reload_replay_difficulty <= 3 : reload_is_save);", handoff)
        self.assertIn("if (reload_valid) {", handoff)

    def test_cmake_selects_original_frontend_and_boundary_sources(self):
        cmake = (ROOT / "CMakeLists.txt").read_text()
        host_cmake = (ROOT / "tools" / "host_a30_definitions" / "CMakeLists.txt").read_text()

        self.assertIn("option(RENEGADE_A4_ORIGINAL_FRONTEND", cmake)
        for token in (
            "${RENEGADE_STAGE}/wwui/dialogmgr.cpp",
            "${RENEGADE_STAGE}/wwui/wwuiinput.cpp",
            "${RENEGADE_STAGE}/wwui/menudialog.cpp",
            "${RENEGADE_STAGE}/wwui/menubackdrop.cpp",
            "${RENEGADE_STAGE}/commando/renegadedialogmgr.cpp",
            "${RENEGADE_STAGE}/commando/dlgmainmenu.cpp",
            "${RENEGADE_STAGE}/commando/dialogtests.cpp",
            "${RENEGADE_STAGE}/commando/dlgloadspgame.cpp",
            "${RENEGADE_STAGE}/commando/mainmenutransition.cpp",
            "${RENEGADE_STAGE}/commando/gamemode.cpp",
            "${RENEGADE_STAGE}/commando/gamemenu.cpp",
            "${RENEGADE_STAGE}/commando/movie.cpp",
            "${RENEGADE_STAGE}/binkmovie/subtitle.cpp",
            "${RENEGADE_STAGE}/binkmovie/subtitleparser.cpp",
            "${RENEGADE_STAGE}/binkmovie/subtitlemanager.cpp",
            "${RENEGADE_STAGE}/combat/savegame.cpp",
            "port/platform/renegade_dialog_resource_provider.cpp",
            "port/platform/a4_frontend_lifecycle_boundary.cpp",
            "port/platform/a4_binkmovie_boundary.cpp",
            "port/platform/renegade_movie_subtitles.cpp",
        ):
            self.assertIn(token, cmake)

        for token in (
            "RENEGADE_A4_ORIGINAL_FRONTEND=1",
            "RENEGADE_A4_ORIGINAL_GAMEMODE=1",
            "RENEGADE_A4_ORIGINAL_MOVIE_OWNER=1",
            "RENEGADE_VITA_FRONTEND_SINGLEPLAYER=1",
            "RENEGADE_VITA_A4_FRONTEND_PORT_SOURCES=7",
        ):
            self.assertIn(token, cmake)
            self.assertIn(token, host_cmake)

        self.assertIn("${RV_STAGE}/commando/movie.cpp", host_cmake)
        self.assertIn("${RV_ROOT}/port/platform/a4_binkmovie_boundary.cpp", host_cmake)
        self.assertIn("${RV_ROOT}/port/platform/renegade_movie_subtitles.cpp", host_cmake)
        for owner in ("subtitle.cpp", "subtitleparser.cpp", "subtitlemanager.cpp"):
            self.assertIn("${RV_STAGE}/binkmovie/" + owner, host_cmake)

    def test_frontend_staging_patches_are_deterministic_and_original_owner_scoped(self):
        stage_sources = (ROOT / "tools" / "stage_sources.sh").read_text()
        gameinit_patch = (
            ROOT / "port" / "patches" / "commando-a4-gameinitmgr-frontend-start-latch.patch"
        ).read_text()
        movie_patch = (
            ROOT / "port" / "patches" / "commando-a4-movie-vita-provider-boundary.patch"
        ).read_text()
        staged_gameinit = (ROOT / "staging" / "commando" / "gameinitmgr.cpp").read_text()
        staged_movie = (ROOT / "staging" / "commando" / "movie.cpp").read_text()

        for patch_name in (
            "commando-a4-gameinitmgr-frontend-start-latch.patch",
            "commando-a4-movie-vita-provider-boundary.patch",
            "a4-post-movie-mainmenu-hardening.patch",
        ):
            self.assertIn(patch_name, stage_sources)
            self.assertIn("--fuzz=0 --no-backup-if-mismatch", stage_sources)

        latch_index = gameinit_patch.index("A4_Frontend_Latch_Start_Game")
        return_index = gameinit_patch.index("return ;", latch_index)
        self.assertLess(latch_index, return_index)
        self.assertIn('#include "a4_frontend_lifecycle_boundary.h"', gameinit_patch)
        self.assertIn("A4_Frontend_Latch_Start_Game(map_name, teamChoice, clanID)", staged_gameinit)

        self.assertIn("MovieGameModeClass::Start_Movie", movie_patch)
        self.assertIn("Play_Movie( filename );", movie_patch)
        self.assertIn("RENEGADE_A4_ORIGINAL_FRONTEND", staged_movie)
        self.assertIn("Play_Movie( filename );", staged_movie)

    def test_vita_freetype_text_pipeline_covers_all_frontend_and_hud_styles(self):
        provider = (
            ROOT / "port" / "renderer" / "vita" / "renegade_freetype_font_provider.cpp"
        ).read_text()
        runtime = (ROOT / "port" / "platform" / "vita" / "a31_vita_runtime.cpp").read_text()
        stage_sources = (ROOT / "tools" / "stage_sources.sh").read_text()
        glyph_patch = (
            ROOT / "port" / "patches" / "ww3d2-a35-freetype-glyph-raster-safety.patch"
        ).read_text()
        atlas_patch = (
            ROOT / "port" / "patches" / "ww3d2-a35-render2d-text-atlas-vita-diagnostics.patch"
        ).read_text()
        uv_patch = (
            ROOT / "port" / "patches" / "ww3d2-a35-render2d-text-atlas-uv.patch"
        ).read_text()
        dialog_patch = (
            ROOT / "port" / "patches" / "wwui-a35-dialog-template-vita-diagnostics.patch"
        ).read_text()
        staged_sentence = (ROOT / "staging" / "ww3d2" / "render2dsentence.cpp").read_text()
        staged_dialog_parser = (ROOT / "staging" / "wwui" / "dialogparser.cpp").read_text()

        self.assertIn("if (file->Open(FileClass::READ))", provider)
        self.assertNotIn("file->Is_Available() && file->Open(FileClass::READ)", provider)
        self.assertIn("bitmap.pixel_mode != FT_PIXEL_MODE_GRAY", provider)
        self.assertIn("bitmap.width == 0U || bitmap.rows == 0U || bitmap.buffer == nullptr", provider)
        self.assertIn("source_row_start", provider)
        self.assertIn("source_column_start", provider)
        self.assertIn("bitmap.pitch < 0", provider)
        self.assertIn("physical_row", provider)
        self.assertIn("int Glyph_Cell_Width(FT_GlyphSlot glyph)", provider)
        self.assertIn("glyph->bitmap_left", provider)
        self.assertIn("bitmap_left + bitmap_width", provider)
        self.assertIn("std::min(0, bitmap_left)", provider)
        self.assertIn("int Glyph_Bitmap_Target_Left(FT_GlyphSlot glyph)", provider)

        for style in (
            "FONT_TITLE",
            "FONT_LG_CONTROLS",
            "FONT_CONTROLS",
            "FONT_LISTS",
            "FONT_TOOLTIPS",
            "FONT_MENU",
            "FONT_SM_MENU",
            "FONT_HEADER",
            "FONT_BIG_HEADER",
            "FONT_CREDITS",
            "FONT_CREDITS_BOLD",
            "FONT_INGAME_TXT",
            "FONT_INGAME_BIG_TXT",
            "FONT_INGAME_SUBTITLE_TXT",
            "FONT_INGAME_HEADER_TXT",
        ):
            self.assertIn(f'StyleMgrClass::{style}', runtime)
            self.assertIn(f'"{style}"', runtime)

        self.assertIn("spacing_0", runtime)
        self.assertIn("visible_pixels_a", runtime)
        self.assertIn("visible_columns_a", runtime)
        self.assertIn("Count_Visible_Glyph_Columns", runtime)
        self.assertIn("Minimum_Visible_Glyph_Columns", runtime)
        self.assertIn("font->Blit_Char(static_cast<WCHAR>('A')", runtime)
        self.assertIn("font->Blit_Char(static_cast<WCHAR>('0')", runtime)
        self.assertIn(
            "(glyph_a_ok || glyph_0_ok)",
            runtime,
        )
        self.assertIn("ww3d2-a35-freetype-glyph-raster-safety.patch", stage_sources)
        self.assertIn("ww3d2-a35-render2d-text-atlas-vita-diagnostics.patch", stage_sources)
        self.assertIn("ww3d2-a35-render2d-text-atlas-uv.patch", stage_sources)
        self.assertIn("wwui-a35-dialog-template-vita-diagnostics.patch", stage_sources)
        self.assertIn("bool rasterized = false;", glyph_patch)
        self.assertIn("::memset(curr_buffer, 0", glyph_patch)
        self.assertIn("if (!rasterized)", glyph_patch)
        self.assertIn("char_width = 0;", glyph_patch)
        self.assertIn("A3.5 Render2D text atlas", atlas_patch)
        self.assertIn("alpha_pixels", atlas_patch)
        self.assertIn("TextureClass (desc.Width, desc.Height", atlas_patch)
        self.assertIn("uv_rect.Top *= v_scale", uv_patch)
        self.assertIn("A3.5 WWUI dialog template", dialog_patch)
        self.assertIn("Vita_Dialog_Text_Length", dialog_patch)
        self.assertIn("Vita_Dialog_Buffer_Remaining", dialog_patch)
        self.assertIn("Vita_Dialog_Copy_Translation", dialog_patch)
        self.assertIn("translated_len=%u copied_len=%u final_len=%u truncated=%d", dialog_patch)
        self.assertIn("bool rasterized = false;", staged_sentence)
        self.assertIn("::memset(curr_buffer, 0", staged_sentence)
        self.assertIn("if (!rasterized)", staged_sentence)
        self.assertIn("A3.5 Render2D text atlas", staged_sentence)
        self.assertIn("TextureClass (desc.Width, desc.Height", staged_sentence)
        self.assertIn("uv_rect.Top *= v_scale", staged_sentence)
        self.assertIn("A3.5 WWUI dialog template", staged_dialog_parser)
        self.assertIn("Vita_Dialog_Buffer_Remaining", staged_dialog_parser)
        self.assertIn("Vita_Dialog_Copy_Translation", staged_dialog_parser)
        self.assertIn("translated_len=%u copied_len=%u final_len=%u truncated=%d", staged_dialog_parser)

    def test_controller_navigation_maps_to_wwui_without_breaking_gameplay_keys(self):
        directinput = (ROOT / "port" / "platform" / "renegade_directinput.cpp").read_text()
        lifecycle = (ROOT / "port" / "platform" / "a4_frontend_lifecycle_boundary.cpp").read_text()
        header = (ROOT / "port" / "platform" / "a4_frontend_lifecycle_boundary.h").read_text()
        controls_doc = (ROOT / "docs" / "CONTROLS.md").read_text()

        self.assertIn('#include "a4_frontend_lifecycle_boundary.h"', directinput)
        self.assertIn("const bool frontend_menu_navigation = A4_Frontend_Is_Menu_Loop_Active();", directinput)
        self.assertIn("DialogMgrClass::Get_Dialog_Count() != 0;", directinput)
        self.assertIn("const bool gameplay_input_active = !dialog_navigation;", directinput)
        for key_name, sce_button in (
            ("VK_UP", "SCE_CTRL_UP"),
            ("VK_DOWN", "SCE_CTRL_DOWN"),
            ("VK_LEFT", "SCE_CTRL_LEFT"),
            ("VK_RIGHT", "SCE_CTRL_RIGHT"),
        ):
            self.assertIn(f"Set_Virtual_Key({key_name},", directinput)
            self.assertIn(f"dialog_navigation && (buttons & {sce_button}) != 0", directinput)

        for token in (
            "Set_Virtual_Key(VK_RETURN, (buttons & SCE_CTRL_CROSS) != 0);",
            "Set_Virtual_Key(VK_ESCAPE, (buttons & SCE_CTRL_CIRCLE) != 0);",
            "Set_Virtual_Key(VK_TAB, (buttons & SCE_CTRL_SELECT) != 0);",
            "CursorPos.X = front_touch.x;",
            "CursorPos.Y = front_touch.y;",
            "Set_Button(DIMouseButtons, DirectInput::BUTTON_MOUSE_LEFT & 0xFF",
            "front touch feeds original mouse cursor and left click",
            "g_rear_camera_down = ordinary_gameplay_input && back_touch.down &&",
            "ordinary_gameplay_input && (g_rear_camera_down || camera_toggle_chord ||",
            "(ordinary_gameplay_input || dialog_navigation) && (buttons & SCE_CTRL_UP) != 0",
            "(ordinary_gameplay_input || dialog_navigation) && (buttons & SCE_CTRL_DOWN) != 0",
            "(ordinary_gameplay_input || dialog_navigation) && (buttons & SCE_CTRL_LEFT) != 0",
            "(ordinary_gameplay_input || dialog_navigation) && (buttons & SCE_CTRL_RIGHT) != 0",
            "(ordinary_gameplay_input || dialog_navigation) && (buttons & SCE_CTRL_CROSS) != 0",
            # Crouch: raw Circle in dialogs, hold-or-latched Circle in gameplay.
            "(dialog_navigation && circle_crouch) ||\n\t\t(ordinary_gameplay_input && (crouch_held ||",
            "(ordinary_gameplay_input || dialog_navigation) &&\n\t\t(buttons & SCE_CTRL_TRIANGLE) != 0",
            "(ordinary_gameplay_input || dialog_navigation) &&\n\t\t(buttons & SCE_CTRL_SQUARE) != 0",
            "(ordinary_gameplay_input || dialog_navigation) &&\n\t\t(buttons & SCE_CTRL_LTRIGGER) != 0",
            "(ordinary_gameplay_input || dialog_navigation) &&\n\t\t(buttons & SCE_CTRL_RTRIGGER) != 0",
            "ordinary_gameplay_input ? left.x.logical : 0",
            "ordinary_gameplay_input ? left.y.logical : 0",
            "DirectInput::Read first entry captured=%d",
            "DirectInput::Read first controller buttons=%08X",
            "DirectInput::Read first touch front/back=%d/%d",
            "DirectInput::Read first complete",
        ):
            self.assertIn(token, directinput)
        self.assertIn("const bool start_pressed = (buttons & SCE_CTRL_START) != 0;", directinput)
        self.assertIn(
            "(frontend_menu_navigation || gameplay_input_active) && start_pressed",
            directinput,
        )
        self.assertIn(
            "START routed through original menu-toggle input; native EVA presenter owns pause",
            directinput,
        )

        self.assertIn("A4_Frontend_Pump_WWUI_Key_Transitions", header)
        self.assertIn("g_frontend_key_dispatcher.ProcessMessage(NULL, message", lifecycle)
        self.assertIn("WM_KEYDOWN", lifecycle)
        self.assertIn("WM_KEYUP", lifecycle)
        self.assertIn("WWUI focus navigation in menus and open dialogs", controls_doc)
        self.assertIn("Front touch", controls_doc)
        self.assertIn("mouse cursor", controls_doc)
        self.assertIn("Rear touch pad", controls_doc)
        self.assertIn("First-person / third-person camera toggle", controls_doc)

    def test_main_menu_tutorial_handoff_reaches_existing_original_m00_route(self):
        dialogtests = (ROOT / "staging" / "commando" / "dialogtests.cpp").read_text()
        gameinit = (ROOT / "staging" / "commando" / "gameinitmgr.cpp").read_text()
        runtime = (ROOT / "port" / "platform" / "vita" / "a31_vita_runtime.cpp").read_text()
        host = (ROOT / "tools" / "host_a30_definitions" / "a31_interactive_main.cpp").read_text()

        self.assertIn("GameInitMgrClass::Start_Game (TUTORIAL_MAP_NAME, -1, 0);", dialogtests)
        handoff_index = runtime.index("const bool frontend_tutorial_selected")
        direct_route_index = runtime.index("GameInitMgrClass::Initialize_SP();", handoff_index)
        self.assertLess(handoff_index, direct_route_index)
        self.assertIn("Run_Original_Frontend_Intro_And_Menu", runtime)
        startup_start = runtime.index("bool Run_Original_Frontend_Intro_And_Menu(")
        startup = runtime[startup_start:runtime.index("} // namespace", startup_start)]
        self.assertLess(
            startup.index("A4_Frontend_Begin_Menu_Loop();"),
            startup.index("Input::Menu_Enable(true);"),
        )
        self.assertLess(
            startup.index("Input::Menu_Enable(true);"),
            startup.index("Input::Update();"),
        )
        self.assertLess(
            startup.index("Input::Update();"),
            startup.index("Input::Menu_Enable(false);"),
        )
        self.assertIn("registered original CombatGameMode owner", runtime)
        self.assertIn("frontend_menu_mode_registered_for_handoff", runtime)
        self.assertIn("retained original Menu mode through Combat handoff", runtime)
        self.assertIn("removed retained Menu mode after Combat handoff", runtime)
        self.assertIn('GameModeManager::Find("Menu") == &frontend_menu_mode', runtime)
        layout = (ROOT / "port/platform/renegade_vita_frontend_layout.h").read_text()
        self.assertIn("kOriginalFrontendLogicalWidth = 800.0f", layout)
        self.assertIn("kOriginalFrontendLogicalHeight = 600.0f", layout)
        self.assertIn('#include "renegade_vita_frontend_layout.h"', runtime)
        self.assertIn("class A31VitaScopedFrontendRenderResolution", runtime)
        self.assertIn("Build_Original_Frontend_Presentation_Rect", runtime)
        self.assertIn("Apply_Original_Frontend_Presentation_Rect", runtime)
        self.assertIn("A31VitaScopedFrontendRenderResolution frontend_render_resolution;", runtime)
        self.assertIn('Validate_StyleMgr_Font_Glyphs("frontend-menu-stylemgr")', runtime)
        self.assertLess(
            startup.index("A31VitaScopedFrontendRenderResolution frontend_render_resolution;"),
            startup.index("RenegadeDialogMgrClass::Initialize();"),
        )
        self.assertIn("if (!tutorial_selected) RenegadeDialogMgrClass::Shutdown();", startup)
        self.assertNotIn("StyleMgrClass::Initialize_From_INI(kStyleManagerIni);", runtime[handoff_index:direct_route_index])
        retained_style_index = runtime.index(
            "stylemgr_initialized = frontend_tutorial_selected;",
            handoff_index,
        )
        self.assertIn("frontend_dialog_manager_retained = frontend_tutorial_selected;", runtime[handoff_index:direct_route_index])
        text_display_index = runtime.index(
            "original TextDisplayGameMode init after final StyleMgr",
            handoff_index,
        )
        self.assertLess(retained_style_index, text_display_index)
        self.assertLess(text_display_index, direct_route_index)
        combat_deactivate_index = runtime.index("frontend_combat_mode.Deactivate();")
        player_remove_index = runtime.index("cPlayerManager::Remove_All();")
        combat_remove_index = runtime.index("GameModeManager::Remove(&frontend_combat_mode);")
        menu_remove_index = runtime.rindex("GameModeManager::Remove(&frontend_menu_mode);")
        self.assertLess(combat_deactivate_index, menu_remove_index)
        self.assertLess(menu_remove_index, player_remove_index)
        self.assertLess(player_remove_index, combat_remove_index)
        self.assertIn(
            "retained inactive Combat mode through player/session teardown", runtime
        )
        self.assertIn(
            "removed original Combat mode after player/session teardown", runtime
        )
        self.assertIn("A4_Frontend_Latch_Start_Game", gameinit)
        self.assertIn("Validate_Frontend_Tutorial_Start_Latch", host)
        self.assertIn("frontend_tutorial_start_latched", host)
        self.assertIn("frontend_tutorial_latched_map", host)

    def test_pause_retains_original_owners_and_tears_down_dialogs_before_world(self):
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        gameplay = (ROOT / "port/platform/a31_gameplay_boundary.cpp").read_text()
        lifecycle = (ROOT / "port/platform/a4_frontend_lifecycle_boundary.cpp").read_text()
        patch = (ROOT / "port/patches/commando-a35-eva-native-dependencies.patch").read_text()
        pause = runtime[runtime.index("bool Run_Original_Gameplay_Pause_Menu("):
                        runtime.index("bool Try_Latch_Development_Save()")]
        for token in (
            "combat_mode->Suspend();", "A4_Frontend_Begin_Pause_Loop(death_dialog);",
            "A31VitaScopedFrontendRenderResolution frontend_render_resolution;",
            "A4_Frontend_Prime_WWUI_Key_Transitions();",
            "EVAEncyclopediaMenuClass::Display();", "cNetwork::Update();",
            "menu_mode.Think();", "A4_Frontend_Pump_WWUI_Key_Transitions();",
            "GameInitMgrClass::Continue_Game();", "A4_Frontend_End_Menu_Loop();",
        ):
            self.assertIn(token, pause)
        self.assertNotIn("GameModeManager::Think();", pause)
        self.assertNotIn("DialogMgrClass::Reset_Inputs();", pause)
        self.assertNotIn("RenegadeDialogMgrClass::Shutdown();", pause)
        self.assertLess(pause.index("Input::Update();"), pause.index("A4_Frontend_Prime_WWUI_Key_Transitions();"))
        self.assertLess(pause.index("A4_Frontend_Prime_WWUI_Key_Transitions();"), pause.index("EVAEncyclopediaMenuClass::Display();"))
        self.assertLess(pause.index("A4_Frontend_End_Menu_Loop();"), pause.rindex("Input::Update();"))
        self.assertIn("if (combat_mode->Is_Active()) A31_Vita_Request_Gameplay_Pause();", gameplay)
        pause_latch = lifecycle[lifecycle.index("void A4_Frontend_Begin_Pause_Loop(bool terminal_dialog)"):
                                lifecycle.index("void A4_Frontend_Prime_WWUI_Key_Transitions(void)")]
        self.assertIn("terminal_dialog_active = terminal_dialog", pause_latch)
        self.assertEqual(lifecycle.count("g_frontend_trace.terminal_dialog_active = false;"), 2)
        self.assertIn("menu_loop_active = true", pause_latch)
        self.assertNotIn("tutorial_start_latched = false", pause_latch)
        self.assertNotIn("exit_requested = false", pause_latch)
        self.assertLess(runtime.index("if (frontend_dialog_manager_retained) {", runtime.index("EVA tabs can retain live world/model pointers")),
                        runtime.index("frontend_combat_mode.Deactivate();"))
        self.assertLess(runtime.index("TextDisplayGameModeClass::Get_Instance()->Shutdown();"),
                        runtime.rindex("RenegadeDialogMgrClass::Shutdown();"))
        for control in ("IDC_HELP_BUTTON", "IDC_MENU_LOAD_SP_GAME_BUTTON", "IDC_MENU_SAVE_SP_GAME_BUTTON"):
            self.assertIn(f"Get_Dlg_Item ({control})->Enable (false);", patch)
        self.assertIn('L"Exit Demo"', patch)
        self.assertIn("Stop_Main_Loop (0);", patch)

    def test_checkpoint_launch_is_opt_in_and_preserves_original_save_ownership(self):
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        cmake = (ROOT / "CMakeLists.txt").read_text()
        build = (ROOT / "tools/build.sh").read_text()
        checkpoint = runtime[runtime.index("bool Try_Latch_Development_Save()"):
                             runtime.index("bool Run_Original_Frontend_Intro_And_Menu(")]
        self.assertIn('"Enable one-shot diagnostic save/mission launch requests; keep OFF for public packages" OFF)', cmake)
        self.assertIn("rv_development_checkpoint=${RENEGADE_DEVELOPMENT_CHECKPOINT:-0}", build)
        self.assertIn("#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT", checkpoint)
        self.assertIn("A31DevelopmentCheckpoint::Parse", checkpoint)
        self.assertIn("A4_Frontend_Resolve_Single_Player_Archive(source", checkpoint)
        self.assertIn("&& is_save", checkpoint)
        self.assertIn("A4_Frontend_Latch_Start_Game(source, -1, 0UL);", checkpoint)
        self.assertLess(checkpoint.index("A4_Frontend_Resolve_Single_Player_Archive(source"),
                        checkpoint.index("remove(request_path)"))
        self.assertNotIn("remove(source)", checkpoint)
        self.assertNotIn("CombatManager::Load", checkpoint)

    def test_native_console_never_suppresses_original_menu_or_movie_rendering(self):
        console_stub = (ROOT / "port" / "compatibility" / "include" / "a31_console_stub.h").read_text()
        game_mode = (ROOT / "staging" / "commando" / "gamemode.cpp").read_text()
        runtime = (ROOT / "port" / "platform" / "vita" / "a31_vita_runtime.cpp").read_text()

        # The original manager intentionally does not call any game-mode Render
        # while the desktop console owns the presentation surface.  Vita has no
        # such surface, so its boundary must release that original gate before
        # it enters the original intro/menu loop.
        self.assertIn("ConsoleModeClass(void) : Exclusive(false)", console_stub)
        self.assertIn("if (!ConsoleBox.Is_Exclusive())", game_mode)
        self.assertIn("ConsoleBox.Set_Exclusive(false);", runtime)
        self.assertIn(
            "native presentation console_exclusive=%d; original WWUI and Bink rendering enabled",
            runtime,
        )
        self.assertLess(
            runtime.index("ConsoleBox.Set_Exclusive(false);"),
            runtime.rindex("Run_Original_Frontend_Intro_And_Menu("),
        )

    def test_intro_movie_provider_uses_original_owner_and_vita_ffmpeg(self):
        movie = (ROOT / "staging" / "commando" / "movie.cpp").read_text()
        bink = (ROOT / "port" / "platform" / "a4_binkmovie_boundary.cpp").read_text()
        runtime = (ROOT / "port" / "platform" / "vita" / "a31_vita_runtime.cpp").read_text()
        host = (ROOT / "tools" / "host_a30_definitions" / "a31_interactive_main.cpp").read_text()
        known_gaps = (ROOT / "reports" / "KNOWN_GAPS.md").read_text()
        dependency_build = (ROOT / "tools" / "build_ffmpeg_bink_vita.sh").read_text()

        for token in (
            "MovieGameModeClass::Startup_Movies",
            "Start_Movie( \"DATA\\\\MOVIES\\\\EA_WW.BIK\" )",
            "Start_Movie( \"DATA\\\\MOVIES\\\\R_INTRO.BIK\" )",
            "RenegadeDialogMgrClass::Goto_Location (RenegadeDialogMgrClass::LOC_MAIN_MENU)",
        ):
            self.assertIn(token, movie)

        self.assertIn("BINKMovie::Play", bink)
        self.assertIn("A4_Frontend_Record_Bink_Play(filename);", bink)
        self.assertIn("A4_Frontend_Record_Bink_Skip(filename);", bink)
        self.assertIn("std::atomic<int64_t> g_presentation_start_us(0);", bink)
        self.assertIn("bool Start_Presentation_Clock(const char *reason)", bink)
        self.assertIn("g_presentation_start_us.compare_exchange_strong", bink)
        self.assertIn("presentation clock started reason=%s movie=%s", bink)
        self.assertIn("g_presentation_start_us.load(std::memory_order_acquire)", bink)
        self.assertIn("if (start_us <= 0) {\n\t\treturn 0;", bink)
        self.assertNotIn('Start_Presentation_Clock("audio-output-armed");', bink)
        self.assertNotIn('Start_Presentation_Clock("first-video-upload");', bink)
        render_start = bink.index("void BINKMovie::Render()")
        self.assertLess(bink.index("glEnd();", render_start),
                        bink.index('Start_Presentation_Clock("first-video-draw");', render_start))
        audio_start = bink.index("void *Audio_Output_Thread(void *)")
        self.assertLess(bink.index("g_presentation_start_us.load(std::memory_order_acquire) <= 0", audio_start),
                        bink.index("g_audio_count -= copied;", audio_start))
        self.assertIn("g_presentation_start_us.store(0, std::memory_order_release);", bink)
        self.assertNotIn("g_start_us", bink)
        for token in (
            "Renegade_Resolve_Path",
            "Build_FFmpeg_File_URL",
            "file:%s",
            "#include <psp2/ctrl.h>",
            "SCE_CTRL_START",
            "SCE_CTRL_CROSS",
            "SCE_CTRL_CIRCLE",
            "SCE_CTRL_TRIANGLE",
            "sceCtrlPeekBufferPositive",
            "Prime_Skip_Button_Latch",
            "Check_Skip_Request",
            "A4 Bink: skip requested buttons=%08X",
            "kUpdateBudgetUs",
            "kMaxBinkUpdateIterations",
            "update budget yield",
            "kMaxMovieUploadWidth = 320",
            "kMaxMovieUploadHeight = 240",
            "Configure_Video_Upload_Dimensions",
            "g_source_video_width",
            "g_source_video_height",
            "source=%dx%d upload=%dx%d max_upload=%dx%d",
            "avformat_open_input",
            "avcodec_find_decoder",
            "g_packet_pending",
            "Submit_Video_Packet",
            "Submit_Audio_Packet",
            "result == AVERROR(EAGAIN)",
            "sws_scale",
			"AV_PIX_FMT_RGBA",
			"kVideoUploadBytesPerPixel = 4U",
			"GL_UNSIGNED_BYTE",
			"upload_format=rgba8888",
            "swr_convert",
            "av_channel_layout_copy(&input_layout",
            "av_channel_layout_default(&input_layout, input_channels)",
            "audio resampler configured input_rate=%d input_channels=%d",
            "sceAudioOutOpenPort",
            "SCE_AUDIO_OUT_PORT_TYPE_MAIN",
            "SCE_AUDIO_OUT_PORT_TYPE_VOICE",
            "SCE_AUDIO_OUT_PORT_TYPE_BGM",
            "SCE_AUDIO_OUT_ERROR_PORT_FULL",
            "all audio output ports unavailable",
            "audio ring unavailable/full capacity=%u count=%u samples=%u movie=%s",
            "const size_t available = capacity - g_audio_count;",
            "capacity > 0U ? std::min(output.size(), g_audio_count) : 0U",
            "A4 Bink: audio output thread entry port=%d ring_samples=%u",
            "A4 Bink: audio output first buffer port=%d copied=%u drained=%d waits=%llu movie=%s",
			"kAudioStartupBufferCount = 6U",
			"kAudioStartupSamples",
			"A4 Bink: audio output armed; waiting for decoded startup samples=%u movie=%s",
			"A4 Bink: audio output worker armed after decoded startup samples=%u movie=%s",
			"if (start_output && !Start_Audio_Output_Thread())",
			"Drain_Deferred_Audio_Output();",
			"A4 Bink: final audio drain worker start failed; video continues",
            "Never submit a zero-filled startup/starvation buffer.",
            "const bool full_output_ready = capacity > 0U &&",
            "g_audio_count >= kAudioFramesPerBuffer * kAudioChannels;",
            "g_audio_wait_count.fetch_add(1U, std::memory_order_relaxed);",
            "sceKernelDelayThread(1000U);",
				"A4 Bink: playback stats reason=%s movie=%s upload_format=rgba8888 source=%dx%d upload=%dx%d storage=%dx%d wall_ms=%llu",
					"video_uploaded/dropped=%llu/%llu",
					"kVideoDropLatenessUs",
					"Drop_Pending_Video_If_Late",
					"Current_Movie_Elapsed_Us",
					"Queued_Audio_Samples",
					"Audio_Output_Under_Pressure",
					"const bool audio_pressure = Audio_Output_Under_Pressure();",
					"audio_pressure=%d queued_audio_samples=%u",
					"audio_queued_samples=%u",
					"std::max(g_frame_duration_us,",
					"SWS_FAST_BILINEAR",
				"A4 Bink: dropped late video frame",
            "audio_waits=%llu output_buffers/samples/partial=%llu/%llu/%llu",
            "audio_decode_calls/total/worst_us=%llu/%llu/%llu",
            "video_decode_calls/total/worst_us=%llu/%llu/%llu",
            "video_upload_calls/total/worst_us=%llu/%llu/%llu",
            "A4 Bink: update entry movie=%s audio=%d pending_packet=%d pending_video=%d texture=%d",
            "A4 Bink: first av_read_frame entry movie=%s",
            "A4 Bink: render entry movie=%s texture=%d pending_video=%d",
            "glTexSubImage2D",
            "g_texture_width = g_video_width;",
            "g_texture_height = g_video_height;",
            "const int intended_texture_width = g_texture_allocated ?",
            "const GLenum setup_error = glGetError();",
            "A4 Bink: texture setup failed error=%08X stale_error=%08X video=%dx%d storage=%dx%d texture=%u movie=%s",
            "A4 Bink: texture upload failed error=%08X stale_error=%08X video=%dx%d storage=%dx%d movie=%s",
            "first decoded video frame source=%dx%d upload=%dx%d",
            "first video texture upload complete texture=%u source=%dx%d upload=%dx%d storage=%dx%d",
            "A failure belongs to this movie.",
            "static_cast<GLfloat>(g_video_width) / static_cast<GLfloat>(g_texture_width)",
            "static_cast<GLfloat>(g_video_height) / static_cast<GLfloat>(g_texture_height)",
            "glOrtho(0.0, 1.0, 1.0, 0.0, -1.0, 1.0);",
            "glTexCoord2f(0.0F, 0.0F); glVertex3f(0.0F, 0.0F, 0.0F);",
            "glTexCoord2f(max_u, 0.0F); glVertex3f(1.0F, 0.0F, 0.0F);",
            "glTexCoord2f(0.0F, max_v); glVertex3f(0.0F, 1.0F, 0.0F);",
            "glTexCoord2f(max_u, max_v); glVertex3f(1.0F, 1.0F, 0.0F);",
            "texture0_enabled = glIsEnabled(GL_TEXTURE_2D);",
            "RenegadeVitaRenderer::Invalidate_Texture_State_Cache();",
            "movie open path logical=%s physical=%s url=%s",
        ):
            self.assertIn(token, bink)
        self.assertLess(
            bink.index("Build_FFmpeg_File_URL"),
            bink.index("avformat_open_input"),
        )
        self.assertLess(
            bink.index("Renegade_Resolve_Path"),
            bink.index("avformat_open_input"),
        )
        self.assertNotIn("kRealtimeBinkPlaybackEnabled", bink)
        self.assertNotIn("disables slow software Bink playback", bink)
        self.assertNotIn("g_movie_decode_disabled_after_upload_failure", bink)
        self.assertLess(
            bink.index("if (Check_Skip_Request()) return;"),
            bink.index("const int64_t elapsed_us"),
        )
        play = bink[
            bink.index("void BINKMovie::Play") :
            bink.index("void BINKMovie::Stop", bink.index("void BINKMovie::Play"))
        ]
        self.assertNotIn("Start_Presentation_Clock", play)
        self.assertLess(
            bink.index("Drop_Pending_Video_If_Late(elapsed_us)"),
            bink.index("if (!Upload_Pending_Video())"),
        )
        update = bink[bink.index("void BINKMovie::Update()") :]
        self.assertLess(
            update.index("update_elapsed_us >= kUpdateBudgetUs"),
            update.index("av_read_frame"),
        )
        self.assertLess(
            update.index("update_elapsed_us >= kUpdateBudgetUs"),
            update.index("Prefetch_Audio_For_Pending_Video()"),
        )
        self.assertLess(
            bink.index("if (capacity == 0U || g_audio_count >= capacity)"),
            bink.index("const size_t available = capacity - g_audio_count;"),
        )
        audio_output = bink.index("void *Audio_Output_Thread(void *)")
        self.assertLess(
            bink.index("const bool full_output_ready = capacity > 0U &&", audio_output),
            bink.index("const int result = sceAudioOutOutput", audio_output),
        )
        self.assertLess(
            bink.index("g_audio_wait_count.fetch_add(1U", audio_output),
            bink.index("const int result = sceAudioOutOutput", audio_output),
        )
        upload = bink.index("bool Upload_Pending_Video()")
        self.assertNotIn("GL_UNPACK_ALIGNMENT", bink)
        self.assertNotIn("glPixelStorei", bink)
        self.assertLess(
            bink.index("glGetError();", upload),
			bink.index("glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, g_texture_width, g_texture_height", upload),
        )
        self.assertLess(
            bink.index("const GLenum setup_error = glGetError();", upload),
			bink.index("glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, g_texture_width, g_texture_height", upload),
        )
        self.assertLess(
            bink.index("const int intended_texture_width = g_texture_allocated ?", upload),
            bink.index("const GLenum setup_error = glGetError();", upload),
        )
        self.assertLess(
            bink.index("const GLenum upload_error = glGetError();", upload),
            bink.index("g_texture_allocated = true;", upload),
        )
        self.assertLess(
            bink.index("g_texture_width = g_video_width;", upload),
			bink.index("glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, g_texture_width, g_texture_height", upload),
        )
        self.assertLess(
            bink.index("glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, g_video_width, g_video_height", upload),
            bink.index("const GLenum upload_error = glGetError();", upload),
        )
        self.assertNotIn("capacity - g_audio_count);", bink)
        self.assertIn("strchr(resolved.physical, ':')", bink)
        video_retry = bink.index("bool Submit_Video_Packet()")
        audio_retry = bink.index("bool Submit_Audio_Packet()")
        update = bink.index("void BINKMovie::Update()")
        render = bink.index("void BINKMovie::Render()")
        self.assertLess(video_retry, update)
        self.assertLess(audio_retry, update)
        demux = bink.index("if (!g_packet_pending)", update)
        self.assertLess(demux, bink.index("g_packet_pending = true;", demux))
        self.assertLess(bink.index("av_packet_move_ref(g_packet, saved)", update), demux)
        self.assertLess(bink.index("if (!packet_consumed)", update), bink.index("av_packet_unref(g_packet);", update))
        self.assertLess(
            bink.index("glActiveTexture(GL_TEXTURE0);", render),
            bink.index("texture0_enabled = glIsEnabled(GL_TEXTURE_2D);", render),
        )
        self.assertLess(
            bink.index("texture0_enabled = glIsEnabled(GL_TEXTURE_2D);", render),
            bink.index("glEnable(GL_TEXTURE_2D);", render),
        )
        self.assertLess(
            bink.index("glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previous_texture));", render),
            bink.index("glActiveTexture(static_cast<GLenum>(previous_active_texture));", render),
        )
        self.assertLess(
            bink.index("glBindTexture(GL_TEXTURE_2D, g_video_texture);", render),
            bink.index("RenegadeVitaRenderer::Invalidate_Texture_State_Cache();", render),
        )
        self.assertLess(
            bink.index("glActiveTexture(static_cast<GLenum>(previous_active_texture));", render),
            bink.rindex("RenegadeVitaRenderer::Invalidate_Texture_State_Cache();", render),
        )
        self.assertIn("decoder provider unavailable; original menu route continues", bink)
        self.assertIn("--enable-demuxer=bink", dependency_build)
        self.assertIn("--enable-decoder=bink,binkaudio_dct,binkaudio_rdft", dependency_build)
        self.assertIn("MovieGameModeClass frontend_movie_mode", runtime)
        self.assertIn("if (!tutorial_selected) GameModeManager::Remove(&movie_mode);", runtime)
        self.assertIn('GameModeManager::Find("Movie") == &frontend_movie_mode', runtime)
        self.assertIn("GameModeManager::Remove(&frontend_movie_mode);", runtime)
        for token in (
            "A4 frontend: first menu loop frame entry",
            "A4 frontend: first menu loop after TimeManager::Update",
            "A4 frontend: first menu loop after Input::Update",
            "A4 frontend: first menu loop after WWUI key pump",
            "A4 frontend: first menu loop after GameModeManager::Think",
            "A4 frontend: first menu loop after GameModeManager::Render",
            "A4 frontend: first menu loop after WWAudio On_Frame_Update",
        ):
            self.assertIn(token, runtime)
        self.assertIn("frontend_movie_provider_fail_closed", host)
        self.assertIn("Bink movie ownership is implemented", known_gaps)
        self.assertIn("historical dev82 candidate disabled", known_gaps)
        self.assertIn("re-enable the provider", known_gaps)
        self.assertNotIn("realtime movie playback is disabled", known_gaps)
        self.assertIn("empty startup/starvation audio buffer", known_gaps)

    def test_post_intro_main_menu_transition_is_guarded_and_logged(self):
        movie = (ROOT / "staging" / "commando" / "movie.cpp").read_text()
        dialogmgr = (ROOT / "staging" / "commando" / "renegadedialogmgr.cpp").read_text()
        mainmenu = (ROOT / "staging" / "commando" / "dlgmainmenu.cpp").read_text()
        menudialog = (ROOT / "staging" / "wwui" / "menudialog.cpp").read_text()
        backdrop = (ROOT / "staging" / "wwui" / "menubackdrop.cpp").read_text()
        patch = (
            ROOT / "port" / "patches" / "a4-post-movie-mainmenu-hardening.patch"
        ).read_text()

        for source in (movie, patch):
            self.assertIn("A4 MovieGameMode: Movie_Done entry", source)
            self.assertIn("A4 MovieGameMode: stopping current movie", source)
        self.assertIn("audio singleton unavailable during movie stop", patch)
        stop = movie[movie.index("void MovieGameModeClass::Stop_Current_Movie( void )"):]
        self.assertIn("if (audio != NULL) audio->Temp_Disable_Audio (false);", stop[:600])
        for source in (movie, patch):
            self.assertIn("A4 MovieGameMode: routing to main menu location", source)
            self.assertIn("A4 MovieGameMode: dialog route returned", source)
            self.assertLess(
                source.index("Movie_Done entry"),
                source.index("routing to main menu location"),
            )

        for source in (dialogmgr, patch):
            self.assertIn("const bool console_exclusive = ConsoleBox.Is_Exclusive();", source)
            self.assertIn("const bool force_dialog_init = true;", source)
            self.assertIn("if (!console_exclusive || force_dialog_init)", source)
            self.assertIn("DialogMgrClass::Initialize (STYLE_MGR_INI);", source)
            self.assertIn("initialized dialog/menu systems console_exclusive=%d", source)
            self.assertIn("MenuDialogClass::Get_BackDrop ()", source)

        for source in (mainmenu, patch):
            self.assertIn("A4 main menu: Display entry", source)
            self.assertIn("A4 main menu: constructed this=%p", source)
            self.assertIn("A4 main menu: animated backdrop setup", source)
            self.assertIn("A4 main menu: Start_Dialog returned", source)
            self.assertIn("A4 main menu: transition in this=%p", source)
            self.assertIn("A4 main menu: transition out this=%p", source)
            self.assertNotIn("transition in bypassed on Vita", source)
            self.assertNotIn("transition out bypassed on Vita", source)
            self.assertIn("backdrop != NULL ? backdrop->Peek_Scene () : NULL", source)
            self.assertIn("backdrop != NULL ? backdrop->Peek_Camera () : NULL", source)
            self.assertIn("transition in disabled title=%p camera=%p", source)
            self.assertIn("transition out disabled title=%p camera=%p", source)
            self.assertIn("transition->Set_Type (DialogTransitionClass::SCREEN_IN);", source)
            self.assertIn("transition->Set_Type (DialogTransitionClass::SCREEN_OUT);", source)
        self.assertNotIn("Get_BackDrop()->Peek_Scene()->Add_Render_Object", mainmenu)
        self.assertNotIn("dialog->Get_BackDrop ()->Peek_Model ()", mainmenu)

        for source in (menudialog, patch):
            self.assertIn("A4 menu dialog: Initialize backdrop=%p", source)
            self.assertIn("render skipped because backdrop is unavailable", source)
            self.assertIn("if (BackDrop == NULL)", source)

        for source in (backdrop, patch):
            self.assertIn("A4 menu backdrop: constructed this=%p", source)
            self.assertIn("SimpleScene allocation failed", source)
            self.assertIn("Camera allocation failed", source)
            self.assertIn("render skipped scene=%p camera=%p", source)
            self.assertIn("Set_Model name=%s model=%p scene=%p camera=%p", source)
            self.assertIn("if (Scene != NULL)", source)
            self.assertIn("if (camera_bone_index > 0 && Camera != NULL)", source)

    def test_vita_freetype_glyph_load_avoids_hinting_crash_path(self):
        provider = (
            ROOT / "port" / "renderer" / "vita" / "renegade_freetype_font_provider.cpp"
        ).read_text()

        for token in (
            "kVitaFontGlyphLoadFlags",
            "FT_LOAD_NO_HINTING",
            "FT_LOAD_NO_AUTOHINT",
            "FT_Select_Charmap(entry.face, FT_ENCODING_UNICODE)",
            "font->face == nullptr",
            "FT_Load_Char(font->face, character, kVitaFontGlyphLoadFlags)",
        ):
            self.assertIn(token, provider)

        load_glyph = provider[provider.index("bool Load_Glyph"):]
        self.assertNotIn("FT_LOAD_DEFAULT", load_glyph)
        self.assertLess(
            provider.index("FT_Select_Charmap(entry.face, FT_ENCODING_UNICODE)"),
            provider.index("g_faces.push_back(std::move(entry));"),
        )
        self.assertLess(
            provider.index("kVitaFontGlyphLoadFlags"),
            provider.index("FT_Load_Char(font->face, character, kVitaFontGlyphLoadFlags)"),
        )

    def test_vita_fontchars_keeps_the_original_asset_manager_owner(self):
        staged_asset_manager = (ROOT / "staging" / "ww3d2" / "assetmgr.cpp").read_text()
        fontchars_start = staged_asset_manager.index(
            "FontCharsClass *\tWW3DAssetManager::Get_FontChars"
        )
        fontchars_end = staged_asset_manager.index(
            "/***********************************************************************************************",
            fontchars_start + 1,
        )
        fontchars = staged_asset_manager[fontchars_start:fontchars_end]

        self.assertNotIn("return NULL;", fontchars)
        self.assertIn("FontCharsList[i]->Is_Font", fontchars)
        self.assertIn("font->Initialize_GDI_Font( name, point_size, is_bold );", fontchars)
        self.assertIn("FontCharsList.Add( font );", fontchars)

    def test_campaign_intermission_preserves_original_state_and_session_owner(self):
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        main = (ROOT / "port/platform/vita/a30_main.cpp").read_text()
        cmake = (ROOT / "CMakeLists.txt").read_text()
        intermission = runtime[runtime.index("bool Run_Original_Campaign_Intermission("):
                               runtime.index("#endif\n#endif\n\n} // namespace", runtime.index("bool Run_Original_Campaign_Intermission("))]
        self.assertIn("CampaignManager::Continue();", intermission)
        self.assertIn("GameModeManager::Find(\"ScoreScreen\")", intermission)
        self.assertIn("A4_Frontend_Pump_WWUI_Key_Transitions();", intermission)
        self.assertIn("CampaignManager::Save(state_writer)", intermission)
        self.assertIn("CampaignManager::Load(state_reader)", runtime)
        self.assertIn("original_end_game_consumed", runtime)
        self.assertIn("if (session_initialized && !original_end_game_consumed)", runtime)
        self.assertIn("interactive.campaign_handoff_completed", main)
        self.assertIn("${RENEGADE_STAGE}/wwlib/ramfile.cpp", cmake)


if __name__ == "__main__":
    unittest.main()
