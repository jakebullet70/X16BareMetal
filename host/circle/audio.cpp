// The Pi host's audio calls, over HDMI. The core resamples to RATE, and host_audio_write queues its
// samples. Circle's HDMI driver plays two chunks in turn by DMA. Each time one ends, it calls
// GetChunk in an interrupt on core 0 to fill that chunk from the queue.
//
// The core writes its samples in bursts, so the queue plays silence until it is half full. When it
// runs dry it fills to half again before it plays.
//
// Trap: the driver needs the HDMI port in HDMI mode, not DVI mode. config.txt sets it with
// hdmi_drive=2. In DVI mode the driver does not start, and the X16 runs without sound.

#include <stdlib.h>
#include <string.h>
#include <circle/interrupt.h>
#include <circle/logger.h>
#include <circle/sound/hdmisoundbasedevice.h>
#include <circle/spinlock.h>
#include "kernel.h"
#include "host.h"

// An HDMI rate near the X16's 48,828 Hz.
#define RATE 48000

// The values in one chunk, two for a stereo sample. It is a multiple of IEC958_SUBFRAMES_PER_BLOCK,
// 384. A chunk lasts 8 ms.
#define CHUNK (2 * IEC958_SUBFRAMES_PER_BLOCK)

static const char from[] = "audio";

static CSpinLock lock(IRQ_LEVEL);	// Guards everything below.
static int16_t *queue;		// A ring of stereo samples; 0 when there is no sound.
static uint32_t queue_size;	// In stereo samples, as are the next two.
static uint32_t read_at;
static uint32_t queued;
static bool playing;		// False while the queue fills to half.

#ifdef X16BM_TIMING
volatile unsigned audio_gaps;
#endif

class CSound : public CHDMISoundBaseDevice
{
public:
	CSound(void) : CHDMISoundBaseDevice(CInterruptSystem::Get(), RATE, CHUNK) {}

protected:
	using CHDMISoundBaseDevice::GetChunk;

	// Fills one chunk. Runs in an interrupt. The sound stops for good if it returns less than size.
	unsigned GetChunk(u32 *chunk, unsigned size) override
	{
		lock.Acquire();
		if (!playing && queued >= queue_size / 2)
			playing = true;
		for (unsigned i = 0; i < size / 2; i++) {
			int left = 0;
			int right = 0;
			if (playing && queued == 0) {
				playing = false;
#ifdef X16BM_TIMING
				audio_gaps++;
#endif
			}
			if (playing) {
				left = queue[read_at * 2];
				right = queue[read_at * 2 + 1];
				if (++read_at == queue_size)
					read_at = 0;
				queued--;
			}
			// The driver takes 24-bit samples.
			unsigned frame = i % IEC958_FRAMES_PER_BLOCK;
			*chunk++ = ConvertIEC958Sample((u32)(left * 256), frame);
			*chunk++ = ConvertIEC958Sample((u32)(right * 256), frame);
		}
		lock.Release();
		return size;
	}
};

static CSound *sound;	// 0 when there is no sound.

// Without sound it still returns a rate, because the core exits on 0. Starting the driver makes a
// firmware call, so this runs before the first frame, as the trap in kernel.h requires.
//
// Trap: the driver tells its two chunks apart by counting its interrupts. When core 0 keeps interrupts
// off for longer than a chunk lasts, one can get lost. From then on GetChunk fills the chunk that is
// playing, and the sound buzzes. Circle keeps interrupts off while it writes to the screen, so
// host_draw_start, which clears the screen, runs before the driver starts.
uint32_t
host_audio_open(const char *device, uint32_t rate, uint32_t size)
{
	(void)device;
	queue = (int16_t *)malloc(size * 2 * sizeof(int16_t));
	if (!queue) {
		CLogger::Get()->Write(from, LogError, "Cannot allocate the sound queue");
		return rate;
	}
	queue_size = size;
	read_at = 0;
	queued = 0;
	playing = false;

	host_draw_start();

	// The first interrupt can come before Start returns, so the queue is ready by now.
	CSound *s = new CSound;
	if (!s->Start()) {
		CLogger::Get()->Write(from, LogError, "No sound: the HDMI sound device did not start");
		return rate;
	}
	sound = s;
	CLogger::Get()->Write(from, LogNotice, "HDMI sound at %u Hz", RATE);
	return RATE;
}

void
host_audio_close(void)
{
	if (sound)
		sound->Cancel();
	sound = 0;
}

void
host_audio_write(const int16_t *samples, uint32_t count)
{
	if (!sound)
		return;
	lock.Acquire();
	if (queued + count > queue_size) {
		uint32_t drop = queued + count - queue_size;
		read_at = (read_at + drop) % queue_size;
		queued -= drop;
	}
	uint32_t write_at = (read_at + queued) % queue_size;
	uint32_t first = queue_size - write_at;
	if (first > count)
		first = count;
	memcpy(queue + write_at * 2, samples, first * 2 * sizeof(int16_t));
	memcpy(queue, samples + first * 2, (count - first) * 2 * sizeof(int16_t));
	queued += count;
	lock.Release();
}

// The Pi has one output, so there is nothing to list.
void
host_audio_list(void)
{
}

uint32_t
host_audio_space(void)
{
	lock.Acquire();
	uint32_t space = queue_size - queued;
	lock.Release();
	return space;
}
