#include "vbe.h"
#include "../mm/kheap.h"

#define CUR_W 13
#define CUR_H 19

static uint32_t *vram = 0;
static uint32_t *bb = 0;
static int width = 0;
static int height = 0;
static uint32_t pitch = 0;

static int clx0 = 0, cly0 = 0, clx1 = 0, cly1 = 0;
static int cur_x = 0, cur_y = 0, cur_ready = 0;

static const char *const cursor_map[18] = {
    "X...........",
    "XX..........",
    "XoX.........",
    "XooX........",
    "XoooX.......",
    "XooooX......",
    "XoooooX.....",
    "XooooooX....",
    "XoooooooX...",
    "XooooooooX..",
    "XoooooooooX.",
    "XooooooXXXXX",
    "XooXooX.....",
    "XoX.XooX....",
    "XX..XooX....",
    "X....XooX...",
    ".....XooX...",
    "......XX....",
};

static inline void fill32(uint32_t *p, int n, uint32_t c) {
    __asm__ volatile ("rep stosl" : "+D"(p), "+c"(n) : "a"(c) : "memory");
}

static inline void copy32(uint32_t *d, const uint32_t *s, int n) {
    __asm__ volatile ("rep movsl" : "+D"(d), "+S"(s), "+c"(n) : : "memory");
}

static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int imax(int a, int b) { return a > b ? a : b; }

static inline uint32_t blend(uint32_t d, uint32_t s, uint32_t a) {
    uint32_t ia = 255 - a;
    uint32_t rb = (s & 0x00FF00FF) * a + (d & 0x00FF00FF) * ia + 0x00800080;
    rb = ((rb + ((rb >> 8) & 0x00FF00FF)) >> 8) & 0x00FF00FF;
    uint32_t g = ((s >> 8) & 0xFF) * a + ((d >> 8) & 0xFF) * ia + 128;
    g = ((g + (g >> 8)) >> 8) & 0xFF;
    return rb | (g << 8);
}

static int isqrt(int n) {
    int r = 0;
    while ((r + 1) * (r + 1) <= n)
        r++;
    return r;
}

static int clip_rect(int *x, int *y, int *w, int *h) {
    int x0 = imax(*x, clx0), y0 = imax(*y, cly0);
    int x1 = imin(*x + *w, clx1), y1 = imin(*y + *h, cly1);
    if (x1 <= x0 || y1 <= y0)
        return 0;
    *x = x0; *y = y0; *w = x1 - x0; *h = y1 - y0;
    return 1;
}

void vbe_init(uint32_t mb_info_ptr) {
    uint8_t *mb = (uint8_t*)mb_info_ptr;
    uint32_t flags = *(uint32_t*)(mb + 0);

    if (flags & (1 << 12)) {
        vram   = (uint32_t*)*(uint32_t*)(mb + 88);
        pitch  = *(uint32_t*)(mb + 96);
        width  = (int)*(uint32_t*)(mb + 100);
        height = (int)*(uint32_t*)(mb + 104);
    } else {
        vram = (uint32_t*)0xFD000000;
        width = 1024;
        height = 768;
        pitch = 1024 * 4;
    }

    bb = (uint32_t*)kmalloc((uint32_t)width * (uint32_t)height * 4);
    if (bb)
        fill32(bb, width * height, 0);

    cur_x = width / 2;
    cur_y = height / 2;
    vbe_reset_clip();
}

int vbe_get_width(void)  {
    return width;
}

int vbe_get_height(void) {
    return height;
}

void vbe_set_clip(int x, int y, int w, int h) {
    int x1 = x + w, y1 = y + h;
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (x1 > width)
        x1 = width;
    if (y1 > height)
        y1 = height;
    if (x1 < x)
        x1 = x;
    if (y1 < y)
        y1 = y;
    clx0 = x; cly0 = y; clx1 = x1; cly1 = y1;
}

void vbe_reset_clip(void) {
    clx0 = 0; cly0 = 0; clx1 = width; cly1 = height;
}

void vbe_get_clip(int *x0, int *y0, int *x1, int *y1) {
    *x0 = clx0; *y0 = cly0; *x1 = clx1; *y1 = cly1;
}

int vbe_rect_visible(int x, int y, int w, int h) {
    return !(x >= clx1 || y >= cly1 || x + w <= clx0 || y + h <= cly0);
}

void vbe_put_pixel(int x, int y, uint32_t color) {
    if (!bb)
        return;
    if (x < clx0 || x >= clx1 || y < cly0 || y >= cly1)
        return;
    bb[y * width + x] = color;
}

void vbe_fill_rect(int x, int y, int w, int h, uint32_t color) {
    if (!bb || !clip_rect(&x, &y, &w, &h))
        return;
    for (int j = 0; j < h; j++) {
        fill32(bb + (y + j) * width + x, w, color);
    }
}

void vbe_fill_rect_alpha(int x, int y, int w, int h, uint32_t color, int alpha) {
    if (!bb || alpha <= 0)
        return;
    if (alpha >= 255) {
        vbe_fill_rect(x, y, w, h, color);
        return;
    }

    if (!clip_rect(&x, &y, &w, &h))
        return;
    for (int j = 0; j < h; j++) {
        uint32_t *p = bb + (y + j) * width + x;
        for (int i = 0; i < w; i++) {
            p[i] = blend(p[i], color, (uint32_t)alpha);
        }
    }
}

static int corner_inset(int r, int d) {
    int Y = 2 * (r - d) - 1;
    int v = 4 * r * r - Y * Y;
    int half = (isqrt(v) + 1) / 2;
    return r - half;
}

void vbe_fill_round_rect_alpha(int x, int y, int w, int h, int r, uint32_t color, int alpha) {
    if (!bb || w <= 0 || h <= 0)
        return;
    if (r * 2 > h)
        r = h / 2;
    if (r * 2 > w)
        r = w / 2;
    if (r <= 0) {
        vbe_fill_rect_alpha(x, y, w, h, color, alpha);
        return;
    }

    for (int j = 0; j < h; j++) {
        int yy = y + j;
        if (yy < cly0 || yy >= cly1)
            continue;
        int inset = 0;
        if (j < r)
            inset = corner_inset(r, j);
        else if (j >= h - r)
            inset = corner_inset(r, h - 1 - j);
        vbe_fill_rect_alpha(x + inset, yy, w - 2 * inset, 1, color, alpha);
    }
}

void vbe_fill_round_rect(int x, int y, int w, int h, int r, uint32_t color) {
    vbe_fill_round_rect_alpha(x, y, w, h, r, color, 255);
}

void vbe_fill_circle(int cx, int cy, int r, uint32_t color, int alpha) {
    if (!bb || r <= 0)
        return;
    for (int dy = -r; dy <= r; dy++) {
        int yy = cy + dy;
        if (yy < cly0 || yy >= cly1)
            continue;
        int hw = isqrt(r * r + r - dy * dy);
        vbe_fill_rect_alpha(cx - hw, yy, 2 * hw + 1, 1, color, alpha);
    }
}

void vbe_fill_gradient_v(int x, int y, int w, int h, uint32_t c1, uint32_t c2) {
    if (!bb || h <= 0 || w <= 0)
        return;

    int x0 = imax(x, clx0), x1 = imin(x + w, clx1);
    if (x1 <= x0)
        return;
    int j0 = imax(0, cly0 - y), j1 = imin(h, cly1 - y);

    int r1 = (c1 >> 16) & 0xFF, g1 = (c1 >> 8) & 0xFF, b1 = c1 & 0xFF;
    int r2 = (c2 >> 16) & 0xFF, g2 = (c2 >> 8) & 0xFF, b2 = c2 & 0xFF;

    for (int j = j0; j < j1; j++) {
        int t = (h > 1) ? (j * 255) / (h - 1) : 0;
        uint32_t r = (uint32_t)(r1 + (r2 - r1) * t / 255);
        uint32_t g = (uint32_t)(g1 + (g2 - g1) * t / 255);
        uint32_t b = (uint32_t)(b1 + (b2 - b1) * t / 255);
        fill32(bb + (y + j) * width + x0, x1 - x0, (r << 16) | (g << 8) | b);
    }
}

void vbe_draw_shadow(int x, int y, int w, int h, int spread, int strength) {
    int off = spread / 2;
    for (int i = 1; i <= spread; i++) {
        int k = spread - i + 1;
        int a = strength * k * k / (spread * spread);
        int X = x - i, Y = y - i + off, W = w + 2 * i, H = h + 2 * i;
        vbe_fill_rect_alpha(X, Y, W, 1, 0x000000, a);
        vbe_fill_rect_alpha(X, Y + H - 1, W, 1, 0x000000, a);
        vbe_fill_rect_alpha(X, Y + 1, 1, H - 2, 0x000000, a);
        vbe_fill_rect_alpha(X + W - 1, Y + 1, 1, H - 2, 0x000000, a);
    }
}

void vbe_clear(uint32_t color) {
    if (!bb)
        return;
    fill32(bb, width * height, color);
}

static void raw_copy(int x, int y, int w, int h) {
    if (!bb || !vram)
        return;

    int x1 = x + w, y1 = y + h;
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (x1 > width)
        x1 = width;
    if (y1 > height)
        y1 = height;
    if (x1 <= x || y1 <= y)
        return;

    int n = x1 - x;
    for (int j = y; j < y1; j++) {
        uint32_t *d = (uint32_t*)((uint8_t*)vram + (uint32_t)j * pitch) + x;
        copy32(d, bb + j * width + x, n);
    }
}

static char cmap(int i, int j) {
    if (i < 0 || j < 0 || i >= 12 || j >= 18)
        return '.';
    return cursor_map[j][i];
}

static void cursor_paint(void) {
    if (!bb || !vram)
        return;

    for (int j = 0; j < CUR_H; j++) {
        int py = cur_y + j;
        if (py < 0 || py >= height)
            continue;

        for (int i = 0; i < CUR_W; i++) {
            int px = cur_x + i;
            if (px < 0 || px >= width)
                continue;

            char c = cmap(i, j);
            uint32_t col;
            if (c == 'X')
                col = 0x000000;
            else if (c == 'o')
                col = 0xFFFFFF;
            else if (cmap(i - 1, j - 1) != '.')
                col = blend(bb[py * width + px], 0x000000, 100);
                else continue;
                *((uint32_t*)((uint8_t*)vram + (uint32_t)py * pitch) + px) = col;
        }
    }
}

void vbe_present_rect(int x, int y, int w, int h) {
    raw_copy(x, y, w, h);
    if (cur_ready)
        cursor_paint();
}

void vbe_swap_buffers(void) {
    raw_copy(0, 0, width, height);
    if (cur_ready)
        cursor_paint();
}

void vbe_cursor_set(int x, int y) {
    cur_x = x;
    cur_y = y;
    cur_ready = 1;
}

void vbe_cursor_move(int x, int y) {
    if (cur_ready && x == cur_x && y == cur_y)
        return;
    if (cur_ready) raw_copy(cur_x, cur_y, CUR_W, CUR_H);
        cur_x = x;
    cur_y = y;
    cur_ready = 1;
    cursor_paint();
}
