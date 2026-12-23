// The Pi host's input: host_poll. It hands the USB keyboard's key changes to the core.
//
// Circle passes each keyboard report to key_report in interrupt context. The core is not
// reentrant, so key_report only queues the report, and host_poll finds the changes and calls the
// core. A report holds every key that is down, not a change.
//
// Shift+Ctrl+R resets the machine, as in host/sdl/events.c. POKE $9FB7,1 turns it off.

#include <string.h>
#include <circle/spinlock.h>
#include <circle/usb/usbkeyboard.h>
#include "kernel.h"
#include "host.h"

// In core/keyboard.c. Takes an X16 key number and ignores 0.
extern "C" void handle_keyboard(bool down, int keynum);

// In core/main.c. disable_emu_cmd_keys is true when the X16 turns the reset key off.
extern "C" void machine_reset(void);
extern "C" bool disable_emu_cmd_keys;

#define REPORT_KEYS 6
#define QUEUE_SIZE 32	// A power of 2.

// The key repeat of a held key, in microseconds.
#define REPEAT_DELAY 250000
#define REPEAT_INTERVAL 33333

// The usage in every key byte when more keys are down than a report holds.
#define USAGE_ROLLOVER 0x01

// The reset key, and the bits of the left and right modifiers in a report.
#define USAGE_R 0x15
#define CTRL_BITS 0x11
#define SHIFT_BITS 0x22

struct Report
{
	u8 modifiers;		// Bit n is the key with usage USAGE_MODIFIERS + n.
	u8 keys[REPORT_KEYS];	// A usage, or 0, in each byte.
};

static CUSBHCIDevice *usb;
static CSpinLock lock(IRQ_LEVEL);	// Guards the queue.
static Report queue[QUEUE_SIZE];
static unsigned head;	// Counts the reports put in. The index is the count modulo QUEUE_SIZE.
static unsigned tail;	// Counts the reports taken out.

static u8 repeat_usage;		// The key that repeats, or 0.
static uint64_t repeat_at;	// The host_micros time of its next repeat.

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

// Returns true when R goes down between a and b with Shift and Ctrl held.
static bool
reset_pressed(const Report &a, const Report &b)
{
	return !disable_emu_cmd_keys && (b.modifiers & CTRL_BITS) && (b.modifiers & SHIFT_BITS) &&
		memchr(b.keys, USAGE_R, REPORT_KEYS) && !memchr(a.keys, USAGE_R, REPORT_KEYS);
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

bool
host_poll(void)
{
	static Report held;	// The last report the core got.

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
	}

	Report r;
	while (next_report(&r)) {
		// Modifiers first, so a key pressed in the same report gets them.
		for (unsigned i = 0; i < 8; i++)
			if ((r.modifiers ^ held.modifiers) & 1 << i)
				handle_keyboard(r.modifiers >> i & 1, KeyNumber(USAGE_MODIFIERS + i));
		send_missing(held, r, false);
		if (reset_pressed(held, r)) {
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
	return true;
}
