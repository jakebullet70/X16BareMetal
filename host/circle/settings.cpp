// The settings in x16bm.txt on the card: one name=value on a line. A line that starts with # and an
// empty line do nothing. To add a setting, give it a variable, a case in set and lines in x16bm.txt.

#include <stdio.h>
#include <string.h>
#include <circle/logger.h>
#include "kernel.h"

#define SETTINGS_PATH "x16bm.txt"
#define DEFAULT_ROM "6502DOS.ROM"
#define VALUE_SIZE 128

static const char from[] = "settings";

static char rom[VALUE_SIZE] = DEFAULT_ROM;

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
	else
		CLogger::Get()->Write(from, LogWarning, "%s: cannot use %s=%s", SETTINGS_PATH, name,
			value);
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

	// The core ends when its ROM does not open, so a wrong name falls back here.
	f = fopen(rom, "rb");
	if (f) {
		fclose(f);
	} else {
		CLogger::Get()->Write(from, LogError, "Cannot open %s; using %s", rom, DEFAULT_ROM);
		strcpy(rom, DEFAULT_ROM);
	}
}

char *
SettingRom(void)
{
	return rom;
}
