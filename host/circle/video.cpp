// The Pi host's host_frame. It centers the core's 640 by 480 frame on black and shows it locked to
// the vertical sync, with three buffers. The frame buffer is the display's size divided by the
// largest whole number that leaves room for the frame, 960 by 540 on a 1920 by 1080 display. The
// firmware scales it up to the display. host_draw_start sets this up before the first frame. From
// then on the log writes to the serial port only. VideoStatus writes a line of text, centered in
// the black above the frame.
//
// Circle maps the frame buffer as device memory, which the CPU writes slowly and must not write
// unaligned. The frame is drawn into a picture in normal memory, and CBcmFrameBuffer::SetArea
// copies the picture to the frame buffer, by DMA unless SCREEN_DMA_BURST_LENGTH is off, as in
// QEMU.
//
// One core draws and core 1 shows. Core 0 draws, or core 2 with X16BM_DRAW, whose DrawRun runs the
// core's video_draw. host_frame draws a picture, hands it over and returns, so the display never
// holds up the X16. VideoRun copies the picture, waits for the vertical sync and
// shows it. A frame that core 1 has no time for is dropped; without a new one, the last one stays.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <circle/atomic.h>
#include <circle/bcmpropertytags.h>
#include <circle/chargenerator.h>
#include <circle/cputhrottle.h>
#include <circle/spinlock.h>
#include <circle/string.h>
#include <circle/synchronize.h>
#include "kernel.h"
#include "host.h"

// DEPTH is compiled into libcircle.a: Config.mk defines it for the library and the kernel alike.
#if DEPTH != 32
#error "host_frame needs Circle built with DEPTH=32"
#endif

#ifndef ARM_ALLOW_MULTI_CORE
#error "VideoRun needs circle-stdlib configured with ARM_ALLOW_MULTI_CORE"
#endif

#define SOURCE_WIDTH 640
#define SOURCE_HEIGHT 480

// One buffer on the display, one that the display may still be leaving, and one to copy into.
#define BUFFERS 3

// One picture for host_frame to draw in, one for core 1 to copy from, and one between them.
#define PICTURES 3
#define FRESH 4		// Set in spare while core 1 has not taken that picture.

#define STATUS_SIZE 160	// The longest status line, with its end.

// A DMA source is aligned to the cache line, 64 bytes on the Pi 3 and 4, in address and size.
#define CACHE_LINE 64

// Circle sets no alpha mode and its COLOR32 sets the alpha byte to 255. Every pixel does the same.
#define OPAQUE 0xFF000000u
#define STATUS_COLOR (OPAQUE | 0xFFFFFFu)

static const char from[] = "video";

static CScreenDevice *screen;
static CLogTee *log_tee;

// host_draw_start sets these on core 0 before the first picture. They do not change after.
static bool started;
static CBcmFrameBuffer *fb;	// BUFFERS buffers, one above the other; 0 until the first frame.
static unsigned fb_height;	// The height of one buffer.
static uint32_t *pictures[PICTURES];	// Frames, in normal memory; the last is 0 until all are there.
static CDisplay::TArea area;	// Where the picture goes in the top buffer.
static unsigned cols, rows;	// The source columns and rows that fit the frame buffer.
static CCharGenerator *font;
static uint32_t *status;	// One line of text, the buffer's width; 0 when it does not fit.
static CDisplay::TArea status_area;	// Where the line goes in the top buffer.

static unsigned drawing = 0;	// The picture that host_frame draws in.
static volatile int spare = 1;	// The picture between the cores, plus FRESH. Each core swaps it for its own.
static unsigned showing = 2;	// The picture that core 1 copies from.
static unsigned filled;		// The buffer copied into last; 0 is the top one. For core 1.

static CSpinLock status_lock(TASK_LEVEL);	// Guards status_text.
static char status_text[STATUS_SIZE];
static volatile int status_new;	// status_text holds a line that core 1 has not drawn.

#ifdef X16BM_TIMING
// The parts of a frame's time on core 1, in microseconds since the last status line. COPY is the
// copy, WAIT the vertical sync and SWAP the flip. The wait for a new picture is not counted.
// clock.cpp times the parts on the other cores.
enum { COPY, WAIT, SWAP, PARTS };

struct Clock
{
	uint64_t sum[PARTS];
	uint64_t start;		// 0 until the first call.
	unsigned frames;
};
static Clock show_clock;	// For core 1.
static uint64_t status_start;	// When the last status line was written. For core 0.
static unsigned drawn;		// The frames host_frame drew since then. Two cores may use it.
static bool status_over;	// The line goes over the top of the frame: the black has no room.
static bool status_drawn;	// status holds a line. For core 1.

// Adds the time since the clock's last call to a part.
static void
part_end(Clock *clock, unsigned part)
{
	uint64_t now = host_micros();
	if (clock->start)
		clock->sum[part] += now - clock->start;
	clock->start = now;
}

// Returns the average for a frame, in tenths of a millisecond.
static unsigned
tenths(uint64_t sum, unsigned frames)
{
	return frames ? (unsigned)(sum / frames / 100) : 0;
}

// Writes the speed, the times in milliseconds a frame and the gaps in the sound since the X16
// started, then clears the times. In place of the speed it writes a title that is not the core's.
//   - Core 0: cpu is the 65C02, the VIAs, the X16's card and host_poll. stall, with X16BM_DRAW only,
//     is the wait for core 2. sound is the sound chips and the mixing. rest is the wait in
//     host_delay, the time to spare at full speed.
//   - Core 2 with X16BM_DRAW, or core 0: vera is the drawing of VERA's lines, and draw is host_frame.
//     With network=on, the network's address or speed takes the place of the two.
// Trap: a display 640 pixels wide shows 80 characters, and show_text adds up to 5. Runs on core 0.
static void
core_text(char *out, size_t size, const char *title)
{
	// The core's title is "Commander X16 (87%)", with no percentage at full speed.
	static const char name[] = "Commander X16";
	char speed[16] = "100%";
	if (strncmp(title, name, sizeof name - 1) == 0) {
		int percent;
		if (sscanf(title + sizeof name - 1, " (%d%%", &percent) == 1)
			snprintf(speed, sizeof speed, "%d%%", percent);
		title = speed;
	}

	uint64_t vera_sum = PartTake(HOST_PART_VERA);
	uint64_t sound_sum = PartTake(HOST_PART_SOUND);
	uint64_t draw_sum = PartTake(HOST_PART_FRAME);
	uint64_t others = delay_sum + sound_sum;
#ifdef X16BM_DRAW
	uint64_t stall_sum = PartTake(HOST_PART_STALL);
	others += stall_sum;
#else
	others += vera_sum + draw_sum;
#endif
	uint64_t now = host_micros();
	uint64_t all = now - status_start;
	status_start = now;
	// In the first line the parts can add up to more than the time since host_draw_start.
	uint64_t cpu_sum = all > others ? all - others : 0;
	unsigned frames = __atomic_exchange_n(&drawn, 0, __ATOMIC_RELAXED);
	unsigned rest = tenths(delay_sum, frames);
	unsigned cpu = tenths(cpu_sum, frames);
	unsigned vera = tenths(vera_sum, frames);
	unsigned sound = tenths(sound_sum, frames);
	unsigned draw = tenths(draw_sum, frames);
	char stall_text[24] = "";
#ifdef X16BM_DRAW
	unsigned stall = tenths(stall_sum, frames);
	snprintf(stall_text, sizeof stall_text, " stall %u.%u", stall / 10, stall % 10);
#endif
	char end[48];
	if (!NetworkText(end, sizeof end))
		snprintf(end, sizeof end, " vera %u.%u draw %u.%u", vera / 10, vera % 10, draw / 10, draw % 10);
	snprintf(out, size, "%s cpu %u.%u%s snd %u.%u rest %u.%u gaps %u%s", title, cpu / 10, cpu % 10,
		stall_text, sound / 10, sound % 10, rest / 10, rest % 10, audio_gaps, end);
	delay_sum = 0;
}

// Logs the line with core 1's times in milliseconds, the frames it showed, the CPU's measured clock,
// its temperature and the firmware's throttle flags, then clears the times. In the flags, bit 0 is
// low voltage now, bit 1 a capped clock, bit 2 throttled and bit 3 the soft temperature limit. Bits
// 16 to 19 say the same has happened since the Pi started. To the line itself, for the screen, it
// adds only the temperature, with a ! when a flag is set or the flags cannot be read. Runs on core 1.
static void
show_text(CString *line)
{
	unsigned copy = tenths(show_clock.sum[COPY], show_clock.frames);
	unsigned wait = tenths(show_clock.sum[WAIT], show_clock.frames);
	unsigned swap = tenths(show_clock.sum[SWAP], show_clock.frames);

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
	unsigned heat = CCPUThrottle::Get()->GetTemperature();

	CLogger::Get()->Write(from, LogNotice,
		"%s copy %u.%u wait %u.%u swap %u.%u shown %u %u MHz %u C flags %x", (const char *)*line,
		copy / 10, copy % 10, wait / 10, wait % 10, swap / 10, swap % 10, show_clock.frames,
		(unsigned)(clock.nRate / 1000000), heat, (unsigned)throttled.nValue);

	CString text;
	text.Format(" %uC%s", heat, throttled.nValue ? "!" : "");
	line->Append(text);

	show_clock.sum[COPY] = show_clock.sum[WAIT] = show_clock.sum[SWAP] = 0;
	show_clock.frames = 0;
}
#else
#define part_end(clock, part)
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

// Takes the screen from the log, sets up the buffers and allocates the pictures. Leaves the last
// picture at 0 when a step fails, and host_frame then shows nothing. Runs on core 0, before core 1
// has work: it calls newlib and the firmware.
//
// Trap: the new frame buffer replaces the screen device's in the firmware. The screen device
// still points at the old one and must not draw again.
void
host_draw_start(void)
{
	if (started)
		return;
	started = true;
#ifdef X16BM_TIMING
	status_start = host_micros();
#endif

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
	for (unsigned i = 0; i < PICTURES; i++) {
		pictures[i] = (uint32_t *)aligned_alloc(CACHE_LINE, bytes);
		if (!pictures[i]) {
			CLogger::Get()->Write(from, LogError, "Cannot allocate %u bytes for a picture",
				(unsigned)bytes);
			return;
		}
	}
	CLogger::Get()->Write(from, LogNotice, "Display %ux%u, buffer %ux%u, frame %ux%u at %u,%u",
		display_width, display_height, width, height, cols, rows, area.x1, area.y1);

	font = new CCharGenerator(Font8x16);
	// The glyphs without the underline space: 16 rows, which fit above the frame at 1280 by 1024.
	unsigned line_height = font->GetUnderline();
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

// Wakes the other cores: core 1 after a change to spare or status_new, core 2 after draw.h's queue
// has more messages.
static void
wake(void)
{
	DataSyncBarrier();
	SendEvent();
}

void
VideoStatus(const char *text)
{
	if (!status)
		return;
	status_lock.Acquire();
#ifdef X16BM_TIMING
	core_text(status_text, sizeof status_text, text);
#else
	snprintf(status_text, sizeof status_text, "%s", text);
#endif
	status_lock.Release();
	AtomicSet(&status_new, 1);
	wake();
}

void
host_frame(const uint8_t *pixels)
{
	if (!pictures[PICTURES - 1])
		return;
#ifdef X16BM_TIMING
	uint64_t start = host_ticks();
#endif

	uint32_t *dst = pictures[drawing];
	for (unsigned y = 0; y < rows; y++, pixels += SOURCE_WIDTH * 4)
		for (unsigned x = 0; x < cols; x++) {
			uint32_t pixel;
			memcpy(&pixel, pixels + x * 4, 4);
			*dst++ = pixel | OPAQUE;
		}

	// The picture that comes back is one core 1 is done with, or one it had no time to show.
	drawing = AtomicExchange(&spare, drawing | FRESH) & ~FRESH;
	wake();
#ifdef X16BM_TIMING
	__atomic_fetch_add(&drawn, 1, __ATOMIC_RELAXED);
	host_part(HOST_PART_FRAME, start);
#endif
}

#ifdef X16BM_DRAW
// In core/video.c.
extern "C" void video_draw(void);

void
host_draw_wake(void)
{
	wake();
}

// Trap: video_draw runs here on core 2, and so does host_frame. Neither may call newlib or the
// firmware.
void
DrawRun(void)
{
	for (;;) {
		video_draw();
		// An event sent since video_draw last read the queue ends the wait at once.
		WaitForEvent();
	}
}
#endif

// Everything below runs on core 1. It does not call newlib, whose state belongs to core 0.

// Copies pixels to an area of one buffer.
static void
copy(const CDisplay::TArea &where, unsigned buffer, const uint32_t *pixels)
{
	CDisplay::TArea target = where;
	target.y1 += buffer * fb_height;
	target.y2 += buffer * fb_height;
	fb->SetArea(target, pixels);
}

// Draws the line that VideoStatus left, in every buffer, so it stays through each flip.
static void
draw_status(void)
{
	AtomicSet(&status_new, 0);
	status_lock.Acquire();
	CString line(status_text);
	status_lock.Release();
#ifdef X16BM_TIMING
	show_text(&line);
	status_drawn = true;
#endif
	const char *text = line;
	unsigned width = status_area.x2 + 1;
	unsigned line_height = font->GetUnderline();
	unsigned char_width = font->GetCharWidth();
	for (size_t i = 0; i < (size_t)width * line_height; i++)
		status[i] = OPAQUE;

	unsigned length = line.GetLength();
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

	for (unsigned i = 0; i < BUFFERS; i++)
		copy(status_area, i, status);
}

void
VideoRun(void)
{
	for (;;) {
		// An event sent between the test and the wait ends the wait at once.
		while (!(AtomicGet(&spare) & FRESH) && !AtomicGet(&status_new))
			WaitForEvent();
		if (AtomicGet(&status_new))
			draw_status();
		if (!(AtomicGet(&spare) & FRESH))
			continue;
#ifdef X16BM_TIMING
		show_clock.start = host_micros();
#endif

		// The buffer after the last one filled left the display a whole vertical sync ago.
		showing = AtomicExchange(&spare, showing) & ~FRESH;
		filled = (filled + 1) % BUFFERS;
		copy(area, filled, pictures[showing]);
#ifdef X16BM_TIMING
		if (status_over && status_drawn)
			copy(status_area, filled, status);
		show_clock.frames++;
#endif
		part_end(&show_clock, COPY);
		fb->WaitForVerticalSync();
		part_end(&show_clock, WAIT);
		fb->SetVirtualOffset(0, filled * fb_height);
		part_end(&show_clock, SWAP);
	}
}
