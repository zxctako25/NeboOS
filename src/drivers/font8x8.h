#ifndef FONT8X8_H
#define FONT8X8_H

#include <stdint.h>

void gfx_draw_char(char c, int x, int y, uint32_t color);
void gfx_draw_string(const char *str, int x, int y, uint32_t color);

#endif
