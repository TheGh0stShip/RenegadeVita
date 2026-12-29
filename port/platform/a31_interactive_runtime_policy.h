#pragma once

#include <stdint.h>

#include "a31_mission_completion_latch.h"

class FileFactoryClass;

/* Restore original Commando's process-level CONV10.CDB load before mission
** scripts can request global conversations. Original Combat owns shutdown. */
bool A31_Interactive_Load_Global_Conversations(FileFactoryClass &factory,
	uint32_t *loaded_count);

/*
** Shared A3.1 interactive-runtime policy.  Platform adapters may provide
** clocks, controller samples, presentation, and logging; they do not choose
** Combat/HUD lifecycle arguments or the original simulation order.
*/
struct A31InteractiveHUDState
{
	bool serialized_enabled;
	bool render_resources_available;
	bool effectively_displayable;
};

/* Original GameModeManager rendering collects PhysicsScene visibility before
** CombatManager::Render and releases the visible lists after the frame. */
struct A31InteractiveRenderTrace
{
	bool scene_available;
	bool camera_available;
	bool star_available;
	bool pre_render_completed;
	bool begin_render_completed;
	bool combat_render_called;
	bool end_render_completed;
	bool post_render_completed;
	bool message_window_available;
	bool message_window_render_called;
	bool objective_viewer_render_called;
	bool text_display_available;
	bool text_display_render_called;
	uint64_t mesh_submissions;
	uint64_t vertex_submissions;
	uint64_t triangle_submissions;
	uint64_t rejected_submissions;
	uint64_t unsupported_submissions;
	uintptr_t scene_pointer;
	uintptr_t camera_pointer;
	uintptr_t star_pointer;
	uint32_t static_object_count;
	uint32_t dynamic_object_count;
	uint32_t static_light_count;
	uint32_t visibility_table_size;
	uint32_t visibility_table_count;
	float camera_x;
	float camera_y;
	float camera_z;
	float camera_transform[12];
	float camera_target[3];
	bool camera_player_owned;
	float player_x;
	float player_y;
	float player_z;
	uint32_t player_object_id;
	char player_definition[96];
	char player_state[32];
	float player_orientation[4];
	float player_velocity[3];
	float player_health;
	bool player_physics_registered;
	bool player_grounded;
	bool first_person_active;
	bool weapon_present;
	uint32_t weapon_definition_id;
	char weapon_definition[96];
	int32_t weapon_total_rounds;
	int32_t weapon_clip_rounds;
	uint32_t weapon_total_rounds_fired;
	int32_t weapon_state;
	bool weapon_triggered;
	bool weapon_fired_this_frame;
	uint32_t action_act_count;
	bool action_active;
	bool action_busy;
	bool control_action_active;
	bool control_reload_active;
	bool input_action_active;
	bool input_reload_active;
	bool input_use_weapon_active;
	bool input_first_person_toggle_active;
	bool input_previous_weapon_active;
	bool input_next_weapon_active;
	bool input_zoom_in_active;
	bool input_zoom_out_active;
	bool input_objectives_toggle_active;
	bool input_square_down;
	bool input_triangle_down;
	bool input_select_down;
	bool input_circle_down;
	bool input_cross_down;
	bool input_left_shoulder_down;
	bool input_right_shoulder_down;
	bool input_front_touch_down;
	bool input_dpad_up_down;
	bool input_dpad_down_down;
	bool input_dpad_left_down;
	bool input_dpad_right_down;
	uint32_t input_action_key_state;
	uint32_t input_reload_key_state;
	uint32_t input_camera_toggle_key_state;
	uint32_t input_previous_weapon_key_state;
	uint32_t input_next_weapon_key_state;
	uint32_t input_zoom_in_key_state;
	uint32_t input_zoom_out_key_state;
	uint32_t input_objectives_toggle_key_state;
	uint32_t input_buttons;
	float near_clip;
	float far_clip;
};

/* Bounded read-only M00 flight-recorder state. Objective IDs 1..6 are the
** official Mission00 primary objectives. Missing entries remain -1. */
struct A31MissionProgressState
{
	bool star_available;
	bool player_control_enabled;
	uint32_t objective_count;
	int32_t objective_status[6];
	uint32_t active_conversation_count;
	int32_t active_conversation_id;
	int32_t active_conversation_state;
	int32_t active_conversation_action_id;
	int32_t active_conversation_current_remark;
	int32_t active_conversation_remark_count;
	int32_t active_conversation_text_id;
	int32_t active_conversation_sound_id;
	bool active_conversation_string_available;
	bool active_conversation_sound_definition_available;
	float active_conversation_next_remark_seconds;
	char active_conversation_name[96];
	int32_t active_conversation_speech_source;
	int32_t active_conversation_speech_class_id;
	int32_t active_conversation_speech_type;
	int32_t active_conversation_speech_state;
	uint32_t active_conversation_speech_duration_ms;
	bool active_conversation_speaker_available;
	bool active_conversation_speech_available;
	bool active_conversation_speech_in_scene;
	bool active_conversation_speech_culled;
	bool active_conversation_speech_playing;
	float active_conversation_speech_dropoff_radius;
	float active_conversation_speech_listener_distance;
};

bool A31_Interactive_Render_HUD_Available();
A31InteractiveHUDState A31_Interactive_Get_HUD_State();
/* Hand the stored performance options, shadows included, to the live scene. */
void A31_Interactive_Apply_Render_Capabilities();
/* Load what projected shadows need while the loading screen is up. The question
** whether memory is too short is asked only for rendered shadows; a level that
** has none left for them shows blobs. */
void A31_Interactive_Prepare_Shadows(bool (*memory_is_short)());
// Bind the Vita controller only through original Input functions and slider
// identifiers.  Player, camera, action, and simulation ownership remains in
// Commando/Combat.
void A31_Interactive_Configure_Vita_Controls();
void A31_Interactive_Register_Headless_Game_Modes();
void A31_Interactive_Run_Simulation_Frame();
struct A31SimulationStageTotals
{
	uint32_t frames;
	uint64_t time_manager_us;
	uint64_t input_us;
	uint64_t path_us;
	uint64_t control_us;
	uint64_t network_us;
	uint64_t combat_us;
	uint64_t other_us;
	uint64_t simulated_us;
	uint64_t real_us;
	// WWPhys scene casts issued inside the Combat stage, indexed like
	// g_renegade_phys_cast_counts: ray/AABox/OBBox x culled/collision-region.
	uint64_t combat_casts[6];
};
A31SimulationStageTotals A31_Interactive_Get_Simulation_Stage_Totals();
A31InteractiveRenderTrace A31_Interactive_Run_Render_Frame(bool present = true);
#if defined(__vita__) && defined(RENEGADE_A4_ORIGINAL_FRONTEND) && !RENEGADE_VITA_M00_DEMO
// The original save owner publishes completion on the game thread.
void A31_Vita_Reset_Autosave_Notice();
bool A31_Vita_Autosave_Notice_Pending();
void A31_Vita_Acknowledge_Autosave_Notice();
#endif
/* Install a presentation/lifecycle observer at CombatManager's original misc
** handler seam. Mission00 and Combat remain the sole owners of completion. */
void A31_Interactive_Begin_Mission_Completion_Observation();
// Begin the next original level's observation only if the native owner is
// already installed. Leave non-native/original callers on their own handler.
bool A31_Interactive_Restart_Mission_Completion_Observation();
A31MissionCompletionState A31_Interactive_Get_Mission_Completion_State();
bool A31_Interactive_Has_Live_Primary_Objective(int id);
bool A31_Interactive_Has_Completed_Primary_Objective(int id);
void A31_Interactive_End_Mission_Completion_Observation();
/* Observe only original ObjectiveManager, ConversationMgr, and Star state.
** This API cannot advance scripts, objectives, or player control. */
A31MissionProgressState A31_Interactive_Get_Mission_Progress_State();

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
