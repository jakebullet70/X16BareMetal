// Stands in for x16-emulator's icon.c. This build has no window icon.
// SDL_SetWindowIcon rejects the NULL surface and the window keeps the default icon.

#include "icon.h"

SDL_Surface *
CommanderX16Icon()
{
	return NULL;
}
