// The Pi host's file calls: host_file_open, host_file_read, host_file_write, host_file_seek,
// host_file_size and host_file_close, over newlib's stdio. newlib reaches the card through FatFs.
//
// The X16's card reads its image one sector at a time. After a few reads in a row, host_file_read takes a
// whole piece of the file from the Pi's card and serves the next reads from memory.
//
// circle-newlib's lseek takes an int, so a file past 2 GB cannot be seeked to its end.

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "host.h"

#define AHEAD_SIZE 32768	// The piece, in bytes.
#define AHEAD_RUN 2		// The reads that must go on from the one before.

struct host_file
{
	FILE *file;
	int64_t pos;		// Where the next read or write starts. The place in file is not used.
	int64_t read_start;	// The last read.
	int64_t read_end;
	unsigned run;		// How many reads in a row went on from the one before.
	int64_t ahead_pos;	// Where ahead starts in the file.
	int64_t ahead_size;	// The bytes that ahead holds, or 0.
	uint8_t ahead[AHEAD_SIZE];
};

// Trap: newlib's own buffer is 512 bytes, and fread fills it again and again for a longer read. Each
// time is a read of its own from the card. Without a buffer, fread asks FatFs for all of it at once.
struct host_file *
host_file_open(const char *path, const char *mode)
{
	struct host_file *f = (struct host_file *)calloc(1, sizeof *f);
	if (!f)
		return 0;
	f->file = fopen(path, mode);
	if (!f->file) {
		free(f);
		return 0;
	}
	setvbuf(f->file, 0, _IONBF, 0);
	return f;
}

// Reads up to size bytes at f->pos from the Pi's card, without ahead.
static uint64_t
read_card(struct host_file *f, void *data, uint64_t size)
{
	return fseek(f->file, f->pos, SEEK_SET) ? 0 : fread(data, 1, size, f->file);
}

uint64_t
host_file_read(struct host_file *f, void *data, uint64_t size)
{
	uint8_t *to = (uint8_t *)data;
	uint64_t done = 0;

	// The X16's card reads the next sector before the X16 asks for it, and reads it again when the X16
	// does. So a read that starts inside the last one also goes on from it.
	f->run = f->pos >= f->read_start && f->pos <= f->read_end ? f->run + 1 : 0;
	f->read_start = f->pos;
	while (done < size) {
		uint64_t left = size - done;
		int64_t at = f->pos - f->ahead_pos;
		if (at < 0 || at >= f->ahead_size) {
			if (f->run < AHEAD_RUN || left >= AHEAD_SIZE) {
				uint64_t count = read_card(f, to + done, left);
				f->pos += count;
				done += count;
				break;
			}
			// The piece ends at a multiple of its size, so that the next one is a single read.
			f->ahead_pos = f->pos;
			f->ahead_size = read_card(f, f->ahead, AHEAD_SIZE - f->pos % AHEAD_SIZE);
			if (f->ahead_size == 0)
				break;
			at = 0;
		}
		uint64_t count = f->ahead_size - at;
		if (count > left)
			count = left;
		memcpy(to + done, f->ahead + at, count);
		f->pos += count;
		done += count;
	}
	f->read_end = f->pos;
	return done;
}

// Returns the bytes written, or 0 when the flush fails. Whole sectors are on the card before the call
// returns: the Pi is switched off with 6502DOS.IMG open. FatFs keeps a part of a sector, and a file's new
// size, in memory until host_file_close.
uint64_t
host_file_write(struct host_file *f, const void *data, uint64_t size)
{
	if (fseek(f->file, f->pos, SEEK_SET))
		return 0;
	uint64_t written = fwrite(data, 1, size, f->file);
	if (fflush(f->file))
		written = 0;

	// ahead must hold what the card holds.
	int64_t start = f->pos > f->ahead_pos ? f->pos : f->ahead_pos;
	int64_t end = f->pos + (int64_t)size;
	if (end > f->ahead_pos + f->ahead_size)
		end = f->ahead_pos + f->ahead_size;
	if (written != size)
		f->ahead_size = 0;
	else if (start < end)
		memcpy(f->ahead + (start - f->ahead_pos), (const uint8_t *)data + (start - f->pos), end - start);

	f->pos += written;
	return written;
}

int
host_file_seek(struct host_file *f, int64_t pos)
{
	if (pos < 0)
		return -1;
	f->pos = pos;
	return 0;
}

int64_t
host_file_size(struct host_file *f)
{
	return fseek(f->file, 0, SEEK_END) ? -1 : ftell(f->file);
}

void
host_file_close(struct host_file *f)
{
	fclose(f->file);
	free(f);
}

// circle-newlib has no access. It returns 0 when path exists and, for W_OK, is not read-only.
// Otherwise it returns -1 with errno from stat, or EACCES.
extern "C" int
access(const char *path, int mode)
{
	struct stat st;
	if (stat(path, &st))
		return -1;
	if ((mode & W_OK) && !(st.st_mode & S_IWUSR)) {
		errno = EACCES;
		return -1;
	}
	return 0;
}
