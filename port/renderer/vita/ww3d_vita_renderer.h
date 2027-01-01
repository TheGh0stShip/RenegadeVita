#pragma once

// Experimental native DDS sampler comparison. Enable for both renderer
// translation units only after validating the corresponding upload path.
#ifndef RENEGADE_VITA_DDS_MIP_FILTERS
#define RENEGADE_VITA_DDS_MIP_FILTERS 0
#endif

#include <stddef.h>
#include <stdint.h>

class CameraClass;
class MeshClass;
class MaterialPassClass;
class RenderInfoClass;
class RenderObjClass;
class ShaderClass;
class TextureClass;
struct RenderStateStruct;
#if defined(RENEGADE_HOST_ABI_TEST)
#include "bittype.h"
class Matrix3D;
class Vector3;
class Vector3i16;
#endif

namespace RenegadeVitaRenderer {

struct Statistics {
	bool initialized;
	uint32_t frames;            // every Begin_Frame, off-screen scenes included
	uint32_t presented_frames;  // End_Frame calls that showed a picture
	uint32_t mesh_submissions;
	uint32_t skinned_mesh_submissions;
	uint32_t deformed_skin_vertices;
	uint32_t skin_deformation_failures;
	uint32_t vertex_submissions;
	uint32_t triangle_submissions;
	uint32_t unsupported_submissions;
	uint32_t geometry_checksum;
	uint32_t indexed_submissions;
	uint32_t indexed_vertex_references;
	uint32_t indexed_triangle_submissions;
	uint32_t indexed_geometry_checksum;
	uint32_t rejected_indexed_submissions;
	uint64_t indexed_state_applications;
	uint64_t material_passes;
	uint64_t texture_uploads;
	uint64_t texture_binds;
	uint64_t texture_bind_skips;
	uint64_t texture_requests;
	uint64_t texture_decodes;
	uint64_t texture_dds_loads;
	uint64_t texture_tga_loads;
	uint64_t texture_missing;
	uint64_t texture_source_missing;
	uint64_t texture_invalid_data;
	uint64_t texture_unsupported_formats;
	uint64_t texture_decode_failures;
	uint64_t texture_upload_failures;
	uint64_t texture_checkerboard_fallbacks;
	uint64_t texture_checkerboard_binds;
	uint64_t texture_invalid_binds;
	uint64_t texture_sampler_updates;
	uint64_t texture_sampler_skips;
	uint64_t texture_sampler_parameter_writes;
	uint64_t material_color_evaluations;
	uint64_t material_light_normalizations;
	uint64_t material_color_cache_hits;
	uint64_t material_color_cache_fallback_passes;
	uint64_t material_color_cache_bytes;
	uint64_t direct_text_atlas_requests;
	uint64_t texture_stage_enable_skips;
	uint64_t texture_combiner_skips;
	uint64_t texture_unsupported_stages;
	uint64_t texture_resident;
	uint64_t texture_bytes_resident;
	uint64_t state_changes;
	uint64_t render_state_skips;
	uint64_t backend_errors;
};

struct BackendMemoryStatistics {
	bool available;
	int64_t system_user_free;
	int64_t system_cdram_free;
	int64_t system_phycont_free;
	uint64_t ram_total;
	uint64_t ram_free;
	uint64_t vram_total;
	uint64_t vram_free;
	uint64_t slow_total;
	uint64_t slow_free;
	uint64_t all_total;
	uint64_t all_free;
};

struct OffscreenDepthStatistics {
	uint32_t created, attached, bytes, vram_bytes;
	uint32_t attached_256, vram_bytes_256;
	uint32_t purge_cycles, vram_free;
};

// vitaGL owns process-lifetime native graphics resources and does not expose
// a matching shutdown operation.  WW3D, however, may have multiple logical
// Init/Shutdown sessions during one process (the retained A2.2 regression
// followed by the live A3.0 world).  Keep those lifetimes explicitly separate
// so a later WW3D session can reactivate known state without calling vglInit a
// second time.
struct BackendLifecycleStatistics {
	bool native_initialization_attempted;
	bool native_backend_ready;
	bool logical_session_active;
	uint32_t native_initialization_calls;
	uint32_t logical_sessions;
	uint32_t logical_shutdowns;
};

// Raw buffer view presented by the original DX8Wrapper draw boundary.  The
// offsets retain Direct3D 8 DrawIndexedPrimitive semantics: indices begin at
// first_index and address vertices relative to base_vertex_index.  The
// min/count pair is the original draw's declared index range, not a request to
// rebase or rewrite the index data.
struct IndexedTriangleSubmission {
	const unsigned char *vertex_data;
	uint32_t vertex_data_size;
	uint32_t vertex_format;
	uint32_t vertex_stride;
	uint32_t vertex_capacity;
	const uint16_t *index_data;
	uint32_t index_capacity;
	uint32_t first_index;
	uint32_t triangle_count;
	uint32_t base_vertex_index;
	uint32_t min_vertex_index;
	uint32_t vertex_count;
	const float *world_transform;
	const float *view_transform;
	const float *projection_transform;
	const char *texture_names[2];
	// Borrowed original draw state; consumed synchronously, never retained.
	const RenderStateStruct *draw_state;
};

// Matrix payload passed to vitaGL's fixed-function transform path.  WW3D's
// DX8Wrapper retains Direct3D row-vector matrices in row-major memory, while
// glLoadMatrixf consumes OpenGL column-major memory.  Keeping the converted
// matrices explicit makes that convention boundary host-testable and, most
// importantly, keeps homogeneous W alive until the GPU performs clipping and
// perspective interpolation.
struct IndexedTransformMatrices {
	float modelview[16];
	float projection[16];
};

// CameraClass expresses its viewport in Direct3D's top-left window
// coordinates. vitaGL accepts the OpenGL lower-left viewport convention and
// performs the display-target Y inversion internally. Keep the resulting
// native viewport explicit so the platform conversion is host-testable.
struct NativeViewport {
	uint32_t x;
	uint32_t y;
	uint32_t width;
	uint32_t height;
	float min_depth;
	float max_depth;
};

enum : uint32_t {
	DISPLAY_WIDTH = 960U,
	DISPLAY_HEIGHT = 544U,
	DISPLAY_BITS = 32U
};

enum IndexedSubmissionResult {
	INDEXED_SUBMISSION_OK = 0,
	INDEXED_SUBMISSION_NOT_INITIALIZED,
	INDEXED_SUBMISSION_INVALID_ARGUMENT,
	INDEXED_SUBMISSION_UNSUPPORTED_FVF,
	INDEXED_SUBMISSION_INDEX_RANGE_ERROR,
	INDEXED_SUBMISSION_VERTEX_RANGE_ERROR,
	INDEXED_SUBMISSION_MISSING_TRANSFORM
};

bool Initialize();
void Shutdown();
void Begin_Frame(bool clear_color, bool clear_depth, float red, float green,
	float blue);
void Clear_Scene(bool clear_color, bool clear_depth, float red, float green, float blue);
void End_Frame(bool present);
void Submit_Mesh(MeshClass &mesh, RenderInfoClass &render_info);
// Submit_Mesh keeps SORT meshes for WW3D::Flush, which draws them far to near
// after the static sort lists. Discard drops them undrawn at a renderer reset.
void Flush_Sorted_Meshes(RenderInfoClass &render_info);
void Discard_Sorted_Meshes();
bool Submit_Material_Pass(MeshClass &mesh, MaterialPassClass &material_pass,
	RenderInfoClass &render_info);
// Around the passes of one queue. Neighbouring projector passes may share a
// draw; End draws what is still collected.
void Begin_Material_Pass_Queue(const CameraClass &camera);
void End_Material_Pass_Queue();
// GPU-resident static mesh streams follow the original DX8 mesh renderer's
// registration lifetime: DX8MeshRendererClass::Invalidate() drops all of
// them, and model or user-lighting destruction drops the matching entries.
// Lit streams belong to one MeshClass (instance) and are dropped with it.
void Invalidate_Static_Mesh_Cache();
void Forget_Static_Mesh_Model(const void *model);
void Forget_Static_Mesh_User_Lighting(const void *model, const void *user_lighting);
void Forget_Static_Mesh_Instance(const void *model, const void *user_lighting,
	const void *instance);
uint32_t Static_Mesh_Cache_Bytes();
// render-sort-v1 (render-sort-v1.flag, RVSO1, default off): while open,
// eligible static-cache replays are queued and drawn pass-major at the next
// barrier (any other draw or state entry point) or at End. Called around
// PhysicsSceneClass's world-space-mesh loop only.
void Begin_Opaque_Sort_Window();
void End_Opaque_Sort_Window();
// Loading-screen pre-staging of one rigid mesh's static cache entry: builds
// and uploads the same streams its first draw would, without drawing.
// The caller supplies the scene's white environment for pre-lit objects
// and NULL for objects that need lighting computed at draw time.
// Every replay still checks its materials and lighting. bytes receives
// the uploaded size.
enum StaticMeshPrebuildResult {
	STATIC_MESH_PREBUILD_SKIPPED,
	STATIC_MESH_PREBUILD_BUILT,
	STATIC_MESH_PREBUILD_BUDGET_FULL
};
// Time a frame may spend on new static meshes, in microseconds; 0 is no limit.
// Returns the limit that applied before.
uint32_t Set_Static_Mesh_Upload_Limit(uint32_t microseconds);
StaticMeshPrebuildResult Prebuild_Static_Mesh(MeshClass &mesh, RenderInfoClass &render_info,
	uint32_t &bytes);
// Dynamic DX8 submissions (including original Render2D glyph quads) retain
// ShaderClass as the owner of both blend/depth state and the per-stage texture
// combiner contract.  The texture-presence arguments make that complete state
// explicit before the native indexed emitter submits the geometry.
// The movie renderer sets up its combiner before binding its own GL image.
enum class IndexedTextureSource { External, DX8 };
void Apply_Indexed_Shader_State(const ShaderClass &shader,
	bool stage0_texture, bool stage1_texture,
	IndexedTextureSource source = IndexedTextureSource::External);
IndexedSubmissionResult Submit_Indexed_Triangles(
	const IndexedTriangleSubmission &submission);
// Primary (ambient/diffuse/emissive) color before the texture cascade.
// Secondary specular composition is a separate, still-open device boundary.
bool Evaluate_Indexed_Primary_Color(const IndexedTriangleSubmission &submission,
	uint32_t vertex_index, float rgba[4]);
#if defined(RENEGADE_HOST_ABI_TEST)
// Synchronous observation of validated submissions; absent from native builds.
void Set_Host_Indexed_Submission_Observer(void (*observer)(const IndexedTriangleSubmission &));
// One mesh or material pass exactly as the draw loop receives it: resolved
// world transform, deformed vertices and draw order (faces == NULL keeps file
// order).
struct HostMeshSubmission {
	MeshClass *mesh;
	MaterialPassClass *material_pass;
	RenderInfoClass *render_info;
	const Matrix3D *world_transform;
	const Vector3 *vertices;
	const Vector3i16 *triangles;
	const uint32 *faces;
	int face_count;
};
void Set_Host_Mesh_Submission_Observer(void (*observer)(const HostMeshSubmission &));
#endif
bool Build_Indexed_Transform_Matrices(const float *world_transform,
	const float *view_transform, const float *projection_transform,
	IndexedTransformMatrices &matrices);
bool Build_Native_Viewport(uint32_t d3d_x, uint32_t d3d_y,
	uint32_t width, uint32_t height, float min_depth, float max_depth,
	NativeViewport &viewport);
bool Build_Native_Viewport(uint32_t d3d_x, uint32_t d3d_y,
	uint32_t width, uint32_t height, float min_depth, float max_depth,
	uint32_t logical_width, uint32_t logical_height, NativeViewport &viewport);
bool Set_Native_Presentation_Rect(uint32_t x, uint32_t y,
	uint32_t width, uint32_t height);
bool Set_Native_Presentation_Rect_Quiet(uint32_t x, uint32_t y,
	uint32_t width, uint32_t height);
void Reset_Native_Presentation_Rect();
void Reset_Native_Presentation_Rect_Quiet();
// Inverse of the current native presentation rectangle for physical touch.
// A touch in pillarbox/letterbox space is not a click on the original UI.
bool Map_Native_Pixel_To_Logical(float x, float y, float logical_width,
	float logical_height, float &logical_x, float &logical_y);
bool Apply_Viewport(uint32_t d3d_x, uint32_t d3d_y, uint32_t width,
	uint32_t height, float min_depth, float max_depth);
bool Apply_Viewport(uint32_t d3d_x, uint32_t d3d_y, uint32_t width,
	uint32_t height, float min_depth, float max_depth,
	uint32_t logical_width, uint32_t logical_height);
void Reject_Indexed_Submission(const char *reason, uint32_t vertex_format);
void Record_Texture_Request();
void Record_Texture_Decode();
void Record_Texture_DDS_Load();
void Record_Texture_Targa_Load();
void Record_Texture_Missing();
void Record_Texture_Source_Missing();
void Record_Texture_Invalid_Data();
void Record_Texture_Unsupported_Format();
void Record_Texture_Decode_Failure();
void Record_Texture_Upload_Failure();
void Record_Texture_Checkerboard_Fallback();
void Record_Texture_Checkerboard_Bind();
void Record_Texture_Upload(uint64_t resident_bytes);
void Record_Texture_Release(uint64_t resident_bytes);
// After a raw bind and before mutating the named texture. Unknown GL
// clients must use the full cache reset below.
void Invalidate_Texture_Upload(uint32_t texture);
void Invalidate_Texture_State_Cache();
// A GL_TEXTURE matrix load outside the renderer (the DX8 boundary's
// D3DTS_TEXTUREn path) ends the renderer's known-identity state for that stage.
void Invalidate_Texture_Matrix_Shadow(uint32_t stage);
// Makes the texture matrix of a stage identity unless it is known to be; false
// when the caller has to load it itself.
bool Load_Texture_Identity_Once(uint32_t stage);
// True while a cached batch is about to apply a combiner of its own.
bool Texture_Combiner_Follows();
bool Bind_Offscreen_Render_Target(uint32_t framebuffer, uint32_t width,
	uint32_t height);
bool Restore_Default_Render_Target();
bool Get_Active_Render_Target_Size(uint32_t *width, uint32_t *height);
// Physical display buffer (960x544 unless internal-resolution-v1.flag selects
// a smaller hardware-scaled scan-out). Full-display glViewport calls outside
// Apply_Viewport must use this, not the 960x544 logical display.
void Get_Physical_Display_Size(uint32_t &width, uint32_t &height);
bool Use_Direct_Text_Atlas_Upload();
bool Use_Native_DDS_Upload();
bool Bind_Texture(uint32_t native_texture, bool valid);
bool Bind_Texture_Stage(uint32_t stage, uint32_t native_texture, bool valid);
void Disable_Texture_Stage(uint32_t stage);
bool Configure_Texture_Sampler(uint32_t native_texture, bool valid,
	uint32_t address_u, uint32_t address_v, uint32_t min_filter,
	uint32_t mag_filter, uint32_t mip_filter);
bool Configure_Texture_Sampler_Stage(uint32_t stage, uint32_t native_texture,
	bool valid, uint32_t address_u, uint32_t address_v, uint32_t min_filter,
	uint32_t mag_filter, uint32_t mip_filter);
bool Apply_DX8_Texture_Stage_State(uint32_t stage, uint32_t color_op,
	uint32_t color_arg1, uint32_t color_arg2, uint32_t alpha_op,
	uint32_t alpha_arg1, uint32_t alpha_arg2, bool texture_enabled);
// Runs one original TextureClass::Apply inside a sampler batch: its bind and
// combiner calls stay immediate, but only each stage's final address/filter
// request reaches the GL texture object (RVRC1 bit 0; immediate when clear).
void Begin_Texture_Sampler_Batch();
void End_Texture_Sampler_Batch();
void Apply_Platform_Texture_Stage(TextureClass &texture, unsigned stage);
bool Apply_DX8_Render_State(uint32_t state, uint32_t value);
void Record_Texture_Unsupported_Stage(uint32_t stage);
void Release_Texture(uint32_t native_texture);
void Submit_Unsupported(RenderObjClass *object);

// Select the just-presented front buffer after End_Render(true); the default
// retains the current back buffer for callers capturing before presentation.
bool Capture_Resolved_Frame_RGBA(uint8_t *output, size_t output_bytes,
	bool presented_frame = false);
bool Query_Backend_Memory(BackendMemoryStatistics &memory);
bool Query_Offscreen_Depth(OffscreenDepthStatistics &depth,
	const BackendMemoryStatistics *pools, const uint32_t *after_purge);
// Main memory for the whole session from the pool that vitaGL sets aside for
// pictures which find no room in graphics memory. NULL unless that much and
// another keep_free bytes are left. Slow to read in small pieces: not cached.
void *Allocate_Session_Memory(size_t bytes, size_t keep_free);
void Free_Unused_Session_Memory(void *memory);
void Reset_Statistics();
const Statistics &Get_Statistics();
// False only while the diagnostic switch RVVS1 turns the wait for the display off.
bool Display_Waits();
const BackendLifecycleStatistics &Get_Backend_Lifecycle_Statistics();

} // namespace RenegadeVitaRenderer

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
