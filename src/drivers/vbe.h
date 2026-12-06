#ifndef VBE_H
#define VBE_H

#include <stdint.h>

void vbe_init(uint32_t mb_info_ptr);
int  vbe_get_width(void);
int  vbe_get_height(void);

void vbe_set_clip(int x, int y, int w, int h);
void vbe_reset_clip(void);
void vbe_get_clip(int *x0, int *y0, int *x1, int *y1);
int  vbe_rect_visible(int x, int y, int w, int h);

void vbe_put_pixel(int x, int y, uint32_t color);
void vbe_fill_rect(int x, int y, int w, int h, uint32_t color);
void vbe_fill_rect_alpha(int x, int y, int w, int h, uint32_t color, int alpha);
void vbe_fill_round_rect(int x, int y, int w, int h, int r, uint32_t color);
void vbe_fill_round_rect_alpha(int x, int y, int w, int h, int r, uint32_t color, int alpha);
void vbe_fill_circle(int cx, int cy, int r, uint32_t color, int alpha);
void vbe_fill_gradient_v(int x, int y, int w, int h, uint32_t c1, uint32_t c2);
void vbe_draw_shadow(int x, int y, int w, int h, int spread, int strength);
void vbe_clear(uint32_t color);

void vbe_present_rect(int x, int y, int w, int h);
void vbe_swap_buffers(void);

void vbe_cursor_set(int x, int y);
void vbe_cursor_move(int x, int y);

#endif
