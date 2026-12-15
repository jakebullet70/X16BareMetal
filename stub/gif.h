// Stands in for extern/include/gif.h. This build records no GIF.
// GifBegin fails, so video.c sets record_gif to RECORD_GIF_DISABLED and calls nothing else.

#ifndef STUB_GIF_H
#define STUB_GIF_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
	int unused;
} GifWriter;

static inline bool GifBegin(GifWriter *writer, const char *filename, uint32_t width,
		uint32_t height, uint32_t delay, int32_t bitDepth, bool dither)
{
	return false;
}

static inline bool GifWriteFrame(GifWriter *writer, const uint8_t *image, uint32_t width,
		uint32_t height, uint32_t delay, int bitDepth, bool dither)
{
	return false;
}

static inline bool GifEnd(GifWriter *writer)
{
	return false;
}

#endif
