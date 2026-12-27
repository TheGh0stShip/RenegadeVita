#include "run_recorder_video.h"

#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT && !RENEGADE_VITA_M00_DEMO

// The hardware side of the run recorder's video: a transfer job of the
// graphics chip halves the presented frame, the JPEG encoder compresses it.
// Neither goes through the CPU, which reads display memory very slowly.
#include "ww3d_vita_renderer.h"

#include <psp2/gxm.h>
#include <psp2/jpegenc.h>
#include <psp2/kernel/threadmgr.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>
#include <vitaGL.h>

// The display buffers of the pinned vitaGL (gxm.c). After a swap the front
// index names the frame that was just handed to the display.
extern "C" {
extern void *gxm_color_surfaces_addr[];
extern SceGxmSyncObject *gxm_sync_objects[];
extern unsigned int gxm_front_buffer_index;
extern int DISPLAY_STRIDE;
}

namespace {

struct Attempt {
	vglMemType pool;
	int encoder_option;
	const char *memory;
};
// The encoder wants physically continuous memory. The contiguous pool has room
// beside the game's textures; video memory is the usual place.
const Attempt kAttempts[] = {
#if RENEGADE_VITAGL_HAS_PHYCONT_MEM
	{RENEGADE_VITAGL_PHYCONT_MEM, SCE_JPEGENC_INIT_PARAM_OPTION_LPDDR2_MEMORY, "contiguous"},
#endif
	{VGL_MEM_VRAM, SCE_JPEGENC_INIT_PARAM_OPTION_NONE, "video"}
};
const unsigned kNotifications = 512U;	// words in the region of the graphics library
const unsigned kAttemptCount = sizeof(kAttempts) / sizeof(kAttempts[0]);

struct Hardware {
	const Attempt *attempt;
	void *block;
	uint8_t *slots[RunRecorderVideo::SLOTS], *planes, *output;
	unsigned source_width, source_height, width, height, stride, coded_height;
	size_t plane_bytes;
	volatile unsigned *fences;
	unsigned fence_values[RunRecorderVideo::SLOTS];
	SceJpegEncoderContext encoder;
	const Attempt *encoder_attempt;
};
Hardware g_hardware;

size_t Align(size_t value, size_t to) { return (value + to - 1U) / to * to; }

int Open_Encoder()
{
	Hardware &hardware = g_hardware;
	if (hardware.encoder == NULL) {
		const int bytes = sceJpegEncoderGetContextSize();
		if (bytes <= 0) return bytes != 0 ? bytes : -1;
		hardware.encoder = memalign(256U, static_cast<size_t>(bytes));
		if (hardware.encoder == NULL) return -1;
	} else (void)sceJpegEncoderEnd(hardware.encoder);
	SceJpegEncoderInitParam parameters = {};
	parameters.size = sizeof(parameters);
	parameters.inWidth = static_cast<int>(hardware.stride);
	parameters.inHeight = static_cast<int>(hardware.coded_height);
	parameters.pixelFormat = SCE_JPEGENC_PIXELFORMAT_YCBCR420 | SCE_JPEGENC_PIXELFORMAT_CSC_ARGB_YCBCR;
	parameters.outBuffer = hardware.output;
	parameters.outSize = hardware.plane_bytes;
	parameters.option = hardware.attempt->encoder_option;
	int result = sceJpegEncoderInitWithParam(hardware.encoder, &parameters);
	if (result < 0) return result;
	result = sceJpegEncoderSetValidRegion(hardware.encoder, static_cast<int>(hardware.width),
		static_cast<int>(hardware.height));
	if (result >= 0) result = sceJpegEncoderSetHeaderMode(hardware.encoder, SCE_JPEGENC_HEADER_MODE_JPEG);
	return result;
}

} // namespace

bool RunRecorderVideo::Hardware_Open(unsigned attempt, Hardware_Info &info)
{
	Hardware &hardware = g_hardware;
	if (hardware.block != NULL) {
		(void)sceGxmTransferFinish();	// nothing may still arrive in the old memory
		vglFree(hardware.block);
		hardware.block = NULL;
	}
	uint32_t width = 0U, height = 0U;
	RenegadeVitaRenderer::Get_Physical_Display_Size(width, height);
	if (width < 64U || height < 64U || width > 1024U || height > 1024U) return false;
	hardware.source_width = width;
	hardware.source_height = height;
	hardware.width = width / 2U & ~1U;
	hardware.height = height / 2U & ~1U;
	hardware.stride = Align(hardware.width, 16U);
	hardware.coded_height = Align(hardware.height, 16U);
	const size_t slot_bytes = Align(static_cast<size_t>(hardware.stride) * hardware.coded_height * 4U, 256U);
	hardware.plane_bytes = Align(static_cast<size_t>(hardware.stride) * hardware.coded_height * 3U / 2U, 256U);
	const size_t bytes = SLOTS * slot_bytes + 2U * hardware.plane_bytes + 256U;
	for (; attempt < kAttemptCount && hardware.block == NULL; ++attempt) {
		hardware.attempt = &kAttempts[attempt];
		hardware.block = vglAlloc(static_cast<uint32_t>(bytes), hardware.attempt->pool);
	}
	if (hardware.block == NULL) return false;
	uint8_t *at = reinterpret_cast<uint8_t *>(Align(reinterpret_cast<uintptr_t>(hardware.block), 256U));
	memset(at, 0, SLOTS * slot_bytes);
	for (unsigned slot = 0U; slot < SLOTS; ++slot, at += slot_bytes) hardware.slots[slot] = at;
	hardware.planes = at;
	hardware.output = at + hardware.plane_bytes;
	// vitaGL uses the first word of this region for its queries.
	hardware.fences = sceGxmGetNotificationRegion() + kNotifications - SLOTS;
	info.width = hardware.width;
	info.height = hardware.height;
	info.memory = hardware.attempt->memory;
	return true;
}

bool RunRecorderVideo::Hardware_Copy(unsigned slot)
{
	Hardware &hardware = g_hardware;
	uint32_t width = 0U, height = 0U;
	RenegadeVitaRenderer::Get_Physical_Display_Size(width, height);
	if (width != hardware.source_width || height != hardware.source_height) return false;
	SceGxmNotification done = {&hardware.fences[slot], ++hardware.fence_values[slot]};
	hardware.fences[slot] = done.value - 1U;
	// The job waits for the frame to be drawn; the CPU does not.
	return sceGxmTransferDownscale(SCE_GXM_TRANSFER_FORMAT_U8U8U8U8_ABGR,
		gxm_color_surfaces_addr[gxm_front_buffer_index], 0U, 0U, hardware.width * 2U, hardware.height * 2U,
		DISPLAY_STRIDE * 4, SCE_GXM_TRANSFER_FORMAT_U8U8U8U8_ABGR, hardware.slots[slot], 0U, 0U,
		static_cast<int>(hardware.stride * 4U), gxm_sync_objects[gxm_front_buffer_index],
		SCE_GXM_TRANSFER_FRAGMENT_SYNC, &done) >= 0;
}

bool RunRecorderVideo::Hardware_Wait(unsigned slot, unsigned timeout_ms)
{
	const Hardware &hardware = g_hardware;
	for (; hardware.fences[slot] != hardware.fence_values[slot]; --timeout_ms) {
		if (timeout_ms == 0U) return false;
		sceKernelDelayThread(1000U);
	}
	return true;
}

int RunRecorderVideo::Hardware_Encode(unsigned slot, const uint8_t *&picture)
{
	Hardware &hardware = g_hardware;
	int result = 0;
	if (hardware.encoder_attempt != hardware.attempt) {
		hardware.encoder_attempt = hardware.attempt;
		result = Open_Encoder();
	}
	if (result >= 0) result = sceJpegEncoderCsc(hardware.encoder, hardware.planes, hardware.slots[slot],
		static_cast<int>(hardware.stride), SCE_JPEGENC_PIXELFORMAT_ARGB8888);
	if (result >= 0) result = sceJpegEncoderEncode(hardware.encoder, hardware.planes);
	picture = hardware.output;
	return result;
}

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
