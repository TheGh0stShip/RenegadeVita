#pragma once

#include "a31_capture_telemetry.h"

#include <stdint.h>

enum : uint32_t {
	A35_CAMPAIGN_FLIGHT_SCHEMA_VERSION = 1U
};

struct A35CampaignFlightMissionState
{
	uint32_t frame;
	const char *archive;
	const char *load_source;
	bool star_available;
	bool player_control_enabled;
	uint32_t objective_count;
	int objective_status[6];
	uint32_t active_conversation_count;
	const char *active_conversation_name;
	int active_conversation_id;
	int active_conversation_state;
	int active_conversation_action_id;
	int active_conversation_current_remark;
	int active_conversation_remark_count;
	int active_conversation_text_id;
	int active_conversation_sound_id;
	bool active_conversation_string_available;
	bool active_conversation_sound_definition_available;
	float active_conversation_next_remark_seconds;
	bool active_conversation_speaker_available;
	int active_conversation_speech_source;
	bool active_conversation_speech_available;
	bool active_conversation_speech_in_scene;
	bool active_conversation_speech_culled;
	bool active_conversation_speech_playing;
	int active_conversation_speech_class_id;
	int active_conversation_speech_type;
	int active_conversation_speech_state;
	uint32_t active_conversation_speech_duration_ms;
	float active_conversation_speech_dropoff_radius;
	float active_conversation_speech_listener_distance;
	float player_x;
	float player_y;
	float player_z;
};

struct A35CampaignFlightRenderState
{
	bool scene_available;
	bool camera_available;
	bool star_available;
	bool pre_render_completed;
	bool begin_render_completed;
	bool combat_render_called;
	bool message_window_render_called;
	bool end_render_completed;
	bool post_render_completed;
	uint64_t mesh_submissions;
	uint64_t vertex_submissions;
	uint64_t triangle_submissions;
	uint64_t rejected_submissions;
	uint64_t unsupported_submissions;
	float camera_x;
	float camera_y;
	float camera_z;
	float player_x;
	float player_y;
	float player_z;
};

struct A35CampaignFlightAudioState
{
	uint32_t active_samples;
	uint32_t active_streams;
	uint32_t active_stream_position_ms;
	uint32_t active_stream_length_ms;
	uint32_t active_stream_cursor_frame;
	uint32_t active_stream_total_frames;
	uint32_t output_write_failures;
	uint32_t stream_open_failures;
	uint32_t stream_start_silent;
	uint32_t mixed_peak_abs;
	const char *last_stream_name;
	const char *last_error;
	float dialog_volume;
	float cinematic_volume;
};

void A35_Campaign_Flight_Reset(const char *candidate, const char *capture_root,
	const char *runtime_log_path, const char *archive, const char *load_source,
	bool script_lookup_enabled = false);
void A35_Campaign_Flight_Shutdown(void);
void A35_Campaign_Flight_Record_Log_Line(const char *line, unsigned length);
void A35_Campaign_Flight_Record_Event(const char *category, const char *name,
	uint32_t frame, uint64_t monotonic_us, const char *detail);
void A35_Campaign_Flight_Record_Frame(const A31FrameTelemetry &frame,
	const A35CampaignFlightRenderState &render,
	const A35CampaignFlightAudioState &audio);
void A35_Campaign_Flight_Record_Mission(
	const A35CampaignFlightMissionState &state);
void A35_Campaign_Flight_Record_Resource_Snapshot(uint32_t frame,
	uint32_t open_attempts, uint32_t open_failures, uint32_t available_attempts,
	uint32_t availability_failures, uint32_t read_calls, uint32_t read_bytes,
	uint32_t write_calls, uint32_t write_bytes);
// Shutdown, pre-clean-exit, fatal and final flushes are synchronous. Other
// reasons are queued to a background writer on Vita (synchronous on host
// unless enabled below), so periodic checkpoints never block the game thread.
bool A35_Campaign_Flight_Flush(const char *reason);
// Asks the background writer for all four files without waiting. Any thread.
bool A35_Campaign_Flight_Request_Standby_Flush(void);
// False, as in a package for players: only exit, failure and standby write.
void A35_Campaign_Flight_Set_Writes_During_Play(bool enabled);
void A35_Campaign_Flight_Set_Background_Flush(bool enabled);
// Shortest time between sidecar writes requested by play. Zero writes each time.
void A35_Campaign_Flight_Set_Gameplay_Flush_Interval(uint32_t milliseconds);
void A35_Campaign_Flight_Wait_For_Background_Flush(void);
// Bounded thread-safe transition collection; owner-thread drain only.
// Enabled with existing script coverage opt-in. Frame 0 means unavailable.
// Instance tokens are process-local diagnostics, absent from save chunks.
uint64_t A35_Campaign_Flight_Allocate_Conversation_Instance(void);
void A35_Campaign_Flight_Observer_Timer_Miss(int32_t object_id,
	int32_t observer_id, int32_t timer_id);
void A35_Campaign_Flight_Action_Observer_Miss(int32_t object_id,
	int32_t observer_id, int32_t action_id, int32_t reason);
// Focused M01 detention stimuli only; entry records are not observer delivery proof.
void A35_Campaign_Flight_Logical_Stimulus(bool heard_entry, int32_t sound_id,
	int32_t type, int32_t receiver_id, int32_t creator_id, bool observers_active);
// outcome: 0 inserted, 1 already present, 2 capacity rejected, 3 call attempted.
void A35_Campaign_Flight_Conversation_Monitor(uint32_t outcome, uint64_t instance,
	int32_t conversation_id, int32_t action_id, int32_t object_id,
	int32_t observer_index, int32_t reason);
void A35_Campaign_Flight_Conversation_Transition(bool completed, uint64_t instance,
	int32_t conversation_id,
	int32_t action_id, int32_t remark, int32_t text_id,
	float next_seconds, int32_t reason);

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
