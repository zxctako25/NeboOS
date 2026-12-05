#ifndef VBE_H
#define VBE_H

#include <stdint.h>

void vbe_init(uint32_t mb_info_ptr);
void vbe_put_pixel(int x, int y, uint32_t color);
void vbe_fill_rect(int x, int y, int w, int h, uint32_t color);
void vbe_clear(uint32_t color);
void vbe_swap_buffers(void);
int vbe_get_width(void);
int vbe_get_height(void);

#endif
