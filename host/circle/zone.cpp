// The time zone of the X16's clock: timezone= and summertime= in x16bm.txt. This file calls nothing of Circle.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "zone.h"

#define MINUTE 60
#define HOUR (60 * MINUTE)
#define DAY (24 * HOUR)

enum Summer { SUMMER_OFF, SUMMER_EU, SUMMER_US };

static int zone;		// Minutes, more than 0 to the east.
static Summer summer = SUMMER_OFF;

bool
ZoneSet(const char *value)
{
	int sign = *value == '-' ? -1 : 1;
	if (*value == '-' || *value == '+')
		value++;
	size_t digits = strspn(value, "0123456789");
	int hours = atoi(value);
	int minutes = 0;
	if (digits < 1 || digits > 2)
		return false;
	value += digits;
	if (*value == ':') {
		if (strspn(value + 1, "0123456789") != 2 || value[3])
			return false;
		minutes = atoi(value + 1);
	} else if (*value) {
		return false;
	}
	if (minutes > 59 || hours * 60 + minutes > 14 * 60)
		return false;
	zone = sign * (hours * 60 + minutes);
	return true;
}

bool
SummerSet(const char *value)
{
	if (strcmp(value, "off") == 0)
		summer = SUMMER_OFF;
	else if (strcmp(value, "eu") == 0)
		summer = SUMMER_EU;
	else if (strcmp(value, "us") == 0)
		summer = SUMMER_US;
	else
		return false;
	return true;
}

// Returns the days from 1970-01-01 to the day of month 3 to 12 in year. 1970 to 2099 has no century without
// a leap day.
static uint32_t
days(uint32_t year, uint32_t month, uint32_t day)
{
	return (year - 1970) * 365 + (year - 1968) / 4 + (153 * (month - 3) + 2) / 5 + day + 58;
}

// Returns the first Sunday from the day on, in days from 1970-01-01, which is a Thursday.
static uint32_t
sunday(uint32_t year, uint32_t month, uint32_t day)
{
	uint32_t first = days(year, month, day);
	return first + (10 - first % 7) % 7;
}

// Returns true when summer time is on at utc.
static bool
is_summer(uint32_t utc)
{
	if (summer == SUMMER_OFF)
		return false;
	uint32_t year = 1970;
	while (year < 2105 && utc / DAY >= days(year, 12, 31) + 1)
		year++;
	uint32_t start, end;
	if (summer == SUMMER_EU) {
		// From 1:00 universal time on the last Sunday of March to that of October.
		start = sunday(year, 3, 25) * DAY + HOUR;
		end = sunday(year, 10, 25) * DAY + HOUR;
	} else {
		// From 2:00 on the second Sunday of March to 2:00 of summer time on the first Sunday of November.
		start = sunday(year, 3, 8) * DAY + 2 * HOUR - zone * MINUTE;
		end = sunday(year, 11, 1) * DAY + HOUR - zone * MINUTE;
	}
	return utc >= start && utc < end;
}

uint32_t
ZoneLocal(uint32_t utc, char name[ZONE_NAME_SIZE])
{
	int minutes = zone + (is_summer(utc) ? 60 : 0);
	if (name) {
		unsigned size = abs(minutes);
		char sign = minutes < 0 ? '-' : '+';
		if (!size)
			strcpy(name, "utc");
		else if (size % 60)
			snprintf(name, ZONE_NAME_SIZE, "utc%c%u:%02u", sign, size / 60 % 100, size % 60);
		else
			snprintf(name, ZONE_NAME_SIZE, "utc%c%u", sign, size / 60 % 100);
	}
	return utc + minutes * MINUTE;
}
