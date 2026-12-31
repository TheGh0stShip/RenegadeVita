// Compile the native upload, both levels of DX8 state caching and the static
// mesh replay together. Only synthetic surface input and host GL are needed.
#include <memory>
#include <vector>
#define RENEGADE_VITA_PORT 1
#define RENEGADE_FRAME_PROFILE(...)
#define DX8_RECORD_TEXTURE(...)
#define DX8_RECORD_TEXTURE_CHANGE(...)
#define DX8_RECORD_TEXTURE_STAGE_STATE_CHANGE(...)
#define SNAPSHOT_SAY(...)
#define DX8CALL(call) do { ++device_calls; (void)device.call; } while (0)

constexpr int MAX_TEXTURE_STAGES = 2;
static unsigned device_calls, uploads, fail_uploads, fail_errors;
static IDirect3DDevice8 device;
struct TextureClass {
#include "texture-enums.inc"
	const char *name;
	TxtAddrMode u, v;
	bool Initialized = false, IsProcedural = false, TextureLoadTask = false, ThumbnailLoadTask = false;
	unsigned LastAccessed = 0, Width = 0, Height = 0, TextureFormat = 0;
	IDirect3DTexture8 *D3DTexture = nullptr;
	MipCountType MipLevelCount = MIP_LEVELS_1;
	FilterType TextureMinFilter = FILTER_TYPE_DEFAULT, TextureMagFilter = FILTER_TYPE_DEFAULT;
	FilterType MipMapFilter = FILTER_TYPE_NONE;
	TxtAddrMode Get_U_Addr_Mode() const { return u; }
	TxtAddrMode Get_V_Addr_Mode() const { return v; }
	const char *Get_Full_Path() const { return name; }
	static void _Init_Filters(TextureFilterMode);
	void Init();
	void Apply(unsigned);
	void Invalidate();
};
struct DX8Caps {
	D3DCAPS8 Caps;
	explicit DX8Caps(const D3DCAPS8 &caps) : Caps(caps) {
#include "filter-caps.inc"
	}
	const D3DCAPS8 &Get_DX8_Caps() const { return Caps; }
};
struct DX8Wrapper {
	static DX8Caps *CurrentCaps;
	static const DX8Caps *Get_Current_Caps() { assert(CurrentCaps); return CurrentCaps; }
	static IDirect3DBaseTexture8 *Textures[MAX_TEXTURE_STAGES];
	static unsigned TextureStageStates[MAX_TEXTURE_STAGES][32];
	static void Set_DX8_Texture(unsigned, IDirect3DBaseTexture8 *);
	static void Set_DX8_Texture_Stage_State(unsigned, D3DTEXTURESTAGESTATETYPE, unsigned);
	static IDirect3DTexture8 *_Create_DX8_Texture(const char *, TextureClass::MipCountType);
};
struct WW3D {
	static inline int TextureFilter;
	static void Set_Texture_Filter(int);
	static unsigned Get_Sync_Time() { return 1; }
	static bool Is_Texturing_Enabled() { return true; }
};
unsigned D3DFormat_To_WW3DFormat(unsigned format) { return format; }
struct VertexMaterialClass {};
using GLvoid = void;
enum { GL_TEXTURE1 = GL_TEXTURE0 + 1, GL_MODELVIEW = 300, GL_FLOAT, GL_UNSIGNED_BYTE,
	GL_UNSIGNED_SHORT, GL_UNSIGNED_SHORT_5_5_5_1, GL_TEXTURE_COORD_ARRAY, GL_TRIANGLES, GL_RGBA };
static bool storage[NAMES];
static void glTexImage2D(unsigned, unsigned, unsigned, unsigned, unsigned, int,
	unsigned, unsigned, const unsigned char *) {
	++uploads;
	const unsigned name = bindings[active_stage];
	assert(name && textures[name].live);
	storage[name] = !fail_uploads;
	if (fail_uploads) --fail_uploads;
	if (fail_errors) { --fail_errors; pending_error = 1; }
}
static void *vglGetTexDataPointer(unsigned) {
	return storage[bindings[active_stage]] ? storage : nullptr;
}
static void glDeleteRenderbuffers(int, const GLuint *) { assert(false); }
static void glDeleteFramebuffers(int, const GLuint *) { assert(false); }
static void glVertexPointer(int, unsigned, int, const void *) {}
static void glColorPointer(int, unsigned, int, const void *) {}
static void glTexCoordPointer(int, unsigned, int, const void *) {}
static void glClientActiveTexture(unsigned) {}
static void glEnableClientState(unsigned) {}
static void glDisableClientState(unsigned) {}
static void glMatrixMode(unsigned) {}
static void glDrawElements(unsigned, GLsizei, unsigned, const void *);
static bool Texture_Pool_Probe_Begin(unsigned, unsigned) { return false; }
static void Texture_Pool_Probe_End(bool, unsigned, unsigned) {}
static unsigned Texture_Packing_Mode() { return 0; }
static struct { unsigned packed16; } g_archive_targa_totals;
static bool Upload_Retained_DDS_Chain(IDirect3DTexture8 *, bool, UINT) { assert(false); return false; }
static bool Readback_Render_Target_Surface(IDirect3DSurface8 *) { assert(false); return false; }
static bool Apply_Texture_Stage_Transform(DWORD) { assert(false); return false; }
namespace RenegadeVitaFrameAlloc {
bool Use_Texture_Scratch(size_t, size_t) { return true; }
}
namespace RenegadeVitaRenderer {
static uint64_t resident;
void Record_Texture_Unsupported_Stage(uint32_t stage) { assert(stage < 2); }
void Record_Texture_Upload(uint64_t size) { resident += size; }
void Record_Texture_Release(uint64_t size) { assert(size <= resident); resident -= size; }
void Record_Texture_Invalid_Data() { assert(false); }
void Record_Texture_Unsupported_Format() { assert(false); }
void Record_Texture_Checkerboard_Fallback() {}
void Record_Texture_Checkerboard_Bind() {}
void Record_Texture_Decode() {}
void Record_Texture_Upload_Failure() {}
void Apply_Original_Shader_State(const ShaderClass &) {}
void Apply_Original_Texture_Coordinate_State(VertexMaterialClass *) {}
void Shadow_Load_Texture_Identity(unsigned stage) { glActiveTexture(GL_TEXTURE0 + stage); }
#include "sampler-production.inc"
}
void RenegadeVita_Invalidate_DX8_Texture_Stage_Transform(DWORD) {}
#include "draw-production.inc"

IDirect3DTexture8 *DX8Wrapper::_Create_DX8_Texture(const char *name, TextureClass::MipCountType count) {
	IDirect3DSurface8 source(8, 8, D3DFMT_A8R8G8B8, 4);
	std::memset(source.Get_Data(), name[0], 8 * 8 * 4);
	return Create_Texture_From_Surface(&source, count);
}

static const char *label;
static TextureClass *requested[2];
static TextureClass *shared_sampler;
static unsigned draws, mismatches;
static unsigned expected_mip_stages;
static void glDrawElements(unsigned mode, GLsizei count, unsigned type, const void *) {
	assert(mode == GL_TRIANGLES && type == GL_UNSIGNED_SHORT && count == 3);
	assert(!active_stage && !RenegadeVitaRenderer::g_texture_sampler_batch_depth);
	++draws;
	for (unsigned stage = 0; stage < 2; ++stage) {
		auto *owner = shared_sampler ? shared_sampler : requested[stage];
		auto *handle = requested[stage] ? requested[stage]->D3DTexture : nullptr;
		const unsigned expected = handle && handle->Uploaded ? handle->NativeTexture : 0;
		const unsigned actual = unit_enabled[stage] ? bindings[stage] : 0;
		const unsigned min_filter = (expected_mip_stages & (1U << stage)) ?
			GL_LINEAR_MIPMAP_NEAREST : GL_LINEAR;
		const Texture &object = textures[actual];
		const auto wrap = [](auto value) { return value == TextureClass::TEXTURE_ADDRESS_CLAMP ?
			GL_CLAMP_TO_EDGE : GL_REPEAT; };
		if (actual != expected || unit_enabled[stage] != bool(expected) ||
			(expected && (!object.live || !storage[actual] || object.u != wrap(owner->u) ||
				object.v != wrap(owner->v) || object.min != min_filter || object.mag != GL_LINEAR))) {
			std::printf("%s stage=%u expected=%u actual=%u enabled=%d wrap=%u/%u\n",
				label, stage, expected, actual, unit_enabled[stage], object.u, object.v);
			++mismatches;
		}
	}
}

static void Draw(const char *name, TextureClass &base, TextureClass *detail, bool warm = false) {
	using namespace RenegadeVitaRenderer;
	requested[0] = &base;
	requested[1] = detail;
	label = name;
	ShaderClass shader;
	shader.Set_Texturing(ShaderClass::TEXTURING_ENABLE);
	shader.Set_Post_Detail_Color_Func(ShaderClass::DETAILCOLOR_SCALE);
	shader.Set_Post_Detail_Alpha_Func(ShaderClass::DETAILALPHA_SCALE);
	StaticMeshBatch batch{&base, detail, nullptr, shader.Get_Bits(), 0, 3, 0, 3, 0, detail != nullptr, 0};
	const StaticMeshBatch *previous = nullptr;
	uint32_t window = ~0U;
	const unsigned binds = bind_calls, params = parameter_calls, calls = device_calls, images = uploads;
	Replay_Static_Mesh_Batch(batch, previous, window);
	if (warm) {
		assert(binds == bind_calls && params == parameter_calls);
		assert(calls == device_calls && images == uploads);
	}
}

static void Update(TextureClass &texture, bool fail) {
	IDirect3DSurface8 *surface = texture.D3DTexture->SurfaceLevels[0];
	D3DLOCKED_RECT locked{};
	assert(surface->LockRect(&locked, nullptr, D3DLOCK_DISCARD) == D3D_OK);
	++*static_cast<unsigned char *>(locked.pBits);
	fail_uploads = fail;
	assert((surface->UnlockRect() != D3D_OK) == fail);
	assert(!fail_uploads && texture.D3DTexture->Uploaded != fail);
}

static void Check_Indexed(TextureClass &base, TextureClass &detail) {
	using namespace RenegadeVitaRenderer;
	struct {
		ShaderClass shader;
		TextureClass *Textures[2];
	} state{{}, {&base, &detail}};
	state.shader.Set_Texturing(ShaderClass::TEXTURING_ENABLE);
	state.shader.Set_Post_Detail_Color_Func(ShaderClass::DETAILCOLOR_SCALE);
	// Inspect the indexed state just before geometry submission. An external
	// image only needs the combiner. DX8 must restore both invalidated units.
	Invalidate_Texture_State_Cache();
	const unsigned binds = bind_calls, writes = parameter_calls;
	Apply_Indexed_Shader_State(state.shader, true, false);
	assert(unit_enabled[0] && !unit_enabled[1]);
	assert(bind_calls == binds && parameter_calls == writes);
#include "indexed-stages.inc"
	assert(unit_enabled[0] && unit_enabled[1]);
	assert(bindings[0] == base.D3DTexture->NativeTexture);
	assert(bindings[1] == detail.D3DTexture->NativeTexture);
	assert(bind_calls >= binds + 2);
	assert(!g_statistics.backend_errors);

	// Reject the first sampler write on each unit. Only that unit should
	// go dark for this draw. The next draw must repair it with no new upload.
	const unsigned images = uploads, calls = device_calls;
	for (unsigned stage = 0; stage < 2; ++stage) {
		Invalidate_Texture_State_Cache();
		if (stage) Apply_Indexed_Shader_State(state.shader, true, false, IndexedTextureSource::DX8);
		fail_parameter = true;
		Apply_Indexed_Shader_State(state.shader, true, true, IndexedTextureSource::DX8);
		assert(!fail_parameter && !unit_enabled[stage] && unit_enabled[1 - stage]);
		assert(g_statistics.backend_errors == stage + 1);
		const unsigned retry_writes = parameter_calls;
		Apply_Indexed_Shader_State(state.shader, true, true, IndexedTextureSource::DX8);
		assert(unit_enabled[0] && unit_enabled[1] && parameter_calls > retry_writes);
		assert(uploads == images && device_calls == calls);
	}
}

// The inputs here are resident handles. The DDS upload tests cover storage
// and layout separately. Record what WW3D requests at the draw boundary.
static int Check_Filters() {
	using namespace RenegadeVitaRenderer;
#include "filter-init.inc"
	constexpr bool enabled = RENEGADE_VITA_DDS_MIP_FILTERS;
	for (unsigned stage = 0; stage < 2; ++stage) {
		constexpr unsigned index = TextureClass::FILTER_TYPE_DEFAULT;
		assert(_MinTextureFilters[stage][index] == (enabled ? D3DTEXF_LINEAR : D3DTEXF_NONE));
		assert(_MagTextureFilters[stage][index] == (enabled ? D3DTEXF_LINEAR : D3DTEXF_NONE));
		assert(_MipMapFilters[stage][index] == (enabled ? D3DTEXF_POINT : D3DTEXF_NONE));
	}
	constexpr auto repeat = TextureClass::TEXTURE_ADDRESS_REPEAT, clamp = TextureClass::TEXTURE_ADDRESS_CLAMP;
	TextureClass base{"base", repeat, clamp}, light{"light", clamp, repeat}, single{"single", repeat, repeat},
		surface{"surface", clamp, clamp}, glyph{"glyph", repeat, repeat}, no_lod{"no-lod", repeat, clamp};
	const auto fixtures = {&base, &light, &single, &surface, &glyph, &no_lod};
	for (auto *owner : fixtures) {
		owner->Initialized = true;
		owner->MipMapFilter = TextureClass::FILTER_TYPE_DEFAULT;
		auto *t = owner->D3DTexture = new IDirect3DTexture8{};
		t->ReferenceCount = 1;
		t->Uploaded = true;
		t->NativeCompressed = owner != &surface && owner != &glyph;
		t->MipLevels = owner == &single || owner == &glyph ? 1U : 6U;
		glGenTextures(1, &t->NativeTexture);
		storage[t->NativeTexture] = true;
		if (t->NativeCompressed && t->MipLevels > 1U) textures[t->NativeTexture].min = GL_LINEAR_MIPMAP_LINEAR;
	}
	light.TextureMinFilter = light.TextureMagFilter = light.MipMapFilter = TextureClass::FILTER_TYPE_FAST;
	no_lod.MipMapFilter = glyph.MipMapFilter = TextureClass::FILTER_TYPE_NONE;
	glyph.TextureMinFilter = glyph.TextureMagFilter = TextureClass::FILTER_TYPE_NONE;
	auto check = [&](TextureClass &a, TextureClass &b, unsigned mask, bool warm = false) {
		expected_mip_stages = enabled ? mask : 0U;
		Draw(a.name, a, &b, warm);
	};
	check(base, light, 3U);
	check(base, light, 3U, true);
	check(single, base, 2U);
	check(light, single, 1U);
	check(surface, glyph, 0U);
	check(no_lod, light, 2U);
	check(base, surface, 1U);
	check(glyph, no_lod, 0U);
	check(light, base, 3U);
	// Identical wrap, different mip requests on the same native object.
	no_lod.Invalidate();
	no_lod.Initialized = true;
	no_lod.D3DTexture = base.D3DTexture;
	no_lod.D3DTexture->AddRef();
	shared_sampler = &no_lod;
	check(base, no_lod, 0U);
	shared_sampler = nullptr;
	check(base, single, 1U);
	shared_sampler = &no_lod;
	check(base, no_lod, 0U);
	shared_sampler = nullptr;
	expected_mip_stages = enabled ? 1U : 0U;
	Draw("single active mip owner", base, nullptr);
	Invalidate_Texture_Upload(base.D3DTexture->NativeTexture);
	Draw("single after invalidation", base, nullptr);
	shared_sampler = &no_lod;
	check(base, no_lod, 0U);
	check(no_lod, no_lod, 0U);
	// Only stage 0 changes its mip filter. Keep its request on a late upload.
	shared_sampler = &base;
	check(base, no_lod, 3U);
	surface.Invalidate();
	surface.Init();
	check(base, no_lod, 3U);
	check(base, no_lod, 3U, true);
	shared_sampler = nullptr;
	check(single, no_lod, 0U);
	for (unsigned stage = 0; stage < 2; ++stage) DX8Wrapper::Set_DX8_Texture(stage, nullptr);
	for (auto *owner : fixtures) owner->Invalidate();
	RenegadeVita_Release_DX8_Bound_Textures();
	if (!enabled) {
		// Stock initialization alone has no advertised linear capability.
		WW3D::Set_Texture_Filter(TextureClass::TEXTURE_FILTER_BILINEAR);
		for (unsigned stage = 0; stage < 2; ++stage) {
			assert(_MinTextureFilters[stage][TextureClass::FILTER_TYPE_DEFAULT] == D3DTEXF_POINT);
			assert(_MagTextureFilters[stage][TextureClass::FILTER_TYPE_DEFAULT] == D3DTEXF_POINT);
		}
	}
	assert(!resident && !pending_error && !g_statistics.backend_errors);
	for (const auto &object : textures) assert(!object.live);
	std::printf("filters=%d cache=%u once=%d draws=%u writes=%u mismatches=%u\n",
		enabled, g_render_work_cache_mode, g_texture_stage_once_enabled, draws, parameter_calls, mismatches);
	return mismatches != 0;
}

int main(int argc, char **argv) {
	using namespace RenegadeVitaRenderer;
	assert(argc == 3 || (argc == 4 && !std::strcmp(argv[3], "filters")));
	g_render_work_cache_mode = std::atoi(argv[1]);
	g_texture_stage_once_enabled = std::atoi(argv[2]);
	if (argc == 4) return Check_Filters();
	constexpr auto clamp = TextureClass::TEXTURE_ADDRESS_CLAMP, repeat = TextureClass::TEXTURE_ADDRESS_REPEAT;
	TextureClass a{"A", clamp, repeat}, b{"B", repeat, clamp}, c{"C", clamp, clamp};
	Draw("both cold", a, &b);
	Draw("both cached", a, &b, true);
	Draw("base only", a, nullptr);
	Draw("late detail", a, &c);
	Draw("same detail", a, &c, true);
	Update(a, false);
	Draw("base rewritten", a, &c);
	Update(c, true);
	Draw("detail missing storage", a, &c);
	Update(c, false);
	Draw("detail unlock retry", a, &c);
	Update(a, true);
	Draw("base missing storage", a, &c);
	Update(a, false);
	Draw("base unlock retry", a, &c);
	c.Invalidate();
	fail_uploads = 2;
	Draw("image and checker failed", a, &c);
	assert(!c.D3DTexture && !fail_uploads);
	Draw("failure stays latched", a, &c, true);
	c.Invalidate();
	Draw("explicit retry", a, &c);
	// With no free name, neither the image nor the diagnostic checker
	// can reach a raw bind. The previous detail must still be disabled.
	GLuint held[NAMES] = {};
	glGenTextures(NAMES, held);
	TextureClass missing{"missing", clamp, repeat};
	Draw("name exhaustion", a, &missing);
	assert(!missing.D3DTexture);
	for (unsigned name : held) if (name) Release_Texture(name);
	Draw("no implicit retry", a, &missing, true);
	missing.Invalidate();
	Draw("retry after name freed", a, &missing);
	missing.Invalidate();
	c.Invalidate();
	fail_errors = 1;
	Draw("GL error and checker", a, &c);
	assert(c.D3DTexture && c.D3DTexture->DiagnosticFallback && !fail_errors);
	Draw("cached checker", a, &c, true);
	c.Invalidate();
	Draw("recover original", a, &c);
	Draw("old detail", a, &b);
	Draw("recover cached pair", a, &b, true);
	// One object has one GL sampler. The most recent DX8 write can be
	// stage 0 even though the material is always applied in order 0, 1.
	TextureClass alias{"alias", repeat, repeat};
	alias.Initialized = true;
	alias.D3DTexture = a.D3DTexture;
	alias.D3DTexture->AddRef();
	shared_sampler = &alias;
	Draw("shared last 1", a, &alias);
	Update(a, false);
	Draw("restore shared last 1", a, &alias);
	shared_sampler = nullptr;
	Draw("detach stage 1", a, &b);
	Draw("warm after detach", a, &b, true);
	shared_sampler = &alias;
	Draw("share again", a, &alias);
	shared_sampler = nullptr;
	Draw("inactive alias", a, nullptr);
	Draw("warm single", a, nullptr, true);
	Update(a, false);
	Draw("single after upload", a, nullptr);
	shared_sampler = &alias;
	Draw("rejoin latent alias", a, &alias);
	Draw("warm rejoined", a, &alias, true);
	a.v = clamp;
	shared_sampler = &a;
	Draw("shared last 0", a, &alias);
	Update(b, false);
	Draw("unrelated update shared last 0", a, &alias);
	Update(a, false);
	Draw("restore shared last 0", a, &alias);
	ShaderClass detail_only;
	detail_only.Set_Texturing(ShaderClass::TEXTURING_ENABLE);
	Apply_Indexed_Shader_State(detail_only, false, true, IndexedTextureSource::DX8);
	assert(!unit_enabled[0] && unit_enabled[1] && textures[bindings[1]].u == GL_REPEAT);
	Draw("rejoin after detail only", a, &alias);
	shared_sampler = nullptr;
	Draw("detach stage 0", b, &alias);
	Draw("warm after base changes", b, &alias, true);
	alias.Invalidate();
	Draw("distinct again", a, &b);
	RenegadeVita_Release_DX8_Bound_Textures();
	Invalidate_Native_State_Cache();
	Draw("same owners on restart", a, &b);
	Check_Indexed(a, b);
	RenegadeVita_Release_DX8_Bound_Textures();
	assert(a.D3DTexture->ReferenceCount == 1 && b.D3DTexture->ReferenceCount == 1);
	a.Invalidate(); b.Invalidate(); c.Invalidate();
	if (g_checkerboard_fallback) g_checkerboard_fallback->Release();
	assert(!resident && !pending_error && g_statistics.backend_errors == 2);
	for (const auto &object : textures) assert(!object.live);
	std::printf("cache=%u once=%d draws=%u binds=%u writes=%u uploads=%u mismatches=%u\n",
		g_render_work_cache_mode, g_texture_stage_once_enabled, draws, bind_calls,
		parameter_calls, uploads, mismatches);
	return mismatches != 0;
}
