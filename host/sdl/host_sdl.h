// Calls that only the SDL host offers. Only host/sdl/ includes this header.

#ifndef HOST_SDL_H
#define HOST_SDL_H

#include <SDL.h>

// Returns the window host_init opened, or NULL before host_init.
SDL_Window *host_sdl_window(void);

// Returns the X16 key number for scancode, or 0 for a key the X16 lacks. host/sdl/keymap.c.
int host_sdl_keynum(SDL_Scancode scancode);

// Returns the SNES bit for SDL game controller button, or 0 for a button the SNES pad lacks.
// host/sdl/joystick.c.
uint16_t host_sdl_pad_bits(uint8_t button);

#endif
