// Stands in for x16-emulator's debugger.c. This build has no debugger.
// DEBUGGetCurrentStatus returns 0, so the CPU runs on as with no debugger. Every other call does
// nothing. A program can still set debugger_enabled through the emulator's register at $9FB0.

#include <stdint.h>
#include "debugger.h"

int showDebugOnRender = 0;

void
DEBUGRenderDisplay(int width, int height)
{
}

void
DEBUGBreakToDebugger(void)
{
}

int
DEBUGGetCurrentStatus(void)
{
	return 0;
}

void
DEBUGSetBreakPoint(struct breakpoint newBreakPoint)
{
}

void
DEBUGInitUI(SDL_Renderer *pRenderer)
{
}

void
DEBUGFreeUI()
{
}
