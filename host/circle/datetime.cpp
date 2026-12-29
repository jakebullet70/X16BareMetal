// The X16's clock across a power cut. The Pi has no clock battery, so CLOCK.TXT on the card holds
// the time, as in 2026-12-23 08:30:00. ClockLoad starts Circle's clock from it. The core's rtc_init
// then starts the X16's clock from Circle's. ClockPoll and ClockSave write the X16's clock back.
// The time the Pi is off is lost. With network=on, ClockPoll sets both clocks when the time server has given the time.
//
// CLOCK.TXT and the two clocks hold local time.
//
// The file is one sector long and is written in place, so a save changes nothing else on the card.

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <circle/logger.h>
#include <circle/timer.h>
#include "kernel.h"
#include "host.h"
#include "zone.h"

// In core/rtc.c. rtc_changed is true after the X16 sets its clock.
extern "C" bool rtc_changed;
extern "C" void rtc_get(struct tm *tm);
extern "C" void rtc_set(const struct tm *tm);

#define CLOCK_PATH "CLOCK.TXT"
#define CLOCK_SIZE 512

// In microseconds. A write to the card can hold up the sound, so saves are far apart. SETTLE lets
// the X16 finish setting the date and the time, one register at a time.
#define SAVE_INTERVAL 600000000ULL
#define SETTLE 1000000ULL

static const char from[] = "clock";

static struct host_file *file;	// Open while the X16 runs; 0 when the clock cannot be saved.
static uint64_t save_at;	// The host_micros time of the next save.

// Writes tm to the start of f. Returns false on failure.
static bool
write_time(struct host_file *f, const struct tm *tm)
{
	char text[CLOCK_SIZE + 1];
	int length = snprintf(text, sizeof text, "%04d-%02d-%02d %02d:%02d:%02d", tm->tm_year + 1900,
		tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min, tm->tm_sec);
	memset(text + length, ' ', CLOCK_SIZE - length);
	memcpy(text + CLOCK_SIZE - 2, "\r\n", 2);
	return host_file_seek(f, 0) == 0 && host_file_write(f, text, CLOCK_SIZE) == CLOCK_SIZE;
}

// Reads a time from text. Returns false when it is not a date and time from 2000 to 2099.
static bool
read_time(const char *text, struct tm *tm)
{
	memset(tm, 0, sizeof *tm);
	if (sscanf(text, "%d-%d-%d %d:%d:%d", &tm->tm_year, &tm->tm_mon, &tm->tm_mday, &tm->tm_hour,
	    &tm->tm_min, &tm->tm_sec) != 6)
		return false;
	tm->tm_year -= 1900;
	tm->tm_mon--;
	return tm->tm_year >= 100 && tm->tm_year < 200 && tm->tm_mon >= 0 && tm->tm_mon < 12 &&
		tm->tm_mday >= 1 && tm->tm_mday <= 31 && tm->tm_hour >= 0 && tm->tm_hour < 24 &&
		tm->tm_min >= 0 && tm->tm_min < 60 && tm->tm_sec >= 0 && tm->tm_sec < 60;
}

void
ClockLoad(void)
{
	char text[CLOCK_SIZE + 1] = "";
	uint64_t size = 0;
	struct host_file *f = host_file_open(CLOCK_PATH, "rb");
	if (f) {
		size = host_file_read(f, text, CLOCK_SIZE);
		host_file_close(f);
	}

	struct tm tm;
	bool valid = read_time(text, &tm);
	if (!valid)
		read_time("2026-01-01 00:00:00", &tm);
	// No time zone is set, so mktime takes tm as universal time.
	CTimer::Get()->SetTime((unsigned)mktime(&tm), FALSE);
	CLogger::Get()->Write(from, LogNotice, valid ? "Clock set from %s" : "No time in %s",
		CLOCK_PATH);

	// A file edited on the PC can be shorter. It gets its full size here, once.
	if (!valid || size != CLOCK_SIZE) {
		f = host_file_open(CLOCK_PATH, "wb");
		if (f) {
			write_time(f, &tm);
			host_file_close(f);
		}
	}
	file = host_file_open(CLOCK_PATH, "r+b");
	if (!file)
		CLogger::Get()->Write(from, LogError, "Cannot write %s", CLOCK_PATH);
	save_at = host_micros() + SAVE_INTERVAL;
}

static void
save(void)
{
	struct tm tm;
	rtc_get(&tm);
	if (file)
		write_time(file, &tm);
	save_at = host_micros() + SAVE_INTERVAL;
}

// Sets Circle's clock and the X16's from the time server's time. Returns false while there is none.
static bool
set_from_network(void)
{
	uint32_t utc = NetworkTime();
	if (!utc)
		return false;
	char zone[ZONE_NAME_SIZE];
	time_t local = ZoneLocal(utc, zone);
	struct tm tm;
	gmtime_r(&local, &tm);
	CTimer::Get()->SetTime((unsigned)local, FALSE);
	rtc_set(&tm);
	CLogger::Get()->Write(from, LogNotice, "Clock set to %04d-%02d-%02d %02d:%02d:%02d %s", tm.tm_year + 1900,
		tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec, zone);
	return true;
}

void
ClockPoll(void)
{
	static bool from_network;	// The time server's time is in the clocks.

	uint64_t now = host_micros();
	if (!from_network && set_from_network()) {
		from_network = true;
		save_at = now + SETTLE;
	}
	if (rtc_changed) {
		rtc_changed = false;
		save_at = now + SETTLE;
	}
	if (now >= save_at)
		save();
}

void
ClockSave(void)
{
	if (!file)
		return;
	save();
	host_file_close(file);
	file = 0;
}
