// The SDL host's clock calls: host_micros and host_delay.

#include <stdint.h>
#include <unistd.h>
#include <SDL.h>
#include "host.h"

uint64_t
host_micros(void)
{
	uint64_t count = SDL_GetPerformanceCounter();
	uint64_t freq = SDL_GetPerformanceFrequency();

	// count * 1000000 overflows after about 21 days of uptime at 10 MHz; the split does not.
	return count / freq * 1000000 + count % freq * 1000000 / freq;
}

void
host_delay(uint64_t micros)
{
	// usleep takes less than one second.
	if (micros >= 1000000) {
		sleep(micros / 1000000);
		micros %= 1000000;
	}
	usleep(micros);
}
