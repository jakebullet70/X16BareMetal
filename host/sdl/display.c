// The SDL host's display: host_init, host_shutdown, host_draw_start, host_frame, host_mouse_grab,
// host_cursor, host_title and host_ask_reset.
// The window settings come from main.c's globals.
// host_frame does not wait for the vertical sync; timing.c holds the speed on the PC.

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <SDL.h>
#include "glue.h"
#include "host.h"
#include "host_sdl.h"
#include "video.h"

#define FRAME_WIDTH 640
#define FRAME_HEIGHT 480
#define APPROX_TITLEBAR_HEIGHT 30

extern int window_scale;
extern float screen_x_scale;
extern float window_opacity;
extern char *scale_quality;
extern bool fullscreen;

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;

SDL_Window *
host_sdl_window(void)
{
	return window;
}

bool
host_init(void)
{
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, scale_quality);
	SDL_SetHint(SDL_HINT_GRAB_KEYBOARD, "1"); // Grabs keyboard shortcuts from the system during window grab
	if (SDL_CreateWindowAndRenderer(FRAME_WIDTH * window_scale * screen_x_scale, FRAME_HEIGHT * window_scale,
	                                SDL_WINDOW_ALLOW_HIGHDPI, &window, &renderer) != 0) {
		fprintf(stderr, "SDL_CreateWindowAndRenderer failed: %s\n", SDL_GetError());
		return false;
	}
	SDL_SetWindowResizable(window, true);
	SDL_RenderSetLogicalSize(renderer, FRAME_WIDTH * screen_x_scale, FRAME_HEIGHT);

	texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING,
	                            FRAME_WIDTH, FRAME_HEIGHT);
	if (texture == NULL) {
		fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
		return false;
	}

	SDL_SetWindowTitle(window, WINDOW_TITLE);
	if (fullscreen) {
		SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN);
	} else {
		// Keeps the title bar on the screen.
		int winX, winY;
		SDL_GetWindowPosition(window, &winX, &winY);
		if (winX < 0 || winY < APPROX_TITLEBAR_HEIGHT) {
			winX = winX < 0 ? 0 : winX;
			winY = winY < APPROX_TITLEBAR_HEIGHT ? APPROX_TITLEBAR_HEIGHT : winY;
			SDL_SetWindowPosition(window, winX, winY);
		}
	}
	SDL_SetWindowOpacity(window, window_opacity);
	return true;
}

void
host_shutdown(void)
{
	SDL_SetWindowFullscreen(window, 0);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	window = NULL;
	renderer = NULL;
	texture = NULL;
}

// host_init has set up all that host_frame needs.
void
host_draw_start(void)
{
}

void
host_frame(const uint8_t *pixels)
{
	SDL_UpdateTexture(texture, NULL, pixels, FRAME_WIDTH * 4);
	SDL_RenderClear(renderer);
	SDL_RenderCopy(renderer, texture, NULL, NULL);
	SDL_RenderPresent(renderer);
}

#ifdef X16BM_DRAW
void
host_draw_wake(void)
{
	video_draw();
}
#endif

void
host_mouse_grab(bool grab, bool keys)
{
	SDL_SetWindowGrab(window, grab && keys);
	SDL_SetRelativeMouseMode(grab);
}

void
host_cursor(bool show)
{
	SDL_ShowCursor(show ? SDL_ENABLE : SDL_DISABLE);
}

void
host_title(const char *title)
{
	SDL_SetWindowTitle(window, title);
}

bool
host_ask_reset(const char *message)
{
	const SDL_MessageBoxButtonData btns[2] = {
		{SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 0, "Reset Machine"},
		{SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, -1, "Ignore"}
	};
	const SDL_MessageBoxData msg_box = {
		SDL_MESSAGEBOX_ERROR, window, "Error", message,
		2, btns, NULL
	};
	int return_btn;
	return SDL_ShowMessageBox(&msg_box, &return_btn) == 0 && return_btn == 0;
}
