// The calls the core makes into the host. host/sdl/ implements them on the PC, host/circle/ on the
// Pi. No core file calls SDL or Circle; each goes through these calls.
//
// The network card, core/netcard.c, has its own calls, in core/net_socket.h. A host implements both headers.
//
// The names start with host_. audio.c defines a global host_sample_rate, so a new call here must
// not take that name.

#ifndef HOST_H
#define HOST_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Starts the host's libraries. The core calls it before host_init and host_audio_open. Returns
// false when one fails to start.
bool host_start(void);

// Stops what host_start started. The core calls it after host_shutdown and host_audio_close.
void host_stop(void);

// Opens the display and the input devices. Returns false when one fails to open.
bool host_init(void);

// Closes what host_init opened.
void host_shutdown(void);

// Sets up what host_frame needs. The core calls it before each frame, on the machine's core; only the
// first call does anything. An error before it still shows on the Pi's screen.
void host_draw_start(void);

// Shows one frame. pixels holds 640 by 480 pixels, row by row from the top, 4 bytes a pixel: blue,
// green, red, then a byte the host ignores. A host may wait for the display's vertical sync before
// it returns; the SDL host does not.
void host_frame(const uint8_t *pixels);

#ifdef X16BM_DRAW
// Has video_draw run, which applies the queued changes, draws the lines and calls host_frame. The
// SDL host calls it before it returns. A host may run it on another core instead, but on one only.
void host_draw_wake(void);
#endif

// Grabs the mouse when grab is true and releases it when false. While the mouse is grabbed, keys
// also grabs the system's key shortcuts.
void host_mouse_grab(bool grab, bool keys);

// Shows the mouse pointer when show is true and hides it when false.
void host_cursor(bool show);

// Sets the window's title.
void host_title(const char *title);

// Shows message, which says that the CPU stopped, and asks whether to reset the machine. Returns
// true when the user asks to reset it.
bool host_ask_reset(const char *message);

// Returns how many input devices are attached. host_joystick_open takes 0 to this count less 1.
int host_joystick_count(void);

// Opens game controller index: a number below host_joystick_count, or one the host's events pass
// to joystick_add. Returns the controller's id, or -1 when the device is no game controller or
// fails to open.
int host_joystick_open(int index);

// Closes the game controller whose id is id. Returns false when no open controller has that id.
bool host_joystick_close(int id);

// Delivers the pending key, mouse and pad events to the core. Returns false when the user asks to
// quit.
bool host_poll(void);

// The X16 asks for a hard reboot. Returns true when the host restarts the computer: its next host_poll then
// returns false. Returns false when the core has to reset the machine.
bool host_reboot(void);

// Returns a clock in microseconds. It starts at an arbitrary value and never goes back.
uint64_t host_micros(void);

// Waits micros microseconds, or a little longer. The SDL host sleeps; the Pi host spins.
void host_delay(uint64_t micros);

#ifdef X16BM_TIMING
// Times VERA's lines, the sound, host_frame and draw.h's wait for its queue, for the Pi's status
// line. host_ticks returns a fine clock, and host_part adds the time since start to a part. The
// parts must not nest. Any core may call them. Only the Pi host has them.
enum { HOST_PART_VERA, HOST_PART_SOUND, HOST_PART_FRAME, HOST_PART_STALL, HOST_PARTS };
uint64_t host_ticks(void);
void host_part(int part, uint64_t start);
#endif

// Opens the audio output for stereo signed 16-bit samples at rate per second, and starts it. device
// names the output; NULL picks the default. The Pi host ignores device. The queue holds queue
// stereo samples. An empty queue plays silence. Returns the rate the host gives, which may differ,
// or 0 when the output fails to open.
uint32_t host_audio_open(const char *device, uint32_t rate, uint32_t queue);

// Closes the audio output.
void host_audio_close(void);

// Queues count stereo samples. samples holds 2 * count values: left, right, left, right. count is
// at most the queue's length. When the queue overflows, the host drops the oldest samples.
void host_audio_write(const int16_t *samples, uint32_t count);

// Writes the names of the audio outputs to the console, one a line.
void host_audio_list(void);

// Returns how many stereo samples the queue can take now.
uint32_t host_audio_space(void);

// An open file. Only the host knows its contents.
struct host_file;

// Opens the file at path. mode is a C fopen mode: "rb", "wb", "r+b" and the like. Returns NULL on
// failure.
struct host_file *host_file_open(const char *path, const char *mode);

// Reads up to size bytes into data. Returns the count read; 0 at the end of the file or on failure.
uint64_t host_file_read(struct host_file *f, void *data, uint64_t size);

// Writes size bytes from data. Returns the count written; less than size on failure.
uint64_t host_file_write(struct host_file *f, const void *data, uint64_t size);

// Moves to pos bytes from the start of the file. Returns 0, or -1 on failure.
int host_file_seek(struct host_file *f, int64_t pos);

// Returns the size of the file in bytes, or -1 on failure.
int64_t host_file_size(struct host_file *f);

// Closes the file.
void host_file_close(struct host_file *f);

// Writes text as one line to the console on the PC, to the serial port on the Pi. text holds no
// newline; the host ends the line.
void host_log(const char *text);

#ifdef __cplusplus
}
#endif

#endif
