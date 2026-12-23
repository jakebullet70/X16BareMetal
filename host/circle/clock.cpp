// The Pi host's clock calls: host_micros and host_delay. Both read Circle's 1 MHz system timer.

#include <circle/timer.h>
#include "kernel.h"
#include "host.h"

#ifdef X16BM_TIMING
uint64_t delay_sum;

// In ticks of the CPU's counter. One core adds to a part and another may take it.
static uint64_t part_sum[HOST_PARTS];

// Reads the CPU's counter: 54 MHz on the Pi 4 and 19.2 MHz on the Pi 3B.
uint64_t
host_ticks(void)
{
	uint64_t ticks;
	asm volatile ("mrs %0, CNTPCT_EL0" : "=r" (ticks));
	return ticks;
}

void
host_part(int part, uint64_t start)
{
	__atomic_fetch_add(&part_sum[part], host_ticks() - start, __ATOMIC_RELAXED);
}

uint64_t
PartTake(int part)
{
	uint64_t rate;
	asm volatile ("mrs %0, CNTFRQ_EL0" : "=r" (rate));
	return __atomic_exchange_n(&part_sum[part], 0, __ATOMIC_RELAXED) * 1000000 / rate;
}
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
