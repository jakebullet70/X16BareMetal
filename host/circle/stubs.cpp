// The Pi host's calls that do nothing yet. PLAN phase 4 replaces host_init and host_shutdown,
// and phase 9 the game controller calls. The Pi has no mouse pointer of its own to grab, show or hide.

#include "host.h"

bool
host_start(void)
{
	return true;
}

void
host_stop(void)
{
}

bool
host_init(void)
{
	return true;
}

void
host_shutdown(void)
{
}

void
host_mouse_grab(bool grab, bool keys)
{
	(void)grab;
	(void)keys;
}

void
host_cursor(bool show)
{
	(void)show;
}

// Logs message and answers no.
bool
host_ask_reset(const char *message)
{
	host_log(message);
	return false;
}

int
host_joystick_count(void)
{
	return 0;
}

int
host_joystick_open(int index)
{
	(void)index;
	return -1;
}

bool
host_joystick_close(int id)
{
	(void)id;
	return false;
}
