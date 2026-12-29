#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Pure, host-testable helpers for the RVTX1 texture upload switch
// (ux0:data/renegade/user/config/tutorial-texture-v1.flag). The DX8 boundary
// owns the GL calls; this header only fixes the flag grammar and the texel
// re-packing so both can be proven without a compiler on the device.
namespace RenegadeVitaTexturePacking {

// Mask bits accepted after "RVTX1 ".
enum {
	// Archive A1R5G5B5 TGAs keep 16-bit GPU texels (RGBA5551) instead of the
	// RGBA8888 expansion. Same 5/5/5/1 fields, moved, never rounded.
	MODE_PACK_A1R5G5B5 = 1U,
	MODE_KNOWN_BITS = 1U
};

// Accepts exactly "RVTX1 <hex digit>\n" (the strict 8-byte style of the other
// RVxx1 switches). Unknown bits are dropped; anything else is 0 = unchanged.
inline unsigned Parse_Mode(const char *data, size_t size)
{
	if (data == NULL || size != 8U || data[0] != 'R' || data[1] != 'V' ||
		data[2] != 'T' || data[3] != 'X' || data[4] != '1' || data[5] != ' ' ||
		data[7] != '\n') {
		return 0U;
	}
	const char digit = data[6];
	unsigned value;
	if (digit >= '0' && digit <= '9') value = static_cast<unsigned>(digit - '0');
	else if (digit >= 'A' && digit <= 'F') value = 10U + static_cast<unsigned>(digit - 'A');
	else if (digit >= 'a' && digit <= 'f') value = 10U + static_cast<unsigned>(digit - 'a');
	else return 0U;
	return value & MODE_KNOWN_BITS;
}

// D3D A1R5G5B5 (A:15 R:14-10 G:9-5 B:4-0, little-endian, as Targa/the DX8
// surface store it) -> GL_UNSIGNED_SHORT_5_5_5_1 (R:15-11 G:10-6 B:5-1 A:0),
// the layout vitaGL stores natively as SCE_GXM_TEXTURE_FORMAT_U5U5U5U1_RGBA.
inline uint16_t Pack_RGBA5551_From_A1R5G5B5(uint16_t pixel)
{
	return static_cast<uint16_t>(((pixel & 0x7fffU) << 1U) | (pixel >> 15U));
}

// Inverse used immediately after the synchronous upload.
inline uint16_t Unpack_A1R5G5B5_From_RGBA5551(uint16_t packed)
{
	return static_cast<uint16_t>((packed >> 1U) | ((packed & 1U) << 15U));
}

// The transient archive surface is byte storage, possibly unaligned. Copy
// little-endian Vita words without aliasing. Keep the original checksum.
inline uint32_t Pack_A1R5G5B5_In_Place(unsigned char *pixels, size_t count)
{
	uint32_t checksum = 2166136261U;
	for (size_t i = 0U; i < count; ++i, pixels += 2) {
		uint16_t pixel;
		memcpy(&pixel, pixels, sizeof(pixel));
		const uint16_t packed = Pack_RGBA5551_From_A1R5G5B5(pixel);
		memcpy(pixels, &packed, sizeof(packed));
		checksum = (checksum ^ packed) * 16777619U;
	}
	return checksum;
}

inline void Restore_A1R5G5B5_In_Place(unsigned char *pixels, size_t count)
{
	for (size_t i = 0U; i < count; ++i, pixels += 2) {
		uint16_t packed;
		memcpy(&packed, pixels, sizeof(packed));
		const uint16_t pixel = Unpack_A1R5G5B5_From_RGBA5551(packed);
		memcpy(pixels, &pixel, sizeof(pixel));
	}
}

// The low four bits of a Targa descriptor count the alpha bits of a texel. A
// 16-bit file that declares none has no alpha, whatever its top bit holds. The
// 16-bit light maps of the retail archives (M04, M08, M09) declare none and
// leave the bit clear: read as A1R5G5B5 they would be fully transparent, and a
// light map drawn as a second texture multiplies its alpha into the surface's.
inline bool Targa_Lacks_Alpha(unsigned pixel_depth, unsigned descriptor)
{
	return pixel_depth == 16U && (descriptor & 0x0fU) == 0U;
}

inline void Set_A1R5G5B5_Row_Opaque(unsigned char *row, unsigned width)
{
	for (unsigned x = 0U; x < width; ++x) row[x * 2U + 1U] |= 0x80U;
}

// vitaGL gpu_alloc_texture storage for a linear level: rows padded to 8 texels.
inline uint64_t Linear_Texture_Bytes(unsigned width, unsigned height,
	unsigned bytes_per_texel)
{
	return static_cast<uint64_t>((width + 7U) & ~7U) * height * bytes_per_texel;
}

} // namespace RenegadeVitaTexturePacking

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
