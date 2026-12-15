// Stands in for extern/include/stb_image_write.h. This build writes no screenshot.
// stbi_write_png fails, so video.c prints its warning.

#ifndef STUB_STB_IMAGE_WRITE_H
#define STUB_STB_IMAGE_WRITE_H

static inline int stbi_write_png(char const *filename, int w, int h, int comp,
		const void *data, int stride_in_bytes)
{
	return 0;
}

#endif
