// The Pi host's host_log and host_title. Both write through Circle's logger, which the kernel sends
// to the screen and the serial port.

#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <circle/logger.h>
#include "host.h"
#include "kernel.h"

#define CORE_TITLE "Commander X16"	// WINDOW_TITLE in core/glue.h, which each title starts with.
#define DOS_NAME "6502DOS"

static bool dos;	// The X16 boots a ROM file whose name starts with DOS_NAME.

void
TitleRom(const char *rom)
{
	dos = strncasecmp(rom, DOS_NAME, strlen(DOS_NAME)) == 0;
}

void
host_log(const char *text)
{
	CLogger::Get()->Write("x16", LogNotice, "%s", text);
}

// The Pi has no window. The core sets the title every 5 s; under 100% the title holds the speed as
// a percentage of the X16's. The title goes to the log and to the status line above the frame. There it
// says 6502DOS too when TitleRom got that ROM, except with X16BM_TIMING, whose core_text reads the title.
void
host_title(const char *title)
{
	host_log(title);
#ifndef X16BM_TIMING
	static const size_t length = sizeof CORE_TITLE - 1;
	char line[160];
	if (dos && strncmp(title, CORE_TITLE, length) == 0) {
		snprintf(line, sizeof line, CORE_TITLE " - " DOS_NAME "%s", title + length);
		title = line;
	}
#endif
	VideoStatus(title);
}
