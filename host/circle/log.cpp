// The Pi host's host_log and host_title. Both write through Circle's logger, which the kernel sends
// to the screen and the serial port.

#include <circle/logger.h>
#include "host.h"
#include "kernel.h"

void
host_log(const char *text)
{
	CLogger::Get()->Write("x16", LogNotice, "%s", text);
}

// The Pi has no window. The core sets the title every 5 s; under 100% the title holds the speed as
// a percentage of the X16's. The title goes to the log and to the status line above the frame.
void
host_title(const char *title)
{
	host_log(title);
	VideoStatus(title);
}
