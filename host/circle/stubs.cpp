// The Pi host's calls that do nothing yet. PLAN phase 4 replaces host_init, host_shutdown and
// host_frame, phase 5 host_poll, phase 8 the audio calls, and phase 9 the game controller, mouse
// and pointer calls.
//
// host_audio_open returns the rate asked for, so the core runs its sound chips, and
// host_audio_write drops the samples. The core exits when host_audio_open returns 0.

#include "host.h"

static uint32_t audio_queue;

bool
host_start(void)
{
	return true;
}

void
host_stop(void)
{
}

bool
host_init(void)
{
	return true;
}

void
host_shutdown(void)
{
}

void
host_frame(const uint8_t *pixels)
{
	(void)pixels;
}

void
host_mouse_grab(bool grab, bool keys)
{
	(void)grab;
	(void)keys;
}

void
host_cursor(bool show)
{
	(void)show;
}

// Logs message and answers no.
bool
host_ask_reset(const char *message)
{
	host_log(message);
	return false;
}

int
host_joystick_count(void)
{
	return 0;
}

int
host_joystick_open(int index)
{
	(void)index;
	return -1;
}

bool
host_joystick_close(int id)
{
	(void)id;
	return false;
}

bool
host_poll(void)
{
	return true;
}

uint32_t
host_audio_open(const char *device, uint32_t rate, uint32_t queue)
{
	(void)device;
	audio_queue = queue;
	return rate;
}

void
host_audio_close(void)
{
}

void
host_audio_write(const int16_t *samples, uint32_t count)
{
	(void)samples;
	(void)count;
}

void
host_audio_list(void)
{
}

// The queue is always empty.
uint32_t
host_audio_space(void)
{
	return audio_queue;
}
