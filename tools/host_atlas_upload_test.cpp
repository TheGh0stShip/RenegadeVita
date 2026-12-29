// Exercise the production DX8 upload and snapshot code with a fake GPU name.
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <new>
#include <vector>
#include "d3d8.h"
#include "texture_upload_packing.h"
#include "texture_upload_contract.h"

using Bytes = std::vector<unsigned char>;
// Exercise the native branches with a synchronous copy and independent
// injection points for GL errors and silent vitaGL storage failures.
#define __vita__ 1
using GLuint = unsigned;
enum { GL_NO_ERROR, GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER,
	GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_LINEAR, GL_LINEAR_MIPMAP_LINEAR,
	GL_REPEAT, GL_RGBA, GL_UNSIGNED_BYTE, GL_UNSIGNED_SHORT_5_5_5_1, GL_NEAREST };
static unsigned bound, names, errors, silent, explicit_errors, packing;
static bool refuse_name;
static Bytes storage[32];
static unsigned glGetError() { unsigned old = errors; errors = 0; return old; }
static void glGenTextures(int, GLuint *out) {
	*out = refuse_name ? 0 : ++names;
	assert(*out < 32);
}
static void glBindTexture(unsigned, GLuint name) { bound = name; }
static void glTexParameteri(unsigned, unsigned, unsigned) {}
static void glDeleteFramebuffers(int, const GLuint *) { assert(false); }
static void glDeleteRenderbuffers(int, const GLuint *) { assert(false); }
static void glTexImage2D(unsigned, unsigned, unsigned, unsigned w, unsigned h,
	int, unsigned, unsigned type, const unsigned char *pixels) {
	assert(bound && (type == GL_UNSIGNED_BYTE || type == GL_UNSIGNED_SHORT_5_5_5_1));
	storage[bound].clear();
	if (silent) { --silent; return; }
	if (explicit_errors) { --explicit_errors; errors = 1; }
	storage[bound].assign(pixels, pixels + w*h*(type == GL_UNSIGNED_BYTE ? 4 : 2));
}
static void *vglGetTexDataPointer(unsigned) {
	return storage[bound].empty() ? nullptr : storage[bound].data();
}
static bool Texture_Pool_Probe_Begin(unsigned, unsigned) { return false; }
static void Texture_Pool_Probe_End(bool, unsigned, unsigned) {}
static unsigned Texture_Packing_Mode() { return packing; }
static struct { unsigned packed16; } g_archive_targa_totals;
static bool Upload_Retained_DDS_Chain(IDirect3DTexture8 *, bool, UINT) { assert(false); return false; }
static int fail_after = -1;
static bool Fail() { return fail_after >= 0 && fail_after-- == 0; }
void *operator new(size_t n, const std::nothrow_t &) noexcept {
	return Fail() ? nullptr : ::operator new(n);
}
void *operator new[](size_t n, const std::nothrow_t &) noexcept {
	return Fail() ? nullptr : ::operator new[](n);
}
static unsigned uploads, releases, failures, decodes;
static uint64_t resident;
namespace RenegadeVitaRenderer {
void Record_Texture_Invalid_Data() { assert(false); }
void Record_Texture_Unsupported_Format() { assert(false); }
void Record_Texture_Upload_Failure() { ++failures; }
void Record_Texture_Decode() { ++decodes; }
void Record_Texture_Checkerboard_Fallback() {}
void Record_Texture_Upload(uint64_t n) { ++uploads; resident += n; }
void Record_Texture_Release(uint64_t n) { assert(n <= resident); resident -= n; }
void Invalidate_Texture_Upload(unsigned name) { assert(name == bound); }
void Release_Texture(uint32_t name) { assert(name && name <= names); storage[name].clear(); ++releases; }
}
struct TextureClass { enum MipCountType { MIP_LEVELS_ALL, MIP_LEVELS_1 }; };
namespace RenegadeVitaFrameAlloc {
bool Use_Texture_Scratch(size_t, size_t) { return true; }
}
static Bytes g_surface_upload_rgba;
static IDirect3DTexture8 fallback{};
static IDirect3DTexture8 *g_checkerboard_fallback = &fallback;
#include "atlas.inc"

static uint32_t Original(const unsigned char *src, unsigned width, unsigned char *dst, uint32_t sum) {
	for (unsigned x = 0; x < width; ++x, src += 2, dst += 4) {
		assert(Convert_Surface_Pixel_To_RGBA(D3DFMT_A4R4G4B4, src, dst));
		sum = Mix_Texture_Checksum(sum, dst[0] | (dst[1] << 8U) |
			(dst[2] << 16U) | (uint32_t(dst[3]) << 24U));
	}
	return sum;
}

static void Compare() {
	constexpr unsigned width = 257, pitch = 2 * width + 3;
	Bytes input(256 * pitch + 1, 0xcd), old(65536 * 4 + 2, 0xea), now = old;
	uint32_t a = 2166136261U, b = a;
	for (unsigned i = 0; i < 65536; i += width) {
		auto *src = input.data() + 1 + i / width * pitch;
		const unsigned n = std::min(width, 65536 - i);
		for (unsigned j = 0; j < n; ++j) {
			src[2*j] = (i+j) & 255;
			src[2*j+1] = (i+j) >> 8;
		}
		a = Original(src, n, old.data() + 1 + i*4, a);
		b = Expand_A4R4G4B4_Row(src, n, now.data() + 1 + i*4, b);
		assert(a == b);
	}
	assert(old == now);
}

static void Snapshot() {
	IDirect3DSurface8 surface(19, 7, D3DFMT_A4R4G4B4, 2);
	for (unsigned i = 0; i < 19*7*2; ++i) surface.Get_Data()[i] = i * 59;
	Bytes expected(19*7*4), scratch(expected.size(), 0xff);
	const uint32_t reference = Original(surface.Get_Data(), 19*7, expected.data(), 2166136261U);
	uint32_t sum;
	assert(Convert_Surface_To_RGBA(&surface, scratch, &sum));
	assert(sum == reference && scratch == expected);
	// Texture handle, three level arrays, surface handle and pixel storage.
	for (int index = 0; index < 6; ++index) {
		fail_after = index;
		assert(Create_Texture_From_Surface(&surface, TextureClass::MIP_LEVELS_1) == &fallback);
		assert(failures == unsigned(index + 1) && releases == unsigned(index));
		assert(!uploads && !resident && !decodes && !surface.Get_Texture_Owner());
	}
	fail_after = -1;
	auto *texture = Create_Texture_From_Surface(&surface, TextureClass::MIP_LEVELS_1);
	assert(texture != &fallback && texture->PixelChecksum == reference && texture->Uploaded);
	assert(uploads == 1 && decodes == 1 && resident == 24*7*4 && g_surface_upload_rgba == expected);
	auto *copy = texture->SurfaceLevels[0];
	assert(copy != &surface && copy->Get_Texture_Owner() == texture);
	assert(!memcmp(copy->Get_Data(), surface.Get_Data(), 19*7*2));
	surface.Get_Data()[1] = 0;
	copy->AddRef();
	assert(!texture->Release() && !resident && releases == 6);
	assert(!copy->Get_Texture_Owner() && copy->Get_Data()[1] == 59);
	assert(!copy->Release());
	// Archive sources retain no CPU snapshot.
	fail_after = 1;
	texture = Create_Texture_From_Surface(&surface, TextureClass::MIP_LEVELS_1, false);
	assert(texture != &fallback && !texture->SurfaceLevels && !texture->Release());
	assert(!resident && releases == 7 && uploads == 2);
	fail_after = -1;
}

static void PackedSnapshot() {
	using namespace RenegadeVitaTexturePacking;
	constexpr auto mip = TextureClass::MIP_LEVELS_1;
	IDirect3DSurface8 surface(19, 7, D3DFMT_A1R5G5B5, 2);
	Bytes src(19*7*2), packed(src.size()), rgba;
	for (unsigned i = 0; i < src.size(); ++i) src[i] = i*79;
	memcpy(surface.Get_Data(), src.data(), src.size());
	uint32_t reference = 2166136261U, full;
	for (unsigned i = 0; i < src.size(); i += 2) {
		unsigned word = src[i] + 256U*src[i+1];
		unsigned rot = (word*2U % 65536U) + word/32768U;
		packed[i] = rot; packed[i+1] = rot >> 8;
		reference = (reference ^ rot)*16777619U;
	}
	assert(Convert_Surface_To_RGBA(&surface, rgba, &full));
	auto create = [&] {
		auto *t = Create_Texture_From_Surface(&surface, mip, false);
		assert(!memcmp(src.data(), surface.Get_Data(), src.size()));
		return t;
	};
	auto *t = create(); // off by default
	assert(!t->NativePackedTarga && storage[t->NativeTexture] == rgba);
	assert(!t->Release() && !resident);
	packing = MODE_PACK_A1R5G5B5;
	IDirect3DSurface8 padded(19, 7, D3DFMT_A1R5G5B5, 3);
	D3DSURFACE_DESC description{};
	assert(padded.GetDesc(&description) == D3D_OK);
	assert(!Create_Packed_A1R5G5B5_Texture(&padded, description, mip));
	for (unsigned i = 0; i < 2; ++i) {
		if (i) silent = 1; else explicit_errors = 1;
		t = create();
		assert(!t->NativePackedTarga && t->PixelChecksum == full && storage[t->NativeTexture] == rgba);
		assert(!t->Release() && !resident && names == releases);
	}
	silent = 2; // both the 16-bit image and its RGBA retry
	assert(create() == &fallback && names == releases && !resident);
	g_checkerboard_fallback = nullptr;
	silent = 3; // no storage even for the diagnostic fallback
	assert(!create() && !g_checkerboard_fallback && names == releases && !resident);
	silent = 2;
	t = create();
	assert(t && t == g_checkerboard_fallback && t->DiagnosticFallback && resident == 64);
	assert(t->Release() == 1 && !g_checkerboard_fallback->Release() && !resident);
	g_checkerboard_fallback = nullptr;
	assert(!g_archive_targa_totals.packed16);
	t = create();
	const unsigned old = t->NativeTexture, before = uploads;
	assert(t->NativePackedTarga && t->Uploaded && storage[old] == packed);
	assert(t->PixelChecksum == reference && resident == 24*7*2 && !t->SurfaceLevels);
	assert(g_archive_targa_totals.packed16 == 1 && Attach_Texture_Surface_Copy(t, 0, &surface));
	t->SurfaceLevels[0]->Get_Data()[0] ^= 1;
	assert(Convert_Surface_To_RGBA(t->SurfaceLevels[0], rgba, &full));
	for (unsigned i = 0; i < 3; ++i) {
		refuse_name = i == 0; silent = i == 1; explicit_errors = i == 2;
		assert(!Upload_Texture_Level_From_Surface(t, 0));
		assert(t->NativeTexture == old && t->NativePackedTarga && t->PixelChecksum == reference);
		assert(storage[old] == packed && uploads == before && resident == 24*7*2 && releases+1 == names);
	}
	assert(Upload_Texture_Level_From_Surface(t, 0));
	assert(!t->NativePackedTarga && t->NativeTexture != old && storage[old].empty());
	assert(t->PixelChecksum == full && storage[t->NativeTexture] == rgba);
	const unsigned expanded = t->NativeTexture;
	silent = 1;
	assert(!Upload_Texture_Level_From_Surface(t, 0));
	assert(!t->Uploaded && t->NativeTexture == expanded && storage[expanded].empty());
	assert(Upload_Texture_Level_From_Surface(t, 0));
	assert(t->Uploaded && t->NativeTexture == expanded && storage[expanded] == rgba);
	assert(uploads == before+1 && resident == 24*7*4 && resident == t->ResidentBytes);
	assert(!t->Release() && !resident && names == releases);
}

// Keep the same observable copy on both sides of the timing boundary.
static __attribute__((noinline)) void Upload(void *dst, const void *src, size_t bytes) {
	memcpy(dst, src, bytes);
}

static void PackedBenchmark(bool timed) {
	using namespace RenegadeVitaTexturePacking;
	using Clock = std::chrono::steady_clock;
	constexpr unsigned count = 256*256, batch = 16;
	Bytes source(count*2*batch+2, 0xa5);
	for (unsigned i = 0; i < count*batch; ++i) {
		source[1+2*i] = i;
		source[2+2*i] = i >> 8;
	}
	const Bytes saved = source;
	Bytes images[2] = {Bytes(count*2*batch), Bytes(count*2*batch)};
	std::vector<double> samples[2];
	for (unsigned pair = 0; pair < (timed ? 103U : 1U); ++pair) {
		uint32_t checksums[2][batch] = {};
		for (unsigned side = 0; side < 2; ++side) {
			const unsigned path = (side + pair) % 2;
			const auto start = Clock::now();
			for (unsigned image = 0; image < batch; ++image) {
				auto *src = source.data()+1+image*count*2;
				auto *dst = images[path].data()+image*count*2;
				if (path) {
					checksums[path][image] = Pack_A1R5G5B5_In_Place(src, count);
					Upload(dst, src, count*2);
					Restore_A1R5G5B5_In_Place(src, count);
				} else {
					std::vector<uint16_t> packed(count);
					uint32_t sum = 2166136261U;
					for (unsigned x = 0; x < count; ++x) {
						uint16_t word = src[2*x] | (src[2*x+1] << 8U);
						packed[x] = Pack_RGBA5551_From_A1R5G5B5(word);
						sum = (sum ^ packed[x]) * 16777619U;
					}
					checksums[path][image] = sum;
					Upload(dst, packed.data(), count*2);
				}
			}
			const double us = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
			if (pair >= 3) samples[path].push_back(us);
			assert(source == saved);
		}
		assert(images[0] == images[1] && !memcmp(checksums[0], checksums[1], sizeof(checksums[0])));
	}
	if (!timed) return;
	for (unsigned path = 0; path < 2; ++path) {
		auto &t = samples[path];
		std::sort(t.begin(), t.end());
		printf("5551 %s us/16 256x256 median=%.2f p95=%.2f p99=%.2f worst=%.2f scratch=%u\n",
			path ? "candidate" : "original", (t[49]+t[50])/2, t[94], t[98], t.back(), path ? 0 : count*2);
	}
}

static void Benchmark() {
	using Clock = std::chrono::steady_clock;
	// First 64 observed PSTV atlases, grouped by size for a fixed workload.
	Bytes src(256*256*2), dst(256*256*4);
	for (unsigned i = 0; i < src.size(); ++i) src[i] = i * 73 + i / 59;
	std::vector<double> samples[2];
	for (unsigned pair = 0; pair < 103; ++pair) {
		uint32_t sums[2] = {};
		for (unsigned side = 0; side < 2; ++side) {
			const unsigned path = (side + pair) % 2;
			const auto expand = path ? Expand_A4R4G4B4_Row : Original;
			const auto start = Clock::now();
			uint32_t sum = 2166136261U;
			for (unsigned atlas = 0; atlas < 64; ++atlas) {
				const unsigned width = atlas < 52 ? 64 : atlas < 63 ? 128 : 256;
				for (unsigned y = 0; y < width; ++y)
					sum = expand(src.data() + y*width*2, width, dst.data() + y*width*4, sum);
			}
			const double us = std::chrono::duration<double, std::micro>(Clock::now() - start).count();
			if (pair >= 3) samples[path].push_back(us);
			sums[path] = sum;
		}
		assert(sums[0] == sums[1]);
	}
	for (unsigned path = 0; path < 2; ++path) {
		auto &t = samples[path];
		std::sort(t.begin(), t.end());
		printf("4444 %s us/64 atlases median=%.2f p95=%.2f p99=%.2f worst=%.2f\n",
			path ? "candidate" : "original", (t[49]+t[50])/2, t[94], t[98], t.back());
	}
}

int main(int argc, char **) {
	Compare();
	Snapshot();
	PackedSnapshot();
	PackedBenchmark(argc > 1);
	puts("5551 PASS 65536 words, exact restore, silent and explicit failure rollback, writable expansion");
	puts("Atlas PASS 65536 RGBA values, 6 injected failures, snapshot and archive lifetimes");
	if (argc > 1) Benchmark();
}
