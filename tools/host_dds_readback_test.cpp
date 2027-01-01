// Exercise original DDSFileClass and the native readback boundary with an
// in-memory two-level BC2 archive member. No game files or GPU are required.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <strings.h>
#include <new>
#include <cstdio>
#include <vector>
#include "d3d8.h"

#define WWINLINE inline
#define WWASSERT assert
using GLenum = unsigned;
using WW3DFormat = unsigned;
enum : unsigned {
	WW3D_FORMAT_DXT1 = D3DFMT_DXT1, WW3D_FORMAT_DXT2 = D3DFMT_DXT2,
	WW3D_FORMAT_DXT3 = D3DFMT_DXT3, WW3D_FORMAT_DXT4 = D3DFMT_DXT4,
	WW3D_FORMAT_DXT5 = D3DFMT_DXT5, WW3D_FORMAT_A8R8G8B8 = D3DFMT_A8R8G8B8,
	WW3D_FORMAT_X8R8G8B8 = D3DFMT_X8R8G8B8,
	WW3D_FORMAT_R8G8B8 = D3DFMT_R8G8B8,
	WW3D_FORMAT_A4R4G4B4 = D3DFMT_A4R4G4B4,
	WW3D_FORMAT_A1R5G5B5 = D3DFMT_A1R5G5B5,
	WW3D_FORMAT_R5G6B5 = D3DFMT_R5G6B5,
	WW3D_FORMAT_R3G3B2 = D3DFMT_R3G3B2,
	WW3D_FORMAT_L8 = D3DFMT_L8,
	WW3D_FORMAT_A8 = D3DFMT_A8,
	WW3D_FORMAT_P8 = D3DFMT_P8,
	GL_COMPRESSED_RGBA_S3TC_DXT1_EXT = 11, GL_COMPRESSED_RGBA_S3TC_DXT3_EXT = 13,
	GL_COMPRESSED_RGBA_S3TC_DXT5_EXT = 15
};
unsigned WW3DFormat_To_D3DFormat(unsigned f) { return f; }
void Bitmap_Assert(bool condition) { assert(condition); }
unsigned Get_Bytes_Per_Pixel(unsigned f) {
	switch (f) {
	case D3DFMT_A8R8G8B8: case D3DFMT_X8R8G8B8: return 4;
	case D3DFMT_R8G8B8: return 3;
	case D3DFMT_A4R4G4B4: case D3DFMT_A1R5G5B5: case D3DFMT_R5G6B5: return 2;
	case D3DFMT_R3G3B2: case D3DFMT_A8: case D3DFMT_L8: return 1;
	default: assert(false); return 0;
	}
}
#include "bitmap.inc"
static unsigned char bytes[81];
static unsigned mip_count = 2, format = D3DFMT_DXT3, file_size = 208, opens = 0;
static int fail_after = -1;
void *operator new(size_t n, const std::nothrow_t &) noexcept {
	if (fail_after >= 0 && fail_after-- == 0) return nullptr;
	return ::operator new(n);
}
struct DDSFileClass {
	unsigned MipLevels = mip_count, Format = format;
	DDSFileClass(const char *, unsigned, bool) { ++opens; }
	bool Is_Available() { return true; }
	bool Load() { return true; }
	unsigned Get_Format() const { return Format; }
	unsigned Get_File_Size() const { return file_size; }
	unsigned Get_Mip_Level_Count() const { return MipLevels; }
	unsigned Get_Level_Size(unsigned l) const { assert(l < MipLevels); return l ? 16 : 64; }
	unsigned Get_Width(unsigned l) const { assert(l < MipLevels); return 8 >> l; }
	unsigned Get_Height(unsigned l) const { return Get_Width(l); }
	const unsigned char *Get_Memory_Pointer(unsigned l) const {
		assert(l < MipLevels);
		return bytes + 1 + (l ? 64 : 0);
	}
	unsigned Get_Pixel(unsigned, unsigned, unsigned) const;
	bool Get_4x4_Block(unsigned char *, unsigned, WW3DFormat, unsigned, unsigned, unsigned) const;
};
static int _TheFileFactory;
struct file_auto_ptr {
	file_auto_ptr(int, const char *) { assert(false); }
	file_auto_ptr *operator->() { return this; }
	bool Is_Available() { return false; }
	int Size() { return 0; }
};
#include "readback.inc"

// Use the real DDS constructor, mip table, file reads, surface copy and
// both decoders. Only the archive and the DX8 format lookup are simulated.
namespace Archive {
constexpr WW3DFormat WW3D_FORMAT_UNKNOWN = D3DFMT_UNKNOWN;
WW3DFormat D3DFormat_To_WW3DFormat(D3DFORMAT f) { return f; }
static std::vector<unsigned char> member;
static bool short_read;
static const char *expected_dds = "fixture.dds";
struct file_auto_ptr {
	unsigned at = 0;
	file_auto_ptr(int, const char *name) { assert(!strcmp(name, expected_dds)); }
	file_auto_ptr *operator->() { return this; }
	bool Is_Available() const { return true; }
	void Open() {}
	void Close() {}
	int Get_Date_Time() const { return 1; }
	int Size() const { return int(member.size()); }
	int Seek(unsigned offset, int = SEEK_SET) { return at = offset; }
	int Read(void *out, unsigned n) {
		assert(at <= member.size());
		n = std::min(n, unsigned(member.size() - at));
		if (short_read && at >= 128 && n) --n;
		if (n) memcpy(out, member.data() + at, n);
		at += n;
		return n;
	}
};
struct StringClass {
	StringClass(int, bool) {}
	void Format(const char *, ...) {}
};
#define WWASSERT_PRINT(check, message) assert(check)
#define WWDEBUG_SAY(message) ((void)0)
#include "layout.inc"
#undef WWASSERT_PRINT
#undef WWDEBUG_SAY

static void Check_Layout(unsigned w, unsigned h, unsigned fmt, unsigned count, unsigned skip) {
	const unsigned stride = fmt == D3DFMT_DXT1 ? 8 : 16;
	const unsigned levels = count > skip + 2 ? count - skip - 2 : 1;
	LegacyDDSURFACEDESC2 desc = {};
	desc.Size = sizeof(desc);
	desc.Width = w;
	desc.Height = h;
	desc.PixelFormat.FourCC = fmt;
	desc.MipMapCount = count;
	member.assign(128, 0);
	memcpy(member.data(), "DDS ", 4);
	memcpy(member.data() + 4, &desc, sizeof(desc));
	const unsigned requested = skip;
	if (skip >= count && count) skip = count - 1;
	unsigned first[12], sizes[12];
	unsigned block = 0;
	for (unsigned i = 0; i < skip + levels; ++i) {
		const unsigned nx = std::max(1u, ((w >> i) + 3) / 4);
		const unsigned ny = std::max(1u, ((h >> i) + 3) / 4);
		first[i] = block;
		sizes[i] = nx * ny * stride;
		for (unsigned j = 0; j < nx * ny; ++j) {
			const size_t off = member.size();
			member.resize(off + stride, 0);
			// Give each block a distinct blue endpoint, selector 0.
			member[off + stride - 8] = ++block & 31;
			if (fmt == D3DFMT_DXT3) memset(member.data() + off, 255, 8);
			if (fmt == D3DFMT_DXT5) member[off] = 255;
		}
	}
	for (bool whole : {false, true}) {
		DDSFileClass dds("fixture.tga", requested, whole);
		assert(dds.Is_Available() && dds.Load() && !dds.Load());
		assert(dds.Get_Mip_Level_Count() == levels);
		for (unsigned l = 0; l < levels; ++l) {
			const unsigned i = skip + l;
			const unsigned width = std::max(4u, w >> i), height = std::max(4u, h >> i);
			const unsigned pitch = width * 4 + 3;
			assert(dds.Get_Level_Size(l) == sizes[i]);
			assert(dds.Get_Width(l) == width && dds.Get_Height(l) == height);
			assert(dds.Get_Memory_Pointer(l) == dds.Get_Memory_Pointer(0) + (first[i] - first[skip]) * stride);
			std::vector<unsigned char> actual(pitch * height + 2, 0xca), expected(actual);
			dds.Copy_Level_To_Surface(l, D3DFMT_A8R8G8B8, width, height, actual.data() + 1, pitch);
			for (unsigned y = 0; y < height; ++y) for (unsigned x = 0; x < width; ++x) {
				const unsigned b = (first[i] + (y / 4) * ((width + 3) / 4) + x / 4 + 1) & 31;
				const unsigned pixel = 0xff000000U | (b * 8 + b / 4);
				assert(dds.Get_Pixel(l, x, y) == pixel);
				memcpy(expected.data() + 1 + y * pitch + x * 4, &pixel, 4);
			}
			assert(expected == actual);
			// Pitches of compressed surfaces advance once per row of blocks.
			for (bool expand : {false, true}) {
				if (expand && fmt != D3DFMT_DXT1) continue;
				const unsigned blocks = (width + 3) / 4, rows = (height + 3) / 4;
				const unsigned dst_size = expand ? 16 : stride;
				const unsigned step = blocks * dst_size + 5;
				std::vector<unsigned char> out(step * rows + 2, 0x5a), ref(out);
				dds.Copy_Level_To_Surface(l, expand ? unsigned(D3DFMT_DXT2) : fmt,
				                          width, height, out.data() + 1, step);
				for (unsigned y = 0; y < rows; ++y) for (unsigned x = 0; x < blocks; ++x) {
					unsigned char *dest = ref.data() + 1 + y * step + x * dst_size;
					if (expand) memset(dest, 255, 8);
					memcpy(dest + (expand ? 8 : 0), member.data() + 128 +
					       (first[i] + y * blocks + x) * stride, stride);
				}
				assert(out == ref);
			}
		}
		// Truncation of the final retained block must fail in both access modes.
		const unsigned char last = member.back();
		member.pop_back();
		DDSFileClass missing("fixture.dds", requested, whole);
		assert(!missing.Load());
		member.push_back(last);
	}
	DDSFileClass retry("fixture.tga", skip, false);
	short_read = true;
	assert(!retry.Load());
	short_read = false;
	assert(retry.Load());
}

static void Check_Reads() {
	for (unsigned f : {D3DFMT_DXT1, D3DFMT_DXT3, D3DFMT_DXT5}) {
		Check_Layout(2, 2, f, 0, 0);
		Check_Layout(6, 4, f, 1, 0);
		Check_Layout(6, 8, f, 4, 0);
		Check_Layout(8, 6, f, 4, 0);
		Check_Layout(32, 4, f, 6, 0);
		Check_Layout(32, 4, f, 6, 1);
		Check_Layout(32, 4, f, 6, 50);
		Check_Layout(64, 16, f, 7, 2);
		Check_Layout(4, 32, f, 6, 2);
	}
}
} // namespace Archive

// Drive the production Vita loader with the staged reader above. Record the
// synchronous GL arguments, not a simulated mip generator or GPU residency.
#include "texture_upload_contract.h"
#include <memory>
using GLuint = unsigned;
using GLsizei = int;
enum { GL_NO_ERROR, GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER,
	GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_LINEAR, GL_LINEAR_MIPMAP_LINEAR,
	GL_REPEAT, GL_RGBA, GL_UNSIGNED_BYTE, GL_BGRA = 77 };
struct TextureClass { enum MipCountType { MIP_LEVELS_ALL, MIP_LEVELS_1, MIP_LEVELS_2 }; };
struct DDSUpload {
	unsigned width, height;
	const unsigned char *source;
	std::vector<unsigned char> data;
};
static struct DDSCalls {
	std::vector<DDSUpload> levels;
	unsigned error, bound, names, releases, failed, uploaded, decoded, loaded, chains, probes;
	uint64_t resident;
	bool no_storage, native_disabled, refuse_name;
	unsigned source_offset;
	unsigned error_at; // 1-based to allow zero-initialized success
} calls;
static IDirect3DTexture8 fallback;
static IDirect3DTexture8 *Create_Checkerboard_Fallback() { return &fallback; }
static void Log_Texture_Fallback(const char *, const char *) {}
static void Log_Texture_Load(const char *, const char *, const IDirect3DTexture8 *) {}
static unsigned glGetError() { unsigned e = calls.error; calls.error = 0; return e; }
static void glGenTextures(int n, GLuint *out) {
	assert(n == 1);
	*out = calls.refuse_name ? 0U : ++calls.names;
	calls.refuse_name = false;
}
static void glBindTexture(unsigned, GLuint t) { calls.bound = t; }
static void glTexParameteri(unsigned, unsigned, unsigned) {}
static void glDeleteRenderbuffers(int, const GLuint *) { assert(false); }
static void glDeleteFramebuffers(int, const GLuint *) { assert(false); }
static void glTexImage2D(unsigned target, unsigned level, unsigned internal, unsigned w, unsigned h,
	int border, unsigned fmt, unsigned type, const unsigned char *pixels) {
	assert(calls.bound && target == GL_TEXTURE_2D && !border && level == calls.levels.size());
	assert(internal == GL_RGBA && fmt == GL_RGBA && type == GL_UNSIGNED_BYTE);
	calls.levels.push_back({w, h, pixels, {pixels, pixels + w*h*4}});
	if (calls.error_at == level + 1) calls.error = 1;
}
static const void *vglGetTexDataPointer(unsigned target) {
	assert(target == GL_TEXTURE_2D && calls.bound && calls.levels.size() == 1);
	++calls.probes;
	return calls.no_storage ? nullptr : calls.levels[0].data.data();
}
static bool Texture_Pool_Probe_Begin(unsigned, unsigned) { return false; }
static void Texture_Pool_Probe_End(bool, unsigned, unsigned) {}
static bool Probed_Upload_DXT_Chain(GLuint id, GLenum fmt, unsigned w, unsigned h,
	unsigned count, const void *const *src, const GLsizei *sizes) {
	assert(id == calls.bound && fmt != GL_BGRA && !calls.native_disabled && count > 0);
	unsigned offset = calls.source_offset ? calls.source_offset : 128;
	for (unsigned i = 0; i < count; ++i) {
		unsigned n = ((w >> i)/4) * ((h >> i)/4) * (fmt == GL_COMPRESSED_RGBA_S3TC_DXT1_EXT ? 8 : 16);
		assert(n && sizes[i] == int(n) && !memcmp(Archive::member.data()+offset, src[i], n));
		offset += n;
	}
	++calls.chains;
	return true;
}
static bool Materialize_Lazy_Targa_Surface_Levels(IDirect3DTexture8 *) { assert(false); return false; }
namespace RenegadeVitaRenderer {
bool Use_Native_DDS_Upload() { return !calls.native_disabled; }
void Record_Texture_Decode_Failure() { ++calls.failed; }
void Record_Texture_Invalid_Data() { ++calls.failed; }
void Record_Texture_Unsupported_Format() { assert(false); }
void Record_Texture_Upload_Failure() { ++calls.failed; }
void Record_Texture_Decode() { ++calls.decoded; }
void Record_Texture_DDS_Load() { ++calls.loaded; }
void Record_Texture_Upload(uint64_t n) { ++calls.uploaded; calls.resident += n; }
void Record_Texture_Release(uint64_t n) { assert(n == calls.resident); calls.resident -= n; }
void Invalidate_Texture_Upload(unsigned id) { assert(id == calls.bound); }
void Release_Texture(uint32_t id) { assert(id && id == calls.bound); ++calls.releases; calls.bound = 0; }
}
#define __vita__ 1
#include "dds-loader.inc"
#undef __vita__

static void Make_DDS(unsigned w, unsigned h, unsigned f, unsigned count) {
	Archive::LegacyDDSURFACEDESC2 desc = {};
	desc.Size = sizeof(desc); desc.Width = w; desc.Height = h;
	desc.PixelFormat.FourCC = f; desc.MipMapCount = count;
	auto &m = Archive::member;
	m.assign(128, 0);
	memcpy(m.data(), "DDS ", 4);
	memcpy(m.data() + 4, &desc, sizeof(desc));
	for (unsigned l = 0; l < count; ++l) {
		unsigned nx = std::max(1U, ((w >> l)+3)/4), ny = std::max(1U, ((h >> l)+3)/4);
		for (unsigned b = 0; b < nx*ny; ++b) {
			unsigned seed = 29*l + 7*b;
			for (unsigned i = 0; i < (f == D3DFMT_DXT1 ? 8U : 16U); ++i)
				m.push_back(static_cast<unsigned char>(seed + 53*i));
		}
	}
}

static void Check_DDS_Upload(unsigned w, unsigned h, unsigned f, unsigned count, bool disable = false) {
	calls = {};
	calls.native_disabled = disable;
	Make_DDS(w,h,f,count);
	bool available = false;
	auto *t = Loader::Load_DDS_Texture("fixture.tga", TextureClass::MIP_LEVELS_ALL, &available);
	assert(available && t && t != &fallback && t->Uploaded && !t->DiagnosticFallback);
	assert(t->Width == w && t->Height == h && t->MipLevels == count-2 && t->SourceFormat == f);
	assert(t->HasAlpha == (f != D3DFMT_DXT1) && !t->LazyDDSSource && !t->NativeCompressed);
	assert(calls.uploaded == 1 && calls.loaded == 1 && calls.decoded == 1 && !calls.failed);
	assert(!calls.chains && calls.levels.size() == t->MipLevels && calls.probes == 1);
	Archive::DDSFileClass oracle("fixture.dds", 0, true);
	assert(oracle.Load());
	Archive::member.clear(); // no new reads after loading, including a retained reference
	uint32_t sum = 2166136261U;
	uint64_t total = 0;
	IDirect3DSurface8 *s = nullptr;
	for (unsigned l = 0; l < t->MipLevels; ++l) {
		const auto &gl = calls.levels[l];
		assert(gl.width == std::max(4U,w>>l) && gl.height == std::max(4U,h>>l));
		D3DSURFACE_DESC d{};
		assert(t->GetLevelDesc(l, &d) == D3D_OK && d.Format == f);
		assert(d.Width == std::max(1U,w>>l) && d.Height == std::max(1U,h>>l));
		assert(t->GetSurfaceLevel(l, &s) == D3D_OK && s->GetDesc(&d) == D3D_OK);
		assert(d.Format == D3DFMT_A8R8G8B8 && d.Width == gl.width && d.Height == gl.height);
		assert(s->Get_Texture_Owner() == t && s->Get_Texture_Owner_Level() == l);
		assert(s->Get_Pitch() == d.Width*4 && s->Get_Data() == gl.source);
		total += d.Size;
		for (unsigned y = 0; y < d.Height; ++y) for (unsigned x = 0; x < d.Width; ++x) {
			const uint32_t argb = oracle.Get_Pixel(l,x,y);
			const size_t offset = (y*d.Width+x)*4;
			uint32_t actual;
			memcpy(&actual, s->Get_Data() + offset, 4);
			assert(actual == argb);
			const auto *p = gl.data.data() + offset;
			assert(p[0] == ((argb >> 16) & 255) && p[1] == ((argb >> 8) & 255));
			assert(p[2] == (argb & 255) && p[3] == (argb >> 24));
			sum = (sum ^ argb)*16777619U;
		}
		if (l + 1 < t->MipLevels) assert(s->Release() == 1);
	}
	assert(total == calls.resident && t->ResidentBytes == total && t->PixelChecksum == sum);
	assert(!t->Release() && !calls.resident && calls.releases == 1);
	assert(!s->Get_Texture_Owner() && !s->Release());
}

static void Make_Opaque_DXT1(unsigned w, unsigned h, unsigned levels) {
	Make_DDS(w,h,D3DFMT_DXT1,levels);
	auto &m = Archive::member;
	for (size_t off = 128; off < m.size(); off += 8) {
		m[off+1] = 255; m[off+3] = 0; // Four-color mode, all selectors opaque.
	}
}

static void Check_Texture_Detail() {
	for (const char *name : {"IF_RENLOGO.TGA","ui\\IF_MenuParts9.tga","IF_ScanLine2.tga",
		"ui/Hud_WinScreen.dds","dsp_metdrums.tga","data:DSP_METDRUMS.DDS",
		"buildings/nod_tridoor1.tga","Mp\\HND_DOOR.DDS","OB_E_DOOR.tga",
		"AGD_pct_master.dds","atr_pct_master.tga","bar_pct_master.tga",
		"com_pct_master.dds","hnd_pct_master.dds","OBL_PCT_MASTER.TGA",
		"data:pwr_pct_master.tga","ref_pct_master.dds","wep_pct_master.dds"})
		assert(Loader::DDS_Keep_Full_Detail(name));
	for (const char *name : {"cliff.tga","if_dir/ground.dds","dsp_metdrums2.tga",
		"mod_pct_master.dds","pwr_pct_master_detail.tga","nod_tridoor1.dds.bak",
		"hnd_door2.dds","nod_tridoor1/ground.dds","hnd_door","ob_e_door.tga.dds"})
		assert(!Loader::DDS_Keep_Full_Detail(name));
	for (unsigned f : {D3DFMT_DXT1, D3DFMT_DXT3, D3DFMT_DXT5}) {
		for (bool linear : {false,true}) for (unsigned setting : {0U,1U,2U}) {
			calls = {};
			calls.native_disabled = linear;
			const unsigned reduction = f == D3DFMT_DXT1 ? setting : 0U;
			if (f == D3DFMT_DXT1) Make_Opaque_DXT1(64,64,7);
			else Make_DDS(64,64,f,7);
			Archive::DDSFileClass oracle("fixture.dds", reduction, true);
			assert(oracle.Load());
			calls.source_offset = 128;
			for (unsigned l = 0; l < reduction; ++l)
				calls.source_offset += (16U >> l)*(16U >> l)*(f == D3DFMT_DXT1 ? 8U : 16U);
			auto *t = Loader::Load_DDS_Texture("fixture.tga",TextureClass::MIP_LEVELS_ALL,nullptr,setting);
			assert(t != &fallback && t->DDSBaseLevel == reduction && t->MipLevels == 5U-reduction);
			assert(t->Width == (64U>>reduction) && t->Height == t->Width && t->NativeCompressed != linear);
			assert(calls.chains == unsigned(!linear) && calls.levels.size() == (linear?t->MipLevels:0U));
			if (!linear) {
				assert(!t->SurfaceLevels && t->LazyDDSSource);
				auto original = Archive::member;
				Archive::member.resize(calls.source_offset + 1U);
				assert(!Loader::Materialize_Lazy_DDS_Surface_Levels(t) && !t->SurfaceLevels);
				Archive::member.swap(original);
				assert(Loader::Materialize_Lazy_DDS_Surface_Levels(t));
			}
			uint64_t resident = 0;
			for (unsigned l=0; l<t->MipLevels; ++l) {
				IDirect3DSurface8 *s = nullptr;
				assert(t->GetSurfaceLevel(l,&s) == D3D_OK && s->Get_Texture_Owner() == t);
				assert(s->Get_Texture_Owner_Level() == l && s->Get_Pitch() == 4U*oracle.Get_Width(l));
				resident += linear ? 4U*oracle.Get_Width(l)*oracle.Get_Height(l) : oracle.Get_Level_Size(l);
				for (unsigned y=0; y<oracle.Get_Height(l); ++y) for (unsigned x=0; x<oracle.Get_Width(l); ++x) {
					uint32_t argb;
					memcpy(&argb,s->Get_Data()+y*s->Get_Pitch()+4*x,4);
					assert(argb == oracle.Get_Pixel(l,x,y));
					if (linear) {
						const auto *p = calls.levels[l].data.data()+y*s->Get_Pitch()+4*x;
						assert(p[0] == ((argb>>16)&255) && p[1] == ((argb>>8)&255));
						assert(p[2] == (argb&255) && p[3] == argb>>24);
					}
				}
				assert(s->Release() == 1);
			}
			assert(resident == t->ResidentBytes && calls.resident == resident);
			assert(!t->Release() && !calls.resident && calls.releases == 1);
		}
	}
	auto check = [](unsigned w,unsigned h,unsigned levels,TextureClass::MipCountType request,unsigned skip,unsigned base) {
		calls={}; calls.native_disabled=true;
		Make_Opaque_DXT1(w,h,levels);
		auto *t=Loader::Load_DDS_Texture("fixture.dds",request,nullptr,skip);
		assert(t != &fallback && t->DDSBaseLevel == base && t->Width == (w>>base) && t->Height == (h>>base));
		assert(!t->Release());
	};
	check(64,64,7,TextureClass::MIP_LEVELS_1,2,0); // HUD and Render2D
	check(64,64,7,TextureClass::MIP_LEVELS_2,2,0);
	check(64,64,1,TextureClass::MIP_LEVELS_ALL,2,0);
	check(64,64,4,TextureClass::MIP_LEVELS_ALL,2,1);
	check(11,7,4,TextureClass::MIP_LEVELS_ALL,2,0);
	check(128,4,8,TextureClass::MIP_LEVELS_ALL,2,0);
	check(128,8,8,TextureClass::MIP_LEVELS_ALL,2,1);
	check(128,32,8,TextureClass::MIP_LEVELS_ALL,2,2);
	check(64,64,7,TextureClass::MIP_LEVELS_ALL,3,0);
	// A single transparent selector in any mip must preserve the entire chain.
	for (size_t offset : {size_t(128),size_t(128+8*16*16),size_t(128+8*(256+64+16+4))}) {
		for (unsigned selector = 0; selector < 16; ++selector) {
			for (unsigned mode : {0U,1U,2U,3U}) {
				calls = {}; calls.native_disabled = true;
				Make_Opaque_DXT1(64,64,7);
				auto *b = Archive::member.data()+offset;
				memset(b,0,8);
				if (mode == 1) b[3] = 1;
				if (mode == 2) b[1] = 1;
				b[4+selector/4] = (mode == 3 ? 2U : 3U) << ((selector%4)*2);
				auto *t = Loader::Load_DDS_Texture("fixture.dds",TextureClass::MIP_LEVELS_ALL,nullptr,2);
				assert(t && t != &fallback && t->DDSBaseLevel == (mode < 2 ? 0U : 2U));
				assert(!t->Release());
			}
		}
	}
	for (const char *name : {"if_renlogo.dds","HUD_full.dds","dsp_metdrums.dds",
		"pwr_pct_master.dds","hnd_door.dds","nod_tridoor1.dds","wep_pct_master.dds"}) {
		calls = {}; calls.native_disabled = true; Make_Opaque_DXT1(64,64,7);
		Archive::expected_dds = name;
		auto *t = Loader::Load_DDS_Texture(name,TextureClass::MIP_LEVELS_ALL,nullptr,2);
		assert(t && t != &fallback && t->DDSBaseLevel == 0U);
		assert(!t->Release());
		Archive::expected_dds = "fixture.dds";
	}
}


static void Check_DDS_Loading() {
	Check_Texture_Detail();
	for (unsigned f : {D3DFMT_DXT1, D3DFMT_DXT3, D3DFMT_DXT5}) {
		Check_DDS_Upload(32,4,f,6);
		Check_DDS_Upload(4,32,f,6);
		Check_DDS_Upload(512,128,f,10);
		Check_DDS_Upload(11,7,f,4);
		Check_DDS_Upload(16,16,f,5,true);
		calls = {};
		Make_DDS(32,4,f,6);
		auto *t = Loader::Load_DDS_Texture("fixture.dds", TextureClass::MIP_LEVELS_1, nullptr);
		assert(t != &fallback && t->NativeCompressed && t->LazyDDSSource && !t->SurfaceLevels);
		assert(calls.chains == 1 && calls.levels.empty() && !calls.decoded);
		assert(t->ResidentBytes == (f == D3DFMT_DXT1 ? 64U : 128U));
		assert(!t->Release() && !calls.resident && calls.releases == 1);
	}
	for (unsigned mode = 0; mode < 6; ++mode) {
		calls = {};
		Make_DDS(32,4,D3DFMT_DXT5,6);
		if (!mode) calls.no_storage = true; // silent allocation failure at level 0
		if (mode == 1 || mode == 2) calls.error_at = mode;
		if (mode == 3) fail_after = 2; // texture, first surface, then second surface fails
		if (mode == 4) Archive::member.resize(128 + 239); // final retained block one byte short
		if (mode == 5) calls.refuse_name = true;
		auto *t = Loader::Load_DDS_Texture("fixture.dds", TextureClass::MIP_LEVELS_ALL, nullptr);
		assert(t == &fallback && calls.failed == 1 && !calls.loaded && !calls.uploaded);
		assert(!calls.resident && !calls.bound && !calls.chains && !calls.decoded);
		assert(!calls.refuse_name && calls.names == (mode >= 4 ? 0U : 1U) && calls.releases == calls.names);
		assert(calls.levels.size() == (mode >= 4 ? 0U : mode == 2 ? 2U : 1U));
	}
}

// Use an independent component oracle. The scalar and block decoders
// share palette math, so comparing them alone can miss a common error.
static void Check_Endpoints() {
	DDSFileClass dds(nullptr, 0, true);
	for (unsigned f : {D3DFMT_DXT1, D3DFMT_DXT3, D3DFMT_DXT5}) {
		dds.Format = f;
		unsigned char *p = bytes + 1;
		memset(p, 0, 16);
		if (f == D3DFMT_DXT3) memset(p, 255, 8);
		if (f == D3DFMT_DXT5) p[0] = 255;
		if (f != D3DFMT_DXT1) p += 8;
		memset(p + 4, 0xe4, 4);
		for (unsigned a = 0; a < 65536; ++a) for (unsigned b : {a, 65535U-a}) {
			p[0] = a; p[1] = a >> 8;
			p[2] = b; p[3] = b >> 8;
			const bool three = f == D3DFMT_DXT1 && a <= b;
			unsigned out[16];
			assert(dds.Get_4x4_Block(reinterpret_cast<unsigned char *>(out), 16,
				D3DFMT_A8R8G8B8, 0, 0, 0) == three);
			unsigned expected[] = {0xff000000U, 0xff000000U, 0xff000000U, three ? 0 : 0xff000000U};
			for (unsigned k = 0; k < 3; ++k) {
				auto expand = [k](unsigned value) {
					if (k == 1) { value = value / 32 % 64; return value * 4 + value / 16; }
					value = (k ? value / 2048 : value) % 32;
					return value * 8 + value / 4;
				};
				const unsigned u = expand(a), v = expand(b), shift = 8 * k;
				expected[0] |= u << shift;
				expected[1] |= v << shift;
				expected[2] |= (three ? (u + v) / 2 : (2*u + v) / 3) << shift;
				if (!three) expected[3] |= ((u + 2*v) / 3) << shift;
			}
			for (unsigned x = 0; x < 4; ++x) {
				assert(dds.Get_Pixel(0, x, 0) == expected[x]);
				for (unsigned y = 0; y < 4; ++y) assert(out[4*y+x] == expected[x]);
			}
		}
	}
	memset(bytes, 0, sizeof(bytes));
	opens = 0;
}

// Compare both decoders on unaligned blocks at the lower-right of an 8x8
// surface. Check every output byte, including the guards and row padding.
static void Check_Block_Readback() {
	DDSFileClass dds(nullptr, 0, true);
	uint32_t state = 0xb53c0de1U;
	for (unsigned f : {D3DFMT_DXT1, D3DFMT_DXT3, D3DFMT_DXT5}) {
		dds.Format = f;
		const unsigned size = f == D3DFMT_DXT1 ? 8 : 16;
		unsigned char *p = bytes + 1 + 3 * size;
		for (unsigned trial = 0; trial < 4096; ++trial) {
			for (unsigned i = 0; i < size; ++i) {
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				p[i] = state & 255;
			}
			if (f == D3DFMT_DXT5 && trial % 4 == 0) {
				memset(p + 2, 0, 6);
				p[0] = trial % 8 ? 255 : 0;
			}
			if (f == D3DFMT_DXT1 && trial % 4 == 0) {
				memcpy(p + 2, p, 2);
				memset(p + 4, trial % 8 ? 0xaa : 0xc0, 4);
			}
			for (unsigned out : {D3DFMT_A8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_R8G8B8,
			                     D3DFMT_R5G6B5, D3DFMT_A4R4G4B4, D3DFMT_A1R5G5B5,
			                     D3DFMT_R3G3B2}) {
				const unsigned bpp = Get_Bytes_Per_Pixel(out), pitch = 4 * bpp + 3;
				unsigned char actual[78], expected[78];
				memset(actual, 0x5a, sizeof(actual));
				memset(expected, 0x5a, sizeof(expected));
				bool transparent = false;
				for (unsigned y = 0; y < 4; ++y) for (unsigned x = 0; x < 4; ++x) {
					unsigned pixel = dds.Get_Pixel(0, 4 + x, 4 + y);
					transparent |= (pixel >> 24) != 255;
					BitmapHandlerClass::Write_B8G8R8A8(expected + 1 + pitch * y + bpp * x, out, pixel);
				}
				assert(dds.Get_4x4_Block(actual + 1, pitch, out, 0, 4, 4) == transparent);
				assert(!memcmp(actual, expected, sizeof(actual)));
			}
		}
	}
	memset(bytes, 0, sizeof(bytes));
	opens = 0;
}

static void Check_Packed_Pixels() {
	// Each RGB332 write owns exactly one byte, including the last pixel.
	unsigned char packed[257];
	memset(packed, 0x5a, sizeof(packed));
	for (unsigned i = 0; i < 256; ++i) {
		unsigned char p = i;
		unsigned pixel;
		BitmapHandlerClass::Read_B8G8R8A8(pixel, &p, D3DFMT_R3G3B2, nullptr, 0);
		BitmapHandlerClass::Write_B8G8R8A8(packed + i, D3DFMT_R3G3B2, pixel);
		assert(packed[i] == i && packed[i + 1] == 0x5a);
	}
	// Exercise both directions of the real converter on odd-sized rows.
	for (unsigned out : {D3DFMT_A8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_R8G8B8,
			                     D3DFMT_R5G6B5, D3DFMT_A4R4G4B4, D3DFMT_A1R5G5B5,
			                     D3DFMT_R3G3B2}) {
		unsigned char buf[6] = {0x5a, 0, 0, 0, 0, 0x5a};
		unsigned char color[] = {0, 0x80, 0xc0, 0xe0, 0xff};
		unsigned char again[6] = {};
		const unsigned n = Get_Bytes_Per_Pixel(out);
		BitmapHandlerClass::Write_B8G8R8A8(buf + 1, out, color + 1);
		BitmapHandlerClass::Read_B8G8R8A8(again + 1, buf + 1, out, nullptr, 0);
		assert(!memcmp(again + 1, color + 1, 3));
		assert(again[4] == (out == D3DFMT_A4R4G4B4 ? 0xf0 : 0xff));
		assert(buf[0] == 0x5a && buf[5] == 0x5a && !again[0] && !again[5]);
		unsigned char copy[6] = {};
		BitmapHandlerClass::Copy_Pixel(copy + 1, out, buf + 1, out, nullptr, 0);
		// Copy_Pixel retains the engine's packed channel permutations.
		uint16_t value;
		memcpy(&value, copy + 1, sizeof(value));
		if (out == D3DFMT_A4R4G4B4) assert(value == 0x8cef);
		else if (out == D3DFMT_A1R5G5B5) assert(value == 0x8639);
		else if (out == D3DFMT_R5G6B5) assert(value == 0x861c);
		else assert(!memcmp(buf + 1, copy + 1, n));
		assert(!copy[0] && !copy[n + 1]);
	}
}

int main() {
	Archive::Check_Reads();
	Check_DDS_Loading();
	Check_Packed_Pixels();
	Check_Endpoints();
	Check_Block_Readback();
	// The lower endpoint comes first. Index 3 is a color even in this order.
	const unsigned palette[] = {0x0000ff, 0xff0000, 0x5500aa, 0xaa0055};
	for (unsigned block = 0; block < 5; ++block) {
		unsigned char *p = bytes + 1 + block * 16;
		for (unsigned i = 0; i < 16; ++i)
			p[i / 2] |= ((i + block) & 15) << (i % 2 * 4);
		p[8] = 31; p[11] = 248;
		memset(p + 12, 0xe4, 4);
	}
	char name[] = "fixture.dds";
	IDirect3DTexture8 t{};
	t.LazyDDSSource = name;
	t.SourceFormat = D3DFMT_DXT3;
	t.MipLevels = 2;
	t.Width = t.Height = 8;
	t.NativeTexture = 47;
	t.Uploaded = t.NativeCompressed = true;
	for (unsigned i = 0; i < 6; ++i) {
		file_size = i == 0 ? 207 : i == 1 ? 127 : 208;
		mip_count = i == 2 ? 1 : 2;
		format = i == 3 ? D3DFMT_DXT5 : D3DFMT_DXT3;
		t.Width = i == 4 ? 16 : 8;
		if (i == 5) fail_after = 1; // fail allocating the second mip after decoding the first
		assert(!Materialize_Lazy_DDS_Surface_Levels(&t));
		assert(!t.SurfaceLevels && !t.SurfaceLocked && !t.SurfaceLockFlags);
		assert(t.NativeTexture == 47 && t.Uploaded && t.NativeCompressed);
	}
	assert(Materialize_Lazy_DDS_Surface_Levels(&t));
	assert(Materialize_Lazy_DDS_Surface_Levels(&t) && opens == 7);
	DDSFileClass dds(name, 0, true);
	for (unsigned l = 0; l < 2; ++l) {
		auto *s = t.SurfaceLevels[l];
		for (unsigned y = 0; y < (8u >> l); ++y) for (unsigned x = 0; x < (8u >> l); ++x) {
			unsigned block = l ? 4 : y / 4 * 2 + x / 4;
			unsigned alpha = ((y % 4 * 4 + x % 4 + block) & 15) * 17;
			unsigned expected = (alpha << 24) | palette[x % 4], actual;
			memcpy(&actual, s->Get_Data() + y * s->Get_Pitch() + x * 4, 4);
			assert(expected == actual && expected == dds.Get_Pixel(l, x, y));
		}
	}
	Destroy_Texture_Surface_Levels(&t);
	unsigned char padded[80];
	memset(padded, 0x5a, sizeof(padded));
	memset(bytes + 1, 255, 8);
	assert(!dds.Get_4x4_Block(padded, 20, D3DFMT_A8R8G8B8, 0, 0, 0));
	for (unsigned y = 0; y < 4; ++y)
		for (unsigned x = 16; x < 20; ++x) assert(padded[20 * y + x] == 0x5a);
}
