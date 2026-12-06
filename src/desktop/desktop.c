#include "desktop.h"
#include "../drivers/vbe.h"
#include "../drivers/font8x8.h"
#include "../drivers/mouse.h"
#include "../drivers/keyboard.h"
#include "../shell/shell.h"
#include "../shell/sys/sys.h"
#include "wm/wm.h"
#include "theme/theme.h"
#include "taskbar/taskbar.h"
#include "apps/files/files.h"
#include "apps/term/term.h"

#define TASK_H   44
#define TITLE_H  32
#define WIN_R    8
#define MENU_W   220
#define MENU_H   222
#define TZ_OFFSET 1

enum {
    W_FILES = 0,
    W_TERM = 1,
    W_COUNT = 2
};

enum {
    H_NONE = 0,
    H_ICON0 = 1,
    H_START = 4,
    H_MENU0 = 5,
    H_CLOSE0 = 9
};

static int sw = 0, sh = 0;
static int mx = 0, my = 0;
static int menu_open = 0;
static int hover = H_NONE;
static int drag_win = -1, drag_ox = 0, drag_oy = 0;

static int dirty = 0, dx0 = 0, dy0 = 0, dx1 = 0, dy1 = 0;

static int blink_on = 1;
static int clock_h = 0, clock_m = 0;

static int slen(const char *s) {
    int n = 0;
    while (s[n])
        n++;
    return n;
}

static int in_rect(int px, int py, int x, int y, int w, int h) {
    return px >= x && px < x + w && py >= y && py < y + h;
}

static void txt(const char *s, int x, int y, uint32_t col) {
    if (!vbe_rect_visible(x, y, slen(s) * 8, 8))
        return;
    gfx_draw_string(s, x, y, col);
}

static void txt_center(const char *s, int cx, int y, uint32_t col) {
    txt(s, cx - slen(s) * 4, y, col);
}

static void txt_shadow(const char *s, int x, int y, uint32_t col) {
    txt(s, x + 1, y + 1, 0x000000);
    txt(s, x, y, col);
}

static void dirty_add(int x, int y, int w, int h) {
    int x1 = x + w, y1 = y + h;
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (x1 > sw)
        x1 = sw;
    if (y1 > sh)
        y1 = sh;
    if (x1 <= x || y1 <= y)
        return;

    if (!dirty) {
        dx0 = x; dy0 = y; dx1 = x1; dy1 = y1; dirty = 1;
    } else {
        if (x < dx0)
            dx0 = x;
        if (y < dy0)
            dy0 = y;
        if (x1 > dx1)
            dx1 = x1;
        if (y1 > dy1)
            dy1 = y1;
    }
}

static void dirty_win(int i) {
    int wx, wy, ww, wh;
    wm_get_bounds(i, &wx, &wy, &ww, &wh);
    dirty_add(wx - 14, wy - 10, ww + 28, wh + 32);
}

static void dirty_menu(void) {
    dirty_add(8 - 14, sh - TASK_H - 8 - MENU_H - 10, MENU_W + 28, MENU_H + 32);
}

static inline void outb(uint16_t port, uint8_t v) {
    __asm__ volatile ("outb %0, %1" : : "a"(v), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t v;
    __asm__ volatile ("inb %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}
static inline uint32_t tsc_lo(void) {
    uint32_t lo, hi;
    __asm__ volatile ("rdtsc" : "=a"(lo), "=d"(hi));
    return lo;
}

static uint8_t cmos(uint8_t reg) {
    outb(0x70, reg);
    return inb(0x71);
}

static uint32_t cps = 1000000000u;
static uint32_t last_poll = 0, sec_tsc = 0, blink_origin = 0;
static int last_sec = -1;

static void time_poll(uint32_t now) {
    if (now - last_poll < cps / 50)
        return;

    last_poll = now;
    if (cmos(0x0A) & 0x80)
        return;

    uint8_t s = cmos(0x00), m = cmos(0x02), h = cmos(0x04), b = cmos(0x0B);
    if (!(b & 0x04)) {
        s = (uint8_t)((s & 0x0F) + (s >> 4) * 10);
        m = (uint8_t)((m & 0x0F) + (m >> 4) * 10);
        h = (uint8_t)((h & 0x0F) + (h >> 4) * 10);
    }

    h = (uint8_t)((h + TZ_OFFSET) % 24);
    if (s != last_sec) {
        if (last_sec >= 0 && s == (last_sec + 1) % 60) {
            uint32_t d = now - sec_tsc;
            if (d > 100000000u)
                cps = d;
        }
        sec_tsc = now;
        last_sec = s;
    }

    if (m != clock_m || h != clock_h) {
        clock_m = m;
        clock_h = h;
        dirty_add(sw - 90, sh - TASK_H, 90, TASK_H);
    }
}

static int close_btn_hit(int i, int px, int py) {
    int wx, wy, ww, wh;
    wm_get_bounds(i, &wx, &wy, &ww, &wh);
    int cx = wx + 20, cy = wy + 16;
    int dx = px - cx, dy = py - cy;
    return dx * dx + dy * dy <= 8 * 8;
}

static int icon_x(void) {
    return 24;
}

static int icon_y(int i) {
    return 28 + i * 100;
}

static int menu_x(void) {
    return 8;
}

static int menu_y(void) {
    return sh - TASK_H - 8 - MENU_H;
}

static int menu_item_y(int i) {
    return menu_y() + 60 + i * 36 + (i >= 2 ? 8 : 0);
}

static void hover_rect(int id, int *x, int *y, int *w, int *h) {
    *x = *y = *w = *h = 0;
    if (id >= H_ICON0 && id < H_ICON0 + 3) {
        *x = icon_x() - 8; *y = icon_y(id - H_ICON0) - 8; *w = 72; *h = 92;
    } else if (id == H_START) {
        *x = 8; *y = sh - TASK_H + 6; *w = 84; *h = 32;
    } else if (id >= H_MENU0 && id < H_MENU0 + 4) {
        *x = menu_x() + 8; *y = menu_item_y(id - H_MENU0); *w = MENU_W - 16; *h = 32;
    } else if (id >= H_CLOSE0 && id < H_CLOSE0 + W_COUNT) {
        int wx, wy, ww, wh;
        wm_get_bounds(id - H_CLOSE0, &wx, &wy, &ww, &wh);
        *x = wx + 20 - 9; *y = wy + 16 - 9; *w = 18; *h = 18;
    }
}

static int compute_hover(void) {
    if (menu_open) {
        for (int i = 0; i < 4; i++) {
            if (in_rect(mx, my, menu_x() + 8, menu_item_y(i), MENU_W - 16, 32))
                return H_MENU0 + i;
        }
        if (in_rect(mx, my, menu_x(), menu_y(), MENU_W, MENU_H))
            return H_NONE;
    }
    if (in_rect(mx, my, 8, sh - TASK_H + 6, 84, 32))
        return H_START;
    if (my >= sh - TASK_H)
        return H_NONE;

    int wi = wm_at(mx, my);
    if (wi >= 0)
        return close_btn_hit(wi, mx, my) ? H_CLOSE0 + wi : H_NONE;

    for (int i = 0; i < 3; i++) {
        if (in_rect(mx, my, icon_x() - 8, icon_y(i) - 8, 72, 92))
            return H_ICON0 + i;
    }
    return H_NONE;
}

static void update_hover(void) {
    int nh = compute_hover();
    if (nh == hover)
        return;

    int x, y, w, h;
    hover_rect(hover, &x, &y, &w, &h);
    if (w)
        dirty_add(x, y, w, h);
    hover_rect(nh, &x, &y, &w, &h);
    if (w)
        dirty_add(x, y, w, h);
    hover = nh;
}

static int tri(int x, int period, int amp) {
    int t = x % period;
    if (t < 0)
        t += period;
    if (t > period / 2)
        t = period - t;
    return t * amp / (period / 2);
}

static void draw_wallpaper(void) {
    int hh = sh * 6 / 10;
    vbe_fill_gradient_v(0, 0, sw, hh, 0x0A0E2A, 0x2B2D73);
    vbe_fill_gradient_v(0, hh, sw, sh - hh, 0x2B2D73, 0xB5517F);

    uint32_t s = 0x1234567u;
    for (int i = 0; i < 170; i++) {
        s = s * 1664525u + 1013904223u;
        int x = (int)((s >> 8) % (uint32_t)sw);
        s = s * 1664525u + 1013904223u;
        int y = (int)((s >> 8) % (uint32_t)(sh * 55 / 100));
        s = s * 1664525u + 1013904223u;
        int b = (int)(s >> 24);
        uint32_t col = b > 200 ? 0xFFFFFF : (b > 100 ? 0xB8BEE8 : 0x7A80B0);
        vbe_put_pixel(x, y, col);
        if (b > 235) {
            vbe_put_pixel(x + 1, y, col);
            vbe_put_pixel(x, y + 1, col);
            vbe_put_pixel(x - 1, y, 0x6A70A8);
            vbe_put_pixel(x, y - 1, 0x6A70A8);
        }
    }

    int mxp = sw - 150, myp = 110;
    vbe_fill_circle(mxp, myp, 90, 0xBFC8FF, 8);
    vbe_fill_circle(mxp, myp, 68, 0xBFC8FF, 12);
    vbe_fill_circle(mxp, myp, 50, 0xDCE2FF, 18);
    vbe_fill_circle(mxp, myp, 30, 0xF2EFD9, 255);
    vbe_fill_circle(mxp - 9, myp - 6, 6, 0xC9C5AC, 150);
    vbe_fill_circle(mxp + 10, myp + 8, 5, 0xC9C5AC, 150);
    vbe_fill_circle(mxp + 2, myp - 15, 4, 0xC9C5AC, 150);

    int cx0, cy0, cx1, cy1;
    vbe_get_clip(&cx0, &cy0, &cx1, &cy1);
    int base = sh - TASK_H;
    for (int x = cx0; x < cx1; x++) {
        int t1 = base - 130 - tri(x + 200, 520, 60) - tri(x * 3 + 50, 140, 10);
        vbe_fill_rect(x, t1, 1, sh - t1, 0x211F5C);
        int t2 = base - 50 - tri(x + 40, 340, 45) - tri(x * 2, 90, 6);
        vbe_fill_rect(x, t2, 1, sh - t2, 0x15123F);
    }
}

static void draw_icon_glyph(int i, int x, int y) {
    int cx = x + 28;
    if (i == 0) {
        vbe_fill_round_rect(x, y, 56, 56, 14, 0x4C7BF4);
        for (int k = 0; k < 11; k++)
            vbe_fill_rect(cx - (k * 2 + 2), y + 12 + k, (k * 2 + 2) * 2, 1, 0xFFFFFF);
        vbe_fill_rect(cx - 13, y + 23, 26, 16, 0xF0F3FF);
        vbe_fill_rect(cx - 4, y + 28, 8, 11, 0x4C7BF4);
    } else if (i == 1) {
        vbe_fill_round_rect(x, y, 56, 56, 14, 0xF0A030);
        vbe_fill_round_rect(x + 10, y + 14, 20, 10, 3, 0xFFE2A0);
        vbe_fill_round_rect(x + 10, y + 19, 36, 24, 4, 0xFFF1CC);
        vbe_fill_round_rect(x + 10, y + 25, 36, 18, 4, 0xFFFFFF);
    } else {
        vbe_fill_round_rect(x - 1, y - 1, 58, 58, 15, 0x4A4F63);
        vbe_fill_round_rect(x, y, 56, 56, 14, 0x16171F);
        txt(">", x + 14, y + 24, 0x8AE234);
        txt(">", x + 15, y + 24, 0x8AE234);
        vbe_fill_rect(x + 28, y + 31, 12, 2, 0xE6E6E6);
    }
}

static void draw_icons(void) {
    static const char *const names[3] = { "Home", "Files", "Terminal" };
    for (int i = 0; i < 3; i++) {
        int x = icon_x(), y = icon_y(i);
        if (hover == H_ICON0 + i)
            vbe_fill_round_rect_alpha(x - 8, y - 8, 72, 92, 10, 0xFFFFFF, 38);
        vbe_fill_round_rect_alpha(x + 2, y + 4, 56, 56, 14, 0x000000, 70);
        draw_icon_glyph(i, x, y);
        txt_shadow(names[i], x + 28 - slen(names[i]) * 4, y + 64, 0xFFFFFF);
    }
}

static void draw_window_content(int i, int wx, int wy, int ww, int wh) {
    if (i == W_FILES) {
        files_draw_content(wx, wy + TITLE_H, ww, wh - TITLE_H);
    } else {
        term_draw(wx, wy + TITLE_H, ww, wh - TITLE_H, (wm_top_open() == i), blink_on);
    }
}

static void draw_window(int i) {
    int wx, wy, ww, wh;
    wm_get_bounds(i, &wx, &wy, &ww, &wh);
    int focused = (wm_top_open() == i);
    uint32_t body  = (i == W_TERM) ? 0x14161F : 0x20233A;
    uint32_t title = focused ? 0x2B2F4A : 0x22253A;

    vbe_draw_shadow(wx, wy, ww, wh, 12, focused ? 120 : 70);
    vbe_fill_round_rect(wx - 1, wy - 1, ww + 2, wh + 2, WIN_R + 1, focused ? 0x4A5278 : 0x2E3350);
    vbe_fill_round_rect(wx, wy, ww, wh, WIN_R, body);
    vbe_fill_round_rect(wx, wy, ww, TITLE_H + WIN_R, WIN_R, title);
    vbe_fill_rect(wx, wy + TITLE_H, ww, WIN_R, body);
    vbe_fill_rect(wx, wy + TITLE_H, ww, 1, 0x0E0F18);

    int cx = wx + 20, cy = wy + 16;
    int hc = (hover == H_CLOSE0 + i);
    vbe_fill_circle(cx, cy, 6, focused ? (hc ? 0xFF8A84 : 0xFF5F57) : 0x4A4F63, 255);
    vbe_fill_circle(cx + 20, cy, 6, focused ? 0xFEBC2E : 0x4A4F63, 255);
    vbe_fill_circle(cx + 40, cy, 6, focused ? 0x28C840 : 0x4A4F63, 255);
    if (hc) txt("x", cx - 3, cy - 3, 0x5A0000);

    txt_center(wm_get_title(i), wx + ww / 2, wy + 12, focused ? 0xE6E9F5 : 0x8B90A6);

    draw_window_content(i, wx, wy, ww, wh);
}

static void draw_taskbar(void) {
    int ty = sh - TASK_H;
    vbe_fill_rect_alpha(0, ty, sw, TASK_H, 0x0C0E1C, 228);
    vbe_fill_rect_alpha(0, ty, sw, 1, 0xFFFFFF, 28);

    uint32_t sc = menu_open ? 0x5568E0 : (hover == H_START ? 0x3B4670 : 0x2B3150);
    vbe_fill_round_rect(8, ty + 6, 84, 32, 8, sc);
    vbe_fill_round_rect(20, ty + 14, 7, 7, 2, 0x6C8CFF);
    vbe_fill_round_rect(29, ty + 14, 7, 7, 2, 0x8AE234);
    vbe_fill_round_rect(20, ty + 23, 7, 7, 2, 0xFCE94F);
    vbe_fill_round_rect(29, ty + 23, 7, 7, 2, 0xEF5350);
    txt("Start", 46, ty + 18, 0xFFFFFF);

    int k = 0;
    for (int i = 0; i < W_COUNT; i++) {
        if (!wm_is_open(i)) continue;
        int bx = 104 + k * 128;
        int active = (wm_top_open() == i);
        vbe_fill_round_rect(bx, ty + 6, 120, 32, 8, active ? 0x2F3555 : 0x1C2036);
        txt(wm_get_title(i), bx + 12, ty + 18, active ? 0xFFFFFF : 0xA0A5C0);
        if (active) vbe_fill_round_rect(bx + 40, ty + 35, 40, 3, 1, 0x6C8CFF);
        k++;
    }

    char t[6];
    t[0] = (char)('0' + clock_h / 10); t[1] = (char)('0' + clock_h % 10);
    t[2] = ':';
    t[3] = (char)('0' + clock_m / 10); t[4] = (char)('0' + clock_m % 10);
    t[5] = 0;
    txt(t, sw - 66, ty + 18, 0xFFFFFF);
}

static void draw_menu(void) {
    int x = menu_x(), y = menu_y();
    vbe_draw_shadow(x, y, MENU_W, MENU_H, 12, 120);
    vbe_fill_round_rect(x - 1, y - 1, MENU_W + 2, MENU_H + 2, 11, 0x363C62);
    vbe_fill_round_rect(x, y, MENU_W, MENU_H, 10, 0x181B2E);

    vbe_fill_circle(x + 30, y + 30, 14, 0x6C8CFF, 255);
    txt("N", x + 26, y + 26, 0xFFFFFF);
    txt("nebo", x + 54, y + 22, 0xFFFFFF);
    txt("NeboOS 0.1", x + 54, y + 36, 0x8A8F9C);
    vbe_fill_rect(x + 12, y + 54, MENU_W - 24, 1, 0x2C3050);

    static const char *const items[4] = { "Files", "Terminal", "Restart", "Shut down" };
    static const uint32_t dots[4] = { 0xF0A030, 0x8AE234, 0xFCE94F, 0xEF5350 };
    for (int i = 0; i < 4; i++) {
        int iy = menu_item_y(i);
        if (hover == H_MENU0 + i) vbe_fill_round_rect(x + 8, iy, MENU_W - 16, 32, 7, 0x2C3354);
        vbe_fill_round_rect(x + 20, iy + 10, 12, 12, 4, dots[i]);
        txt(items[i], x + 44, iy + 12, 0xFFFFFF);
    }
    vbe_fill_rect(x + 12, menu_item_y(2) - 5, MENU_W - 24, 1, 0x2C3050);
}

static void draw_all(void) {
    draw_wallpaper();
    draw_icons();
    for (int k = 0; k < 2; k++) {
        int i = wm_zorder(k);
        if (wm_is_open(i)) draw_window(i);
    }
    draw_taskbar();
    if (menu_open) draw_menu();
}

static void flush(void) {
    if (!dirty) return;
    int w = dx1 - dx0, h = dy1 - dy0;
    vbe_set_clip(dx0, dy0, w, h);
    draw_all();
    vbe_reset_clip();
    vbe_present_rect(dx0, dy0, w, h);
    dirty = 0;
}

static void menu_action(int i) {
    menu_open = 0;
    dirty_menu();
    if (i == 0) wm_open(W_FILES);
    else if (i == 1) wm_open(W_TERM);
    else if (i == 2) sys_reboot();
    else sys_poweroff();
}

static void on_press(void) {
    if (menu_open) {
        for (int i = 0; i < 4; i++) {
            if (in_rect(mx, my, menu_x() + 8, menu_item_y(i), MENU_W - 16, 32)) {
                menu_action(i);
                return;
            }
        }
        if (in_rect(mx, my, menu_x(), menu_y(), MENU_W, MENU_H)) return;
    }

    if (in_rect(mx, my, 8, sh - TASK_H + 6, 84, 32)) {
        menu_open = !menu_open;
        dirty_menu();
        dirty_add(8, sh - TASK_H, 90, TASK_H);
        return;
    }

    if (menu_open) {
        menu_open = 0;
        dirty_menu();
    }

    if (my >= sh - TASK_H) {
        int k = 0;
        for (int i = 0; i < W_COUNT; i++) {
            if (!wm_is_open(i)) continue;
            if (in_rect(mx, my, 104 + k * 128, sh - TASK_H + 6, 120, 32)) { wm_raise(i); return; }
            k++;
        }
        return;
    }

    int wi = wm_at(mx, my);
    if (wi >= 0) {
        wm_raise(wi);
        if (close_btn_hit(wi, mx, my)) {
            wm_close(wi);
        } else {
            int wx, wy, ww, wh;
            wm_get_bounds(wi, &wx, &wy, &ww, &wh);
            if (my < wy + TITLE_H) {
                drag_win = wi;
                drag_ox = mx - wx;
                drag_oy = my - wy;
            }
        }
        return;
    }

    for (int i = 0; i < 3; i++) {
        if (in_rect(mx, my, icon_x() - 8, icon_y(i) - 8, 72, 92)) {
            wm_open(i == 2 ? W_TERM : W_FILES);
            return;
        }
    }
}

static void drag_update(void) {
    int wx, wy, ww, wh;
    wm_get_bounds(drag_win, &wx, &wy, &ww, &wh);
    int nx = mx - drag_ox, ny = my - drag_oy;
    if (nx + ww > sw) nx = sw - ww;
    if (ny + wh > sh - TASK_H) ny = sh - TASK_H - wh;
    if (nx < 0) nx = 0;
    if (ny < 0) ny = 0;
    if (nx == wx && ny == wy) return;

    dirty_win(drag_win);
    wm_set_pos(drag_win, nx, ny);
    dirty_win(drag_win);
}

void desktop_init(void) {
    sw = vbe_get_width();
    sh = vbe_get_height();

    wm_init(sw, sh);
    shell_init();

    menu_open = 0;
    drag_win = -1;
    hover = H_NONE;
}

void desktop_run(void) {
    int last_click = 0;
    int pmx, pmy;

    mouse_poll();
    mx = pmx = mouse_get_x();
    my = pmy = mouse_get_y();

    blink_origin = tsc_lo();
    last_poll = blink_origin;

    dirty_add(0, 0, sw, sh);
    vbe_cursor_set(mx, my);
    flush();

    while (1) {
        mouse_poll();
        mx = mouse_get_x();
        my = mouse_get_y();
        int click = mouse_get_left_click();
        uint32_t now = tsc_lo();

        if (mx != pmx || my != pmy) {
            vbe_cursor_move(mx, my);
            update_hover();
            if (drag_win >= 0) drag_update();
            pmx = mx;
            pmy = my;
        }
        if (click && !last_click) {
            on_press();
            update_hover();
        }
        if (!click && last_click) {
            drag_win = -1;
        }
        last_click = click;

        if (keyboard_has_key()) {
            int term_focus = wm_is_open(W_TERM) && wm_top_open() == W_TERM;
            while (keyboard_has_key()) {
                char c = keyboard_getchar();
                if (term_focus) shell_handle_key(c);
            }
            if (term_focus) {
                blink_origin = now;
                blink_on = 1;
                if (shell_should_close()) {
                    wm_close(W_TERM);
                    update_hover();
                } else {
                    int wx, wy, ww, wh;
                    wm_get_bounds(W_TERM, &wx, &wy, &ww, &wh);
                    dirty_add(wx, wy + TITLE_H, ww, wh - TITLE_H);
                }
            }
        }

        time_poll(now);
        if (wm_is_open(W_TERM) && wm_top_open() == W_TERM) {
            int nb = (int)(((now - blink_origin) / (cps / 2)) & 1) == 0;
            if (nb != blink_on) {
                blink_on = nb;
                int wx, wy, ww, wh;
                wm_get_bounds(W_TERM, &wx, &wy, &ww, &wh);
                int rx, ry, rw, rh;
                shell_input_rect(wx, wy + TITLE_H, ww, wh - TITLE_H, &rx, &ry, &rw, &rh);
                dirty_add(rx, ry, rw, rh);
            }
        }

        flush();
        __asm__ volatile ("pause");
    }
}
