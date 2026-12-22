// The Pi host's key table: USB HID usage code, page 7, to X16 key number. SDL scancodes are the
// same codes, so a change here goes in host/sdl/keymap.c too.

#include "kernel.h"

// Usage 0x00 to 0x65. 0 is a key the X16 lacks.
static const u8 keys[] =
{
	0, 0, 0, 0,					// 00: no key and the error codes
	31, 50, 48, 33, 19, 34, 35, 36, 24,		// 04: A to I
	37, 38, 39, 52, 51, 25, 26, 17, 20,		// 0D: J to R
	32, 21, 23, 49, 18, 47, 22, 46,			// 16: S to Z
	2, 3, 4, 5, 6, 7, 8, 9, 10, 11,			// 1E: 1 to 9, 0
	43, 110, 15, 16, 61,				// 28: Return, Esc, Backspace, Tab, Space
	12, 13, 27, 28, 29,				// 2D: - = [ ] backslash
	0,						// 32: non-US #
	40, 41, 1, 53, 54, 55,				// 33: ; ' ` , . /
	30,						// 39: Caps Lock
	112, 113, 114, 115, 116, 117,			// 3A: F1 to F6
	118, 119, 120, 121, 122, 123,			// 40: F7 to F12
	0, 125, 126,					// 46: Print Screen, Scroll Lock, Pause
	75, 80, 85, 76, 81, 86,				// 49: Insert, Home, PgUp, Delete, End, PgDn
	89, 79, 84, 83,					// 4F: Right, Left, Down, Up
	90, 95, 100, 105, 106, 108,			// 53: Num Lock, keypad / * - + Enter
	93, 98, 103, 92, 97, 102, 91, 96, 101,		// 59: keypad 1 to 9
	99, 104,					// 62: keypad 0 and .
	45, 65						// 64: non-US backslash, Menu
};
static_assert(sizeof keys == 0x66, "keys needs one entry for each usage from 0x00 to 0x65");

// Usage 0xE0 to 0xE7: Ctrl, Shift, Alt and GUI, left then right.
static const u8 modifiers[] = { 58, 44, 60, 59, 64, 57, 62, 63 };

#define USAGE_INTERNATIONAL1 0x87

int
KeyNumber(u8 usage)
{
	if (usage < sizeof keys)
		return keys[usage];
	if (usage >= USAGE_MODIFIERS && usage < USAGE_MODIFIERS + sizeof modifiers)
		return modifiers[usage - USAGE_MODIFIERS];
	return usage == USAGE_INTERNATIONAL1 ? 56 : 0;
}
