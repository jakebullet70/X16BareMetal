// The Pi host's host_frame. It centers the core's 640 by 480 frame on black and shows it locked to
// the vertical sync, with three buffers. The frame buffer is the display's size divided by the
// largest whole number that leaves room for the frame, 960 by 540 on a 1920 by 1080 display. The
// firmware scales it up to the display. At the first frame the log stops writing to the screen; it
// still writes to the serial port. VideoStatus writes a line of text, centered in the black above
// the frame.
//
// Circle maps the frame buffer as device memory, which the CPU writes slowly and must not write
// unaligned. The frame is drawn into a picture in normal memory, and CBcmFrameBuffer::SetArea
// copies the picture to the frame buffer, by DMA unless SCREEN_DMA_BURST_LENGTH is off, as in
// QEMU. The DMA runs while the core works on the next frame, so a frame shows one display frame
// after it is drawn.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <circle/bcmpropertytags.h>
#include <circle/chargenerator.h>
#include <circle/cputhrottle.h>
#include "kernel.h"
#include "host.h"

// DEPTH is compiled into libcircle.a: Config.mk defines it for the library and the kernel alike.
#if DEPTH != 32
#error "host_frame needs Circle built with DEPTH=32"
#endif

#define SOURCE_WIDTH 640
#define SOURCE_HEIGHT 480

// One buffer on the display, one that the display may still be leaving, and one to copy into.
#define BUFFERS 3

// A DMA source is aligned to the cache line, 64 bytes on the Pi 3 and 4, in address and size.
#define CACHE_LINE 64

// Circle sets no alpha mode and its COLOR32 sets the alpha byte to 255. Every pixel does the same.
#define OPAQUE 0xFF000000u
#define STATUS_COLOR (OPAQUE | 0xFFFFFFu)

static const char from[] = "video";

static CScreenDevice *screen;
static CLogTee *log_tee;

static bool started;
static CBcmFrameBuffer *fb;	// BUFFERS buffers, one above the other; 0 until the first frame.
static unsigned fb_height;	// The height of one buffer.
static unsigned filled;		// The buffer copied into last; 0 is the top one.
static volatile bool copying;	// The DMA is reading picture. copy_done clears it, in the interrupt.
static uint32_t *picture;	// The frame, in normal memory; 0 until the first frame.
static CDisplay::TArea area;	// Where the picture goes in the top buffer.
static unsigned cols, rows;	// The source columns and rows that fit the frame buffer.
static CCharGenerator *font;
static uint32_t *status;	// One line of text, the buffer's width; 0 when it does not fit.
static CDisplay::TArea status_area;	// Where the line goes in the top buffer.

#ifdef X16BM_TIMING
// The parts of a frame's time, summed in microseconds since the last status line. CORE is all the
// time outside host_frame: the X16, the sound, host_poll and the core's own wait at full speed.
// COPY is the time to start the copy, and any wait for the last one to end.
enum { CORE, DRAW, WAIT, COPY, SWAP, PARTS };
static uint64_t part_sum[PARTS];
static uint64_t part_start;	// 0 until the first frame.
static unsigned part_frames;
static bool status_over;	// The line goes over the top of the frame: the black has no room.
static bool status_drawn;	// status holds a line.

// Adds the time since the last call to a part.
static void
part_end(unsigned part)
{
	uint64_t now = host_micros();
	if (part_start)
		part_sum[part] += now - part_start;
	part_start = now;
}

// Writes the title, the frame buffer's size, each part's average in milliseconds, the CPU's measured
// clock, its temperature and the firmware's throttle flags, then clears the sums. In the flags, bit
// 0 is low voltage now, bit 1 a capped clock, bit 2 throttled and bit 3 the soft temperature limit.
// Bits 16 to 19 say the same has happened since the Pi started.
static void
timing_text(char *out, size_t size, const char *title)
{
	unsigned tenths[PARTS];
	for (unsigned i = 0; i < PARTS; i++) {
		tenths[i] = part_frames ? (unsigned)(part_sum[i] / part_frames / 100) : 0;
		part_sum[i] = 0;
	}
	part_frames = 0;

	// A mask of 0 leaves the firmware's flags as they are.
	CBcmPropertyTags tags;
	TPropertyTagClockRate clock;
	clock.nClockId = CLOCK_ID_ARM;
	if (!tags.GetTag(PROPTAG_GET_CLOCK_RATE_MEASURED, &clock, sizeof clock, 4))
		clock.nRate = 0;
	TPropertyTagSimple throttled;
	throttled.nValue = 0;
	if (!tags.GetTag(PROPTAG_GET_THROTTLED, &throttled, sizeof throttled, 4))
		throttled.nValue = 0xFFFFFFFF;

	snprintf(out, size,
		"%s %ux%u core %u.%u draw %u.%u wait %u.%u copy %u.%u swap %u.%u %u MHz %u C flags %x", title,
		fb->GetWidth(), fb->GetHeight(), tenths[CORE] / 10, tenths[CORE] % 10,
		tenths[DRAW] / 10, tenths[DRAW] % 10, tenths[WAIT] / 10, tenths[WAIT] % 10,
		tenths[COPY] / 10, tenths[COPY] % 10, tenths[SWAP] / 10, tenths[SWAP] % 10,
		(unsigned)(clock.nRate / 1000000), CCPUThrottle::Get()->GetTemperature(),
		(unsigned)throttled.nValue);
}
#else
#define part_end(part)
#endif

void
VideoAttach(CScreenDevice *s, CLogTee *log)
{
	screen = s;
	log_tee = log;
}

static size_t
dma_size(size_t bytes)
{
	return (bytes + CACHE_LINE - 1) & ~(size_t)(CACHE_LINE - 1);
}

// Fills every buffer with black. Returns false when the allocation fails.
static bool
clear_buffers(unsigned width, unsigned height)
{
	size_t bytes = dma_size((size_t)width * height * 4);
	void *black = aligned_alloc(CACHE_LINE, bytes);
	if (!black)
		return false;
	for (size_t i = 0; i < bytes / 4; i++)
		((uint32_t *)black)[i] = OPAQUE;
	for (unsigned i = 0; i < BUFFERS; i++) {
		CDisplay::TArea target = { 0, width - 1, i * height, (i + 1) * height - 1 };
		fb->SetArea(target, black);
	}
	free(black);
	return true;
}

// Takes the screen from the log, sets up the buffers and allocates the picture. Leaves
// picture at 0 when a step fails.
//
// Trap: the new frame buffer replaces the screen device's in the firmware. The screen device
// still points at the old one and must not draw again.
static void
start(void)
{
	// Cursor invisible, cursor home, clear to the end of the screen.
	static const char clear[] = "\x1b[?25l\x1b[H\x1b[J";
	screen->Write(clear, sizeof clear - 1);
	log_tee->DropFirst();

	CBcmFrameBuffer *log_fb = screen->GetFrameBuffer();
	unsigned display_width = log_fb->GetWidth();
	unsigned display_height = log_fb->GetHeight();
	unsigned scale = display_width / SOURCE_WIDTH < display_height / SOURCE_HEIGHT ?
		display_width / SOURCE_WIDTH : display_height / SOURCE_HEIGHT;
	if (scale == 0)
		scale = 1;
	unsigned buffer_width = display_width / scale;
	unsigned buffer_height = display_height / scale;
	fb = new CBcmFrameBuffer(buffer_width, buffer_height, DEPTH, buffer_width,
		BUFFERS * buffer_height);
	if (!fb->Initialize()) {
		CLogger::Get()->Write(from, LogError, "Cannot set up the frame buffer with %u buffers",
			BUFFERS);
		return;
	}
	unsigned width = fb->GetWidth();
	unsigned height = fb->GetHeight();
	fb_height = height;
	if (!clear_buffers(width, height)) {
		CLogger::Get()->Write(from, LogError, "Cannot allocate the black for %ux%u", width,
			height);
		return;
	}

	cols = width < SOURCE_WIDTH ? width : SOURCE_WIDTH;
	rows = height < SOURCE_HEIGHT ? height : SOURCE_HEIGHT;
	area.x1 = (width - cols) / 2;
	area.y1 = (height - rows) / 2;
	area.x2 = area.x1 + cols - 1;
	area.y2 = area.y1 + rows - 1;

	size_t bytes = dma_size((size_t)cols * rows * 4);
	picture = (uint32_t *)aligned_alloc(CACHE_LINE, bytes);
	if (!picture) {
		CLogger::Get()->Write(from, LogError, "Cannot allocate %u bytes for the picture",
			(unsigned)bytes);
		return;
	}
	CLogger::Get()->Write(from, LogNotice, "Display %ux%u, buffer %ux%u, frame %ux%u at %u,%u",
		display_width, display_height, width, height, cols, rows, area.x1, area.y1);

	font = new CCharGenerator(Font8x16);
	unsigned line_height = font->GetCharHeight();
#ifdef X16BM_TIMING
	status_over = area.y1 < line_height;
#else
	if (area.y1 < line_height)
		return;
#endif
	status = (uint32_t *)aligned_alloc(CACHE_LINE, dma_size((size_t)width * line_height * 4));
	status_area.x1 = 0;
	status_area.x2 = width - 1;
	status_area.y1 = area.y1 < line_height ? 0 : (area.y1 - line_height) / 2;
	status_area.y2 = status_area.y1 + line_height - 1;
}

void
VideoStatus(const char *text)
{
	if (!status)
		return;
#ifdef X16BM_TIMING
	char line[160];
	timing_text(line, sizeof line, text);
	text = line;
	CLogger::Get()->Write(from, LogNotice, "%s", text);
	status_drawn = true;
#endif
	unsigned width = status_area.x2 + 1;
	unsigned line_height = font->GetCharHeight();
	unsigned char_width = font->GetCharWidth();
	for (size_t i = 0; i < (size_t)width * line_height; i++)
		status[i] = OPAQUE;

	unsigned length = strlen(text);
	if (length > width / char_width)
		length = width / char_width;
	unsigned left = (width - length * char_width) / 2;
	for (unsigned c = 0; c < length; c++)
		for (unsigned y = 0; y < line_height; y++) {
			CCharGenerator::TPixelLine pixels = font->GetPixelLine(text[c], y);
			uint32_t *dst = status + y * width + left + c * char_width;
			for (unsigned x = 0; x < char_width; x++)
				if (font->GetPixel(x, pixels))
					dst[x] = STATUS_COLOR;
		}

	// Every buffer, so the line stays through each flip. SetArea waits for a copy that is running.
	for (unsigned i = 0; i < BUFFERS; i++) {
		CDisplay::TArea target = status_area;
		target.y1 += i * fb_height;
		target.y2 += i * fb_height;
		fb->SetArea(target, status);
	}
}

// Runs in the DMA interrupt.
static void
copy_done(void *)
{
	copying = false;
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
	part_end(CORE);

	// Past this point picture is free, and the buffer filled holds a whole frame.
	while (copying)
		;
	part_end(COPY);

	uint32_t *dst = picture;
	for (unsigned y = 0; y < rows; y++, pixels += SOURCE_WIDTH * 4)
		for (unsigned x = 0; x < cols; x++) {
			uint32_t pixel;
			memcpy(&pixel, pixels + x * 4, 4);
			*dst++ = pixel | OPAQUE;
		}

	// Show the buffer that the last call filled, then start the copy into the one after it. That
	// one left the display a whole vertical sync ago. The wait blocks the core for up to one display
	// frame.
	part_end(DRAW);
	fb->WaitForVerticalSync();
	part_end(WAIT);
	fb->SetVirtualOffset(0, filled * fb_height);
	part_end(SWAP);

	filled = (filled + 1) % BUFFERS;
	CDisplay::TArea target = area;
	target.y1 += filled * fb_height;
	target.y2 += filled * fb_height;
	copying = true;
	fb->SetArea(target, picture, copy_done);
#ifdef X16BM_TIMING
	// This SetArea waits for the copy, so COPY then holds the whole copy.
	if (status_over && status_drawn) {
		CDisplay::TArea over = status_area;
		over.y1 += filled * fb_height;
		over.y2 += filled * fb_height;
		fb->SetArea(over, status);
	}
	part_frames++;
#endif
	part_end(COPY);
}
