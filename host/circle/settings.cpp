// The settings in x16bm.txt on the card: one name=value on a line. A line that starts with # and an
// empty line do nothing. To add a setting, give it a variable, a case in set and lines in x16bm.txt.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <circle/logger.h>
#include "kernel.h"
#include "zone.h"

#define SETTINGS_PATH "x16bm.txt"
#define DEFAULT_ROM "6502DOS.ROM"
#define DEFAULT_CARD "6502DOS.IMG"
#define VALUE_SIZE 128
#define ROM_CARD "card."
#define MAX_ROM_CARDS 9		// One for each ROM that the boot menu lists.

// The X16's fastest CPU clock, in MHz.
//
// Trap: the emulated SD card is busy for 0.8 CPU cycles a byte for each MHz. The stock ROM's fast read loop
// takes a byte every 9 cycles and does not check. Above 11 MHz it gets wrong bytes, and a write after that
// can spoil the X16's card image.
#define MAX_SPEED 10

static const char from[] = "settings";

static char rom[VALUE_SIZE] = DEFAULT_ROM;
static char card[VALUE_SIZE] = DEFAULT_CARD;
static char sound[] = "hdmi";		// Or jack, which is as long.
static char speed[3] = "8";		// In MHz, two digits at most.
static bool network;

// The ROMs with a card image of their own, from lines such as card.X16.ROM=GAMES.IMG.
static struct {
	char rom[VALUE_SIZE];
	char card[VALUE_SIZE];
} rom_cards[MAX_ROM_CARDS];
static unsigned rom_card_count;

// The stock ROM's keyboard layouts, by the names that KEYMAP takes, in the order of the ROM's table. The core's
// list, keymaps in core/main.c, has the same order.
static const char *const keyboards[] = {
	"ABC/X16", "EN-US/INT", "EN-GB", "SV-SE", "DE-DE", "DA-DK", "IT-IT",
	"PL-PL", "NB-NO", "HU-HU", "ES-ES", "FI-FI", "PT-BR", "CS-CZ",
	"JA-JP", "FR-FR", "DE-CH", "EN-US/DVO", "ET-EE", "FR-BE", "EN-CA",
	"IS-IS", "PT-PT", "HR-HR", "SK-SK", "SL-SI", "LV-LV", "LT-LT",
};
static unsigned keyboard;		// A place in keyboards.

// Removes the spaces and line ends around text.
static char *
trim(char *text)
{
	static const char blank[] = " \t\r\n";
	text += strspn(text, blank);
	size_t length = strlen(text);
	while (length && strchr(blank, text[length - 1]))
		text[--length] = 0;
	return text;
}

// Returns true when value is a whole number from 1 to MAX_SPEED.
static bool
is_speed(const char *value)
{
	char *end;
	long number = strtol(value, &end, 10);
	return !*end && number >= 1 && number <= MAX_SPEED;
}

// Returns the place of name in rom_cards, or rom_card_count when it is not there. Upper and lower case are
// the same, as on the card.
static unsigned
find_rom_card(const char *name)
{
	unsigned i = 0;
	while (i < rom_card_count && strcasecmp(rom_cards[i].rom, name) != 0)
		i++;
	return i;
}

// Gives the ROM called name its own card image. Returns false when it cannot.
static bool
set_rom_card(const char *name, const char *value)
{
	unsigned i = find_rom_card(name);
	if (!*name || strlen(name) >= VALUE_SIZE || !*value || strlen(value) >= VALUE_SIZE || i == MAX_ROM_CARDS)
		return false;
	strcpy(rom_cards[i].rom, name);
	strcpy(rom_cards[i].card, value);
	if (i == rom_card_count)
		rom_card_count++;
	return true;
}

// Picks the keyboard layout called name. Returns false when there is none.
static bool
set_keyboard(const char *name)
{
	for (unsigned i = 0; i < sizeof keyboards / sizeof *keyboards; i++) {
		if (strcasecmp(keyboards[i], name) == 0) {
			keyboard = i;
			return true;
		}
	}
	return false;
}

static void
set(const char *name, const char *value)
{
	if (strcmp(name, "rom") == 0 && *value && strlen(value) < sizeof rom)
		strcpy(rom, value);
	else if (strcmp(name, "card") == 0 && *value && strlen(value) < sizeof card)
		strcpy(card, value);
	else if (strncmp(name, ROM_CARD, strlen(ROM_CARD)) == 0 && set_rom_card(name + strlen(ROM_CARD), value))
		return;
	else if (strcmp(name, "sound") == 0 && (strcmp(value, "hdmi") == 0 || strcmp(value, "jack") == 0))
		strcpy(sound, value);
	else if (strcmp(name, "speed") == 0 && strlen(value) < sizeof speed && is_speed(value))
		strcpy(speed, value);
	else if (strcmp(name, "keyboard") == 0 && set_keyboard(value))
		return;
	else if (strcmp(name, "network") == 0 && (strcmp(value, "on") == 0 || strcmp(value, "off") == 0))
		network = strcmp(value, "on") == 0;
	else if (strcmp(name, "timezone") == 0 && ZoneSet(value))
		return;
	else if (strcmp(name, "summertime") == 0 && SummerSet(value))
		return;
	else
		CLogger::Get()->Write(from, LogWarning, "%s: cannot use %s=%s", SETTINGS_PATH, name,
			value);
}

// Puts the path normal in path, which holds VALUE_SIZE bytes, when the file in path does not open.
static void
fall_back(char *path, const char *normal)
{
	FILE *f = fopen(path, "rb");
	if (f) {
		fclose(f);
		return;
	}
	CLogger::Get()->Write(from, LogError, "Cannot open %s; using %s", path, normal);
	strcpy(path, normal);
}

void
SettingsLoad(void)
{
	FILE *f = fopen(SETTINGS_PATH, "r");
	if (!f) {
		CLogger::Get()->Write(from, LogNotice, "No %s", SETTINGS_PATH);
		return;
	}
	char line[256];
	while (fgets(line, sizeof line, f)) {
		char *name = trim(line);
		if (!*name || *name == '#')
			continue;
		char *value = strchr(name, '=');
		if (value)
			*value++ = 0;
		else
			value = name + strlen(name);
		set(trim(name), trim(value));
	}
	fclose(f);

	// The core ends when its ROM does not open, and runs with no card when the image does not.
	fall_back(rom, DEFAULT_ROM);
	fall_back(card, DEFAULT_CARD);
	for (unsigned i = 0; i < rom_card_count; i++)
		fall_back(rom_cards[i].card, card);
}

char *
SettingRom(void)
{
	return rom;
}

char *
SettingCard(const char *rom)
{
	unsigned i = find_rom_card(rom);
	return i < rom_card_count ? rom_cards[i].card : card;
}

char *
SettingSound(void)
{
	return sound;
}

char *
SettingSpeed(void)
{
	return speed;
}

unsigned
SettingKeyboard(void)
{
	return keyboard;
}

bool
SettingNetwork(void)
{
	return network;
}
