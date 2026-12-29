// Targa owns decoding, including RLE and orientation. Substitute only an
// in-memory file and a surface with adjustable pitch and failure injection.
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "targa.h"
#include "texture_upload_packing.h"

using Bytes = std::vector<unsigned char>;
static Bytes file;
static size_t cursor, opens, allocated;
static bool fail_image;
static void *ImageAlloc(size_t size) {
	allocated += size;
	return fail_image ? nullptr : std::malloc(size);
}
#define malloc ImageAlloc
#include "decoder.inc"
#undef malloc

class FileClass {};
static FileClass handle;
void Targa::Clear_File() { TGAFile = nullptr; }
void Targa::Close() { Clear_File(); }
bool Targa::Is_File_Open() { return TGAFile != nullptr; }
bool Targa::File_Open_Read(const char *) { ++opens; cursor = 0; TGAFile = &handle; return true; }
bool Targa::File_Open_Write(const char *) { return false; }
bool Targa::File_Open_ReadWrite(const char *) { return false; }
int Targa::File_Seek(int pos, int dir) {
	long offset = (dir == SEEK_SET ? 0L : long(dir == SEEK_CUR ? cursor : file.size())) + pos;
	if (offset < 0 || size_t(offset) > file.size()) return -1;
	cursor = offset;
	return offset;
}
int Targa::File_Read(void *out, int size) {
	assert(size >= 0);
	if (size_t(size) > file.size() - cursor) return 0;
	memcpy(out, file.data() + cursor, size);
	cursor += size;
	return size;
}

#define WWDEBUG_SAY(x) ((void)0)
enum WW3DFormat { WW3D_FORMAT_UNKNOWN, WW3D_FORMAT_A8R8G8B8, WW3D_FORMAT_R8G8B8,
	WW3D_FORMAT_A1R5G5B5, WW3D_FORMAT_P8, WW3D_FORMAT_L8, WW3D_FORMAT_A8 };
enum D3DFORMAT { D3DFMT_A8R8G8B8, D3DFMT_X8R8G8B8, D3DFMT_R8G8B8, D3DFMT_A4R4G4B4,
	D3DFMT_A1R5G5B5, D3DFMT_R5G6B5, D3DFMT_A8, D3DFMT_L8 };
namespace RenegadeVitaRenderer {
	void Record_Texture_Source_Missing() {}
	void Record_Texture_Decode_Failure() {}
	void Record_Texture_Invalid_Data() {}
	void Record_Texture_Upload_Failure() {}
}

static int padding, live;
static bool fail_lock, fail_unlock, fail_surface;
enum { D3D_OK = 0 };
struct D3DLOCKED_RECT { int Pitch; void *pBits; };
struct IDirect3DSurface8 {
	int pitch;
	Bytes pixels;
	bool locked = false;
	IDirect3DSurface8(int w, int h, int depth) : pitch(w * depth + padding), pixels(pitch * h, 0) { ++live; }
	int LockRect(D3DLOCKED_RECT *out, void *, unsigned) {
		if (fail_lock) return -1;
		out->Pitch = pitch;
		out->pBits = pixels.data();
		locked = true;
		return D3D_OK;
	}
	int UnlockRect() { assert(locked); locked = false; return fail_unlock ? -1 : D3D_OK; }
	void Release() { assert(!locked); --live; delete this; }
};
struct DX8Wrapper {
	static IDirect3DSurface8 *_Create_DX8_Surface(int w, int h, WW3DFormat fmt) {
		const int bpp = fmt == WW3D_FORMAT_A1R5G5B5 ? 2 : fmt == WW3D_FORMAT_R8G8B8 ? 3 :
			fmt == WW3D_FORMAT_A8R8G8B8 ? 4 : 1;
		return fail_surface ? nullptr : new IDirect3DSurface8(w, h, bpp);
	}
	static IDirect3DSurface8 *_Create_DX8_Surface(const char *);
};
#include "boundary.inc"

static void Make(int w, int h, int bytes, int origin, bool rle) {
	TGAHeader hdr{};
	hdr.Width = w;
	hdr.Height = h;
	hdr.PixelDepth = bytes * 8;
	hdr.ImageDescriptor = origin;
	hdr.ImageType = rle ? TGA_TRUECOLOR_ENCODED : bytes == 1 ? TGA_MONO : TGA_TRUECOLOR;
	hdr.IDLength = 9;
	file.assign(sizeof(hdr) + hdr.IDLength, 0);
	memcpy(file.data(), &hdr, sizeof(hdr));
	if (w <= 0 || h <= 0 || w > 1024) return;
	int count = w * h;
	if (rle) {
		file.push_back(0x82);  // repeat three times
		file.insert(file.end(), bytes, 0x37);
		count -= 3;
		file.push_back(count - 1);  // remaining pixels verbatim
	}
	for (int i = 0; i < count * bytes; ++i) file.push_back((i * 73 + i / 29) & 255);
}

// The previous two-buffer route, independent of the new pitch decision.
static IDirect3DSurface8 *Reference() {
	Targa t;
	assert(t.Open("fixture", TGA_READMODE) == 0);
	t.Header.ImageDescriptor ^= TGAIDF_YORIGIN;
	assert(t.Load("fixture", TGAF_IMAGE, false) == 0);
	const int bytes = t.Header.PixelDepth / 8;
	auto *dest = new IDirect3DSurface8(t.Header.Width, t.Header.Height, bytes);
	for (int y = 0; y < t.Header.Height; ++y) {
		const int n = t.Header.Width * bytes;
		auto *row = dest->pixels.data() + y * dest->pitch;
		memcpy(row, t.GetImage() + y * n, n);
		if (bytes == 2 && !(t.Header.ImageDescriptor & 15))
			for (int x = 1; x < n; x += 2) row[x] |= 128;
	}
	return dest;
}

static IDirect3DSurface8 *Read() {
	const size_t before = opens;
	auto *surface = DX8Wrapper::_Create_DX8_Surface("fixture");
	assert(opens == before + 1);
	return surface;
}

static void CheckLoads() {
	for (int bpp : {1, 2, 3, 4}) for (int origin : {0, 16, 32, 48})
	for (bool rle : {false, true}) for (int pad : {0, 5}) for (int alpha : {0, 1}) {
		padding = pad;
		Make(7, 5, bpp, origin | alpha, rle);
		auto *ref = Reference();
		allocated = 0;
		auto *surface = Read();
		assert(surface && ref->pixels == surface->pixels);
		assert(allocated == (pad ? size_t(35 * bpp) : 0U));
		ref->Release();
		surface->Release();
	}
	for (int pad : {0, 3}) {
		padding = pad;
		Make(128, 1, 2, 0, true);
		file.resize(sizeof(TGAHeader) + 9);
		file.insert(file.end(), {0xff, 0x5a, 0x3b}); // maximum run
		auto *run = Read();
		assert(run && run->pixels[254] == 0x5a && run->pixels[255] == 0xbb);
		run->Release();
		file.pop_back();
		assert(!Read());
		Make(7, 5, 2, 0, false);
		file.pop_back();
		assert(!Read());
		for (unsigned packet : {0x83U, 3U}) {
			Make(3, 1, 2, 0, true);
			file[sizeof(TGAHeader) + 9] = packet; // exceeds the final row
			file.insert(file.end(), 8, 0);
			assert(!Read());
		}
		Make(7, 5, 2, 0, false);
		for (bool *failure : {&fail_lock, &fail_unlock, &fail_surface}) {
			*failure = true;
			assert(!Read());
			*failure = false;
		}
		fail_image = true;
		auto *surface = Read();
		assert(bool(surface) == !pad);
		if (surface) surface->Release();
		fail_image = false;
	}
	for (int width : {-1, 0, 32767}) {
		Make(width, 32767, 4, 0, false);
		assert(!Read());
	}
	padding = -1;
	Make(7, 5, 2, 0, false);
	assert(!Read());
	padding = 0;
	assert(live == 0);
}

static uint32_t Scalar(const unsigned char *src, unsigned width, unsigned char *dst, uint32_t sum) {
	for (unsigned x = 0; x < width; ++x, src += 2, dst += 4) {
		assert(Convert_Surface_Pixel_To_RGBA(D3DFMT_A1R5G5B5, src, dst));
		sum = Mix_Texture_Checksum(sum, dst[0] | (dst[1] << 8U) | (dst[2] << 16U) | (uint32_t(dst[3]) << 24U));
	}
	return sum;
}

static void CheckExpansion() {
	Bytes src(2 * 65536 + 1), expected(4 * 65536 + 2, 0xad), actual = expected;
	for (unsigned i = 0; i < 65536; ++i) {
		src[1 + 2*i] = i & 255;
		src[2 + 2*i] = i >> 8;
	}
	uint32_t a = 2166136261U, b = a;
	for (unsigned first = 0; first < 65536; first += 257) {
		const unsigned n = std::min(257U, 65536 - first);
		a = Scalar(src.data() + first*2 + 1, n, expected.data() + first*4 + 1, a);
		b = Expand_A1R5G5B5_Row(src.data() + first*2 + 1, n, actual.data() + first*4 + 1, b);
		assert(a == b);
	}
	assert(expected == actual);
}

static void Time(bool expansion) {
	Make(256, 256, 2, 0, false);
	Bytes dst(256 * 256 * 4);
	using Clock = std::chrono::steady_clock;
	std::vector<double> timing[2];
	for (int pair = 0; pair < 43; ++pair) {
		uint32_t values[2] = {};
		for (int side = 0; side < 2; ++side) {
			int path = (pair + side) & 1;
			uint32_t sum = 2166136261U;
			allocated = 0;
			auto start = Clock::now();
			for (int i = 0; i < 16; ++i) {
				if (expansion) {
					const auto *src = file.data() + sizeof(TGAHeader) + 9;
					sum = (path ? Expand_A1R5G5B5_Row : Scalar)(src, 65536, dst.data(), sum);
				} else {
					auto *surface = path ? Read() : Reference();
					assert(surface);
					sum = Mix_Texture_Checksum(sum, surface->pixels[(i * 7951) % 131072]);
					surface->Release();
				}
			}
			double us = std::chrono::duration<double, std::micro>(Clock::now() - start).count() / 16;
			assert(allocated == ((!expansion && (!path || padding)) ? 16U * 131072U : 0U));
			values[path] = sum;
			if (pair >= 2) timing[path].push_back(us);
		}
		assert(values[0] == values[1]);
	}
	for (int path = 0; path < 2; ++path) {
		auto &t = timing[path];
		std::sort(t.begin(), t.end());
		printf("%s %s us/image median=%.2f p95=%.2f p99=%.2f worst=%.2f\n",
			expansion ? "expand" : padding ? "padded" : "decode",
			path ? "candidate" : "original", t[20], t[38], t[40], t.back());
	}
}

int main(int argc, char **) {
	CheckLoads();
	CheckExpansion();
	puts("Targa PASS 128 image comparisons, 65536 RGBA values, tight 0 vs copied 131072 temporary bytes at 256x256x16");
	if (argc > 1) { Time(false); Time(true); padding = 7; Time(false); }
}
