// The Pi host's game controllers: PadsFind, PadsSend, host_joystick_count, host_joystick_open and
// host_joystick_close. They hand the USB gamepads to the core.
//
// Circle names the buttons of some pads, such as an Xbox pad. On any other pad it numbers them in the
// pad's own order. A Layout here says which of them press which button of the X16's pad. The hat and
// the left stick both work as the X16's D-pad.

#include <circle/devicenameservice.h>
#include <circle/macros.h>
#include <circle/usb/usbdevice.h>
#include <circle/usb/usbgamepad.h>
#include "kernel.h"
#include "host.h"

// In core/joystick.c. The id is the pad's index here. The bits are the X16's buttons, in the order of
// a Layout.
extern "C" void joystick_add(int index);
extern "C" void joystick_remove(int id);
extern "C" void joystick_button_down(int id, uint16_t bits);
extern "C" void joystick_button_up(int id, uint16_t bits);

#define MAX_PADS 2	// The ports that core/main.c turns on.

// The bits of the X16's D-pad.
#define UP 0x10
#define DOWN 0x20
#define LEFT 0x40
#define RIGHT 0x80

// For each of the X16's buttons, the bits of Circle's button mask that press it. The order is B, Y,
// SELECT, START, up, down, left, right, A, X, L, R.
#define X16_BUTTONS 12
typedef unsigned Layout[X16_BUTTONS];

// The pads whose buttons Circle names, by place. Circle's A is the lowest of the four, which is B on
// the X16's pad.
static const Layout by_place = {
	GamePadButtonA, GamePadButtonX, GamePadButtonSelect, GamePadButtonStart,
	GamePadButtonUp, GamePadButtonDown, GamePadButtonLeft, GamePadButtonRight,
	GamePadButtonB, GamePadButtonY, GamePadButtonLB, GamePadButtonRB
};

// The Switch Pro pad, by letter. Its letters are in the same places as the X16's.
static const Layout by_letter = {
	GamePadButtonB, GamePadButtonY, GamePadButtonMinus, GamePadButtonPlus,
	GamePadButtonUp, GamePadButtonDown, GamePadButtonLeft, GamePadButtonRight,
	GamePadButtonA, GamePadButtonX, GamePadButtonLB, GamePadButtonRB
};

// The pads whose buttons Circle numbers, by USB vendor and product. BIT(n) is button n. A pad with no row
// of its own gets the last one, the most common order in SDL's list of pads.
static const struct
{
	u16 vendor, product;
	Layout layout;
}
numbered[] = {
	// A SNES-style pad that calls itself "usb gamepad".
	{0x0810, 0xE501, {BIT(2), BIT(3), BIT(8), BIT(9), 0, 0, 0, 0, BIT(1), BIT(0), BIT(4), BIT(6)}},
	{0, 0, {BIT(1), BIT(0), BIT(8), BIT(9), 0, 0, 0, 0, BIT(2), BIT(3), BIT(4), BIT(5)}}
};

struct Pad
{
	CUSBGamePadDevice *device;	// 0 when there is no pad.
	const unsigned *layout;
	volatile u16 down;		// The X16's buttons that are down.
};
static Pad pads[MAX_PADS];

// Returns low in the lowest quarter of an axis, high in the highest and 0 between them.
static u16
axis_bits(int value, int minimum, int maximum, u16 low, u16 high)
{
	// Trap: Circle reads a maximum of 255 as -1 when the pad gives it in one byte.
	if (maximum < minimum)
		maximum = 255;
	int quarter = (maximum - minimum) / 4;
	return value < minimum + quarter ? low : value > maximum - quarter ? high : 0;
}

// Finds the X16's buttons in a pad's report. Runs in interrupt context.
static void
pad_report(unsigned index, const TGamePadState *state)
{
	// A hat counts clockwise from up. A value past 7 is its center.
	static const u16 hat[8] = {
		UP, UP | RIGHT, RIGHT, RIGHT | DOWN, DOWN, DOWN | LEFT, LEFT, LEFT | UP
	};

	u16 down = 0;
	for (unsigned i = 0; i < X16_BUTTONS; i++)
		if (state->buttons & pads[index].layout[i])
			down |= 1 << i;
	if (state->nhats > 0 && (unsigned)state->hats[0] < 8)
		down |= hat[state->hats[0]];
	if (state->naxes >= 2)
		down |= axis_bits(state->axes[0].value, state->axes[0].minimum, state->axes[0].maximum,
				  LEFT, RIGHT) |
			axis_bits(state->axes[1].value, state->axes[1].minimum, state->axes[1].maximum,
				  UP, DOWN);
	pads[index].down = down;
}

// Drops a pad that is unplugged. UpdatePlugAndPlay calls it.
static void
pad_gone(CDevice *, void *context)
{
	Pad *pad = (Pad *)context;
	pad->device = 0;
	pad->down = 0;
}

static const unsigned *
layout_of(CUSBGamePadDevice *device)
{
	unsigned properties = device->GetProperties();
	if (properties & GamePadPropertyHasAlternativeMapping)
		return by_letter;
	if (properties & GamePadPropertyIsKnown)
		return by_place;

	const TUSBDeviceDescriptor *id = device->GetDevice()->GetDeviceDescriptor();
	unsigned i = 0;
	while (numbered[i].vendor &&
	       (numbered[i].vendor != id->idVendor || numbered[i].product != id->idProduct))
		i++;
	return numbered[i].layout;
}

void
PadsFind(void)
{
	for (unsigned i = 0; i < MAX_PADS; i++) {
		if (pads[i].device)
			continue;
		// Circle numbers the pads from 1 and gives a new one the lowest number that is free.
		CUSBGamePadDevice *device =
			(CUSBGamePadDevice *)CDeviceNameService::Get()->GetDevice("upad", i + 1, FALSE);
		if (!device)
			continue;
		pads[i].device = device;
		pads[i].layout = layout_of(device);
		device->RegisterRemovedHandler(pad_gone, &pads[i]);
		device->RegisterStatusHandler(pad_report);
	}
}

void
PadsSend(void)
{
	static bool added[MAX_PADS];	// The core has the pad.

	for (int i = 0; i < MAX_PADS; i++) {
		bool present = pads[i].device != 0;
		if (present && !added[i])
			joystick_add(i);
		else if (!present && added[i])
			joystick_remove(i);
		added[i] = present;

		u16 down = pads[i].down;
		joystick_button_down(i, down);
		joystick_button_up(i, ~down);
	}
}

// Returns 0. PadsSend adds each pad.
int
host_joystick_count(void)
{
	return 0;
}

// PadsSend passes only a pad that is there.
int
host_joystick_open(int index)
{
	return index;
}

bool
host_joystick_close(int id)
{
	(void)id;
	return true;
}
