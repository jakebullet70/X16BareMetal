// The Pi host's clock calls: host_micros and host_delay. Both read Circle's 1 MHz system timer.

#include <circle/timer.h>
#include "kernel.h"
#include "host.h"

#ifdef X16BM_TIMING
uint64_t delay_sum;
#endif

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
#ifdef X16BM_TIMING
	delay_sum += CTimer::GetClockTicks64() - start;
#endif
}
