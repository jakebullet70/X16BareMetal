// The Pi host's host_frame. It scales the core's 640 by 480 frame by the largest whole number that
// fits the display, centers it on black, and copies it to the screen device's frame buffer. At the
// first frame the log stops writing to the screen; it still writes to the serial port.
//
// Circle maps the frame buffer as device memory, which the CPU writes slowly and must not write
// unaligned. The frame is scaled into a picture in normal memory, and CBcmFrameBuffer::SetArea
// copies the picture to the frame buffer, by DMA unless SCREEN_DMA_BURST_LENGTH is off, as in
// QEMU.

#include <stdlib.h>
#include <string.h>
#include "kernel.h"
#include "host.h"

// DEPTH is compiled into libcircle.a: Config.mk defines it for the library and the kernel alike.
#if DEPTH != 32
#error "host_frame needs Circle built with DEPTH=32"
#endif

#define SOURCE_WIDTH 640
#define SOURCE_HEIGHT 480

// A DMA source is aligned to the cache line, 64 bytes on the Pi 3 and 4, in address and size.
#define CACHE_LINE 64

static const char from[] = "video";

static CScreenDevice *screen;
static CLogTee *log_tee;

static bool started;
static uint32_t *picture;	// The scaled frame, in normal memory; 0 until the first frame.
static CDisplay::TArea area;	// Where the picture goes in the frame buffer.
static unsigned scale;
static unsigned cols, rows;	// The source columns and rows that fit the display.

void
VideoAttach(CScreenDevice *s, CLogTee *log)
{
	screen = s;
	log_tee = log;
}

// Takes the screen from the log, clears it and allocates the picture. Leaves picture at 0 when the
// allocation fails.
static void
start(void)
{
	// Cursor invisible, cursor home, clear to the end of the screen.
	static const char clear[] = "\x1b[?25l\x1b[H\x1b[J";
	screen->Write(clear, sizeof clear - 1);
	log_tee->DropFirst();

	CBcmFrameBuffer *fb = screen->GetFrameBuffer();
	unsigned width = fb->GetWidth();
	unsigned height = fb->GetHeight();
	scale = width / SOURCE_WIDTH < height / SOURCE_HEIGHT ? width / SOURCE_WIDTH :
		height / SOURCE_HEIGHT;
	if (scale == 0)
		scale = 1;
	cols = width / scale < SOURCE_WIDTH ? width / scale : SOURCE_WIDTH;
	rows = height / scale < SOURCE_HEIGHT ? height / scale : SOURCE_HEIGHT;

	unsigned w = cols * scale;
	unsigned h = rows * scale;
	area.x1 = (width - w) / 2;
	area.y1 = (height - h) / 2;
	area.x2 = area.x1 + w - 1;
	area.y2 = area.y1 + h - 1;

	size_t bytes = ((size_t)w * h * 4 + CACHE_LINE - 1) & ~(size_t)(CACHE_LINE - 1);
	picture = (uint32_t *)aligned_alloc(CACHE_LINE, bytes);
	if (!picture) {
		CLogger::Get()->Write(from, LogError, "Cannot allocate %u bytes for the picture",
			(unsigned)bytes);
		return;
	}
	CLogger::Get()->Write(from, LogNotice, "Display %ux%u, frame at %u times, %ux%u at %u,%u",
		width, height, scale, w, h, area.x1, area.y1);
}

void
host_frame(const uint8_t *pixels)
{
	if (!started) {
		started = true;
		start();
	}
	if (!picture)
		return;

	unsigned width = cols * scale;
	uint32_t *dst = picture;
	for (unsigned y = 0; y < rows; y++, pixels += SOURCE_WIDTH * 4) {
		uint32_t *line = dst;
		for (unsigned x = 0; x < cols; x++) {
			uint32_t pixel;
			memcpy(&pixel, pixels + x * 4, 4);
			for (unsigned i = 0; i < scale; i++)
				*dst++ = pixel;
		}
		for (unsigned i = 1; i < scale; i++, dst += width)
			memcpy(dst, line, width * 4);
	}
	screen->GetFrameBuffer()->SetArea(area, picture);
}
