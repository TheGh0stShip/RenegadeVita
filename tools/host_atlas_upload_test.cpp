// Exercise the production DX8 upload and snapshot code with a fake GPU name.
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <new>
#include <vector>
#include "d3d8.h"

using Bytes = std::vector<unsigned char>;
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
void Record_Texture_Upload(uint64_t n) { ++uploads; resident += n; }
void Record_Texture_Release(uint64_t n) { assert(n <= resident); resident -= n; }
void Release_Texture(uint32_t name) { assert(name == 1); ++releases; }
}
struct TextureClass { enum MipCountType { MIP_LEVELS_ALL, MIP_LEVELS_1 }; };
namespace RenegadeVitaFrameAlloc {
bool Use_Texture_Scratch(size_t, size_t) { return true; }
}
static Bytes g_surface_upload_rgba;
static IDirect3DTexture8 fallback{};
static IDirect3DTexture8 *Create_Checkerboard_Fallback() { return &fallback; }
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
	assert(uploads == 1 && decodes == 1 && resident == expected.size() && g_surface_upload_rgba == expected);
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
	puts("Atlas PASS 65536 RGBA values, 6 injected failures, snapshot and archive lifetimes");
	if (argc > 1) Benchmark();
}
