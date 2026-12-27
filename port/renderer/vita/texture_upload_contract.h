#pragma once

#include <stddef.h>
#include <stdint.h>

// Pure, host-testable part of the DDS-to-vitaGL boundary. DDSFileClass yields
// an engine ARGB value; VitaGL receives byte-addressed RGBA. Keeping this
// conversion here prevents a silent red/blue or alpha-order regression.
namespace RenegadeVitaTextureUpload {

inline void Store_RGBA_From_ARGB(uint32_t argb, unsigned char *destination)
{
	destination[0] = static_cast<unsigned char>((argb >> 16U) & 0xffU);
	destination[1] = static_cast<unsigned char>((argb >> 8U) & 0xffU);
	destination[2] = static_cast<unsigned char>(argb & 0xffU);
	destination[3] = static_cast<unsigned char>((argb >> 24U) & 0xffU);
}

// DDSFileClass addresses pixels from the retail image's top row. Uploads
// preserve that row order; the renderer converts original D3D passthrough V
// coordinates to vitaGL/OpenGL texture coordinates at draw time.
inline void Store_RGBA_From_ARGB_At(uint32_t argb, unsigned source_x,
	unsigned source_y, unsigned width, unsigned char *destination)
{
	Store_RGBA_From_ARGB(argb,
		destination + (static_cast<size_t>(source_y) * width + source_x) * 4U);
}

// Retained only for intentionally bottom-up diagnostic surfaces. Retail DDS
// uploads use Store_RGBA_From_ARGB_At.
inline void Store_RGBA_From_ARGB_Flipped(uint32_t argb, unsigned source_x,
	unsigned source_y, unsigned width, unsigned height,
	unsigned char *destination)
{
	const unsigned destination_y = height - 1U - source_y;
	Store_RGBA_From_ARGB(argb,
		destination + (static_cast<size_t>(destination_y) * width + source_x) * 4U);
}

inline void Build_Checkerboard_RGBA(unsigned char *destination)
{
	static const uint32_t pixels[4] = {
		0xffff00ffU, 0xff000000U, 0xff000000U, 0xffff00ffU
	};
	for (unsigned index = 0U; index < 4U; ++index) {
		Store_RGBA_From_ARGB(pixels[index], destination + 4U * index);
	}
}

} // namespace RenegadeVitaTextureUpload

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
