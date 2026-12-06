#ifndef THEME_H
#define THEME_H

#include <stdint.h>

#define COLOR_BG_DARK 0x15172A
#define COLOR_BG_LIGHT 0x181A2B
#define COLOR_ACCENT 0x4C7BF4
#define COLOR_TEXT 0xE6E6E6
#define COLOR_TEXT_DIM 0xB8BCD6
#define COLOR_WIN_BG 0x1E1E1E
#define COLOR_WIN_TITLE 0x1D1F2E
#define COLOR_CLOSE_RED 0xE81123
#define COLOR_TASKBAR 0x1D1F2E
#define COLOR_START_HOV 0x3E3E3E

void theme_text(const char *s, int x, int y, uint32_t col);
void theme_text_center(const char *s, int cx, int y, uint32_t col);
void theme_text_shadow(const char *s, int x, int y, uint32_t col);
int  theme_strlen(const char *s);

#endif
