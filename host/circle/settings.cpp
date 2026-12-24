// The settings in x16bm.txt on the card: one name=value on a line. A line that starts with # and an
// empty line do nothing. To add a setting, give it a variable, a case in set and lines in x16bm.txt.

#include <stdio.h>
#include <string.h>
#include <circle/logger.h>
#include "kernel.h"

#define SETTINGS_PATH "x16bm.txt"
#define DEFAULT_ROM "6502DOS.ROM"
#define DEFAULT_CARD "SD.IMG"
#define VALUE_SIZE 128

static const char from[] = "settings";

static char rom[VALUE_SIZE] = DEFAULT_ROM;
static char card[VALUE_SIZE] = DEFAULT_CARD;
static char sound[] = "hdmi";		// Or jack, which is as long.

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

static void
set(const char *name, const char *value)
{
	if (strcmp(name, "rom") == 0 && *value && strlen(value) < sizeof rom)
		strcpy(rom, value);
	else if (strcmp(name, "card") == 0 && *value && strlen(value) < sizeof card)
		strcpy(card, value);
	else if (strcmp(name, "sound") == 0 && (strcmp(value, "hdmi") == 0 || strcmp(value, "jack") == 0))
		strcpy(sound, value);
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
}

char *
SettingRom(void)
{
	return rom;
}

char *
SettingCard(void)
{
	return card;
}

char *
SettingSound(void)
{
	return sound;
}
