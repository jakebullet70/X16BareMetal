// The Pi host's clock calls: host_micros and host_delay. Both read Circle's 1 MHz system timer.

#include <circle/timer.h>
#include "host.h"

uint64_t
host_micros(void)
{
	return CTimer::GetClockTicks64();
}

void
host_delay(uint64_t micros)
{
	uint64_t start = CTimer::GetClockTicks64();
	while (CTimer::GetClockTicks64() - start < micros)
		;
}
