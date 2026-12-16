// The SDL host's game controllers: host_joystick_count, host_joystick_open, host_joystick_close and
// host_sdl_pad_bits.

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <SDL.h>
#include "host.h"
#include "host_sdl.h"

// The SNES bit for each SDL game controller button.
static const uint16_t button_map[SDL_CONTROLLER_BUTTON_MAX] = {
    1 << 0,  //SDL_CONTROLLER_BUTTON_A,
    1 << 8,  //SDL_CONTROLLER_BUTTON_B,
    1 << 1,  //SDL_CONTROLLER_BUTTON_X,
    1 << 9,  //SDL_CONTROLLER_BUTTON_Y,
    1 << 2,  //SDL_CONTROLLER_BUTTON_BACK,
    0,       //SDL_CONTROLLER_BUTTON_GUIDE,
    1 << 3,  //SDL_CONTROLLER_BUTTON_START,
    0,       //SDL_CONTROLLER_BUTTON_LEFTSTICK,
    0,       //SDL_CONTROLLER_BUTTON_RIGHTSTICK,
    1 << 10, //SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
    1 << 11, //SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
    1 << 4,  //SDL_CONTROLLER_BUTTON_DPAD_UP,
    1 << 5,  //SDL_CONTROLLER_BUTTON_DPAD_DOWN,
    1 << 6,  //SDL_CONTROLLER_BUTTON_DPAD_LEFT,
    1 << 7,  //SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
};

int
host_joystick_count(void)
{
	return SDL_NumJoysticks();
}

int
host_joystick_open(int index)
{
	if (!SDL_IsGameController(index)) {
		return -1;
	}

	SDL_GameController *controller = SDL_GameControllerOpen(index);
	if (controller == NULL) {
		fprintf(stderr, "Could not open controller %d: %s\n", index, SDL_GetError());
		return -1;
	}

	return SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller));
}

bool
host_joystick_close(int id)
{
	SDL_GameController *controller = SDL_GameControllerFromInstanceID(id);
	if (controller == NULL) {
		fprintf(stderr, "Could not find controller from instance_id %d: %s\n", id, SDL_GetError());
		return false;
	}
	SDL_GameControllerClose(controller);
	return true;
}

uint16_t
host_sdl_pad_bits(uint8_t button)
{
	return button < SDL_CONTROLLER_BUTTON_MAX ? button_map[button] : 0;
}
