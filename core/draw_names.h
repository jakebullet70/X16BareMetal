// X16BM: from here to draw_names_end.h, these names in video.c mean the drawing's copy. See draw.h.
// Keep the two lists the same. It has no include guard: video.c includes it more than once.

#ifdef X16BM_DRAW
#define video_ram draw_video_ram
#define palette draw_palette
#define sprite_data draw_sprite_data
#define reg_layer draw_reg_layer
#define reg_composer draw_reg_composer
#define video_space_read draw_space_read
#endif
