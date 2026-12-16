// The SDL host's file calls: host_file_open, host_file_read, host_file_write, host_file_seek,
// host_file_size and host_file_close. Each is a thin wrapper over SDL_RWops.

#include <stdint.h>
#include <SDL.h>
#include "host.h"

struct host_file *
host_file_open(const char *path, const char *mode)
{
	return (struct host_file *)SDL_RWFromFile(path, mode);
}

uint64_t
host_file_read(struct host_file *f, void *data, uint64_t size)
{
	return SDL_RWread((SDL_RWops *)f, data, 1, size);
}

uint64_t
host_file_write(struct host_file *f, const void *data, uint64_t size)
{
	return SDL_RWwrite((SDL_RWops *)f, data, 1, size);
}

int
host_file_seek(struct host_file *f, int64_t pos)
{
	return SDL_RWseek((SDL_RWops *)f, pos, RW_SEEK_SET) < 0 ? -1 : 0;
}

int64_t
host_file_size(struct host_file *f)
{
	return SDL_RWsize((SDL_RWops *)f);
}

void
host_file_close(struct host_file *f)
{
	SDL_RWclose((SDL_RWops *)f);
}
