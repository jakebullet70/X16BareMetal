// The Pi host's input: host_poll. It hands the USB keyboard's key changes and the USB mouse to the
// core. joystick.cpp does the same for the gamepads.
//
// Circle passes each keyboard report to key_report in interrupt context. The core is not
// reentrant, so key_report only queues the report, and host_poll finds the changes and calls the
// core. A report holds every key that is down, not a change.
//
// mouse_report adds up the mouse's movement in interrupt context, and host_poll passes the sum on.
//
// InputUsage reads the keyboard for the boot menu, before the core runs.
//
// Shift+Ctrl+R resets the machine, as in host/sdl/events.c. Shift+Ctrl+Escape ends the core, and the kernel
// then restarts the Pi. POKE $9FB7,1 turns both off. The X16's hard reboot, I2CPOKE $42,1,1, restarts the Pi
// too. After the X16 powers off, InputWaitRestart takes Shift+Ctrl+Escape.

#include <string.h>
#include <circle/input/mouse.h>
#include <circle/spinlock.h>
#include <circle/usb/usbkeyboard.h>
#include "kernel.h"
#include "host.h"

// In core/keyboard.c. Takes an X16 key number and ignores 0.
extern "C" void handle_keyboard(bool down, int keynum);

// In core/i2c.c. The buttons are 0 left, 1 right and 2 middle, the bit numbers of Circle's buttons.
// A positive y moves down, and a positive wheel is a turn away from the user. mouse_send_state
// queues one packet for the X16.
extern "C" void mouse_button_down(int num);
extern "C" void mouse_button_up(int num);
extern "C" void mouse_move(int x, int y);
extern "C" void mouse_set_wheel(int8_t y);
extern "C" void mouse_send_state(void);

// In core/main.c. disable_emu_cmd_keys is true when the X16 turns the reset and restart keys off.
extern "C" void machine_reset(void);
extern "C" bool disable_emu_cmd_keys;

#define REPORT_KEYS 6
#define QUEUE_SIZE 32	// A power of 2.

// The key repeat of a held key, in microseconds.
#define REPEAT_DELAY 250000
#define REPEAT_INTERVAL 33333

// The usage in every key byte when more keys are down than a report holds.
#define USAGE_ROLLOVER 0x01

// The reset key and the restart key, and the bits of the left and right modifiers in a report.
#define USAGE_R 0x15
#define USAGE_ESCAPE 0x29
#define CTRL_BITS 0x11
#define SHIFT_BITS 0x22

struct Report
{
	u8 modifiers;		// Bit n is the key with usage USAGE_MODIFIERS + n.
	u8 keys[REPORT_KEYS];	// A usage, or 0, in each byte.
};

static CUSBHCIDevice *usb;
static CSpinLock lock(IRQ_LEVEL);	// Guards the queue and mouse_now.
static Report queue[QUEUE_SIZE];
static unsigned head;	// Counts the reports put in. The index is the count modulo QUEUE_SIZE.
static unsigned tail;	// Counts the reports taken out.

#define MOUSE_BUTTONS 3

struct Mouse
{
	unsigned buttons;	// Bit n is button n.
	int x, y, wheel;	// The movement since host_poll last took it.
	bool changed;		// A report came since then.
};
static Mouse mouse_now;
static CMouseDevice *mouse;	// 0 when there is no mouse.

static u8 repeat_usage;		// The key that repeats, or 0.
static uint64_t repeat_at;	// The host_micros time of its next repeat.

static bool restart;		// The core has to end, for a restart of the Pi.

void
InputAttach(CUSBHCIDevice *u)
{
	usb = u;
}

// Queues a report that differs from the last. A full queue drops its oldest report; the next one
// still holds the full state, so no key sticks. Runs in interrupt context.
static void
key_report(unsigned char modifiers, const unsigned char keys[REPORT_KEYS], void *)
{
	static Report last;

	if (keys[0] == USAGE_ROLLOVER)
		return;
	Report r;
	r.modifiers = modifiers;
	memcpy(r.keys, keys, REPORT_KEYS);
	if (memcmp(&r, &last, sizeof r) == 0)
		return;
	last = r;

	lock.Acquire();
	if (head - tail == QUEUE_SIZE)
		tail++;
	queue[head++ % QUEUE_SIZE] = r;
	lock.Release();
}

// Adds a mouse report to mouse_now. Runs in interrupt context.
static void
mouse_report(unsigned buttons, int x, int y, int wheel, void *)
{
	lock.Acquire();
	mouse_now.buttons = buttons;
	mouse_now.x += x;
	mouse_now.y += y;
	mouse_now.wheel += wheel;
	mouse_now.changed = true;
	lock.Release();
}

// Lets go of every button when the mouse is unplugged. UpdatePlugAndPlay calls it.
static void
mouse_gone(CDevice *, void *)
{
	mouse = 0;
	mouse_report(0, 0, 0, 0, 0);
}

// Passes the mouse's changes since the last call to the core, as one packet.
static void
send_mouse(void)
{
	static unsigned held;	// The buttons the core got last.

	lock.Acquire();
	Mouse m = mouse_now;
	mouse_now.x = mouse_now.y = mouse_now.wheel = 0;
	mouse_now.changed = false;
	lock.Release();
	if (!m.changed)
		return;

	for (int i = 0; i < MOUSE_BUTTONS; i++)
		if ((m.buttons ^ held) & 1 << i) {
			if (m.buttons & 1 << i)
				mouse_button_down(i);
			else
				mouse_button_up(i);
		}
	held = m.buttons;
	mouse_move(m.x, m.y);
	if (m.wheel)
		mouse_set_wheel(m.wheel > 127 ? 127 : m.wheel < -127 ? -127 : m.wheel);
	mouse_send_state();
}

// Takes the oldest report. Returns false when the queue is empty.
static bool
next_report(Report *r)
{
	lock.Acquire();
	bool found = head != tail;
	if (found)
		*r = queue[tail++ % QUEUE_SIZE];
	lock.Release();
	return found;
}

// Calls the core for each key that is in a and not in b.
static void
send_missing(const Report &a, const Report &b, bool down)
{
	for (unsigned i = 0; i < REPORT_KEYS; i++)
		if (a.keys[i] && !memchr(b.keys, a.keys[i], REPORT_KEYS))
			handle_keyboard(down, KeyNumber(a.keys[i]));
}

// Returns true when the key goes down between a and b with Shift and Ctrl held.
static bool
command_pressed(const Report &a, const Report &b, u8 usage)
{
	return !disable_emu_cmd_keys && (b.modifiers & CTRL_BITS) && (b.modifiers & SHIFT_BITS) &&
		memchr(b.keys, usage, REPORT_KEYS) && !memchr(a.keys, usage, REPORT_KEYS);
}

// Sets the key that repeats after the core got the change from a to b. The last key down repeats
// until it goes up or another key goes down. A modifier does not repeat, and one that goes down
// stops the repeat.
static void
set_repeat(const Report &a, const Report &b)
{
	if ((b.modifiers & ~a.modifiers) || !memchr(b.keys, repeat_usage, REPORT_KEYS))
		repeat_usage = 0;
	for (unsigned i = 0; i < REPORT_KEYS; i++)
		if (b.keys[i] && !memchr(a.keys, b.keys[i], REPORT_KEYS)) {
			repeat_usage = b.keys[i];
			repeat_at = host_micros() + REPEAT_DELAY;
		}
}

// Sends the held key again when its time has come, at most once a call.
static void
send_repeat(void)
{
	uint64_t now = host_micros();
	if (!repeat_usage || now < repeat_at)
		return;
	handle_keyboard(true, KeyNumber(repeat_usage));
	repeat_at += REPEAT_INTERVAL;
	if (repeat_at <= now)
		repeat_at = now + REPEAT_INTERVAL;
}

// Finds the keyboard, the mouse and the gamepads after a device comes or goes.
static void
find_devices(void)
{
	// True after a device comes or goes, and on the first call. The keyboard found at boot is
	// there by then.
	if (usb && usb->UpdatePlugAndPlay()) {
		CUSBKeyboardDevice *keyboard =
			(CUSBKeyboardDevice *)CDeviceNameService::Get()->GetDevice("ukbd1", FALSE);
		// Trap: the overload without the last argument sets its handler before the address
		// that handler calls, so a report between the two calls address 0.
		if (keyboard) {
			keyboard->RegisterKeyStatusHandlerRaw(key_report, FALSE, 0);
		} else {
			// The keyboard is gone. An empty report lets go of every key.
			static const unsigned char none[REPORT_KEYS] = {0};
			key_report(0, none, 0);
		}

		// Trap: Circle takes a mouse's handler once and asserts on a second call, so a mouse
		// that is still there is left alone. The overload without the last argument has the
		// keyboard's trap too.
		if (!mouse) {
			mouse = (CMouseDevice *)CDeviceNameService::Get()->GetDevice("mouse1", FALSE);
			if (mouse) {
				mouse->RegisterRemovedHandler(mouse_gone);
				mouse->RegisterStatusHandler(mouse_report, 0);
			}
		}

		PadsFind();
	}
}

u8
InputUsage(void)
{
	static Report before;

	find_devices();
	Report r;
	while (next_report(&r)) {
		u8 usage = 0;
		for (unsigned i = 0; i < REPORT_KEYS && !usage; i++)
			if (r.keys[i] && !memchr(before.keys, r.keys[i], REPORT_KEYS))
				usage = r.keys[i];
		before = r;
		if (usage)
			return usage;
	}
	return 0;
}

bool
InputRestart(void)
{
	return restart;
}

void
InputWaitRestart(void)
{
	Report held = {};

	disable_emu_cmd_keys = false;
	for (;;) {
		find_devices();
		Report r;
		while (next_report(&r)) {
			if (command_pressed(held, r, USAGE_ESCAPE))
				return;
			held = r;
		}
		CTimer::SimpleMsDelay(10);
	}
}

bool
host_reboot(void)
{
	restart = true;
	return true;
}

bool
host_poll(void)
{
	static Report held;	// The last report the core got.

	if (restart)
		return false;
	find_devices();
	Report r;
	while (next_report(&r)) {
		if (command_pressed(held, r, USAGE_ESCAPE)) {
			host_reboot();
			return false;
		}
		// Modifiers first, so a key pressed in the same report gets them.
		for (unsigned i = 0; i < 8; i++)
			if ((r.modifiers ^ held.modifiers) & 1 << i)
				handle_keyboard(r.modifiers >> i & 1, KeyNumber(USAGE_MODIFIERS + i));
		send_missing(held, r, false);
		if (command_pressed(held, r, USAGE_R)) {
			// The core does not get the R, and a held R does not reset again.
			repeat_usage = 0;
			machine_reset();
		} else {
			send_missing(r, held, true);
			set_repeat(held, r);
		}
		held = r;
	}
	send_repeat();
	send_mouse();
	PadsSend();
	ClockPoll();
	return true;
}
