// Stands in for x16-emulator's Windows window code. This build leaves the window corners as
// Windows draws them.

struct SDL_Window;

void
video_win32_set_rounded_corners(struct SDL_Window *window)
{
}
