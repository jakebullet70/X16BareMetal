// Stands in for x16-emulator's serial.c. This build has no device on the serial bus.
// A bus line reads as the X16 drives it. serial_step does nothing; main.c calls it only with
// -serial.

#include <stdbool.h>
#include "serial.h"

serial_port_t serial_port;

bool
serial_port_read_clk()
{
	return serial_port.in.clk;
}

bool
serial_port_read_data()
{
	return serial_port.in.data;
}

void
serial_step(int clocks)
{
}
