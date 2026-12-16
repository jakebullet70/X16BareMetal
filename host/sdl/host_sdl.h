// Calls that only the SDL host offers. A core file that includes this header still calls SDL.
// video.c includes it for the mouse grab, the window title and the stop message box. PLAN phase 1
// step 12 leaves no SDL in core/, so by then this header has left video.c.

#ifndef HOST_SDL_H
#define HOST_SDL_H

#include <SDL.h>

// Returns the window host_init opened, or NULL before host_init.
SDL_Window *host_sdl_window(void);

// Returns the X16 key number for scancode, or 0 for a key the X16 lacks. host/sdl/keymap.c.
int host_sdl_keynum(SDL_Scancode scancode);

#endif
