// Calls that only the SDL host offers. A core file that includes this header still calls SDL.
// video.c includes it for the event loop, the mouse grab, the window title and the stop message
// box. PLAN phase 1 step 6 moves those into host/sdl/, and this header leaves video.c.

#ifndef HOST_SDL_H
#define HOST_SDL_H

#include <SDL.h>

// Returns the window host_init opened, or NULL before host_init.
SDL_Window *host_sdl_window(void);

#endif
