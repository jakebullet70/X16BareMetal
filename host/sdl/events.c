// The SDL host's input: host_poll. It hands keys, the mouse and pads to the core.
// The emulator command keys are gone. Shift+Ctrl+R resets the machine; -noemucmdkeys and
// POKE $9FB7,1 turn it off. Ctrl is Cmd on the Mac.

#include <stdbool.h>
#include <stdint.h>
#include <SDL.h>
#include "glue.h"
#include "host.h"
#include "host_sdl.h"
#include "i2c.h"
#include "joystick.h"
#include "keyboard.h"

#ifdef __APPLE__
#define LSHORTCUT_KEY SDL_SCANCODE_LGUI
#define RSHORTCUT_KEY SDL_SCANCODE_RGUI
#else
#define LSHORTCUT_KEY SDL_SCANCODE_LCTRL
#define RSHORTCUT_KEY SDL_SCANCODE_RCTRL
#endif

static bool cmd_down = false;

// Maps an SDL mouse button to the core's number: 0 left, 1 right, 2 middle. Returns -1 for others.
static int
mouse_button(uint8_t button)
{
	switch (button) {
		case SDL_BUTTON_LEFT:
			return 0;
		case SDL_BUTTON_RIGHT:
			return 1;
		case SDL_BUTTON_MIDDLE:
			return 2;
	}
	return -1;
}

static void
key_down(const SDL_KeyboardEvent *key)
{
	bool is_cmd = key->keysym.scancode == LSHORTCUT_KEY || key->keysym.scancode == RSHORTCUT_KEY;
	if (cmd_down && (key->keysym.mod & KMOD_SHIFT) && !disable_emu_cmd_keys &&
	    key->keysym.sym == SDLK_r) {
		machine_reset();
		return;
	}
	if (is_cmd) {
		cmd_down = true;
	}
	handle_keyboard(true, host_sdl_keynum(key->keysym.scancode));
}

static void
key_up(const SDL_KeyboardEvent *key)
{
	if (key->keysym.scancode == LSHORTCUT_KEY || key->keysym.scancode == RSHORTCUT_KEY) {
		cmd_down = false;
	}
	handle_keyboard(false, host_sdl_keynum(key->keysym.scancode));
}

bool
host_poll(void)
{
	static int mouse_x;
	static int mouse_y;
	bool mouse_changed = false;
	SDL_Event event;
	int num;

	while (SDL_PollEvent(&event)) {
		switch (event.type) {
			case SDL_QUIT:
				return false;
			case SDL_KEYDOWN:
				key_down(&event.key);
				break;
			case SDL_KEYUP:
				key_up(&event.key);
				break;
			case SDL_MOUSEBUTTONDOWN:
				num = mouse_button(event.button.button);
				if (num >= 0) {
					mouse_button_down(num);
					mouse_changed = true;
				}
				break;
			case SDL_MOUSEBUTTONUP:
				num = mouse_button(event.button.button);
				if (num >= 0) {
					mouse_button_up(num);
					mouse_changed = true;
				}
				break;
			case SDL_MOUSEMOTION:
				if (mouse_grabbed) {
					mouse_move(event.motion.xrel, event.motion.yrel);
				} else {
					mouse_move(event.motion.x - mouse_x, event.motion.y - mouse_y);
				}
				mouse_x = event.motion.x;
				mouse_y = event.motion.y;
				mouse_changed = true;
				break;
			case SDL_MOUSEWHEEL:
				mouse_set_wheel(event.wheel.y);
				mouse_changed = true;
				break;
			case SDL_JOYDEVICEADDED:
				joystick_add(event.jdevice.which);
				break;
			case SDL_JOYDEVICEREMOVED:
				joystick_remove(event.jdevice.which);
				break;
			case SDL_CONTROLLERBUTTONDOWN:
				joystick_button_down(event.cbutton.which, host_sdl_pad_bits(event.cbutton.button));
				break;
			case SDL_CONTROLLERBUTTONUP:
				joystick_button_up(event.cbutton.which, host_sdl_pad_bits(event.cbutton.button));
				break;
		}
	}
	if (mouse_changed) {
		mouse_send_state();
	}
	return true;
}

// The PC does not restart.
bool
host_reboot(void)
{
	return false;
}
