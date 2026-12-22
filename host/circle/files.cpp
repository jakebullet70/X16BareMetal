// The Pi host's file calls: host_file_open, host_file_read, host_file_write, host_file_seek,
// host_file_size and host_file_close, over newlib's stdio. newlib reaches the card through FatFs.
//
// circle-newlib's lseek takes an int, so a file past 2 GB cannot be seeked to its end.

#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include "host.h"

struct host_file *
host_file_open(const char *path, const char *mode)
{
	return (struct host_file *)fopen(path, mode);
}

uint64_t
host_file_read(struct host_file *f, void *data, uint64_t size)
{
	return fread(data, 1, size, (FILE *)f);
}

// Returns the bytes written, or 0 when the flush fails. The flush puts whole sectors on the card
// before the call returns: the Pi is switched off with SD.IMG open. FatFs keeps a part of a sector,
// and a file's new size, in memory until host_file_close.
uint64_t
host_file_write(struct host_file *f, const void *data, uint64_t size)
{
	uint64_t written = fwrite(data, 1, size, (FILE *)f);
	return fflush((FILE *)f) ? 0 : written;
}

int
host_file_seek(struct host_file *f, int64_t pos)
{
	return fseek((FILE *)f, pos, SEEK_SET) ? -1 : 0;
}

int64_t
host_file_size(struct host_file *f)
{
	FILE *file = (FILE *)f;
	long pos = ftell(file);
	if (pos < 0 || fseek(file, 0, SEEK_END))
		return -1;
	long size = ftell(file);
	if (fseek(file, pos, SEEK_SET))
		return -1;
	return size;
}

void
host_file_close(struct host_file *f)
{
	fclose((FILE *)f);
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
