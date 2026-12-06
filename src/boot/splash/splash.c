#include "splash.h"
#include "../../drivers/vbe.h"
#include "../../drivers/font8x8.h"
#include "../../drivers/mouse.h"

static int slen(const char *s) {
    int n = 0;
    while (s[n]) n++;
    return n;
}

static void txt(const char *s, int x, int y, uint32_t col) {
    gfx_draw_string(s, x, y, col);
}

static void txt_center(const char *s, int cx, int y, uint32_t col) {
    txt(s, cx - slen(s) * 4, y, col);
}

static int in_rect(int px, int py, int x, int y, int w, int h) {
    return px >= x && px < x + w && py >= y && py < y + h;
}

static void draw_logo(int cx, int cy) {
    vbe_fill_circle(cx, cy, 50, 0x4C7BF4, 255);
    vbe_fill_circle(cx, cy, 46, 0x5B8CFF, 255);
    vbe_fill_circle(cx, cy, 42, 0x6C8CFF, 255);
    vbe_fill_circle(cx, cy, 38, 0x8AA6FF, 255);
    vbe_fill_circle(cx, cy, 34, 0x0A0E2A, 255);

    vbe_fill_round_rect(cx - 20, cy - 20, 40, 40, 10, 0xFFFFFF);
    vbe_fill_round_rect(cx - 15, cy - 15, 30, 30, 8, 0x4C7BF4);
    txt_center("N", cx, cy - 4, 0xFFFFFF);
}

static void draw_login(int cx, int cy) {
    vbe_fill_round_rect(cx - 150, cy + 20, 300, 220, 15, 0x1E2238);
    vbe_fill_rect(cx - 150, cy + 20, 300, 2, 0x2C3050);

    txt_center("NeboOS", cx, cy + 50, 0xFFFFFF);
    txt_center("Welcome to your desktop", cx, cy + 70, 0x8A8F9C);

    vbe_fill_round_rect(cx - 80, cy + 185, 160, 32, 8, 0x4C7BF4);
    txt_center("Log In", cx, cy + 195, 0xFFFFFF);
}

void splash_run(void) {
    int sw = vbe_get_width();
    int sh = vbe_get_height();
    int cx = sw / 2;
    int cy = sh / 2 - 160;

    int last_click = 0;

    vbe_clear(0x0A0E2A);
    draw_logo(cx, cy);
    txt_center("NeboOS", cx, cy + 70, 0xFFFFFF);
    txt_center("Loading system...", cx, cy + 90, 0x8A8F9C);

    draw_login(cx, cy);
    vbe_swap_buffers();

    while (1) {
        mouse_poll();
        int mx = mouse_get_x();
        int my = mouse_get_y();
        int click = mouse_get_left_click();

        vbe_cursor_move(mx, my);

        if (click && !last_click) {
            if (in_rect(mx, my, cx - 80, cy + 185, 160, 32)) {
                break;
            }
        }
        last_click = click;
        __asm__ volatile ("pause");
    }
}
