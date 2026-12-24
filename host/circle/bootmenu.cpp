// The boot menu: BootMenu. It lists the ROM files in the card's root and waits for a number key, or for R,
// which receives files from the PC. A card with one ROM gets no list, only the wait for R.

#include <string.h>
#include <strings.h>
#include <circle/string.h>
#include "kernel.h"
#include "host.h"

#define ROOT "SD:/"
#define ROM_EXTENSION ".ROM"
#define MAX_ROMS 9		// One for each of the keys 1 to 9.
#define NAME_SIZE 64
#define SECONDS 10
#define SECONDS_ONE_ROM 3

// USB HID usages. The keys 1 to 9 follow each other, on the main keys and on the keypad.
#define USAGE_R 0x15
#define USAGE_1 0x1E
#define USAGE_ENTER 0x28
#define USAGE_KEYPAD_ENTER 0x58
#define USAGE_KEYPAD_1 0x59

static char names[MAX_ROMS][NAME_SIZE];

// Fills names with the ROM files in the card's root and returns how many there are. A name that
// starts with a dot is left out: macOS puts such a file beside each file it copies.
static unsigned
find_roms(void)
{
	DIR dir;
	if (f_opendir(&dir, ROOT) != FR_OK)
		return 0;
	unsigned count = 0;
	FILINFO info;
	while (count < MAX_ROMS && f_readdir(&dir, &info) == FR_OK && info.fname[0]) {
		size_t length = strlen(info.fname);
		if ((info.fattrib & AM_DIR) || info.fname[0] == '.' || length >= NAME_SIZE ||
		    length <= strlen(ROM_EXTENSION) ||
		    strcasecmp(info.fname + length - strlen(ROM_EXTENSION), ROM_EXTENSION) != 0)
			continue;
		strcpy(names[count++], info.fname);
	}
	f_closedir(&dir);
	return count;
}

static void
print(CScreenDevice *screen, const char *text)
{
	screen->Write(text, strlen(text));
}

// Returns the ROM that a key picks, or 0. Enter picks rom.
static char *
picked(u8 usage, unsigned count, char *rom)
{
	if (usage == USAGE_ENTER || usage == USAGE_KEYPAD_ENTER)
		return rom;
	if (usage >= USAGE_1 && usage < USAGE_1 + count)
		return names[usage - USAGE_1];
	if (usage >= USAGE_KEYPAD_1 && usage < USAGE_KEYPAD_1 + count)
		return names[usage - USAGE_KEYPAD_1];
	return 0;
}

char *
BootMenu(CScreenDevice *screen, char *rom)
{
	unsigned count = find_roms();
	if (count == 0)
		return rom;

	CString line;
	unsigned seconds = SECONDS_ONE_ROM;
	// Both take rom and the seconds left. The escape clears the rest of the line, where the last count
	// was longer.
	const char *prompt = "\rPress R to receive files from the PC. Booting %s in %u s.\x1b[K";
	print(screen, "\n\n");
	if (count > 1) {
		seconds = SECONDS;
		prompt = "\rPress a number. Enter boots %s, and so does no key in %u s.\x1b[K";
		print(screen, "Boot which ROM?\n\n");
		for (unsigned i = 0; i < count; i++) {
			line.Format("  %u  %s\n", i + 1, names[i]);
			print(screen, line);
		}
		print(screen, "\n  R  Receive files from the PC\n\n");
	}

	uint64_t start = host_micros();
	unsigned shown = 0;
	char *choice = 0;
	while (!choice) {
		unsigned gone = (unsigned)((host_micros() - start) / 1000000);
		if (gone >= seconds) {
			choice = rom;
			break;
		}
		if (seconds - gone != shown) {
			shown = seconds - gone;
			line.Format(prompt, rom, shown);
			print(screen, line);
		}
		u8 usage = InputUsage();
		if (usage == USAGE_R)
			ReceiveFiles(screen);
		choice = picked(usage, count, rom);
	}
	line.Format("\n\nBooting %s\n", choice);
	print(screen, line);
	return choice;
}
