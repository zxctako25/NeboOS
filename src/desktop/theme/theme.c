#include "theme.h"
#include "../../drivers/font8x8.h"
#include "../../drivers/vbe.h"

int theme_strlen(const char *s) {
    int n = 0;
    while (s[n]) n++;
    return n;
}

void theme_text(const char *s, int x, int y, uint32_t col) {
    if (!vbe_rect_visible(x, y, theme_strlen(s) * 8, 8)) return;
        gfx_draw_string(s, x, y, col);
}

void theme_text_center(const char *s, int cx, int y, uint32_t col) {
    theme_text(s, cx - theme_strlen(s) * 4, y, col);
}

void theme_text_shadow(const char *s, int x, int y, uint32_t col) {
    theme_text(s, x + 1, y + 1, 0x000000);
    theme_text(s, x, y, col);
}
