import pathlib
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[1]


class MissionConversationDiagnosticsContractTests(unittest.TestCase):
    def test_diagnostics_observe_original_owner_without_advancing_it(self):
        patch = (ROOT / "port/patches/combat-a35-conversation-diagnostics.patch").read_text()
        policy = (ROOT / "port/platform/a31_gameplay_boundary.cpp").read_text()
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        self.assertIn("Peek_Active_Conversation_For_Diagnostics", patch)
        self.assertIn("Get_Current_Remark_For_Diagnostics", patch)
        self.assertIn("Get_Next_Remark_Seconds_For_Diagnostics", patch)
        self.assertIn("Peek_Current_Sound_For_Diagnostics", patch)
        self.assertIn("Peek_Current_Speech_For_Diagnostics", patch)
        self.assertIn("Peek_Active_Conversation_For_Diagnostics(0)", policy)
        self.assertIn("active_conversation_current_remark", runtime)
        self.assertIn("active_conversation_text_id", runtime)
        self.assertIn("active_conversation_sound_id", runtime)
        self.assertIn("active_conversation_speech_culled", runtime)
        self.assertIn("active_conversation_speech_listener_distance", runtime)
        self.assertIn("DefinitionMgrClass::Find_Definition", policy)
        self.assertNotIn("Stop_Conversation", policy[policy.index("A31MissionProgressState A31_Interactive_Get_Mission_Progress_State"):])

    def test_mission_progress_logs_original_speech_culling_state(self):
        policy = (ROOT / "port/platform/a31_gameplay_boundary.cpp").read_text()
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        shared_policy = (ROOT / "port/platform/a31_interactive_runtime_policy.h").read_text()
        progress = policy[
            policy.index("A31MissionProgressState A31_Interactive_Get_Mission_Progress_State"):
            policy.index("void A31_Interactive_Run_Simulation_Frame")
        ]
        helper = policy[
            policy.index("AudibleSoundClass *Find_Conversation_Speech_For_Diagnostics"):
            policy.index("class A31VitaCombatMiscHandler")
        ]
        log_start = runtime.index('A30_Vita_Log("A3.5 mission progress:')
        log_end = runtime.index("trace.player_x", log_start)
        log_block = runtime[log_start:log_end]

        for token in (
            "active_conversation_speech_source",
            "active_conversation_speech_class_id",
            "active_conversation_speech_state",
            "active_conversation_speech_duration_ms",
            "active_conversation_speaker_available",
            "active_conversation_speech_available",
            "active_conversation_speech_in_scene",
            "active_conversation_speech_culled",
            "active_conversation_speech_playing",
            "active_conversation_speech_dropoff_radius",
            "active_conversation_speech_listener_distance",
        ):
            self.assertIn(token, shared_policy)
            self.assertIn(token, policy)

        self.assertIn("Fill_Conversation_Speech_Diagnostics(active, &state)", progress)
        self.assertIn("Peek_Current_Speech_For_Diagnostics", helper)
        self.assertIn("Peek_Current_Sound_For_Diagnostics", helper)
        self.assertIn("Get_Listener_Position", helper)
        self.assertIn("Quick_Length", helper)
        self.assertIn(
            "speech=speaker:%d src:%d present/scene/culled/playing=%d/%d/%d/%d",
            log_block,
        )
        self.assertIn("dur/dropoff/dist=%u/%.3f/%.3f", log_block)
        self.assertNotIn("Play(", progress)

    def test_direct_render_restores_original_message_window_pass(self):
        policy = (ROOT / "port/platform/a31_gameplay_boundary.cpp").read_text()
        render = policy[
            policy.index("A31InteractiveRenderTrace A31_Interactive_Run_Render_Frame"):
            policy.index("scene->Post_Render_Processing();")
        ]
        combat = render.index("CombatManager::Render();")
        message = render.index("message_window->Render();", combat)
        objective = render.index("ObjectiveManager::Render_Viewer();", message)
        text_display = render.index("text_display->Render();", objective)
        end = render.index("WW3D::End_Render(present)", text_display)
        header = (ROOT / "port/platform/a31_interactive_runtime_policy.h").read_text()
        self.assertIn("A31_Interactive_Run_Render_Frame(bool present = true)", header)
        self.assertLess(combat, message)
        self.assertLess(message, objective)
        self.assertLess(objective, text_display)
        self.assertLess(text_display, end)

    def test_direct_m00_links_translate_db_object_factories(self):
        manifest = (ROOT / "cmake" / "A31OriginalSources.cmake").read_text()
        tdb_category = manifest.index("wwtranslatedb/tdbcategory.cpp")
        tdb_object = manifest.index("wwtranslatedb/translateobj.cpp", tdb_category)
        tdb_database = manifest.index("wwtranslatedb/translatedb.cpp", tdb_object)
        tdb_twiddler = manifest.index("wwtranslatedb/stringtwiddler.cpp", tdb_database)
        audio_events = manifest.index("wwaudio/AudioEvents.cpp", tdb_twiddler)
        self.assertLess(tdb_category, tdb_object)
        self.assertLess(tdb_object, tdb_database)
        self.assertLess(tdb_database, tdb_twiddler)
        self.assertLess(tdb_twiddler, audio_events)

    def test_direct_m00_enables_original_hud_for_message_window(self):
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        policy = (ROOT / "port/platform/a31_gameplay_boundary.cpp").read_text()
        self.assertIn("CombatManager::Init(render_hud);", runtime)
        self.assertIn("CombatManager::Pre_Load_Level(true);", runtime)
        self.assertNotIn("CombatManager::Pre_Load_Level(false);", runtime)
        handoff_index = runtime.index("const bool frontend_tutorial_selected")
        retained_style_index = runtime.index(
            "stylemgr_initialized = frontend_tutorial_selected;",
            handoff_index,
        )
        self.assertIn("frontend_dialog_manager_retained = frontend_tutorial_selected;", runtime)
        self.assertIn("if (!tutorial_selected) RenegadeDialogMgrClass::Shutdown();", runtime)
        text_display_index = runtime.index(
            "original TextDisplayGameMode init after final StyleMgr",
            retained_style_index,
        )
        self.assertNotIn("StyleMgrClass::Initialize_From_INI(kStyleManagerIni);", runtime[handoff_index:text_display_index])
        self.assertLess(retained_style_index, text_display_index)
        self.assertLess(
            text_display_index,
            runtime.index("GameInitMgrClass::Initialize_SP();", text_display_index),
        )
        hud_function = policy[
            policy.index("bool A31_Interactive_Render_HUD_Available()"):
            policy.index("A31InteractiveHUDState A31_Interactive_Get_HUD_State")
        ]
        self.assertIn("return true;", hud_function)
        self.assertNotIn("RENEGADE_A4_ENABLE_HUD_TEST", hud_function)

    def test_direct_vita_action_and_reload_are_not_the_same_button(self):
        policy = (ROOT / "port/platform/a31_gameplay_boundary.cpp").read_text()
        directinput = (ROOT / "port/platform/renegade_directinput.cpp").read_text()

        controls = policy[
            policy.index("void A31_Interactive_Configure_Vita_Controls()"):
            policy.index("void A31_Interactive_Begin_Mission_Completion_Observation")
        ]
        self.assertIn("Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ACTION, DIK_E);", controls)
        self.assertIn("Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_RELOAD_WEAPON, DIK_R);", controls)
        self.assertIn("Input::Set_Secondary_Key_For_Function(INPUT_FUNCTION_ACTION, 0);", controls)
        self.assertIn("Input::Set_Secondary_Key_For_Function(INPUT_FUNCTION_RELOAD_WEAPON, 0);", controls)
        self.assertIn(
            "Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_FIRST_PERSON_TOGGLE, DIK_F);",
            controls,
        )
        self.assertIn("Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_PREV_WEAPON, DIK_LEFT);", controls)
        self.assertIn("Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_NEXT_WEAPON, DIK_RIGHT);", controls)
        self.assertIn("Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ZOOM_IN, DIK_UP);", controls)
        self.assertIn("Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_ZOOM_OUT, DIK_DOWN);", controls)
        self.assertNotIn("Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_USE_WEAPON, DIK_E);", controls)
        self.assertIn("Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_FIRE_WEAPON_SECONDARY,\n\t\tDirectInput::BUTTON_JOYSTICK_A);", controls)
        self.assertIn(
            "INPUT_FUNCTION_EVA_MISSION_OBJECTIVES_TOGGLE, 0",
            controls,
        )
        self.assertIn("Input::Set_Secondary_Key_For_Function(INPUT_FUNCTION_MOVE_FORWARD, 0);", controls)
        self.assertIn("Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_TURN_LEFT, 0);", controls)
        self.assertIn("Input::Set_Primary_Key_For_Function(INPUT_FUNCTION_TURN_RIGHT, 0);", controls)
        self.assertIn("const bool gameplay_input_active = !dialog_navigation;", directinput)
        # Since 17d6d5f the ordinary-gameplay gate also excludes radio pages and
        # multiplayer chords (ordinary_gameplay_input), and dialog navigation
        # keeps driving the same original keys. Each original key still has its
        # own distinct button: Triangle=E (action), Square=R (reload), rear
        # touch=F, D-pad=arrows. Compare whitespace-normalized source.
        flat_directinput = " ".join(directinput.split())
        for token in (
            "Set_Button(DIKeyboardButtons, DIK_E, (ordinary_gameplay_input || dialog_navigation) && "
            "(buttons & SCE_CTRL_TRIANGLE) != 0 && !public_chat_chord);",
            "g_rear_camera_down = ordinary_gameplay_input && back_touch.down && "
            "(back_touch.rear_press || g_rear_camera_down);",
            "Set_Button(DIKeyboardButtons, DIK_F, ordinary_gameplay_input && (g_rear_camera_down",
            "Set_Button(DIMouseButtons, DirectInput::BUTTON_MOUSE_LEFT & 0xFF",
            "front_touch.down",
            "CursorPos.X = front_touch.x;",
            "CursorPos.Y = front_touch.y;",
            "Set_Button(DIKeyboardButtons, DIK_R, (ordinary_gameplay_input || dialog_navigation) && "
            "(buttons & SCE_CTRL_SQUARE) != 0 && !quicksave_chord);",
            "Set_Button(DIKeyboardButtons, DIK_UP, (ordinary_gameplay_input || dialog_navigation) && "
            "(buttons & SCE_CTRL_UP) != 0);",
            "Set_Button(DIKeyboardButtons, DIK_DOWN, (ordinary_gameplay_input || dialog_navigation) && "
            "(buttons & SCE_CTRL_DOWN) != 0);",
            "Set_Button(DIKeyboardButtons, DIK_LEFT, (ordinary_gameplay_input || dialog_navigation) && "
            "(buttons & SCE_CTRL_LEFT) != 0);",
            "Set_Button(DIKeyboardButtons, DIK_RIGHT, (ordinary_gameplay_input || dialog_navigation) && "
            "(buttons & SCE_CTRL_RIGHT) != 0);",
        ):
            self.assertIn(token, flat_directinput)
        self.assertIn('#include "a4_frontend_lifecycle_boundary.h"', directinput)
        self.assertIn("const bool frontend_menu_navigation = A4_Frontend_Is_Menu_Loop_Active();", directinput)
        self.assertIn("Set_Virtual_Key(VK_LEFT,", directinput)
        self.assertIn("dialog_navigation && (buttons & SCE_CTRL_LEFT) != 0", directinput)
        self.assertIn("Set_Virtual_Key(VK_RIGHT,", directinput)
        self.assertIn("dialog_navigation && (buttons & SCE_CTRL_RIGHT) != 0", directinput)
        self.assertIn("Set_Virtual_Key(VK_UP,", directinput)
        self.assertIn("dialog_navigation && (buttons & SCE_CTRL_UP) != 0", directinput)
        self.assertIn("Set_Virtual_Key(VK_DOWN,", directinput)
        self.assertIn("dialog_navigation && (buttons & SCE_CTRL_DOWN) != 0", directinput)
        self.assertIn("g_vita_input_telemetry.zoom_in_key_state", directinput)
        self.assertIn("g_vita_input_telemetry.zoom_out_key_state", directinput)
        self.assertIn("g_vita_input_telemetry.objectives_toggle_key_state = 0U;", directinput)
        self.assertIn(
            "D-pad Up delivered original sniper zoom-in key DIK_UP",
            directinput,
        )
        self.assertIn(
            "D-pad Down delivered original sniper zoom-out key DIK_DOWN",
            directinput,
        )
        self.assertNotIn("Set_Button(DIKeyboardButtons, DIK_R, (buttons & SCE_CTRL_SELECT) != 0);", directinput)

    def test_direct_route_initializes_original_text_window_scene_binding(self):
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()
        self.assertIn('#include "textwindow.h"', runtime)
        init_index = runtime.index(
            "TextWindowClass::Initialize(CombatManager::Get_Background_Scene());"
        )
        shutdown_index = runtime.index("TextWindowClass::Shutdown();", init_index)
        combat_shutdown = runtime.index("CombatManager::Shutdown();", shutdown_index)
        self.assertLess(init_index, shutdown_index)
        self.assertLess(shutdown_index, combat_shutdown)

    def test_projectors_remain_disabled_after_original_combat_scripts_think(self):
        policy = (ROOT / "port/platform/a31_gameplay_boundary.cpp").read_text()
        simulation = policy[
            policy.index("void A31_Interactive_Run_Simulation_Frame"):
            policy.index("uint32_t Count_Physics_Objects")
        ]
        combat_think = simulation.index("CombatManager::Think();")
        projector_policy = simulation.index(
            "A31_Interactive_Apply_Render_Capabilities();", combat_think
        )
        self.assertLess(combat_think, projector_policy)

    def test_reload_animation_path_has_bounded_vita_diagnostics(self):
        patch = (ROOT / "port/patches/combat-a35-weaponview-reload-latch.patch").read_text()
        stage_sources = (ROOT / "tools/stage_sources.sh").read_text()
        weaponview = (ROOT / "staging/combat/weaponview.cpp").read_text()
        weaponview_header = (ROOT / "staging/combat/weaponview.h").read_text()
        weapons = (ROOT / "staging/combat/weapons.cpp").read_text()
        self.assertIn("combat-a35-weaponview-reload-latch.patch", stage_sources)
        self.assertIn("combat-a35-weaponview-animation-varargs.patch", stage_sources)
        self.assertIn("combat-a35-m00-ui-hud-subtitles.patch", stage_sources)
        for source in (patch, weaponview_header, weapons, weaponview):
            self.assertIn("Notify_Reload_Started", source)
        for source in (patch, weaponview):
            self.assertIn("ReloadAnimationPending", source)
            self.assertIn("A3.5 weapon view: state candidate", source)
            self.assertIn("A3.5 weapon view: play state=%s", source)
            self.assertIn("missing first-person weapon reload anim", source)
            self.assertIn("missing first-person hands reload anim", source)
        for source in (patch, weapons):
            self.assertIn("WeaponViewClass::Notify_Reload_Started(this);", source)
            # A reload without a duration is over before the view is drawn.
            self.assertIn("if ( Get_Owner() == COMBAT_STAR && StateTimer > 0 ) {", source)
        # Genuine weapon/hand animations own reload; the old synthetic bob
        # masked malformed animation names and repeatedly restarted reload.
        self.assertNotIn("WWMath::Sin(phase * WWMATH_PI)", weaponview)
        self.assertNotIn("kVitaReloadViewSeconds", weaponview)
        self.assertIn("ReloadAnimationPending = false;", weaponview)

    def test_deferred_dazzle_layer_does_not_reject_original_sky_scene(self):
        patch = (ROOT / "port/patches/ww3d2-a22-vita-boundaries.patch").read_text()
        dazzle_start = patch.index("void DazzleRenderObjClass::Render")
        dazzle_end = patch.index("void DazzleRenderObjClass::Render_Dazzle", dazzle_start)
        dazzle_render = patch[dazzle_start:dazzle_end]
        self.assertIn("absent optional presentation layer is a bounded", dazzle_render)
        self.assertNotIn("Submit_Unsupported", dazzle_render)

    def test_direct_m00_activates_and_services_original_wwaudio(self):
        entry = (ROOT / "port/platform/vita/a30_main.cpp").read_text()
        runtime = (ROOT / "port/platform/vita/a31_vita_runtime.cpp").read_text()

        chain = runtime.index("_TheFileFactory = &factory_list;")
        adapter = runtime.index("A31AudioFileFactoryClass audio_file_factory(&factory_list);", chain)
        construction = runtime.index("WWAudioClass application_audio(false);", adapter)
        initialization = runtime.index("application_audio.Initialize();", construction)
        file_factory = runtime.index(
            "application_audio.Set_File_Factory(&audio_file_factory, true);", initialization
        )
        engine = runtime.index("CombatManager::Init(render_hud);", file_factory)
        self.assertLess(chain, adapter)
        self.assertLess(adapter, construction)
        self.assertLess(construction, initialization)
        self.assertLess(initialization, file_factory)
        self.assertLess(file_factory, engine)
        self.assertIn(
            "class A31AudioFileFactoryClass final : public SimpleFileFactoryClass",
            runtime,
        )
        self.assertIn("Strip_Path_From_Filename(stripped, filename);", runtime)
        adapter_source = runtime[
            runtime.index("class A31AudioFileFactoryClass") : runtime.index(
                "bool Load_Strings_Database_For_Loading_Screen"
            )
        ]
        self.assertNotIn("Return_File", adapter_source)
        self.assertNotIn("WWAudioClass application_audio(true);", entry + runtime)
        self.assertIn("WWAudioClass::Get_Instance() == NULL", entry)
        audio_teardown = runtime.index(
            "application audio teardown complete singleton=%p", engine
        )
        asset_teardown = runtime.index(
            "if (asset_manager != NULL) WW3DAssetManager::Delete_This();",
            audio_teardown,
        )
        factory_restore = runtime.index(
            "_TheFileFactory = previous_read_factory;", asset_teardown
        )
        self.assertLess(audio_teardown, asset_teardown)
        self.assertLess(asset_teardown, factory_restore)

        simulation = runtime.index("A31_Interactive_Run_Simulation_Frame();")
        suspended = runtime.index("if (is_suspended) {", simulation)
        suspended_update = runtime.index("audio->On_Frame_Update(0);", suspended)
        suspended_continue = runtime.index("continue;", suspended_update)
        render = runtime.index("A31_Interactive_Run_Render_Frame();", suspended_continue)
        active_update = runtime.index("audio->On_Frame_Update(0);", render)
        self.assertLess(suspended_update, suspended_continue)
        self.assertLess(render, active_update)
        self.assertIn("audio->Get_2D_Driver() == NULL", runtime)
        self.assertIn("audio->Get_3D_Driver() == 0U", runtime)

    def test_vita_audio_constructor_initializes_dialogue_volumes_without_registry(self):
        staged = (ROOT / "staging" / "wwaudio" / "WWAudio.cpp").read_text()
        fallback = (ROOT / "port" / "platform" / "a31_gameplay_boundary.cpp").read_text()
        patch = (ROOT / "port" / "patches" / "wwaudio-a35-posix-runtime.patch").read_text()

        for source in (staged, fallback, patch):
            self.assertIn("m_DialogVolume", source)
            self.assertIn("DEF_DIALOG_VOL", source)
            self.assertIn("m_CinematicVolume", source)
            self.assertIn("DEF_CINEMATIC_VOL", source)

    def test_audio_runtime_diagnostics_include_dialogue_volume(self):
        runtime = (ROOT / "port" / "platform" / "vita" / "a31_vita_runtime.cpp").read_text()
        log_start = runtime.index('A30_Vita_Log("A3.5 audio:')
        log_end = runtime.index("stats.last_error[0]", log_start)
        log_block = runtime[log_start:log_end]

        self.assertIn("volumes_dialog/cinematic=%.3f/%.3f", log_block)
        self.assertIn(
            "output_stream=buffers:%llu frames:%llu nonzero:%llu peak:%u",
            log_block,
        )
        self.assertIn(
            "last_output_stream=active/frames/nonzero/peak:%u/%u/%u/%u",
            log_block,
        )
        self.assertIn("stream_mix=buffers:%llu frames:%llu nonzero:%llu peak:%u", log_block)
        self.assertIn(
            "last_stream_mix=active/frames/nonzero/peak:%u/%u/%u/%u",
            log_block,
        )
        self.assertIn(
            "frames/fact/estimate/untrimmed/trimmed/rate/vol/pan=%u/%u/%u/%u/%u/%u/%u/%u",
            log_block,
        )
        self.assertIn("allocated/active/streams=%u/%u/%u", log_block)
        self.assertIn(
            "active_stream=pos/len/cursor/frames/loops/vol/pan=%u/%u/%u/%u/%u/%u/%u",
            log_block,
        )
        self.assertIn("audio->Get_Dialog_Volume()", runtime)
        self.assertIn("audio->Get_Cinematic_Volume()", runtime)
        self.assertIn("stats.stream_mixed_nonzero_buffers", log_block)
        self.assertIn("stats.output_stream_buffers_written", log_block)
        self.assertIn("stats.output_stream_nonzero_buffers_written", log_block)
        self.assertIn("stats.last_output_stream_active", log_block)
        self.assertIn("stats.last_output_stream_nonzero", log_block)
        self.assertIn("stats.last_output_stream_peak_abs", log_block)
        self.assertIn("stats.last_stream_mix_active", log_block)
        self.assertIn("stats.last_stream_mix_nonzero", log_block)
        self.assertIn("stats.last_stream_mix_peak_abs", log_block)
        self.assertIn("stats.last_stream_fact_frames", log_block)
        self.assertIn("stats.last_stream_estimated_frames", log_block)
        self.assertIn("stats.last_stream_untrimmed_frames", log_block)
        self.assertIn("stats.last_stream_trimmed_frames", log_block)
        self.assertIn("stats.active_streams", log_block)
        self.assertIn("stats.active_stream_position_ms", log_block)
        self.assertIn("stats.active_stream_cursor_frame", log_block)
        self.assertIn("stats.active_stream_loop_count", log_block)
        self.assertEqual(log_block.count("stats.sample_start_silent"), 1)

    def test_streamed_dialogue_duration_uses_wave_frame_count(self):
        staged = (ROOT / "staging" / "wwaudio" / "SoundBuffer.cpp").read_text()
        patch = (ROOT / "port" / "patches" / "wwaudio-a35-original-runtime-correctness.patch").read_text()
        provider = (ROOT / "port" / "audio" / "vita" / "renegade_miles_provider.cpp").read_text()
        decoder = (ROOT / "port" / "audio" / "vita" / "renegade_wave_decoder.cpp").read_text()

        for source in (staged, patch):
            self.assertIn("AIL_WAV_info_bounded", source)
            self.assertIn("info.samples != 0 && m_Rate != 0", source)
            self.assertIn("static_cast<double>(info.samples)", source)

        self.assertIn("info->samples = wave.sample_frames;", provider)
        self.assertIn("fact_sample_frames", decoder)
        self.assertIn("estimated_sample_frames", decoder)
        self.assertIn("untrimmed_sample_frames", decoder)
        self.assertIn("trimmed_sample_frames", decoder)
        self.assertIn("UINT32_C(0x74636166)", decoder)
        self.assertIn("parsed.sample_frames = parsed.fact_sample_frames != 0U", decoder)
        self.assertIn("output.samples.resize(static_cast<size_t>(info.sample_frames)", decoder)

    def test_stream_handle_loop_count_returns_provider_value(self):
        staged = (ROOT / "staging" / "wwaudio" / "soundstreamhandle.cpp").read_text()
        patch = (ROOT / "port" / "patches" / "wwaudio-a35-original-runtime-correctness.patch").read_text()

        for source in (staged, patch):
            self.assertIn("retval = ::AIL_stream_loop_count (StreamHandle);", source)

    def test_conversation_think_removes_same_pointer_after_script_callbacks(self):
        patch = (ROOT / "port/patches/combat-a35-conversation-reentrant-think.patch").read_text()
        staged = (ROOT / "staging" / "combat" / "conversationmgr.cpp").read_text()
        stage_sources = (ROOT / "tools" / "stage_sources.sh").read_text()

        for source in (patch, staged):
            self.assertIn("active_conversation->Add_Ref ();", source)
            self.assertIn("ActiveConversationList[remove_index] == active_conversation", source)
            self.assertIn("Do not delete a newly chained conversation by using a stale index.", source)
        self.assertIn("combat-a35-conversation-reentrant-think.patch", stage_sources)

    def test_conversation_list_release_preserves_callback_guard(self):
        staged = (ROOT / "staging/combat/conversationmgr.cpp").read_text()
        patch = (ROOT / "port/patches/combat-a35-conversation-guard-release.patch").read_text()
        stage_sources = (ROOT / "tools/stage_sources.sh").read_text()
        think = staged.split("ConversationMgrClass::Think (void)", 1)[1].split(
            "ConversationMgrClass::Add_Conversation", 1)[0]
        self.assertEqual(think.count("active_conversation->Release_Ref ();"), 2)
        self.assertEqual(think.count("REF_PTR_RELEASE (active_conversation);"), 2)
        self.assertIn("retain the local callback guard below", patch)
        self.assertIn("combat-a35-conversation-guard-release.patch", stage_sources)

    def test_vehicle_proximity_diagnostics_are_bounded_and_staged(self):
        patch = (ROOT / "port/patches/combat-a35-vehicle-proximity-diagnostics.patch").read_text()
        staged = (ROOT / "staging" / "combat" / "vehicle.cpp").read_text()
        stage_sources = (ROOT / "tools" / "stage_sources.sh").read_text()

        self.assertIn("combat-a35-vehicle-proximity-diagnostics.patch", stage_sources)
        for source in (patch, staged):
            self.assertIn("g_vita_vehicle_init_logs < 64U", source)
            self.assertIn("g_vita_vehicle_transition_create_logs < 96U", source)
            self.assertIn("g_vita_vehicle_transition_update_logs < 160U", source)
            self.assertIn("Vita_Distance_To_Star", source)
            self.assertIn("A3.5 vehicle: init", source)
            self.assertIn("A3.5 vehicle: create transitions", source)
            self.assertIn("A3.5 vehicle: update transitions", source)
            self.assertIn("update_elapsed_us >= 3000U", source)


if __name__ == "__main__":
    unittest.main()
