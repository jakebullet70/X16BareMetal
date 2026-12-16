// The SDL host's audio output: host_audio_open, host_audio_close, host_audio_write and
// host_audio_list. The queue is a ring of stereo samples. SDL's callback drains it on SDL's audio
// thread; host_audio_write fills it under the device lock.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL.h>
#include "host.h"

// Each callback asks for this many stereo samples. An overflow drops whole periods.
#define PERIOD 256
#define SAMPLE_BYTES (2 * sizeof(int16_t))

static SDL_AudioDeviceID dev;
static int16_t *queue;
static uint32_t queue_size; // int16_t values in queue, 2 for each stereo sample
static uint32_t rdidx;
static uint32_t wridx;
static uint32_t queued; // int16_t values written and not yet read

static void
callback(void *userdata, Uint8 *stream, int len)
{
	if (dev == 0) {
		return;
	}

	int expected = PERIOD * SAMPLE_BYTES;
	if (len != expected) {
		printf("Audio buffer size mismatch! (expected: %d, got: %d)\n", expected, len);
		return;
	}

	uint32_t spos = 0;
	if (rdidx > wridx) {
		uint32_t actual_len = SDL_min(len / SAMPLE_BYTES, (queue_size - rdidx) / 2);
		if (actual_len > 0) {
			memcpy(&stream[spos], &queue[rdidx], actual_len * SAMPLE_BYTES);
			spos += actual_len * SAMPLE_BYTES;
			len -= actual_len * SAMPLE_BYTES;
			rdidx = (rdidx + actual_len * 2) % queue_size;
			queued -= actual_len * 2;
		}
	}
	uint32_t actual_len = SDL_min(len / SAMPLE_BYTES, (wridx - rdidx) / 2);
	if (actual_len > 0) {
		memcpy(&stream[spos], &queue[rdidx], actual_len * SAMPLE_BYTES);
		spos += actual_len * SAMPLE_BYTES;
		len -= actual_len * SAMPLE_BYTES;
		rdidx = (rdidx + actual_len * 2) % queue_size;
		queued -= actual_len * 2;
	}
	if (len > 0) memset(&stream[spos], 0, len);
}

uint32_t
host_audio_open(const char *device, uint32_t rate, uint32_t queue_samples)
{
	queue_size = queue_samples * 2;
	queue = malloc(queue_size * sizeof(int16_t));
	rdidx = 0;
	wridx = 0;
	queued = 0;

	SDL_AudioSpec desired;
	SDL_AudioSpec obtained;
	memset(&desired, 0, sizeof(desired));
	desired.freq     = rate;
	desired.format   = AUDIO_S16SYS;
	desired.samples  = PERIOD;
	desired.channels = 2;
	desired.callback = callback;

	dev = SDL_OpenAudioDevice(device, 0, &desired, &obtained, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
	if (dev == 0) {
		fprintf(stderr, "SDL_OpenAudioDevice failed: %s\n", SDL_GetError());
		free(queue);
		queue = NULL;
		return 0;
	}
	if (obtained.freq <= 0) {
		fprintf(stderr, "Obtained sample rate is too low");
		host_audio_close();
		return 0;
	}

	SDL_PauseAudioDevice(dev, 0);
	return obtained.freq;
}

void
host_audio_close(void)
{
	if (dev == 0) {
		return;
	}

	SDL_CloseAudioDevice(dev);
	dev = 0;
	free(queue);
	queue = NULL;
}

void
host_audio_write(const int16_t *samples, uint32_t count)
{
	if (dev == 0) {
		return;
	}

	uint32_t n = count * 2;
	SDL_LockAudioDevice(dev);
	uint32_t first = SDL_min(n, queue_size - wridx);
	memcpy(&queue[wridx], samples, first * sizeof(int16_t));
	memcpy(&queue[0], samples + first, (n - first) * sizeof(int16_t));
	wridx = (wridx + n) % queue_size;
	queued += n;
	if (queued > queue_size) {
		// Prevent the queue from overflowing by skipping the read pointer ahead.
		uint32_t skip = (queued / queue_size) * PERIOD * 2;
		rdidx = (rdidx + skip) % queue_size;
		queued -= skip;
	}
	SDL_UnlockAudioDevice(dev);
}

void
host_audio_list(void)
{
	// SDL names no device before its audio subsystem starts, and main.c reads the command line
	// before it starts SDL.
	SDL_InitSubSystem(SDL_INIT_AUDIO);
	const int sounds = SDL_GetNumAudioDevices(0);
	for (int i = 0; i < sounds; ++i) {
		printf("\t%s\n", SDL_GetAudioDeviceName(i, 0));
	}
	SDL_Quit();
}
