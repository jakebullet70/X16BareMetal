// The time zone of the X16's clock, in zone.cpp.

#ifndef ZONE_H
#define ZONE_H

#include <stdint.h>

#define ZONE_NAME_SIZE 12

// Sets the time zone from the value of timezone=: the hours, such as +2, -5 or +5:30, 14 at most. Returns false
// when the value is none, and changes nothing then.
bool ZoneSet(const char *value);

// Sets the summer time from the value of summertime=: eu, us or off. Returns false for another value, and changes
// nothing then.
bool SummerSet(const char *value);

// Returns the local time at utc. Both are seconds since 1970-01-01, and utc is before 2100. It writes the zone
// to name, such as utc+2 or utc, unless name is 0.
uint32_t ZoneLocal(uint32_t utc, char name[ZONE_NAME_SIZE]);

#endif
