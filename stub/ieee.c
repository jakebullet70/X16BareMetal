// Stands in for x16-emulator's ieee.c. This build has no host file system.
// Every call returns -2, "not handled", so main.c leaves each KERNAL IEEE call to the KERNAL.
// ieee_unit keeps the upstream default, 8; the switch -hostfsdev still sets it.

#include <stdint.h>
#include "ieee.h"

int ieee_unit = 8;

void
ieee_init()
{
}

int
SECOND(uint8_t a)
{
	return -2;
}

int
TKSA(uint8_t a)
{
	return -2;
}

int
ACPTR(uint8_t *a)
{
	return -2;
}

int
CIOUT(uint8_t a)
{
	return -2;
}

int
UNTLK(void)
{
	return -2;
}

int
UNLSN(void)
{
	return -2;
}

int
LISTEN(uint8_t a)
{
	return -2;
}

int
TALK(uint8_t a)
{
	return -2;
}

int
MACPTR(uint16_t addr, uint16_t *count, uint8_t stream_mode)
{
	return -2;
}

int
MCIOUT(uint16_t addr, uint16_t *count, uint8_t stream_mode)
{
	return -2;
}

int
XMACPTR(uint8_t stream_mode)
{
	return -2;
}

int
XMCIOUT(uint8_t stream_mode)
{
	return -2;
}
