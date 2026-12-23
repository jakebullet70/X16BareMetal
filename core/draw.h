// X16BM: how video.c hands VERA's changes to its line drawing. Only video.c includes this file.
//
// Without X16BM_DRAW each call acts at once on the one set of state.
//
// With X16BM_DRAW the drawing has its own copy of the state, and may run on another core. Each call
// queues a message, and video_draw applies the messages in order. The state has two owners:
//   - The machine's side: every name in video.c outside the two below, and draw_head and draw_seen.
//   - The drawing's side: the draw_ names in this file, framebuffer, and everything between
//     draw_names.h and draw_names_end.h in video.c. The machine's side may touch it only after
//     draw_wait, and before its next message.
// A new write to video_ram, palette, sprite_data, reg_layer or reg_composer 0 to 7 needs its call
// here too, or the two copies differ. X16BM_CHECK, with X16BM_DRAW, compares them after each frame.

#ifndef DRAW_H
#define DRAW_H

#ifndef X16BM_DRAW

#define palette_changed(address, value) (video_palette.dirty = true)
#define sprite_changed(address, value) refresh_sprite_properties(((address) >> 3) & 0x7f)
#define layer_changed(layer, reg, value) refresh_layer_properties(layer)
#define composer_changed(reg, value) do { if ((reg) == 0) video_palette.dirty = true; } while (0)
#define framebuffer_clear() memset(framebuffer, 0x00, sizeof(framebuffer))
#define frame_done(led) show_frame(led)
#define warp_skip() (warp_mode && (frame_count & 63))
#define draw_wait() ((void)0)
#define draw_copy() ((void)0)

static inline void
vram_write(uint32_t address, uint8_t value)
{
	video_ram[address & 0x1FFFF] = value;
}

#else

// A message is one word. Bits 28 to 31 hold its type.
enum {
	DRAW_RAM,      // bits 8 to 24 the address, bits 0 to 7 the byte
	DRAW_PORT,     // the same, for the palette and the sprites; DRAW_RAM carries the memory's byte
	DRAW_COMPOSER, // bits 8 to 10 the register, bits 0 to 7 the byte
	DRAW_LAYER,    // bit 11 the layer, bits 8 to 10 the register, bits 0 to 7 the byte
	DRAW_LINE,     // bit 26 the warp skip, bits 16 to 25 the scan position, bits 0 to 15 the line
	DRAW_CLEAR,    // clears framebuffer
	DRAW_FRAME,    // bits 0 to 7 the activity LED
};

#define DRAW_QUEUE_SIZE 16384 // a power of 2

static uint32_t draw_queue[DRAW_QUEUE_SIZE];
// The positions count messages and wrap at 32 bits. Each group has its own cache line, 64 bytes on the
// Pi 3 and 4: two cores that write to one line slow each other down.
#define OWN_CACHE_LINE _Alignas(64)
static OWN_CACHE_LINE uint32_t draw_head;    // The machine's side: the next message to write.
static uint32_t draw_seen;                    // The machine's side: draw_read when last loaded.
static OWN_CACHE_LINE uint32_t draw_written; // Shared: the messages before it are ready to read.
static OWN_CACHE_LINE uint32_t draw_read;    // Shared: the messages before it are applied.

static OWN_CACHE_LINE uint8_t draw_video_ram[sizeof(video_ram)];
static uint8_t draw_palette[sizeof(palette)];
static uint8_t draw_sprite_data[128][8];
static uint8_t draw_reg_layer[2][7];
static uint8_t draw_reg_composer[COMPOSER_SLOTS]; // Only registers 0 to 7 follow the machine's.
static bool draw_skip;

#define warp_skip() draw_skip

static inline uint8_t
draw_space_read(uint32_t address)
{
	return draw_video_ram[address & 0x1FFFF];
}

// Hands the messages so far to video_draw.
static void
draw_publish(void)
{
	__atomic_store_n(&draw_written, draw_head, __ATOMIC_RELEASE);
	host_draw_wake();
}

// Hands over the messages, then returns when at most most of them are left to apply.
static void
draw_drain(uint32_t most)
{
	draw_publish();
#ifdef X16BM_TIMING
	uint64_t start = host_ticks();
#endif
	do {
		draw_seen = __atomic_load_n(&draw_read, __ATOMIC_ACQUIRE);
	} while (draw_head - draw_seen > most);
#ifdef X16BM_TIMING
	host_part(HOST_PART_STALL, start);
#endif
}

// Returns when video_draw has applied every message.
static void
draw_wait(void)
{
	if (draw_seen == draw_head) {
		return;
	}
	draw_drain(0);
}

static inline void
draw_send(uint32_t type, uint32_t data)
{
	if (draw_head - draw_seen == DRAW_QUEUE_SIZE) {
		draw_seen = __atomic_load_n(&draw_read, __ATOMIC_ACQUIRE);
		if (draw_head - draw_seen == DRAW_QUEUE_SIZE) {
			draw_drain(DRAW_QUEUE_SIZE - 1);
		}
	}
	draw_queue[draw_head++ & (DRAW_QUEUE_SIZE - 1)] = type << 28 | data;
}

static inline void
vram_write(uint32_t address, uint8_t value)
{
	video_ram[address & 0x1FFFF] = value;
	draw_send(DRAW_RAM, (address & 0x1FFFF) << 8 | value);
}

static inline void
palette_changed(uint32_t address, uint8_t value)
{
	draw_send(DRAW_PORT, (address & 0x1FFFF) << 8 | value);
}

static inline void
sprite_changed(uint32_t address, uint8_t value)
{
	draw_send(DRAW_PORT, (address & 0x1FFFF) << 8 | value);
}

static inline void
layer_changed(uint8_t layer, uint8_t reg, uint8_t value)
{
	draw_send(DRAW_LAYER, layer << 11 | reg << 8 | value);
}

static inline void
composer_changed(int reg, uint8_t value)
{
	if (reg < 8) {
		draw_send(DRAW_COMPOSER, reg << 8 | value);
	}
}

static inline void
framebuffer_clear(void)
{
	draw_send(DRAW_CLEAR, 0);
}

static inline void
frame_done(uint8_t led)
{
	draw_send(DRAW_FRAME, led);
	draw_publish();
}

// Stands in for render_line on the machine's side. The scan position is 0 to 800.
static void
draw_line(uint16_t y, float scan_pos_x)
{
	uint32_t x = round(scan_pos_x);
	uint32_t skip = warp_mode && (frame_count & 63);
	draw_send(DRAW_LINE, skip << 26 | x << 16 | y);
	draw_publish();
}

// Copies the machine's state to the drawing's side. Call draw_wait first, and send nothing between.
static void
draw_copy(void)
{
	memcpy(draw_video_ram, video_ram, sizeof(video_ram));
	memcpy(draw_palette, palette, sizeof(palette));
	memcpy(draw_sprite_data, sprite_data, sizeof(sprite_data));
	memcpy(draw_reg_layer, reg_layer, sizeof(reg_layer));
	memcpy(draw_reg_composer, reg_composer, sizeof(reg_composer));
	refresh_palette();
}

#ifdef X16BM_CHECK

#define DRAW_CHECK_REPORT 600 // frames between two count lines

// Compares one part of the two copies. It logs the first byte that differs, once for each part.
static bool
draw_check_part(const char *name, const void *machine, const void *drawing, size_t size, bool *logged)
{
	const uint8_t *a = machine;
	const uint8_t *b = drawing;

	if (memcmp(a, b, size) == 0) {
		return true;
	}
	if (!*logged) {
		size_t i = 0;
		while (a[i] == b[i]) {
			i++;
		}
		printf("Draw check: %s differs at $%05X: machine $%02X, drawing $%02X\n", name, (unsigned)i, a[i], b[i]);
		*logged = true;
	}
	return false;
}

// Compares the drawing's copy with the machine's. Call it on the machine's side after each frame.
static void
draw_check(void)
{
	static bool logged[5];
	static uint32_t frames;
	static uint32_t bad;
	uint8_t machine[8];
	uint8_t drawing[8];
	bool same = true;

	draw_wait();

	// The drawing does not read bit 7 of register 0, the field bit, and no message carries it.
	memcpy(machine, reg_composer, sizeof(machine));
	memcpy(drawing, draw_reg_composer, sizeof(drawing));
	machine[0] &= 0x7f;
	drawing[0] &= 0x7f;

	same &= draw_check_part("video memory", video_ram, draw_video_ram, sizeof(video_ram), &logged[0]);
	same &= draw_check_part("palette", palette, draw_palette, sizeof(palette), &logged[1]);
	same &= draw_check_part("sprites", sprite_data, draw_sprite_data, sizeof(sprite_data), &logged[2]);
	same &= draw_check_part("layers", reg_layer, draw_reg_layer, sizeof(reg_layer), &logged[3]);
	same &= draw_check_part("composer", machine, drawing, sizeof(machine), &logged[4]);

	frames++;
	if (!same) {
		bad++;
	}
	if (frames == 1 || frames % DRAW_CHECK_REPORT == 0) {
		printf("Draw check: %u frames, %u with a difference\n", (unsigned)frames, (unsigned)bad);
	}
	fflush(stdout);
}

#endif

#endif

#endif
